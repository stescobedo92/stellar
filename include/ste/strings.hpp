// SPDX-License-Identifier: MIT
// Stellar Toolkit Extensions — ste::strings
//
// Header-only C++23 string utilities matching the surface of
// BinaryCoffee.Extensions (C#) one-for-one, plus a curated set of
// professional extras. All hot paths are single-pass, use pre-reserved
// buffers, and accept std::string_view so callers never pay for a copy.
//
// Fluent syntax is available via ste::str (a thin std::string wrapper):
//     ste::str("hello world").ToCamelCase();   // → "HelloWorld"
// Free functions are also exported in the ste:: namespace for ergonomic
// use with raw std::string / std::string_view.
#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <ranges>
#include <regex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "csv.hpp"
#include "detail/ascii.hpp"
#include "detail/concepts.hpp"
#include "detail/graphemes.hpp"

namespace ste {

// ============================================================================
//  Predicates — IsNullOrEmpty / IsNullOrWhiteSpace (mirror C# BCL)
// ============================================================================

[[nodiscard]] constexpr bool IsNullOrEmpty(std::string_view s) noexcept {
    return s.empty();
}

[[nodiscard]] constexpr bool IsNullOrWhiteSpace(std::string_view s) noexcept {
    for (char c : s)
        if (!detail::is_space(c)) return false;
    return true;
}

// ============================================================================
//  Case conversion
// ============================================================================

// Matches C# BinaryCoffee.Extensions behaviour exactly: whitespace / separator
// toggles 'needUpper'; first non-ws char is uppercased; rest lowercased.
[[nodiscard]] inline std::string ToCamelCase(std::string_view name) {
    if (name.empty()) return {};
    std::string out;
    out.reserve(name.size());
    bool need_upper = true;
    for (char ch : name) {
        if (detail::is_space(ch)) {
            need_upper = true;
            continue;
        }
        out.push_back(need_upper ? detail::to_upper(ch) : detail::to_lower(ch));
        need_upper = false;
    }
    return out;
}

[[nodiscard]] inline std::string ToPascalCase(std::string_view name) {
    if (name.empty()) return {};
    std::string out;
    out.reserve(name.size());
    bool capitalize = true;
    for (char ch : name) {
        if (detail::is_space(ch)) {
            capitalize = true;
            continue;
        }
        out.push_back(capitalize ? detail::to_upper(ch) : detail::to_lower(ch));
        capitalize = false;
    }
    return out;
}

namespace detail {
template <bool Upper>
[[nodiscard]] inline std::string to_snake_impl(std::string_view name) {
    if (name.empty()) return {};
    std::string out;
    out.reserve(name.size() + name.size() / 4);
    bool started = false;
    char last = '\0';
    for (char ch : name) {
        if (is_upper(ch) && started && is_lower(last)) {
            out.push_back('_');
        }
        out.push_back(Upper ? to_upper(ch) : to_lower(ch));
        started = true;
        last = ch;
    }
    return out;
}
}  // namespace detail

[[nodiscard]] inline std::string ToSnakeLowerCase(std::string_view n) { return detail::to_snake_impl<false>(n); }
[[nodiscard]] inline std::string ToSnakeUpperCase(std::string_view n) { return detail::to_snake_impl<true>(n); }

// Extra (not in C#): kebab-case, same word-boundary rule as snake_case.
[[nodiscard]] inline std::string ToKebabCase(std::string_view name) {
    if (name.empty()) return {};
    std::string out;
    out.reserve(name.size() + name.size() / 4);
    bool started = false;
    char last = '\0';
    for (char ch : name) {
        if (detail::is_space(ch)) {
            if (started && !out.empty() && out.back() != '-') out.push_back('-');
            started = true;
            last = ch;
            continue;
        }
        if (detail::is_upper(ch) && started && detail::is_lower(last)) out.push_back('-');
        out.push_back(detail::to_lower(ch));
        started = true;
        last = ch;
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

// Title-case (ASCII invariant). Capitalizes first letter of each whitespace-separated word.
[[nodiscard]] inline std::string ToTitleCase(std::string_view name) {
    std::string out;
    out.reserve(name.size());
    bool at_word_start = true;
    for (char ch : name) {
        if (detail::is_space(ch)) {
            out.push_back(ch);
            at_word_start = true;
            continue;
        }
        out.push_back(at_word_start ? detail::to_upper(ch) : detail::to_lower(ch));
        at_word_start = false;
    }
    return out;
}

// ============================================================================
//  Regex and simple transforms
// ============================================================================

[[nodiscard]] inline bool MatchesPattern(std::string_view input, std::string_view pattern) {
    if (input.empty())   throw std::invalid_argument("input is empty");
    if (pattern.empty()) throw std::invalid_argument("pattern is empty");
    // std::regex needs std::string; construct once.
    std::regex re{std::string(pattern)};
    return std::regex_search(input.begin(), input.end(), re);
}

// Variadic convenience — RemoveCharacters(s, 'a', 'b') or RemoveCharacters(s, std::string_view{"ab"}).
[[nodiscard]] inline std::string RemoveCharacters(std::string_view input, std::string_view chars) {
    if (input.empty()) return {};
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        if (chars.find(c) == std::string_view::npos) out.push_back(c);
    }
    return out;
}

template <std::same_as<char>... Chars>
[[nodiscard]] inline std::string RemoveCharacters(std::string_view input, Chars... cs) {
    const std::array<char, sizeof...(Chars)> table{cs...};
    if (input.empty()) return {};
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        if (std::find(table.begin(), table.end(), c) == table.end()) out.push_back(c);
    }
    return out;
}

[[nodiscard]] inline std::string Reverse(std::string_view input) {
    std::string out(input.rbegin(), input.rend());
    return out;
}

// URL slug: lowercase ASCII, [^a-z0-9\s-] removed, whitespace runs → single '-', trimmed '-'.
[[nodiscard]] inline std::string ToSlug(std::string_view input) {
    if (input.empty()) return {};
    std::string out;
    out.reserve(input.size());
    bool prev_dash = true;  // trim leading
    for (char ch : input) {
        char low = detail::to_lower(ch);
        if ((low >= 'a' && low <= 'z') || (low >= '0' && low <= '9') || low == '-') {
            out.push_back(low);
            prev_dash = (low == '-');
        } else if (detail::is_space(ch)) {
            if (!prev_dash) { out.push_back('-'); prev_dash = true; }
        }
        // anything else silently dropped
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

[[nodiscard]] inline std::string CapitalizeWords(std::string_view input) {
    if (input.empty()) return {};
    std::string out;
    out.reserve(input.size());
    bool word_start = true;
    for (char ch : input) {
        if (ch == ' ') { out.push_back(ch); word_start = true; continue; }
        out.push_back(word_start ? detail::to_upper(ch) : detail::to_lower(ch));
        word_start = false;
    }
    return out;
}

[[nodiscard]] inline std::string NormalizeSpaces(std::string_view input) {
    // Trim leading/trailing whitespace then collapse internal whitespace runs to a single space.
    std::size_t b = 0;
    std::size_t e = input.size();
    while (b < e && detail::is_space(input[b])) ++b;
    while (e > b && detail::is_space(input[e - 1])) --e;
    if (b == e) return {};
    std::string out;
    out.reserve(e - b);
    bool prev_space = false;
    for (std::size_t i = b; i < e; ++i) {
        char c = input[i];
        if (detail::is_space(c)) {
            if (!prev_space) out.push_back(' ');
            prev_space = true;
        } else {
            out.push_back(c);
            prev_space = false;
        }
    }
    return out;
}

[[nodiscard]] inline std::string StripTags(std::string_view input) {
    if (input.empty()) return {};
    std::string out;
    out.reserve(input.size());
    bool in_tag = false;
    for (char c : input) {
        if (c == '<')      in_tag = true;
        else if (c == '>') in_tag = false;
        else if (!in_tag)  out.push_back(c);
    }
    return out;
}

// ============================================================================
//  Extras — case-insensitive helpers (ASCII)
// ============================================================================

[[nodiscard]] inline bool EqualsIgnoreCase(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!detail::ieq(a[i], b[i])) return false;
    return true;
}

[[nodiscard]] inline bool StartsWithIgnoreCase(std::string_view s, std::string_view prefix) noexcept {
    if (prefix.size() > s.size()) return false;
    return EqualsIgnoreCase(s.substr(0, prefix.size()), prefix);
}

[[nodiscard]] inline bool EndsWithIgnoreCase(std::string_view s, std::string_view suffix) noexcept {
    if (suffix.size() > s.size()) return false;
    return EqualsIgnoreCase(s.substr(s.size() - suffix.size()), suffix);
}

[[nodiscard]] inline bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) noexcept {
    if (needle.empty()) return true;
    if (needle.size() > haystack.size()) return false;
    const std::size_t last = haystack.size() - needle.size();
    for (std::size_t i = 0; i <= last; ++i) {
        bool ok = true;
        for (std::size_t j = 0; j < needle.size(); ++j) {
            if (!detail::ieq(haystack[i + j], needle[j])) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

// ============================================================================
//  Extras — truncate, pad, repeat, left / right
// ============================================================================

[[nodiscard]] inline std::string Truncate(std::string_view input, std::size_t max_len,
                                          std::string_view ellipsis = "...") {
    if (input.size() <= max_len) return std::string(input);
    if (ellipsis.size() >= max_len) return std::string(input.substr(0, max_len));
    std::string out;
    out.reserve(max_len);
    out.append(input.substr(0, max_len - ellipsis.size()));
    out.append(ellipsis);
    return out;
}

enum class Utf8Error { InvalidInput, InvalidSuffix };

namespace detail {
inline std::optional<char32_t> next_utf8(std::string_view s, std::size_t& i) noexcept {
    const auto lead = static_cast<unsigned char>(s[i++]);
    if (lead < 0x80) return lead;
    if (lead < 0xC2 || lead > 0xF4) return std::nullopt;
    const std::size_t count = lead < 0xE0 ? 1 : lead < 0xF0 ? 2 : 3;
    if (s.size() - i < count) return std::nullopt;
    const auto second = static_cast<unsigned char>(s[i]);
    // Exclude overlong encodings, UTF-16 surrogates and values above U+10FFFF.
    if ((lead == 0xE0 && second < 0xA0) || (lead == 0xED && second > 0x9F) ||
        (lead == 0xF0 && second < 0x90) || (lead == 0xF4 && second > 0x8F))
        return std::nullopt;
    char32_t cp = lead & (0x3Fu >> count);
    for (std::size_t j = 0; j < count; ++j) {
        const auto byte = static_cast<unsigned char>(s[i++]);
        if ((byte & 0xC0) != 0x80) return std::nullopt;
        cp = (cp << 6) | (byte & 0x3Fu);
    }
    return cp;
}

// Validate all bytes, including the discarded tail. The returned index is the
// last complete code point boundary at or before the requested byte limit.
inline std::optional<std::size_t> utf8_prefix(std::string_view s, std::size_t limit) noexcept {
    std::size_t boundary = 0;
    for (std::size_t i = 0; i < s.size();) {
        if (!next_utf8(s, i)) return std::nullopt;
        if (i <= limit) boundary = i;
    }
    return boundary;
}
}  // namespace detail

[[nodiscard]] inline std::expected<std::string, Utf8Error>
TruncateGraphemes(std::string_view input, std::size_t max_clusters) {
    detail::grapheme_breaker breaker;
    std::size_t end = input.size();
    for (std::size_t i = 0; i < input.size();) {
        const auto start = i;
        const auto cp = detail::next_utf8(input, i);
        if (!cp) return std::unexpected(Utf8Error::InvalidInput);
        // Once the cut is known only UTF-8 validation remains.
        if (end == input.size() && breaker.starts_cluster(*cp)) {
            if (max_clusters == 0) end = start;
            else --max_clusters;
        }
    }
    return std::string(input.substr(0, end));
}

[[nodiscard]] inline std::expected<std::string, Utf8Error>
TruncateUtf8(std::string_view input, std::size_t max_bytes, std::string_view suffix = "...") {
    if (!detail::utf8_prefix(suffix, suffix.size())) return std::unexpected(Utf8Error::InvalidSuffix);
    if (input.size() <= max_bytes || suffix.size() > max_bytes) suffix = {};
    const auto prefix = detail::utf8_prefix(input, max_bytes - suffix.size());
    if (!prefix) return std::unexpected(Utf8Error::InvalidInput);
    std::string result;
    result.reserve(*prefix + suffix.size());
    result.append(input.substr(0, *prefix)).append(suffix);
    return result;
}

[[nodiscard]] inline std::string PadLeft(std::string_view input, std::size_t total_width, char pad = ' ') {
    if (input.size() >= total_width) return std::string(input);
    std::string out;
    out.reserve(total_width);
    out.append(total_width - input.size(), pad);
    out.append(input);
    return out;
}

[[nodiscard]] inline std::string PadRight(std::string_view input, std::size_t total_width, char pad = ' ') {
    if (input.size() >= total_width) return std::string(input);
    std::string out;
    out.reserve(total_width);
    out.append(input);
    out.append(total_width - input.size(), pad);
    return out;
}

[[nodiscard]] inline std::string Repeat(std::string_view s, std::size_t n) {
    std::string out;
    if (s.empty() || n == 0) return out;
    if (n > out.max_size() / s.size())
        throw std::length_error("Repeat: result too large");
    out.reserve(s.size() * n);
    for (std::size_t i = 0; i < n; ++i) out.append(s);
    return out;
}

// A borrowed result must never silently outlive a temporary owning string.
template <detail::temporary_string S>
std::string_view Left(S&&, std::size_t) = delete;
template <detail::temporary_string S>
std::string_view Right(S&&, std::size_t) = delete;

[[nodiscard]] constexpr std::string_view Left(std::string_view s, std::size_t n) noexcept {
    return s.substr(0, std::min(n, s.size()));
}

[[nodiscard]] constexpr std::string_view Right(std::string_view s, std::size_t n) noexcept {
    return n >= s.size() ? s : s.substr(s.size() - n);
}

// ============================================================================
//  Extras — classification / counting
// ============================================================================

enum class ParseIntError { InvalidBase, InvalidFormat, OutOfRange, TrailingCharacters };

template <std::integral T>
    requires (!std::same_as<T, bool> && std::same_as<T, std::remove_cv_t<T>> &&
              requires(const char* p, T& v) { std::from_chars(p, p, v, 10); })
[[nodiscard]] inline std::expected<T, ParseIntError>
TryParseInt(std::string_view input, int base = 10) noexcept {
    if (base < 2 || base > 36) return std::unexpected(ParseIntError::InvalidBase);
    if (input.empty()) return std::unexpected(ParseIntError::InvalidFormat);
    T value{};
    const auto* last = input.data() + input.size();
    const auto [ptr, ec] = std::from_chars(input.data(), last, value, base);
    if (ec == std::errc::result_out_of_range) return std::unexpected(ParseIntError::OutOfRange);
    if (ec != std::errc{}) return std::unexpected(ParseIntError::InvalidFormat);
    if (ptr != last) return std::unexpected(ParseIntError::TrailingCharacters);
    return value;
}

enum class ParseFloatError { InvalidFormat, OutOfRange, TrailingCharacters, NonFinite };

template <std::floating_point T = double>
    requires (std::same_as<T, std::remove_cv_t<T>> &&
              requires(const char* p, T& v) { std::from_chars(p, p, v, std::chars_format::general); })
[[nodiscard]] inline std::expected<T, ParseFloatError>
TryParseFloat(std::string_view input) noexcept {
    if (input.empty()) return std::unexpected(ParseFloatError::InvalidFormat);
    T value{};
    const auto* last = input.data() + input.size();
    const auto [ptr, ec] = std::from_chars(input.data(), last, value, std::chars_format::general);
    if (ec == std::errc::result_out_of_range) return std::unexpected(ParseFloatError::OutOfRange);
    if (ec != std::errc{}) return std::unexpected(ParseFloatError::InvalidFormat);
    if (ptr != last) return std::unexpected(ParseFloatError::TrailingCharacters);
    if (!std::isfinite(value)) return std::unexpected(ParseFloatError::NonFinite);
    return value;
}

[[nodiscard]] constexpr bool IsNumeric(std::string_view s) noexcept {
    if (s.empty()) return false;
    for (char c : s)
        if (!detail::is_digit(c)) return false;
    return true;
}

[[nodiscard]] constexpr bool IsAlpha(std::string_view s) noexcept {
    if (s.empty()) return false;
    for (char c : s)
        if (!detail::is_alpha(c)) return false;
    return true;
}

[[nodiscard]] constexpr bool IsAlphanumeric(std::string_view s) noexcept {
    if (s.empty()) return false;
    for (char c : s)
        if (!detail::is_alnum(c)) return false;
    return true;
}

[[nodiscard]] constexpr std::size_t WordCount(std::string_view s) noexcept {
    std::size_t count = 0;
    bool in_word = false;
    for (char c : s) {
        if (detail::is_space(c)) { in_word = false; }
        else if (!in_word)       { in_word = true; ++count; }
    }
    return count;
}

[[nodiscard]] constexpr std::size_t LineCount(std::string_view s) noexcept {
    if (s.empty()) return 0;
    std::size_t n = 1;
    for (char c : s) if (c == '\n') ++n;
    return n;
}

// ============================================================================
//  Extras — Split (eager std::vector<string_view>) and SplitView (lazy range)
// ============================================================================

template <detail::temporary_string S>
void Split(S&&, char, bool = true) = delete;
template <detail::temporary_string S>
void SplitView(S&&, char) = delete;

[[nodiscard]] inline std::vector<std::string_view> Split(std::string_view s, char sep,
                                                         bool keep_empty = true) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == sep) {
            if (keep_empty || i > start) out.emplace_back(s.data() + start, i - start);
            start = i + 1;
        }
    }
    if (keep_empty || start < s.size()) out.emplace_back(s.substr(start));
    return out;
}

// Match literals against the original text. A match starting inside another
// match can extend its mask. This makes overlapping secrets order-independent.
[[nodiscard]] inline std::string Redact(std::string_view input, std::span<const std::string_view> secrets,
                                        std::string_view mask = "[REDACTED]") {
    std::string result;
    std::size_t covered = 0;
    for (std::size_t pos = 0; pos < input.size(); ++pos) {
        const auto previous_end = covered;
        for (auto secret : secrets) {
            if (secret.empty() || (pos < covered && secret.size() <= covered - pos)) continue;
            if (input.substr(pos).starts_with(secret)) covered = pos + secret.size();
        }
        if (pos >= previous_end && pos < covered) {
            result.append(input.substr(previous_end, pos - previous_end));
            result.append(mask);
        }
    }
    result.append(input.substr(covered));
    return result;
}

[[nodiscard]] inline std::string Redact(std::string_view input, std::initializer_list<std::string_view> secrets,
                                        std::string_view mask = "[REDACTED]") {
    return Redact(input, std::span<const std::string_view>(secrets.begin(), secrets.size()), mask);
}

[[nodiscard]] inline std::string Redact(std::string_view input, std::string_view secret,
                                        std::string_view mask = "[REDACTED]") {
    return Redact(input, {secret}, mask);
}

// Preserve empty fields. With a finite limit the last field owns the unsplit tail.
[[nodiscard]] inline std::vector<std::string>
SplitOwned(std::string_view s, char sep, std::size_t max_parts = std::string_view::npos) {
    std::vector<std::string> fields;
    if (max_parts == 0) return fields;
    while (fields.size() < max_parts - 1) {
        const auto end = s.find(sep);
        if (end == s.npos) break;
        fields.emplace_back(s.substr(0, end));
        s.remove_prefix(end + 1);
    }
    fields.emplace_back(s);
    return fields;
}

// Lazy lightweight split — returns a std::ranges::split_view-like range.
[[nodiscard]] inline auto SplitView(std::string_view s, char sep) {
    return s | std::views::split(sep) | std::views::transform([](auto&& sub) {
        return std::string_view(sub.data(), sub.size());
    });
}

// ============================================================================
//  Extras — ReplaceAll
// ============================================================================

[[nodiscard]] inline std::string ReplaceAll(std::string_view input, std::string_view from,
                                            std::string_view to) {
    if (from.empty()) return std::string(input);
    std::string out;
    out.reserve(input.size());
    std::size_t pos = 0;
    while (pos <= input.size()) {
        const std::size_t hit = input.find(from, pos);
        if (hit == std::string_view::npos) { out.append(input.substr(pos)); break; }
        out.append(input.substr(pos, hit - pos));
        out.append(to);
        pos = hit + from.size();
    }
    return out;
}

// ============================================================================
//  Extras — Levenshtein distance (two-row DP, O(min(m,n)) memory)
// ============================================================================

[[nodiscard]] inline std::size_t LevenshteinDistance(std::string_view a, std::string_view b) {
    if (a.size() < b.size()) std::swap(a, b);
    if (b.empty()) return a.size();
    std::vector<std::size_t> prev(b.size() + 1), curr(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        curr[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t cost = (a[i - 1] == b[j - 1]) ? 0U : 1U;
            curr[j] = std::min({curr[j - 1] + 1, prev[j] + 1, prev[j - 1] + cost});
        }
        prev.swap(curr);
    }
    return prev[b.size()];
}

// Banded edit distance. Only columns within k of the diagonal can participate
// in a solution costing at most k edits. Row offsets keep memory O(min(n, k)+1).
[[nodiscard]] inline std::optional<std::size_t>
LevenshteinAtMost(std::string_view a, std::string_view b, std::size_t k) {
    if (a.size() < b.size()) std::swap(a, b);
    if (a.size() - b.size() > k) return std::nullopt;
    while (!b.empty() && a.front() == b.front()) {
        a.remove_prefix(1);
        b.remove_prefix(1);
    }
    while (!b.empty() && a.back() == b.back()) {
        a.remove_suffix(1);
        b.remove_suffix(1);
    }
    if (b.empty()) return a.size();
    if (k == 0) return std::nullopt;
    if (k >= a.size()) return LevenshteinDistance(a, b);

    const auto n = b.size();
    const auto width = k >= n / 2 ? n + 1 : 2 * k + 1;
    std::vector<std::size_t> prev(width), curr(width);
    std::size_t lo = 0, hi = std::min(k, n);
    for (std::size_t j = 0; j <= hi; ++j) prev[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        const auto first = i > k ? i - k : 0;
        const auto last = i >= n || k >= n - i ? n : i + k;
        auto best = k + 1;
        for (auto j = first; j <= last; ++j) {
            auto cost = k + 1;
            if (j > first) cost = std::min(cost, curr[j - first - 1] + 1);
            if (j <= hi) cost = std::min(cost, prev[j - lo] + 1);
            if (j > lo) cost = std::min(cost, prev[j - lo - 1] + (a[i - 1] != b[j - 1]));
            curr[j - first] = cost;
            best = std::min(best, cost);
        }
        if (best > k) return std::nullopt;
        prev.swap(curr);
        lo = first;
        hi = last;
    }
    if (prev[n - lo] > k) return std::nullopt;
    return prev[n - lo];
}

// ============================================================================
//  Extras — Base64 (RFC 4648, no line breaks)
// ============================================================================

namespace detail {
inline constexpr std::array<char, 64> b64_alphabet{
    'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P',
    'Q','R','S','T','U','V','W','X','Y','Z','a','b','c','d','e','f',
    'g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v',
    'w','x','y','z','0','1','2','3','4','5','6','7','8','9','+','/'};

// 256-entry decode table initialized at compile time.
inline constexpr auto make_b64_decode_table() {
    std::array<std::int8_t, 256> t{};
    for (auto& v : t) v = -1;
    for (std::int8_t i = 0; i < 64; ++i) t[static_cast<std::uint8_t>(b64_alphabet[i])] = i;
    return t;
}
inline constexpr auto b64_decode_table = make_b64_decode_table();
}  // namespace detail

[[nodiscard]] inline std::string ToBase64(std::string_view input) {
    std::string out;
    out.reserve(((input.size() + 2) / 3) * 4);
    std::size_t i = 0;
    while (i + 3 <= input.size()) {
        const auto b0 = static_cast<std::uint8_t>(input[i]);
        const auto b1 = static_cast<std::uint8_t>(input[i + 1]);
        const auto b2 = static_cast<std::uint8_t>(input[i + 2]);
        out.push_back(detail::b64_alphabet[b0 >> 2]);
        out.push_back(detail::b64_alphabet[((b0 & 0x03) << 4) | (b1 >> 4)]);
        out.push_back(detail::b64_alphabet[((b1 & 0x0F) << 2) | (b2 >> 6)]);
        out.push_back(detail::b64_alphabet[b2 & 0x3F]);
        i += 3;
    }
    if (i < input.size()) {
        const auto b0 = static_cast<std::uint8_t>(input[i]);
        const std::uint8_t b1 = (i + 1 < input.size()) ? static_cast<std::uint8_t>(input[i + 1]) : 0;
        out.push_back(detail::b64_alphabet[b0 >> 2]);
        out.push_back(detail::b64_alphabet[((b0 & 0x03) << 4) | (b1 >> 4)]);
        if (i + 1 < input.size()) out.push_back(detail::b64_alphabet[(b1 & 0x0F) << 2]);
        else                      out.push_back('=');
        out.push_back('=');
    }
    return out;
}

[[nodiscard]] inline std::optional<std::string> FromBase64(std::string_view input) {
    if (input.size() % 4 != 0) return std::nullopt;
    std::string out;
    out.reserve((input.size() / 4) * 3);
    for (std::size_t i = 0; i < input.size(); i += 4) {
        const bool pad2 = input[i + 2] == '=';
        const bool pad3 = input[i + 3] == '=';
        if (input[i] == '=' || input[i + 1] == '=' || (pad2 && !pad3) ||
            (pad3 && i + 4 != input.size())) return std::nullopt;
        std::int32_t v[4];
        for (int k = 0; k < 4; ++k) {
            char c = input[i + k];
            if (c == '=') { v[k] = 0; continue; }
            auto d = detail::b64_decode_table[static_cast<std::uint8_t>(c)];
            if (d < 0) return std::nullopt;
            v[k] = d;
        }
        // RFC 4648 canonical form requires all unused bits to be zero.
        if ((pad2 && (v[1] & 15) != 0) || (pad3 && !pad2 && (v[2] & 3) != 0))
            return std::nullopt;
        out.push_back(static_cast<char>((v[0] << 2) | (v[1] >> 4)));
        if (!pad2) out.push_back(static_cast<char>(((v[1] & 0x0F) << 4) | (v[2] >> 2)));
        if (!pad3) out.push_back(static_cast<char>(((v[2] & 0x03) << 6) | v[3]));
    }
    return out;
}

// ============================================================================
//  Join — collection → string (with/without formatter)
// ============================================================================

template <std::ranges::input_range R, class Fn>
    requires std::invocable<Fn&, std::ranges::range_reference_t<R>>
[[nodiscard]] inline std::string Join(R&& range, Fn formatter, std::string_view separator = "") {
    std::string out;
    bool first = true;
    for (auto&& item : range) {
        if (!first) out.append(separator);
        out.append(static_cast<std::string>(formatter(item)));
        first = false;
    }
    return out;
}

template <std::ranges::input_range R>
[[nodiscard]] inline std::string Join(R&& range, std::string_view separator = "") {
    using T = std::ranges::range_value_t<R>;
    if constexpr (std::convertible_to<T, std::string_view>) {
        std::string out;
        bool first = true;
        for (auto&& item : range) {
            if (!first) out.append(separator);
            out.append(std::string_view(item));
            first = false;
        }
        return out;
    } else {
        return Join(std::forward<R>(range),
                    [](const auto& v) { return std::to_string(v); }, separator);
    }
}

// ============================================================================
//  ste::str — fluent wrapper exposing PascalCase methods matching the C# API
// ============================================================================

class str : public std::string {
public:
    using std::string::string;

