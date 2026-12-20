// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>
#include <ste/ste.hpp>

#include <array>
#include <atomic>
#include <barrier>
#include <limits>
#include <numeric>
#include <span>

namespace {

TEST(Extensions, SplitOwnedPreservesSourceAndRemainder) {
    std::string text = ",ab,,cd,";
    auto all = ste::SplitOwned(text, ',');
    text.clear();
    EXPECT_EQ(all, (std::vector<std::string>{"", "ab", "", "cd", ""}));
    EXPECT_EQ(ste::str("a:b:c").SplitOwned(':', 2), (std::vector<std::string>{"a", "b:c"}));
    EXPECT_EQ(ste::SplitOwned("a:b", ':', 1), (std::vector<std::string>{"a:b"}));
    EXPECT_TRUE(ste::SplitOwned("a", ':', 0).empty());
    EXPECT_EQ(ste::SplitOwned("", ':'), (std::vector<std::string>{""}));
}

TEST(Extensions, ParseIntegersStrictly) {
    using Error = ste::ParseIntError;
    EXPECT_EQ(ste::TryParseInt<int>("-42").value(), -42);
    EXPECT_EQ(ste::str("ff").TryParseInt<unsigned>(16).value(), 255U);
    EXPECT_EQ(ste::TryParseInt<short>("-32768").value(), -32768);
    EXPECT_EQ(ste::TryParseInt<int>("101", 2).value(), 5);
    EXPECT_EQ(ste::TryParseInt<int>("", 1), std::unexpected(Error::InvalidBase));
    EXPECT_EQ(ste::TryParseInt<int>("0", 37), std::unexpected(Error::InvalidBase));
    for (auto text : {"", " 23", "+1", "-1"})
        EXPECT_EQ(ste::TryParseInt<unsigned>(text), std::unexpected(Error::InvalidFormat));
    EXPECT_EQ(ste::TryParseInt<unsigned char>("256"), std::unexpected(Error::OutOfRange));
    EXPECT_EQ(ste::TryParseInt<int>("3.14"), std::unexpected(Error::TrailingCharacters));
    EXPECT_EQ(ste::TryParseInt<int>(std::string_view("0\0", 2)), std::unexpected(Error::TrailingCharacters));
}

TEST(Extensions, Utf8TruncationBudgetsSuffix) {
    const std::string emoji = "\xF0\x9F\x8C\x9F";
    const std::string text = "a" + emoji + "\xC3\xA9";
    EXPECT_EQ(ste::TruncateUtf8(text, 0).value(), "");
    EXPECT_EQ(ste::TruncateUtf8(text, 2).value(), "a");
    EXPECT_EQ(ste::TruncateUtf8(text, 5, "").value(), "a" + emoji);
    EXPECT_EQ(ste::str(text).TruncateUtf8(6, "!").value(), "a" + emoji + "!");
    EXPECT_EQ(ste::TruncateUtf8(text, 5, emoji).value(), "a" + emoji);
    EXPECT_EQ(ste::TruncateUtf8(text, 7).value(), text);
    for (std::size_t i = 0; i <= text.size(); ++i)
        EXPECT_LE(ste::TruncateUtf8(text, i).value().size(), i);
}

TEST(Extensions, Utf8RejectsInvalidTailOverlongSurrogateAndOverflow) {
    for (auto invalid : {"ab\x80", "ab\xC0\x80", "ab\xE0\x80\x80", "ab\xED\xA0\x80", "ab\xF4\x90\x80\x80",
                         "ab\xF0\x80\x80\x80", "ab\xF5\x80\x80\x80", "ab\xE2\x82", "ab\xC2!"})
        EXPECT_EQ(ste::TruncateUtf8(invalid, 1), std::unexpected(ste::Utf8Error::InvalidInput));
    EXPECT_EQ(ste::TruncateUtf8("abc", 2, "\x80"), std::unexpected(ste::Utf8Error::InvalidSuffix));
}

TEST(Extensions, BandedDistanceMatchesFullMatrix) {
    std::vector<std::string> words{""};
    for (std::size_t i = 0; i < 31; ++i) {
        words.emplace_back(words[i] + 'a');
        words.emplace_back(words[i] + 'b');
    }
    for (const auto& a : words) {
        for (const auto& b : words) {
            const auto exact = ste::LevenshteinDistance(a, b);
            for (std::size_t k = 0; k <= 5; ++k) {
                const auto result = ste::LevenshteinAtMost(a, b, k);
                EXPECT_EQ(result, k < exact ? std::nullopt : std::optional{exact}) << a << " " << b << " " << k;
            }
        }
    }
    EXPECT_EQ(ste::str("kitten").LevenshteinAtMost("sitting", 3), 3U);
    EXPECT_EQ(ste::LevenshteinAtMost("a", "b", std::string::npos), 1U);
    EXPECT_FALSE(ste::LevenshteinAtMost(std::string(50000, 'a'), std::string(50000, 'b'), 2));
}

TEST(Extensions, CountByOwnsTextKeysAndMatchesGroupSizes) {
    std::vector<std::string> text{"red", "blue", "red", "red", "blue"};
    auto project = [](const auto& s) { return std::string_view(s); };
    const auto groups = ste::GroupBy(text, project);
    auto counts = ste::CountBy(text, project);
    text.clear();
    EXPECT_TRUE(ste::CountBy(text, project).empty());
    std::size_t sum = 0;
    for (const auto& [key, count] : counts) {
        EXPECT_EQ(count, groups.at(key).size());
        sum += count;
    }
    EXPECT_EQ(sum, 5U);
}

TEST(Extensions, TransformOwnsInputsAndHonorsOrderAndLimit) {
    std::vector<int> inputs(24);
    std::iota(inputs.begin(), inputs.end(), 0);
    std::atomic<int> active{}, peak{};
    std::barrier sync(3);
    auto result = ste::TransformAsync(std::span(inputs), [&](int x) {
        const int n = ++active;
        int old = peak.load();
        while (n > old && !peak.compare_exchange_weak(old, n)) {}
        if (x < 3) sync.arrive_and_wait();
        --active;
        return x * 2;
    }, 3);
    inputs.clear();
    const auto output = result.get();
    ASSERT_EQ(output.size(), 24U);
    for (std::size_t i = 0; i < output.size(); ++i) EXPECT_EQ(output[i], static_cast<int>(i * 2));
    EXPECT_EQ(peak, 3);
    EXPECT_EQ(active, 0);
}

TEST(Extensions, TransformPropagatesErrorsAndCancellation) {
    auto identity = [](int i) { return i; };
    EXPECT_THROW((void)ste::TransformAsync(std::array{1}, identity, 0), std::invalid_argument);
    EXPECT_TRUE(ste::TransformAsync(std::vector<int>{}, identity, 8).get().empty());
    auto failed = ste::TransformAsync(std::array{1, 2}, [](int) -> int { throw std::runtime_error("bad"); }, 2);
    EXPECT_THROW(failed.get(), std::runtime_error);
    std::stop_source source;
    auto cancelled = ste::TransformAsync(std::array{1, 2, 3}, [&](int i, std::stop_token token) {
        source.request_stop();
        EXPECT_TRUE(token.stop_requested());
        return i;
    }, 1, source.get_token());
    EXPECT_THROW(cancelled.get(), std::system_error);
    auto pre = ste::TransformAsync(std::array{1}, identity, 2, source.get_token());
    EXPECT_THROW(pre.get(), std::system_error);
}

TEST(Extensions, TransformCopiesBorrowedResults) {
    auto future = ste::TransformAsync(std::vector<std::string>{"alpha", "beta"},
        [](const std::string& s) { return std::string_view(s); }, 2);
    EXPECT_EQ(future.get(), (std::vector<std::string>{"alpha", "beta"}));
}

}  // namespace
