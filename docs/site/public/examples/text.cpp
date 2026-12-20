// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>

int main() {
    const ste::str label{"  client   order ID "};
    const auto words = label.NormalizeSpaces();
    const auto type = words.ToPascalCase();
    std::cout << words << '\n'
              << type << '\n'
              << type.ToSnakeLowerCase() << '\n'
              << words.ToSlug() << '\n';
}
