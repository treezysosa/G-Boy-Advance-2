#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace gba::loops {
inline constexpr int ticksPerBeat=960;
struct Note {int tick,duration;std::uint8_t key,velocity;};
struct SourceEvent {int tick;std::uint8_t key,velocity;bool on;};
struct Clip {
    std::string_view id,name;
    int style,root;
    bool minor;
    std::span<const Note> notes;
    std::span<const SourceEvent> events;
    bool randomEligible=true; // Legacy duplicates remain playable in saved projects.
    int lengthTicks=32*ticksPerBeat; double sourceTempo=120;
    bool userReference=false;int scaleId=0; // 0 uses the minor/major default.
};
}
