#include "config_store.hpp"
#include "feature_catalog.hpp"
#include "input_router.hpp"

#include <cassert>
#include <filesystem>
#include <string>

int main() {
    std::size_t count = 0;
    const auto* features = clawz::featureCatalog(count);
    assert(features != nullptr);
    // Upstream GDK registry instantiates 51 modules; FEATURES.md prose says 47,
    // while its table and native module registries enumerate 51.
    assert(count == 51);
    assert(features[0].name == "Watermark");
    assert(std::string(clawz::categoryName(features[0].category)) == "HUD");

    std::size_t categoryCounts[6]{};
    for (std::size_t i = 0; i < count; ++i) {
        ++categoryCounts[static_cast<std::size_t>(features[i].category)];
    }
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::Hud)] == 17);
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::Render)] == 8);
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::Movement)] == 3);
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::Player)] == 10);
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::World)] == 7);
    assert(categoryCounts[static_cast<std::size_t>(clawz::FeatureCategory::Misc)] == 6);

    clawz::InputRouter router;
    router.pushTouch(0, 1, 12.0f, 24.0f);
    router.pushKey(66, true, false);
    clawz::InputEvent events[4];
    assert(router.drain(events, 4) == 2);
    assert(events[0].type == clawz::InputType::Touch);
    assert(events[1].type == clawz::InputType::Key);
    for (std::size_t i = 0; i < clawz::InputRouter::Capacity + 1; ++i)
        router.pushKey(static_cast<int>(i), true, false);
    assert(router.droppedEvents() == 1);
    assert(router.drain(events, 4) == 4);

    const auto dir = std::filesystem::temp_directory_path() / "clawz_android_port_test";
    std::filesystem::remove_all(dir);
    clawz::ConfigStore store;
    assert(store.load(dir.string()));
    store.config().menuOpen = true;
    store.config().menuScale = 1.2f;
    assert(store.save());
    clawz::ConfigStore loaded;
    assert(loaded.load(dir.string()));
    assert(loaded.config().menuOpen);
    assert(loaded.config().menuScale > 1.19f && loaded.config().menuScale < 1.21f);
    std::filesystem::remove_all(dir);
    return 0;
}
