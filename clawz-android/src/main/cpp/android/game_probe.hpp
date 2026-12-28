#pragma once

#include <cstdint>
#include <string>

namespace clawz {

struct GameProbeResult {
    bool found = false;
    std::uintptr_t baseAddress = 0;
    std::string libraryPath;
};

GameProbeResult probeMinecraftLibrary() noexcept;

} // namespace clawz
