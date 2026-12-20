// SPDX-License-Identifier: MIT
#include <ste/ste.hpp>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

struct Event { unsigned id; std::string state; };

int main() {
    std::vector<Event> events;
    unsigned rejected = 0;
    for (std::string_view line : {"41|Ready", "xx|Ready", "42|HOLD", "43| ready ", "44|"}) {
        auto fields = ste::Split(line, '|');
        if (fields.size() != 2) { ++rejected; continue; }
        auto id = ste::TryParseInt<unsigned>(fields[0]);
        auto state = ste::NormalizeSpaces(fields[1]);
        if (!id || (!ste::EqualsIgnoreCase(state, "ready") &&
                    !ste::EqualsIgnoreCase(state, "hold"))) {
            ++rejected;
            continue;
        }
        events.push_back({*id, ste::ToSlug(state)});
    }

    auto counts = ste::CountBy(events, &Event::state);
    auto ids = ste::Join(events, [](const Event& e) { return std::to_string(e.id); }, ",");
    ste::StringBuilder report;
    report.AppendFormat("ids=[{}]", ids).AppendLine()
          .AppendFormat("ready={} hold={} rejected={}", counts["ready"], counts["hold"], rejected);
    std::cout << report.ToString() << '\n';
}
