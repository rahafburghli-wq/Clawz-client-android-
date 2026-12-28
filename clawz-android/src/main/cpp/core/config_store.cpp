#include "config_store.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace clawz {

bool ConfigStore::load(const std::string& directory) noexcept {
    try {
        const std::filesystem::path dir(directory);
        std::filesystem::create_directories(dir);
        filePath_ = (dir / "clawz-android.cfg").string();
        std::ifstream input(filePath_);
        if (!input.good()) return true; // first launch: defaults are valid

        std::string line;
        while (std::getline(input, line)) {
            const auto split = line.find('=');
            if (split == std::string::npos) continue;
            const std::string key = line.substr(0, split);
            const std::string value = line.substr(split + 1);
            if (key == "menu_open") {
                config_.menuOpen = (value == "1" || value == "true");
            } else if (key == "menu_scale") {
                char* end = nullptr;
                const float parsed = std::strtof(value.c_str(), &end);
                if (end != value.c_str() && *end == '\0') {
                    config_.menuScale = std::clamp(parsed, 0.65f, 1.5f);
                }
            } else if (key == "menu_key") {
                char* end = nullptr;
                const long parsed = std::strtol(value.c_str(), &end, 10);
                if (end != value.c_str() && *end == '\0' && parsed >= 0 && parsed <= 1000) {
                    config_.menuKeyCode = static_cast<int>(parsed);
                }
            }
        }
        return input.eof() || input.good();
    } catch (...) {
        return false;
    }
}

bool ConfigStore::save() noexcept {
    if (filePath_.empty()) return false;
    try {
        const std::string temporary = filePath_ + ".tmp";
        {
            std::ofstream output(temporary, std::ios::trunc);
            if (!output.good()) return false;
            output << "# Clawz Android settings\n";
            output << "menu_open=" << (config_.menuOpen ? 1 : 0) << '\n';
            output << "menu_scale=" << config_.menuScale << '\n';
            output << "menu_key=" << config_.menuKeyCode << '\n';
            output.flush();
            if (!output.good()) return false;
        }
        std::filesystem::rename(temporary, filePath_);
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace clawz
