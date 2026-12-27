// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>
#include <ste/ste.hpp>

#include <array>
#include <cmath>
#include <memory>
#include <sstream>

namespace {

TEST(ParseFloat, AcceptsDecimalsAndExponents) {
    EXPECT_EQ(ste::TryParseFloat("1.25e+2"), 125.0);
    EXPECT_EQ(ste::TryParseFloat<long double>(".125"), 0.125L);
    EXPECT_EQ(ste::str("-5e-1").TryParseFloat<float>(), -0.5f);
    EXPECT_TRUE(std::signbit(ste::TryParseFloat("-0").value()));
}

TEST(ParseFloat, RejectsInvalidPartialNonFiniteAndOutOfRange) {
    using Error = ste::ParseFloatError;
    for (auto input : {"", " 1", "+1.5", ".", "--1"})
        EXPECT_EQ(ste::TryParseFloat(input), std::unexpected(Error::InvalidFormat));
    for (auto input : {"1 ", "1e", "1,5", "0x1p2", "1.2ms"})
        EXPECT_EQ(ste::TryParseFloat(input), std::unexpected(Error::TrailingCharacters));
    EXPECT_EQ(ste::TryParseFloat(std::string_view("1\0", 2)), std::unexpected(Error::TrailingCharacters));
    for (auto input : {"NaN", "INF", "-infinity"})
        EXPECT_EQ(ste::TryParseFloat(input), std::unexpected(Error::NonFinite));
    for (auto input : {"1e5000", "1e-5000"})
        EXPECT_EQ(ste::TryParseFloat(input), std::unexpected(Error::OutOfRange));
}

TEST(Csv, QuotedMultilineAndEscapedFields) {
    const auto rows = ste::ParseCsv(std::string("a,b,c\r\n\"x,y\",\"a\"\"b\",\"1\r\n2\"\n"));
    ASSERT_TRUE(rows);
    EXPECT_EQ(*rows, (ste::CsvRows{{"a", "b", "c"}, {"x,y", "a\"b", "1\r\n2"}}));
    EXPECT_EQ(ste::str(" a ;\"b;c\";").ParseCsv(';').value(), (ste::CsvRows{{" a ", "b;c", ""}}));
}

TEST(Csv, EmptyFieldsRecordsAndEmbeddedNul) {
    EXPECT_TRUE(ste::ParseCsv("").value().empty());
    EXPECT_EQ(ste::ParseCsv("\n,,\r\"\"\r\n,").value(),
              (ste::CsvRows{{""}, {"", "", ""}, {""}, {"", ""}}));
    EXPECT_EQ(ste::ParseCsv(std::string_view("a\0b,", 4)).value(),
              (ste::CsvRows{{std::string("a\0b", 3), ""}}));
}

TEST(Csv, ReportsOriginalByteOffsets) {
    using Code = ste::CsvError::Code;
    const auto check = [](std::string_view text, Code code, std::size_t offset) {
        auto rows = ste::ParseCsv(text);
        ASSERT_FALSE(rows);
        EXPECT_EQ(rows.error().code, code);
        EXPECT_EQ(rows.error().offset, offset);
    };
    check("x\nab\"cd", Code::UnexpectedQuote, 4);
    check("a,\"ab\"\"", Code::UnclosedQuote, 2);
    check("\"a\" x", Code::TrailingCharacters, 3);
    for (char sep : {'"', '\r', '\n'})
        EXPECT_EQ(ste::ParseCsv("", sep).error().code, Code::InvalidDelimiter);
}

TEST(Redact, MasksLiteralValuesOnlyAndDoesNotRescanReplacement) {
    const std::array<std::string_view, 2> values{"a.b", "xyz"};
    EXPECT_EQ(ste::Redact("id=a.b name=acb key=xyz", values, "xyz"), "id=xyz name=acb key=xyz");
    EXPECT_EQ(ste::str("first/last").Redact({"first", "last"}, "*"), "*/*");
    EXPECT_EQ(ste::Redact("ab-ab", "ab"), "[REDACTED]-[REDACTED]");
    EXPECT_EQ(ste::Redact("abc", {"", "x"}), "abc");
    EXPECT_EQ(ste::Redact("aabb", "a", ""), "bb");
    EXPECT_EQ(ste::Redact(std::string_view("a\0b", 3), std::string_view("\0", 1), "*"), "a*b");
}

TEST(Redact, CoversOverlapsRegardlessOfPatternOrder) {
    EXPECT_EQ(ste::Redact("0abcde1", {"ab", "bc", "cde"}, "#"), "0#1");
    EXPECT_EQ(ste::Redact("0abcde1", {"cde", "ab", "bc"}, "#"), "0#1");
    EXPECT_EQ(ste::Redact("abcd", {"abc", "ab", "abcd"}, "#"), "#");
    EXPECT_EQ(ste::Redact("aaaaa", "aaa", "#"), "#");
    EXPECT_EQ(ste::Redact("xyxy", "xy", "#"), "##");
}

TEST(AggregateBy, ReducesAnInputRangeOncePerItem) {
    std::istringstream stream("1 2 3 4 5");
    int calls = 0;
    const auto totals = ste::AggregateBy(std::views::istream<int>(stream), [](int i) { return i % 2; },
        10, [&](int sum, int i) { ++calls; return sum + i; });
    EXPECT_EQ(totals.at(0), 16);
    EXPECT_EQ(totals.at(1), 19);
    EXPECT_EQ(calls, 5);
    EXPECT_TRUE(ste::AggregateBy(std::vector<int>{}, std::identity{}, 0, std::plus{}).empty());
}

TEST(AggregateBy, OwnsViewKeysAndSupportsInPlaceStatistics) {
    struct Sale { std::string region; int amount; };
    struct Stats { int count = 0, total = 0; };
    const auto stats = ste::AggregateBy(std::vector<Sale>{{"A", 5}, {"B", 3}, {"A", 9}},
        [](const Sale& sale) { return std::string_view(sale.region); }, Stats{},
        [](Stats& acc, const Sale& sale) { ++acc.count; acc.total += sale.amount; });
    EXPECT_EQ(stats.at("A").total, 14);
    EXPECT_EQ(stats.at("A").count, 2);
    EXPECT_EQ(stats.at("B").count, 1);
}

TEST(WhenAll, KeepsInputOrderAndSupportsMoveOnlyResults) {
    std::promise<std::unique_ptr<int>> a, b;
    auto all = ste::WhenAll(std::array{a.get_future(), b.get_future()});
    b.set_value(std::make_unique<int>(2));
    a.set_value(std::make_unique<int>(1));
    const auto values = all.get();
    ASSERT_EQ(values.size(), 2U);
    EXPECT_EQ(*values[0], 1);
    EXPECT_EQ(*values[1], 2);
    EXPECT_TRUE(ste::WhenAll(std::vector<std::future<int>>{}).get().empty());
}

TEST(WhenAll, CopiesSharedResultsAndOwnsText) {
    std::string input = "abc";
    auto shared = std::async(std::launch::deferred, [&] { return std::string_view(input); }).share();
    const std::array futures{shared, shared};
    const auto results = ste::WhenAll(futures).get();
    EXPECT_EQ(shared.get(), "abc");
    input.clear();
    EXPECT_EQ(results, (std::vector<std::string>{"abc", "abc"}));
}

TEST(WhenAll, DrainsEveryTaskBeforePropagatingFirstError) {
    int ran = 0;
    std::vector<std::future<void>> tasks;
    tasks.emplace_back(std::async(std::launch::deferred, [] { throw std::logic_error("first"); }));
    tasks.emplace_back(std::async(std::launch::deferred, [&] { ++ran; throw std::runtime_error("last"); }));
    tasks.emplace_back(std::async(std::launch::deferred, [&] { ++ran; }));
    EXPECT_THROW(ste::WhenAll(std::move(tasks)).get(), std::logic_error);
    EXPECT_EQ(ran, 2);
    EXPECT_NO_THROW(ste::WhenAll(std::vector<std::future<void>>{}).get());
    std::vector<std::future<int>> invalid(1);
    EXPECT_THROW(ste::WhenAll(std::move(invalid)).get(), std::future_error);
}

TEST(Graphemes, KeepsMarksFlagsAndEmojiSequencesTogether) {
    const std::string accent = "a\xCC\x81";
    const std::string flag = "\xF0\x9F\x87\xB2\xF0\x9F\x87\xBD";
    const std::string coder = "\xF0\x9F\x91\xA9\xF0\x9F\x8F\xBD\xE2\x80\x8D\xF0\x9F\x92\xBB";
    const auto input = accent + flag + flag + coder + "!";
    EXPECT_EQ(ste::TruncateGraphemes(input, 0), "");
    EXPECT_EQ(ste::str(input).TruncateGraphemes(1), accent);
    EXPECT_EQ(ste::TruncateGraphemes(input, 2), accent + flag);
    EXPECT_EQ(ste::TruncateGraphemes(input, 4), accent + flag + flag + coder);
    EXPECT_EQ(ste::TruncateGraphemes(input, std::string::npos), input);
}

TEST(Graphemes, HandlesHangulIndicControlsAndInvalidTails) {
    const std::string hangul = "\xE1\x84\x80\xE1\x85\xA1\xE1\x86\xA8";
    const std::string indic = "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xB7";
    for (const auto& cluster : {hangul, indic, std::string("\r\n")})
        EXPECT_EQ(ste::TruncateGraphemes(cluster + "!", 1), cluster);
    EXPECT_EQ(ste::TruncateGraphemes("", 10), "");
    EXPECT_EQ(ste::TruncateGraphemes(std::string_view("a\0b", 3), 2), std::string("a\0", 2));
    for (auto bad : {"\x80", "a\xC0\x80", "abc\xED\xA0\x80", "abc\xF4\x90\x80\x80", "abc\xE2\x82"})
        EXPECT_EQ(ste::TruncateGraphemes(bad, 0), std::unexpected(ste::Utf8Error::InvalidInput));
}

}  // namespace
