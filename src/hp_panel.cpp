#include "hp_panel.hpp"

#include <algorithm>
#include <cmath>

namespace monster_info {
std::string_view species_name(int id) {
    switch (id) {
#define MONSTER(id, name) case id: return name;
#include "large_monsters.inc"
#undef MONSTER
    default: return {};
    }
}

void HealthPanel::update(HealthContext context, std::span<const HealthReading> readings, bool always) {
    count_ = 0;
    if (context != context_) {
        observed_count_ = 0;
        context_ = context;
    }
    if (readings.size() > max_entities) return;

    for (const auto& reading : readings) {
        const auto name = species_name(reading.species);
        if (!reading.instance || name.empty() || !std::isfinite(reading.current) ||
            !std::isfinite(reading.maximum) || reading.current <= 0 || reading.current > reading.maximum)
            continue;
        rows_[count_++] = {reading, name, 100.0 * reading.current / reading.maximum};
    }
    std::sort(rows_.begin(), rows_.begin() + count_, [](const HealthRow& a, const HealthRow& b) {
        return a.reading.instance < b.reading.instance;
    });

    // Match consecutive samples by monster and health object. A change in
    // maximum HP can accompany multiplayer scaling, so rebase that sample.
    std::array<ObservedMonster, max_entities> next{};
    std::size_t previous = 0, visible = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto& reading = rows_[i].reading;
        while (previous < observed_count_ && observed_[previous].reading.instance < reading.instance)
            ++previous;
        bool engaged = false;
        if (previous < observed_count_) {
            const auto& old = observed_[previous];
            if (old.reading.instance == reading.instance && old.reading.species == reading.species &&
                old.reading.health_object == reading.health_object) {
                engaged = old.engaged || (reading.maximum == old.reading.maximum &&
                                         reading.current < old.reading.current);
            }
        }
        next[i] = {reading, engaged};
        if (engaged || always) rows_[visible++] = rows_[i];
    }
    std::copy_n(next.begin(), count_, observed_.begin());
    observed_count_ = count_;
    count_ = visible;
}
} // namespace monster_info
