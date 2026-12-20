// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string_view>

int main() {
    const std::string_view name = "caf\xC3\xA9 noir";
    for (auto limit : {5u, 6u}) {
        auto label = ste::TruncateUtf8(name, limit, "!");
        if (!label) return 1;
        std::cout << limit << " -> " << *label
                  << " (" << label->size() << " bytes)\n";
    }
    const auto bad = ste::TruncateUtf8("ok\x80", 1);
    if (!bad && bad.error() == ste::Utf8Error::InvalidInput)
        std::cout << "InvalidInput\n";
}
