// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>

#include <cstdlib>
#include <future>
#include <iostream>
#include <string>
#include <vector>

int main() {
    ste::str s{"  my AWESOME name  "};
    const auto pascal = s.NormalizeSpaces().ToPascalCase();
    const auto slug   = ste::ToSlug("Hello, World! 100%");
    std::vector<std::future<std::string>> futures;
    futures.emplace_back(std::async(std::launch::deferred, [] { return std::string("verified"); }));
    const auto joined = ste::JoinAsync(std::move(futures), [](const std::string& value) {
        return value;
    }).get();
#if STELLAR_VERSION_MINOR >= 2 || STELLAR_VERSION_MAJOR > 0
    if (ste::TryParseInt<int>("42") != 42 || ste::SplitOwned("one,two", ',').size() != 2)
        return EXIT_FAILURE;
#endif
    std::cout << "pascal=" << pascal << " slug=" << slug << '\n';
    return (pascal == "MyAwesomeName" && slug == "hello-world-100" && joined == "verified")
        ? EXIT_SUCCESS : EXIT_FAILURE;
}