    str() = default;
    str(const std::string& s) : std::string(s) {}
    str(std::string&& s) noexcept : std::string(std::move(s)) {}
    str(std::string_view sv) : std::string(sv) {}
    str(const char* s) : std::string(s) {}

    [[nodiscard]] str ToCamelCase()       const { return str(ste::ToCamelCase(*this)); }
    [[nodiscard]] str ToPascalCase()      const { return str(ste::ToPascalCase(*this)); }
    [[nodiscard]] str ToSnakeLowerCase()  const { return str(ste::ToSnakeLowerCase(*this)); }
    [[nodiscard]] str ToSnakeUpperCase()  const { return str(ste::ToSnakeUpperCase(*this)); }
    [[nodiscard]] str ToKebabCase()       const { return str(ste::ToKebabCase(*this)); }
    [[nodiscard]] str ToTitleCase()       const { return str(ste::ToTitleCase(*this)); }

    [[nodiscard]] bool MatchesPattern(std::string_view p) const { return ste::MatchesPattern(*this, p); }

    [[nodiscard]] str RemoveCharacters(std::string_view chars) const {
        return str(ste::RemoveCharacters(*this, chars));
    }
    template <std::same_as<char>... Cs>
    [[nodiscard]] str RemoveCharacters(Cs... cs) const {
        return str(ste::RemoveCharacters(std::string_view(*this), cs...));
    }

