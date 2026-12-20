// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string_view>

int main() {
    for (std::string_view item : {"sensor", "sensors", "sector", "connector"}) {
        auto edits = ste::LevenshteinAtMost("sensr", item, 2);
        if (edits) std::cout << item << " -> " << *edits << '\n';
    }
}
