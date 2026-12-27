// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <stop_token>
#include <string>
#include <system_error>
#include <vector>

int main() {
    const std::vector<std::string> labels{"Blue Sky", "Red Sun", "Dark Moon"};
    auto slug = [](const auto& s) { return ste::ToSlug(s); };
    auto job = ste::TransformAsync(labels, slug, 2);
    auto result = job.get();
    std::cout << ste::Join(result, " | ") << '\n';

    std::stop_source source;
    source.request_stop();
    auto stopped = ste::TransformAsync(labels, slug, 2, source.get_token());
    try {
        (void)stopped.get();
    } catch (const std::system_error& e) {
        if (e.code() != std::errc::operation_canceled) throw;
        std::cout << "operation_canceled\n";
    }
}
