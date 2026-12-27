// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string>

int main() {
    const std::string bytes{"A\0B", 3};
    const auto encoded = ste::ToBase64(bytes);
    const auto decoded = ste::FromBase64(encoded);
    if (!decoded || *decoded != bytes) return 1;
    std::cout << encoded << " -> " << decoded->size() << " bytes\n";
    if (!ste::FromBase64("TQ=A")) std::cout << "TQ=A -> invalid\n";
}
