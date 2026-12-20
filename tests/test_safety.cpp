// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>
#include <ste/ste.hpp>

#include <array>
#include <limits>
#include <span>

namespace {

constexpr auto largest = std::numeric_limits<std::size_t>::max();

template<class S>
concept CanSplit = requires(S&& s) { ste::Split(std::forward<S>(s), ','); };
template<class S>
concept CanView = requires(S&& s) { std::forward<S>(s).View(); };
template<class S>
concept CanTakeLeft = requires(S&& s) { std::forward<S>(s).Left(1); };
static_assert(CanSplit<std::string&> && CanSplit<std::string_view>);
static_assert(!CanSplit<std::string> && !CanSplit<ste::str>);
static_assert(!CanView<ste::StringBuilder> && !CanTakeLeft<ste::str>);
static_assert(std::same_as<decltype(ste::StringBuilder{}.ToString()), std::string>);

TEST(Safety, RepeatsOwnStorage) {
    for (auto reserve : {0U, 512U}) {
        ste::StringBuilder b{"abcdefghijklmnopqrstuvwxyz"};
        b.Reserve(reserve);
        auto reference = b.ToString();
        b.AppendRepeated(b.View(), 2);
        EXPECT_EQ(b.ToString(), ste::Repeat(reference, 3));
        reference = b.ToString();
        b.AppendRepeated(b.View().substr(4, 21), 12);
        EXPECT_EQ(b.ToString(), reference + ste::Repeat(reference.substr(4, 21), 12));
    }
}

TEST(Safety, EmptyAndOversizedRanges) {
    ste::StringBuilder b{"start"};
    EXPECT_THROW(b.AppendRepeated("ab", largest), std::length_error);
    b.AppendRepeated("", largest);
    EXPECT_EQ(b.ToString(), "start");
    EXPECT_THROW((void)ste::Repeat("ab", largest), std::length_error);
    EXPECT_TRUE(ste::Repeat("", largest).empty());
    EXPECT_TRUE(ste::Chunk(std::vector<int>{}, largest).empty());
    EXPECT_EQ(ste::Chunk(std::array{1, 2}, largest), (std::vector<std::vector<int>>{{1, 2}}));
}

TEST(Safety, BorrowedSplitIncludesFinalEmptyField) {
    std::vector<std::string_view> fields;
    for (auto part : ste::SplitView(",a,,", ',')) fields.push_back(part);
    EXPECT_EQ(fields, (std::vector<std::string_view>{"", "a", "", ""}));
    EXPECT_TRUE(std::ranges::empty(ste::SplitView("", ',')));
    EXPECT_EQ(ste::Split({}, ',').size(), 1U);
}

TEST(Safety, StrictBase64) {
    for (auto invalid : {"=AAA", "A=AA", "AA=A", "A===", "AAAAAA=A", "TQ==TQ==", "Zh==", "Zm9="})
        EXPECT_FALSE(ste::FromBase64(invalid)) << invalid;
    constexpr std::array encoded{"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
    for (std::size_t i = 0; i < encoded.size(); ++i) {
        auto prefix = std::string_view("foobar").substr(0, i);
        EXPECT_EQ(ste::ToBase64(prefix), encoded[i]);
        EXPECT_EQ(ste::FromBase64(encoded[i]), prefix);
    }
}

TEST(Safety, NonAsciiBytesStayIntact) {
    for (auto bytes : {"\xC2\xA0", "\xC3\xA0", "\xE2\x82\xA0"}) {
        auto input = std::string("a") + bytes + "b";
        EXPECT_EQ(ste::ToCamelCase(input), std::string("A") + bytes + "b");
        EXPECT_EQ(ste::ToPascalCase(input), std::string("A") + bytes + "b");
        EXPECT_EQ(ste::ToKebabCase(input), input);
    }
}

TEST(Safety, ViewsAreOwnedWhenStored) {
    std::vector<std::string> text{"hello", "world"};
    auto view = [](const std::string& s) { return std::string_view(s); };
    auto grouped = ste::GroupBy(text, view);
    auto dict = ste::ToDictionary(text, view, view);
    std::array<std::string_view, 2> borrowed{text[0], text[1]};
    std::promise<void> start;
    auto join = ste::JoinAsync(std::span(borrowed), [gate = start.get_future().share()](std::string_view s) {
        gate.wait();
        return s;
    }, "-");
    text.clear();
    start.set_value();
    EXPECT_EQ(join.get(), "hello-world");
    EXPECT_EQ(grouped.at("hello").front(), "hello");
    EXPECT_EQ(dict.at("world"), "world");
}

struct Gate {
    std::coroutine_handle<> suspended;
    bool await_ready() const noexcept { return false; }
    void await_suspend(std::coroutine_handle<> h) noexcept { suspended = h; }
    void await_resume() const noexcept {}
};

ste::Task<int> delayed(Gate& gate) {
    co_await gate;
    co_return 41;
}

ste::Task<int> increment(ste::Task<int> input) {
    co_return 1 + co_await input;
}

ste::Task<int> failing() {
    throw std::runtime_error("failed");
    co_return 0;
}

TEST(Safety, TaskConsumesOnceIncludingErrors) {
    ste::Task<int> empty;
    EXPECT_FALSE(empty.Ready());
    EXPECT_THROW(empty.Get(), std::future_error);
    EXPECT_THROW(increment(std::move(empty)).Get(), std::future_error);
    auto failed = failing();
    EXPECT_THROW(failed.Get(), std::runtime_error);
    EXPECT_THROW(failed.Get(), std::future_error);
    auto source = ste::ToTitleCaseTask("abc");
    auto target = std::move(source);
    EXPECT_THROW(source.Get(), std::future_error);
    EXPECT_EQ(target.Get(), "Abc");
    EXPECT_THROW(target.Get(), std::future_error);
}

TEST(Safety, TaskSerializesCompletionAndRegistration) {
    for (int i = 0; i < 50; ++i) {
        Gate gate{};
        auto child = delayed(gate);
        EXPECT_FALSE(child.Ready());
        std::jthread producer([h = gate.suspended] { h.resume(); });
        auto parent = increment(std::move(child));
        EXPECT_EQ(parent.Get(), 42);
    }
}

TEST(Safety, AbandonedTaskCompletesOnItsProducer) {
    Gate gate{};
    { auto task = increment(delayed(gate)); }
    gate.suspended.resume();
}

}  // namespace