    [[nodiscard]] str Reverse()          const { return str(ste::Reverse(*this)); }
    [[nodiscard]] str ToSlug()           const { return str(ste::ToSlug(*this)); }
    [[nodiscard]] str CapitalizeWords()  const { return str(ste::CapitalizeWords(*this)); }
    [[nodiscard]] str NormalizeSpaces()  const { return str(ste::NormalizeSpaces(*this)); }
    [[nodiscard]] str StripTags()        const { return str(ste::StripTags(*this)); }

    [[nodiscard]] bool IsNullOrEmpty()       const noexcept { return ste::IsNullOrEmpty(*this); }
    [[nodiscard]] bool IsNullOrWhiteSpace()  const noexcept { return ste::IsNullOrWhiteSpace(*this); }

    [[nodiscard]] bool EqualsIgnoreCase(std::string_view o)     const noexcept { return ste::EqualsIgnoreCase(*this, o); }
    [[nodiscard]] bool StartsWithIgnoreCase(std::string_view o) const noexcept { return ste::StartsWithIgnoreCase(*this, o); }
    [[nodiscard]] bool EndsWithIgnoreCase(std::string_view o)   const noexcept { return ste::EndsWithIgnoreCase(*this, o); }
    [[nodiscard]] bool ContainsIgnoreCase(std::string_view o)   const noexcept { return ste::ContainsIgnoreCase(*this, o); }

