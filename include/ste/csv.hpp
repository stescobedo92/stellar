// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace ste {

using CsvRows = std::vector<std::vector<std::string>>;

struct CsvError {
    enum class Code { InvalidDelimiter, UnexpectedQuote, UnclosedQuote, TrailingCharacters };
    Code code;
    std::size_t offset;  // Zero-based byte offset in the source.
};

// Fields own their contents. CRLF, LF and CR separate records only outside
// quotes. Preserve whitespace, embedded line endings and empty fields.
[[nodiscard]] inline std::expected<CsvRows, CsvError>
ParseCsv(std::string_view input, char delimiter = ',') {
    using Code = CsvError::Code;
    if (delimiter == '"' || delimiter == '\r' || delimiter == '\n')
        return std::unexpected(CsvError{Code::InvalidDelimiter, 0});

    CsvRows rows;
    std::size_t pos = 0;
    while (pos < input.size()) {
        auto& row = rows.emplace_back();
        for (;;) {
            const auto start = pos;
            if (pos < input.size() && input[pos] == '"') {
                auto& field = row.emplace_back();
                ++pos;
                for (;;) {
                    const auto quote = input.find('"', pos);
                    if (quote == input.npos)
                        return std::unexpected(CsvError{Code::UnclosedQuote, start});
                    field.append(input.substr(pos, quote - pos));
                    pos = quote + 1;
                    if (pos == input.size() || input[pos] != '"') break;
                    field.push_back('"');
                    ++pos;
                }
            } else {
                while (pos < input.size() && input[pos] != delimiter &&
                       input[pos] != '\r' && input[pos] != '\n') {
                    if (input[pos] == '"')
                        return std::unexpected(CsvError{Code::UnexpectedQuote, pos});
                    ++pos;
                }
                row.emplace_back(input.substr(start, pos - start));
            }

            if (pos == input.size()) break;
            const char next = input[pos++];
            if (next == delimiter) continue;
            if (next != '\r' && next != '\n')
                return std::unexpected(CsvError{Code::TrailingCharacters, pos - 1});
            if (next == '\r' && pos < input.size() && input[pos] == '\n') ++pos;
            break;
        }
    }
    return rows;
}

}  // namespace ste
