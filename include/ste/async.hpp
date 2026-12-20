// SPDX-License-Identifier: MIT
// Stellar Toolkit Extensions — ste::async
//
// Asynchronous analogues of the C# API. Two tiers:
//
//  1. Future-based (portable, works on every compiler today):
//         ste::ToCamelCaseAsync(sv) -> std::future<std::string>
//         ste::ToPascalCaseAsync(sv) -> std::future<std::string>
//         ste::ToTitleCaseAsync(sv)  -> std::future<std::string>
//         ste::JoinAsync(range, formatter, sep) -> std::future<std::string>
//
//  2. Coroutine-based (C++20/23 `co_await` support):
//         ste::Task<std::string> ste::ToCamelCaseTask(std::string sv);
//     Task<T> is a minimal eager task type (satisfies the Awaitable concept,
//     suspend-never for the initial suspend, symmetric transfer via
//     final_suspend). Enough to compose async pipelines in user code.
//
//  JoinAsync snapshots its input before returning. Futures are awaited in order.
#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <coroutine>
#include <exception>
#include <functional>
#include <future>
#include <mutex>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "strings.hpp"

namespace ste {

// ============================================================================
//  Task<T> — minimal eager coroutine return type
// ============================================================================

template <class T>
class Task {
public:
    struct promise_type {
        std::optional<T> value;
        std::exception_ptr error;
        std::mutex mutex;
        std::condition_variable completed;
        std::coroutine_handle<> continuation{};
        bool finished = false;
        bool abandoned = false;

        Task get_return_object() noexcept {
            return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_never initial_suspend() noexcept { return {}; }

        struct final_awaiter {
            bool await_ready() noexcept { return false; }
            std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept {
                auto& p = h.promise();
                std::unique_lock lock(p.mutex);
                if (p.abandoned) {
                    // The pending producer owns the frame until final suspension.
                    lock.unlock();
                    h.destroy();
                    return std::noop_coroutine();
                }
                p.finished = true;
                p.completed.notify_one();
                // Copy the continuation before releasing the lock. The consumer
                // can destroy the suspended frame immediately after unlock.
                return p.continuation ? p.continuation : std::noop_coroutine();
            }
            void await_resume() noexcept {}
        };
        final_awaiter final_suspend() noexcept { return {}; }

        template <class U>
        void return_value(U&& v) { value.emplace(std::forward<U>(v)); }
        void unhandled_exception() noexcept { error = std::current_exception(); }
    };

