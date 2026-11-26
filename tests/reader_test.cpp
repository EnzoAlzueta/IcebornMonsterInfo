#include "../src/hp_reader.hpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <map>
#include <vector>

using namespace monster_info;
using Address = std::uint64_t;
constexpr Address base = 0x140000000, manager = 0x700000, component = 0x800000;
constexpr Address monster = 0x900000, status = 0xa00000, health = 0xb00000;
constexpr Address zone = 0xc00000;
constexpr auto hash = "c2ebbbd2c49f216d484e31a5219bed419eb1e5e7d206d02cba040a3ab79d90ea";

class Fixture final : public SampleSource {
public:
    std::map<Address, std::vector<char>> fields;
    mutable std::map<Address, int> calls;
    mutable int quest_calls = 0;
    bool switch_quest = false;
    QuestSample current_quest{61103, 2, 1};
    Address invalidate_on_second_read = 0;

    template<class T>
    void put(Address address, const T& value) {
        const char* bytes = reinterpret_cast<const char*>(&value);
        fields[address] = {bytes, bytes + sizeof(T)};
    }
    Fixture() {
        put(base + 0x0500eca0, zone);
        put(zone + 0xaed0, 101);
        std::array<Address, max_entities> slots{component, component};
        put(base + 0x0500cf40, manager);
        put(manager + 0x38, slots);
        put(component + 0x138, monster);
        put(monster + 0x1bc48, status);
        put(status + 0x148, monster);
        put(monster + 0x12280, 30);
        put(monster + 0x7670, health);
        put(health + 0x60, std::array<float, 2>{1160, 1062});
    }
    QuestSample quest() const override {
        ++quest_calls;
        auto current = current_quest;
        if (switch_quest && quest_calls > 1) ++current.generation;
        return current;
    }
    bool copy(Address address, void* destination, std::size_t size) const override {
        ++calls[address];
        const auto entry = fields.find(address);
        if (entry == fields.end() || entry->second.size() != size) return false;
        std::memcpy(destination, entry->second.data(), size);
        if (address == invalidate_on_second_read && calls[address] >= 2)
            std::memset(destination, 0, size);
        return true;
    }
};

int main() {
    Fixture good;
    HealthPanel panel;
    sample_health(panel, good, hash, base, true);
    assert(panel.rows().size() == 1 && panel.rows()[0].reading.current == 1062);
    assert(panel.rows()[0].name == "Tobi-Kadachi" && panel.rows()[0].reading.maximum == 1160);
    assert(good.calls.at(health + 0x60) == 1);
    Fixture unsupported;
    sample_health(panel, unsupported, "unknown", base);
    assert(panel.rows().empty() && unsupported.calls.empty() && unsupported.quest_calls == 0);

    for (Address address : {base + 0x0500cf40, manager + 0x38, component + 0x138,
                            monster + 0x7670, monster + 0x12280, status + 0x148,
                            monster + 0x1bc48}) {
        Fixture changing;
        changing.invalidate_on_second_read = address;
        sample_health(panel, changing, hash, base, true);
        assert(panel.rows().empty());
    }
    Fixture transition;
    transition.switch_quest = true;
    sample_health(panel, transition, hash, base, true);
    assert(panel.rows().empty());
    Fixture partial;
    partial.fields[health + 0x60].resize(4);
    sample_health(panel, partial, hash, base, true);
    assert(panel.rows().empty());
    Fixture unknown_species;
    unknown_species.put(monster + 0x12280, 3); // Small Jagras.
    sample_health(panel, unknown_species, hash, base, true);
    assert(panel.rows().empty() && !unknown_species.calls.contains(health + 0x60));

    Fixture field;
    field.current_quest = {-1, 0, 1};
    field.put(zone + 0xaed0, 109);
    auto check = [&](float max, float current, bool visible, bool always = false) {
        field.put(health + 0x60, std::array<float, 2>{max, current});
        sample_health(panel, field, hash, base, always);
        assert(panel.rows().size() == std::size_t(visible));
        if (visible) assert(panel.rows()[0].reading.current == current);
    };
    check(1160, 1160, false);
    check(1000, 980, false); // A change in party scaling can lower both values.
    check(1000, 890, true);
    check(1000, 890, true);
    check(1000, 0, false);
    check(1000, 1000, false);
    check(1000, 950, true);
    field.put(zone + 0xaed0, 101);
    check(1000, 900, false, true);
    check(1000, 875, true, true);
    field.put(zone + 0xaed0, 109);
    check(1000, 900, false);
    check(1000, 850, true);
    field.put(manager + 0x38, std::array<Address, max_entities>{});
    check(1000, 850, false);
    field.put(manager + 0x38, std::array<Address, max_entities>{component});
    check(1000, 800, false);
    check(1000, 750, true);
    ++field.current_quest.generation;
    check(1000, 700, false);
    // A formal quest on the Guiding Lands map also uses hit activation.
    field.current_quest = {51606, 2, 1};
    check(1000, 1000, false, true);
    check(1000, 990, true, true);
    field.current_quest = {61103, 2, 1};
    field.put(zone + 0xaed0, 101);
    check(1000, 975, false); // A new quest cannot inherit an earlier hit.
    check(1000, 975, true, true);
    check(1000, 975, false);
    check(1000, 960, true);
    std::cout << "Native reader fixtures passed.\n";
}
