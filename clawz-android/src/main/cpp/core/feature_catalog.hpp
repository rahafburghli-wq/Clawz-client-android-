#pragma once

#include <cstddef>
#include <string_view>

namespace clawz {

enum class FeatureCategory {
    Hud,
    Render,
    Movement,
    Player,
    World,
    Misc,
};

struct FeatureDescriptor {
    std::string_view name;
    FeatureCategory category;
    std::string_view sourceNote;
};

// Catalog mirrors the current GDK feature inventory. A catalog entry is metadata only:
// it must not be presented as functional until a tested Android engine adapter is attached.
const FeatureDescriptor* featureCatalog(std::size_t& count) noexcept;
const char* categoryName(FeatureCategory category) noexcept;

} // namespace clawz
