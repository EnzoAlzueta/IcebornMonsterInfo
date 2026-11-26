#include "../src/hp_panel.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    monster_info::HealthPanel panel;
    int profile, quest, state, count;
    std::cout << std::setprecision(12);
    while (std::cin >> profile >> quest >> state >> count) {
        if (count < 0 || count > 129) return 1;
        std::vector<monster_info::HealthReading> readings(count);
        for (auto& reading : readings) {
            if (!(std::cin >> reading.instance >> reading.species >> reading.current >> reading.maximum))
                return 1;
        }
        if (profile == 421810 && quest > 0 && state == 2) panel.update({0, quest, 0}, readings, true);
        else panel.reset();
        for (const auto& row : panel.rows()) {
            std::cout << row.reading.instance << ' ' << std::quoted(row.name) << ' ' << row.reading.current
                      << ' ' << row.reading.maximum << ' ' << row.percent << ' ';
        }
        std::cout << '\n';
    }
    return std::cin.eof() ? 0 : 1;
}
