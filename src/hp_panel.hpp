#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace monster_info {

// Private C++ model. The Core adapter will supply one complete validated sample.
inline constexpr std::size_t max_entities = 128;
std::string_view species_name(int id);

struct HealthReading {
    std::uint64_t instance;
    int species;
    float current;
    float maximum;
    std::uint64_t health_object = 0;
};

struct HealthRow {
    HealthReading reading;
    std::string_view name;
    double percent;
};

struct HealthContext {
    std::uint64_t generation{};
    int quest{}, expedition_stage{};
    bool operator==(const HealthContext&) const = default;
};

class HealthPanel {
public:
    void update(HealthContext context, std::span<const HealthReading> readings, bool always = false);
    void clear_rows() { count_ = 0; }
    void reset() { clear_rows(); observed_count_ = 0; context_ = {}; }
    std::span<const HealthRow> rows() const { return {rows_.data(), count_}; }

private:
    std::array<HealthRow, max_entities> rows_{};
    std::size_t count_ = 0;
    struct ObservedMonster {
        HealthReading reading{};
        bool engaged = false;
    };
    std::array<ObservedMonster, max_entities> observed_{};
    std::size_t observed_count_ = 0;
    HealthContext context_{};
};

} // namespace monster_info