    [[nodiscard]] str Truncate(std::size_t n, std::string_view ell = "...") const { return str(ste::Truncate(*this, n, ell)); }
    [[nodiscard]] str PadLeft(std::size_t w, char c = ' ')                  const { return str(ste::PadLeft(*this, w, c)); }
    [[nodiscard]] str PadRight(std::size_t w, char c = ' ')                 const { return str(ste::PadRight(*this, w, c)); }
    [[nodiscard]] str Repeat(std::size_t n) const { return str(ste::Repeat(*this, n)); }
    [[nodiscard]] std::string_view Left(std::size_t n)  const & noexcept { return ste::Left(*this, n); }
    [[nodiscard]] std::string_view Right(std::size_t n) const & noexcept { return ste::Right(*this, n); }
    std::string_view Left(std::size_t) const && = delete;
    std::string_view Right(std::size_t) const && = delete;

    [[nodiscard]] bool IsNumeric()       const noexcept { return ste::IsNumeric(*this); }
    [[nodiscard]] bool IsAlpha()         const noexcept { return ste::IsAlpha(*this); }
    [[nodiscard]] bool IsAlphanumeric()  const noexcept { return ste::IsAlphanumeric(*this); }
    [[nodiscard]] std::size_t WordCount() const noexcept { return ste::WordCount(*this); }
    [[nodiscard]] std::size_t LineCount() const noexcept { return ste::LineCount(*this); }

