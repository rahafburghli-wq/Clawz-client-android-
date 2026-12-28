#pragma once

#include <string>

namespace clawz {

struct ClientConfig {
    bool menuOpen = false;
    float menuScale = 1.0f;
    int menuKeyCode = 139; // Android KeyEvent.KEYCODE_F9; host may remap this for touch devices.
};

class ConfigStore {
public:
    bool load(const std::string& directory) noexcept;
    bool save() noexcept;
    ClientConfig& config() noexcept { return config_; }
    const ClientConfig& config() const noexcept { return config_; }
    const std::string& filePath() const noexcept { return filePath_; }

private:
    std::string filePath_;
    ClientConfig config_{};
};

} // namespace clawz