    Task() = default;
    explicit Task(std::coroutine_handle<promise_type> h) noexcept : handle_(h) {}
    Task(const Task&)            = delete;
    Task& operator=(const Task&) = delete;
    Task(Task&& o) noexcept : handle_(std::exchange(o.handle_, nullptr)) {}
    Task& operator=(Task&& other) noexcept {
        if (this != &other) {
            reset();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }
    ~Task() { reset(); }

    [[nodiscard]] bool Ready() const {
        if (!handle_) return false;
        auto& p = handle_.promise();
        std::lock_guard lock(p.mutex);
        return p.finished;
    }

    // Like std::future, each task has a single consumer. The awaiting
    // coroutine owns the task even if the caller moves or drops its wrapper.
    Task operator co_await() noexcept { return std::move(*this); }

    bool await_ready() const {
        require_state();
        return Ready();
    }
    bool await_suspend(std::coroutine_handle<> waiter) {
        require_state();
        auto& p = handle_.promise();
        std::lock_guard lock(p.mutex);
        if (p.finished) return false;
        p.continuation = waiter;
        return true;
    }
    T await_resume() { return consume(false); }
    T Get() { return consume(true); }

private:
    void require_state() const {
        if (!handle_) throw std::future_error(std::future_errc::no_state);
    }

    T consume(bool wait) {
        require_state();
        Task owner(std::move(*this));
        auto& p = owner.handle_.promise();
        {
            std::unique_lock lock(p.mutex);
            if (wait) p.completed.wait(lock, [&] { return p.finished; });
            if (!p.finished) throw std::future_error(std::future_errc::no_state);
        }
        if (p.error) std::rethrow_exception(p.error);
        return std::move(p.value.value());
    }

    void reset() noexcept {
        if (!handle_) return;
        auto& p = handle_.promise();
        {
            std::lock_guard lock(p.mutex);
            if (!p.finished) {
                p.abandoned = true;
                p.continuation = {};
                return;
            }
        }
        handle_.destroy();
    }

    std::coroutine_handle<promise_type> handle_{};
};

// ============================================================================
//  Future-based async variants — mirror C# Task<T> style
// ============================================================================

[[nodiscard]] inline std::future<std::string> ToCamelCaseAsync(std::string name) {
    return std::async(std::launch::async,
        [n = std::move(name)] { return ste::ToCamelCase(n); });
}
[[nodiscard]] inline std::future<std::string> ToPascalCaseAsync(std::string name) {
    return std::async(std::launch::async,
        [n = std::move(name)] { return ste::ToPascalCase(n); });
}
[[nodiscard]] inline std::future<std::string> ToTitleCaseAsync(std::string name) {
    return std::async(std::launch::async,
        [n = std::move(name)] { return ste::ToTitleCase(n); });
}
[[nodiscard]] inline std::future<std::string> ToSlugAsync(std::string name) {
    return std::async(std::launch::async,
        [n = std::move(name)] { return ste::ToSlug(n); });
}

// ============================================================================
//  JoinAsync — consumes a range of values, or a range of std::future<T>.
//
// Two overloads so MSVC doesn't get tripped up by an `if constexpr` branch
// that would otherwise be parsed for both instantiations.
// ============================================================================

namespace detail {
template <class T>
struct is_future : std::false_type {};
template <class T>
struct is_future<std::future<T>>        : std::true_type {};
template <class T>
struct is_future<std::shared_future<T>> : std::true_type {};

template <class R>
inline constexpr bool range_of_futures_v =
    is_future<std::remove_cvref_t<std::ranges::range_value_t<R>>>::value;

// Owning the range object alone does not own the elements of a span, a
// transform view, or a vector of string_views. Copy those before launching.
template <std::ranges::input_range R>
auto snapshot(R&& range) {
    using T = stored_value_t<std::ranges::range_value_t<R>>;
    if constexpr (std::same_as<std::remove_cvref_t<R>, std::vector<T>>) {
        return std::forward<R>(range);
    } else {
        std::vector<T> values;
        if constexpr (std::ranges::sized_range<R>) values.reserve(std::ranges::size(range));
        for (auto&& item : range) {
            if constexpr (!std::ranges::borrowed_range<R> &&
                          (!std::ranges::view<std::remove_cvref_t<R>> ||
                           !std::is_lvalue_reference_v<decltype(item)>))
                values.emplace_back(std::move(item));
            else
                values.emplace_back(item);
        }
        return values;
    }
}
}  // namespace detail

// (a) Plain-value range.
template <std::ranges::input_range R, class Fn>
    requires (!detail::range_of_futures_v<R>)
[[nodiscard]] inline std::future<std::string>
JoinAsync(R&& range, Fn formatter, std::string separator = "") {
    return std::async(std::launch::async,
        [r = detail::snapshot(std::forward<R>(range)), f = std::move(formatter),
         sep = std::move(separator)]() mutable {
            std::string out;
            bool first = true;
            for (auto&& item : r) {
                if (!first) out.append(sep);
                out.append(f(item));
                first = false;
            }
            return out;
        });
}

// (b) Future range — await each future in order, then format.
template <std::ranges::input_range R, class Fn>
    requires detail::range_of_futures_v<R>
[[nodiscard]] inline std::future<std::string>
JoinAsync(R&& range, Fn formatter, std::string separator = "") {
    return std::async(std::launch::async,
        [r = detail::snapshot(std::forward<R>(range)), f = std::move(formatter),
         sep = std::move(separator)]() mutable {
            std::string out;
            bool first = true;
            for (auto&& fut : r) {
                if (!first) out.append(sep);
                auto awaited = fut.get();
                out.append(f(awaited));
                first = false;
            }
            return out;
        });
}

// Drain every future, even after an error. A single coordinator observes
// outcomes in input order, including deferred work and invalid handles.
template <std::ranges::input_range R>
    requires detail::range_of_futures_v<R>
[[nodiscard]] inline auto WhenAll(R&& futures) {
    return std::async(std::launch::async,
        [pending = detail::snapshot(std::forward<R>(futures))]() mutable {
            auto collect = [&](auto consume) {
                std::exception_ptr first_error;
                for (auto& future : pending) {
                    try {
                        if (!future.valid()) throw std::future_error(std::future_errc::no_state);
                        consume(future);
                    } catch (...) {
                        if (!first_error) first_error = std::current_exception();
                    }
                }
                if (first_error) std::rethrow_exception(first_error);
            };
            using Result = decltype(pending.front().get());
            if constexpr (std::is_void_v<Result>) {
                collect([](auto& future) { future.get(); });
            } else {
                std::vector<detail::stored_value_t<Result>> results;
                results.reserve(pending.size());
                collect([&](auto& future) { results.emplace_back(future.get()); });
                return results;
            }
        });
}

namespace detail {
template <class Fn, class T>
decltype(auto) invoke_transform(Fn& fn, const T& item, std::stop_token token) {
    if constexpr (std::invocable<Fn&, const T&, std::stop_token>)
        return std::invoke(fn, item, token);
    else
        return std::invoke(fn, item);
}
}  // namespace detail

// One independent callable per worker. Results keep input order even when
// individual calls finish out of order. No worker outlives the returned future.
template <std::ranges::input_range R, std::copy_constructible Fn>
[[nodiscard]] inline auto TransformAsync(R&& range, Fn transform, std::size_t max_concurrency,
                                         std::stop_token cancellation = {}) {
    if (!max_concurrency) throw std::invalid_argument("TransformAsync: zero concurrency");
    auto values = detail::snapshot(std::forward<R>(range));
    using T = typename decltype(values)::value_type;
    using Result = detail::stored_value_t<decltype(detail::invoke_transform(
        transform, std::declval<const T&>(), cancellation))>;
    static_assert(std::is_object_v<Result>, "TransformAsync requires a value result");

    return std::async(std::launch::async,
        [items = std::move(values), fn = std::move(transform), max_concurrency, cancellation] {
            std::stop_source stop;
            std::stop_callback cancel(cancellation, [&] { stop.request_stop(); });
            std::atomic<std::size_t> next{0};
            std::vector<std::optional<Result>> slots(items.size());
            std::once_flag failed;
            std::exception_ptr error;
            auto worker = [&, work = fn]() mutable {
                try {
                    while (!stop.stop_requested()) {
                        const auto i = next.fetch_add(1, std::memory_order_relaxed);
                        if (i >= items.size()) break;
                        slots[i].emplace(detail::invoke_transform(work, items[i], stop.get_token()));
                    }
                } catch (...) {
                    std::call_once(failed, [&] { error = std::current_exception(); });
                    stop.request_stop();
                }
            };
            // The coordinator also runs work, so the limit counts all threads.
            const auto count = std::min(max_concurrency, items.size());
            {
                std::vector<std::jthread> workers;
                try {
                    if (count > 1) workers.reserve(count - 1);
                    for (std::size_t i = 1; i < count && !stop.stop_requested(); ++i)
                        workers.emplace_back(worker);
                    worker();
                } catch (...) {
                    stop.request_stop();
                    throw;
                }
            }
            if (error) std::rethrow_exception(error);
            if (stop.stop_requested()) throw std::system_error(std::make_error_code(std::errc::operation_canceled));
            std::vector<Result> results;
            results.reserve(slots.size());
            for (auto& slot : slots) results.emplace_back(std::move(slot).value());
            return results;
        });
}

// ============================================================================
//  Coroutine-based variants
// ============================================================================

inline Task<std::string> ToCamelCaseTask(std::string name) {
    co_return ste::ToCamelCase(name);
}
inline Task<std::string> ToPascalCaseTask(std::string name) {
    co_return ste::ToPascalCase(name);
}
inline Task<std::string> ToTitleCaseTask(std::string name) {
    co_return ste::ToTitleCase(name);
}

}  // namespace ste
