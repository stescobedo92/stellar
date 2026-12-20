// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <array>
#include <iostream>
#include <string>
#include <vector>

struct Sale { std::string region; double kg; };

int main() {
    auto rows = ste::ParseCsv("\"north, west\",2.5\nsouth,1\nsouth,4.5");
    if (!rows) return 1;
    std::vector<Sale> sales;
    for (const auto& row : *rows) {
        if (row.size() != 2) return 2;
        auto kg = ste::TryParseFloat(row[1]);
        if (!kg) return 3;
        sales.push_back({row[0], *kg});
    }
    auto totals = ste::AggregateBy(sales, &Sale::region, 0.0,
        [](double sum, const Sale& sale) { return sum + sale.kg; });
    std::cout << "south=" << totals.at("south") << " kg\n";
    auto names = ste::WhenAll(std::array{
        ste::ToSlugAsync(sales[0].region), ste::ToSlugAsync(sales[1].region)
    }).get();
    std::cout << ste::Join(names, " | ") << '\n';
    std::cout << ste::Redact("user=Ada key=demo", {"Ada", "demo"}, "***") << '\n';
    auto initial = ste::TruncateGraphemes("e\xCC\x81lan", 1);
    if (!initial) return 4;
    std::cout << initial->size() << " bytes\n";
}
