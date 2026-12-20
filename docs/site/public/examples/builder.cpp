// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string>

int main() {
    const int rejected = 1;
    ste::StringBuilder report(80);
    report.AppendLine("Batch 17")
          .AppendRepeated('-', 12).AppendLine()
          .AppendFormat("ok={:03}", 23).AppendLine()
          .AppendLineIf(rejected > 0, [=] {
              return "rejected=" + std::to_string(rejected);
          });
    auto saved = report.MoveToString();
    report.Clear();
    std::cout << saved;
}
