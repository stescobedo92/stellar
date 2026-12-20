// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string>
#include <string_view>

int main() {
    std::string row = "42|ready|box|blue";
    auto fields = ste::SplitOwned(row, '|', 3);
    row.clear();
    if (fields.size() != 3) return 1;

    auto id = ste::TryParseInt<unsigned>(fields[0]);
    if (!id) return 2;
    std::cout << *id << " / " << fields[1] << " / " << fields[2] << '\n';

    for (std::string_view s : {"42kg", "-1", "256"}) {
        auto n = ste::TryParseInt<unsigned char>(s);
        if (n) continue;
        std::cout << s << " -> ";
        switch (n.error()) {
        case ste::ParseIntError::InvalidFormat: std::cout << "InvalidFormat"; break;
        case ste::ParseIntError::InvalidBase: std::cout << "InvalidBase"; break;
        case ste::ParseIntError::OutOfRange: std::cout << "OutOfRange"; break;
        case ste::ParseIntError::TrailingCharacters: std::cout << "TrailingCharacters"; break;
        }
        std::cout << '\n';
    }
}
