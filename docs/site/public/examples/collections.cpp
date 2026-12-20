// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string>
#include <vector>

struct Order { int id; std::string region; int units; };

int main() {
    const std::vector<Order> rows{
        {10, "north", 4}, {11, "south", 7}, {10, "north", 4},
        {12, "north", 2}, {13, "south", 0}
    };
    const auto unique = ste::DistinctBy(rows, [](const auto& o) { return o.id; });
    const auto [valid, rejected] = ste::Partition(unique,
        [](const auto& o) { return o.units > 0; });
    const auto counts = ste::CountBy(valid, &Order::region);
    std::cout << "north=" << counts.at("north") << " south=" << counts.at("south")
              << " rejected=" << rejected.size() << '\n';
    auto biggest = ste::MaxBy(valid, [](const auto& o) { return o.units; });
    if (biggest) std::cout << "max=" << biggest->id << " (" << biggest->units << ")\n";
    std::cout << "batches=" << ste::Chunk(valid, 2).size() << '\n';
}
