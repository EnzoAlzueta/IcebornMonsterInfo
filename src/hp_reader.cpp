#include "hp_reader.hpp"

#include <algorithm>

namespace monster_info {
namespace {
using Address = std::uint64_t;
using Slots = std::array<Address, max_entities>;
constexpr int guiding_lands_stage = 109;

template<class T>
bool field(const SampleSource& source, Address base, Address offset, T& value) {
    constexpr Address limit = 0x800000000000;
    return base >= 0x10000 && base <= limit - sizeof(T) &&
           offset <= limit - sizeof(T) - base &&
           source.copy(base + offset, &value, sizeof(T));
}

bool read_monster(const SampleSource& source, Address component, HealthReading& result) {
    Address monster{}, status{}, owner{}, health{}, check{};
    int species{}, check_species{};
    std::array<float, 2> hp{};
    if (!field(source, component, 0x138, monster) ||
        !field(source, monster, 0x1bc48, status) ||
        !field(source, status, 0x148, owner) || owner != monster ||
        !field(source, monster, 0x12280, species) ||
        species_name(species).empty() ||
        !field(source, monster, 0x7670, health) ||
        !field(source, health, 0x60, hp))
        return false;

    if (!field(source, monster, 0x7670, check) || check != health ||
        !field(source, monster, 0x12280, check_species) || check_species != species ||
        !field(source, status, 0x148, check) || check != monster ||
        !field(source, monster, 0x1bc48, check) || check != status ||
        !field(source, component, 0x138, check) || check != monster)
        return false;

    result = {monster, species, hp[1], hp[0], health};
    return true;
}

bool read_stage(const SampleSource& source, Address image_base, int& stage) {
    Address zone{};
    return field(source, image_base, 0x0500eca0, zone) && field(source, zone, 0xaed0, stage);
}
bool is_expedition_stage(int stage) {
    return (stage >= 101 && stage <= 105) || stage == 108 || stage == guiding_lands_stage;
}
}

void sample_health(HealthPanel& panel, const SampleSource& source,
                   std::string_view executable_sha256, Address image_base, bool always_in_quests) {
    panel.clear_rows();
    if (executable_sha256 != supported_executable_sha256) {
        panel.reset();
        return;
    }
    const QuestSample quest = source.quest();
    const bool active_quest = quest.id > 0 && quest.state == 2;
    const bool expedition = quest.generation && (quest.state == 0 || (quest.state == 2 && quest.id <= 0));
    if (!active_quest && !expedition) {
        panel.reset();
        return;
    }
    int stage = 0;
    const bool stage_known = (expedition || always_in_quests) && read_stage(source, image_base, stage);
    if (expedition && !stage_known) return;
    if (expedition && !is_expedition_stage(stage)) {
        panel.reset();
        return;
    }

    Address manager{}, final_manager{};
    Slots slots{}, final_slots{};
    if (!field(source, image_base, 0x0500cf40, manager) ||
        !field(source, manager, 0x38, slots)) return;

    std::array<HealthReading, max_entities> readings{};
    std::size_t count = 0;
    auto components = slots;
    std::sort(components.begin(), components.end());
    const auto unique_end = std::unique(components.begin(), components.end());
    for (auto it = components.begin(); it != unique_end; ++it) {
        const auto component = *it;
        HealthReading reading{};
        if (!component || !read_monster(source, component, reading)) continue;
        bool duplicate = false;
        for (std::size_t i = 0; i < count; ++i)
            duplicate |= readings[i].instance == reading.instance;
        if (!duplicate) readings[count++] = reading;
    }
    if (!field(source, manager, 0x38, final_slots) || slots != final_slots ||
        !field(source, image_base, 0x0500cf40, final_manager) || manager != final_manager ||
        source.quest() != quest) return;
    int final_stage = 0;
    if (stage_known && (!read_stage(source, image_base, final_stage) || final_stage != stage)) return;
    const bool always = always_in_quests && active_quest && stage_known && stage != guiding_lands_stage;
    panel.update({quest.generation, active_quest ? quest.id : 0, expedition ? stage : 0},
                 {readings.data(), count}, always);
}
}
