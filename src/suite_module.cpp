#include "../dependencies/core/1.0.0-dev.1/iceborn_panel.h"
#include "hp_reader.hpp"
#include <algorithm>
#include <cstring>

namespace {
bool alwaysInQuests=false; // Accessed only by the serialized Core worker.
class Source final : public monster_info::SampleSource {
    const IcebornFrame& frame_;
public:
    explicit Source(const IcebornFrame& frame) : frame_(frame) {}
    monster_info::QuestSample quest() const override {
        return {frame_.quest, frame_.state, frame_.generation};
    }
    bool copy(uint64_t address, void* destination, size_t size) const override {
        return size <= UINT32_MAX && frame_.read_exact(frame_.context, address, destination,
                                                       static_cast<uint32_t>(size)) != 0;
    }
};

uint32_t sample(const IcebornFrame* frame, IcebornRow* out, uint32_t capacity) {
    if (!frame || frame->size != sizeof(*frame) || frame->profile != 421810 ||
        !frame->read_exact || !out || !capacity) return 0;
    Source source(*frame);
    static monster_info::HealthPanel panel; // The Core serializes callbacks.
    monster_info::sample_health(panel, source, monster_info::supported_executable_sha256,
                                frame->image_base, alwaysInQuests);
    uint32_t count = 0;
    for (const auto& row : panel.rows()) {
        if (count == capacity) break;
        auto& dst = out[count++];
        dst = {};
        dst.instance = row.reading.instance;
        std::memcpy(dst.label, row.name.data(), std::min(row.name.size(), sizeof(dst.label)-1));
        dst.current = row.reading.current;
        dst.maximum = row.reading.maximum;
    }
    return count;
}
const IcebornPanelModule module{sizeof(IcebornPanelModule), ICEBORN_PANEL_ABI, "monster-info", 200, sample};
}

extern "C" __declspec(dllexport) const IcebornPanelModule* IcebornQueryPanel(uint32_t abi) {
    return abi == ICEBORN_PANEL_ABI ? &module : nullptr;
}
extern "C" __declspec(dllexport) void IcebornSetMonsterHealthAlways(int32_t enabled) {
    alwaysInQuests=enabled!=0;
}
