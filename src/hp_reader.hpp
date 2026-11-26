#pragma once

#include "hp_panel.hpp"

namespace monster_info {
inline constexpr std::string_view supported_executable_sha256 =
    "c2ebbbd2c49f216d484e31a5219bed419eb1e5e7d206d02cba040a3ab79d90ea";
struct QuestSample {
    int id;
    int state;
    std::uint64_t generation;
    bool operator==(const QuestSample&) const = default;
};

// Module-private dependencies. quest() returns the latest shared quest snapshot.
class SampleSource {
public:
    virtual QuestSample quest() const = 0;
    // Return true only after copying exactly size bytes.
    virtual bool copy(std::uint64_t address, void* destination, std::size_t size) const = 0;
protected:
    ~SampleSource() = default;
};

void sample_health(HealthPanel& panel, const SampleSource& source,
                   std::string_view executable_sha256, std::uint64_t image_base,
                   bool always_in_quests = false);
}
