// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>

int main() {
    const ste::str title{
        "  Solar   Panel  42!  "
    };
    const auto clean = title.NormalizeSpaces();
    std::cout << clean << '\n';
    std::cout << "/products/"
              << clean.ToSlug() << '\n';
}