    [[nodiscard]] std::vector<std::string_view> Split(char sep, bool keep_empty = true) const & {
        return ste::Split(*this, sep, keep_empty);
    }
    void Split(char, bool = true) const && = delete;
    [[nodiscard]] auto SplitOwned(char sep, std::size_t limit = npos) const {
        return ste::SplitOwned(*this, sep, limit);
    }
    template <std::integral T>
    [[nodiscard]] auto TryParseInt(int base = 10) const noexcept {
        return ste::TryParseInt<T>(*this, base);
    }
    template <std::floating_point T = double>
    [[nodiscard]] auto TryParseFloat() const noexcept {
        return ste::TryParseFloat<T>(*this);
    }
    [[nodiscard]] auto ParseCsv(char delimiter = ',') const { return ste::ParseCsv(*this, delimiter); }
    [[nodiscard]] str Redact(std::span<const std::string_view> secrets,
                             std::string_view mask = "[REDACTED]") const {
        return str(ste::Redact(*this, secrets, mask));
    }
    [[nodiscard]] str Redact(std::initializer_list<std::string_view> secrets,
                             std::string_view mask = "[REDACTED]") const {
        return str(ste::Redact(*this, secrets, mask));
    }
    [[nodiscard]] str Redact(std::string_view secret, std::string_view mask = "[REDACTED]") const {
        return str(ste::Redact(*this, secret, mask));
    }
    [[nodiscard]] auto TruncateUtf8(std::size_t bytes, std::string_view suffix = "...") const {
        return ste::TruncateUtf8(*this, bytes, suffix);
    }
    [[nodiscard]] auto TruncateGraphemes(std::size_t max_clusters) const {
        return ste::TruncateGraphemes(*this, max_clusters);
    }
    [[nodiscard]] auto LevenshteinAtMost(std::string_view other, std::size_t k) const {
        return ste::LevenshteinAtMost(*this, other, k);
    }
    [[nodiscard]] str ReplaceAll(std::string_view from, std::string_view to) const {
        return str(ste::ReplaceAll(*this, from, to));
    }
    [[nodiscard]] std::size_t LevenshteinDistance(std::string_view o) const {
        return ste::LevenshteinDistance(*this, o);
    }
    [[nodiscard]] str ToBase64()                       const { return str(ste::ToBase64(*this)); }
    [[nodiscard]] std::optional<str> FromBase64()      const {
        auto r = ste::FromBase64(*this);
        return r ? std::optional<str>{str(*r)} : std::nullopt;
    }
};

}  // namespace ste
