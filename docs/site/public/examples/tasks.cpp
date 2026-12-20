// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <future>
#include <iostream>
#include <string>

ste::Task<std::string> title(std::string name) {
    auto normalized = co_await ste::ToTitleCaseTask(name);
    co_return "[" + normalized + "]";
}

int main() {
    auto task = title("lunar BASE");
    std::cout << task.Get() << '\n';
    try {
        (void)task.Get();
    } catch (const std::future_error& e) {
        if (e.code() != std::future_errc::no_state) throw;
        std::cout << "no_state\n";
    }
}
