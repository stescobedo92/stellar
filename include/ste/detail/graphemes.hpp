// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <iterator>

#include "grapheme_data.hpp"

namespace ste::detail {

[[nodiscard]] inline grapheme_properties properties_of(char32_t cp) noexcept {
    if (cp >= 0x20 && cp < 0x7F) return {gcb::Other};
    if (cp >= 0xAC00 && cp <= 0xD7A3)
        return {(cp - 0xAC00) % 28 == 0 ? gcb::LV : gcb::LVT};
    const auto it = std::lower_bound(std::begin(grapheme_data), std::end(grapheme_data), cp,
        [](const grapheme_interval& entry, char32_t value) { return entry.last < value; });
    if (it == std::end(grapheme_data) || cp < it->first) return {gcb::Other};
    return it->properties;
}

// Unicode 18.0, UAX #29 section 3.1.1. Only the state of the preceding
// sequence is needed, even for arbitrarily long runs of combining marks.
class grapheme_breaker {
public:
    [[nodiscard]] bool starts_cluster(char32_t cp) noexcept {
        const auto current = properties_of(cp);
        const bool boundary = breaks_before(current);
        odd_indicators_ = current.kind == gcb::Regional_Indicator && !odd_indicators_;
        after_emoji_zwj_ = current.kind == gcb::ZWJ && emoji_sequence_;
        emoji_sequence_ = current.pictographic || (current.kind == gcb::Extend && emoji_sequence_);
        after_linker_ = current.indic == incb::Linker || (current.indic == incb::Extend && after_linker_);
        previous_ = current.kind;
        return boundary;
    }

private:
    [[nodiscard]] static bool control(gcb kind) noexcept {
        return kind == gcb::CR || kind == gcb::LF || kind == gcb::Control;
    }

    [[nodiscard]] bool breaks_before(grapheme_properties current) const noexcept {
        const auto next = current.kind;
        if (previous_ == gcb::CR && next == gcb::LF) return false;  // GB3
        if (control(previous_) || control(next)) return true;       // GB4–5
        if (previous_ == gcb::L && (next == gcb::L || next == gcb::V ||
                                    next == gcb::LV || next == gcb::LVT)) return false;
        if ((previous_ == gcb::LV || previous_ == gcb::V) && (next == gcb::V || next == gcb::T))
            return false;
        if ((previous_ == gcb::LVT || previous_ == gcb::T) && next == gcb::T) return false;
        if (next == gcb::Extend || next == gcb::ZWJ || next == gcb::SpacingMark) return false;
        if (previous_ == gcb::Prepend) return false;
        if (after_linker_ && current.indic == incb::Consonant) return false;  // GB9c
        if (after_emoji_zwj_ && current.pictographic) return false;            // GB11
        if (odd_indicators_ && next == gcb::Regional_Indicator) return false;  // GB12–13
        return true;
    }

    gcb previous_ = gcb::Control;  // Force a boundary at the start of the text.
    bool odd_indicators_ = false;
    bool emoji_sequence_ = false;
    bool after_emoji_zwj_ = false;
    bool after_linker_ = false;
};

}  // namespace ste::detail
