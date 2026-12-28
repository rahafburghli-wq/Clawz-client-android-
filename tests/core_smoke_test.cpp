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
    assert(count >= 45);
    assert(features[0].name == "Watermark");
    assert(std::string(clawz::categoryName(features[0].category)) == "HUD");

    clawz::InputRouter router;
    router.pushTouch(0, 1, 12.0f, 24.0f);
    router.pushKey(66, true, false);
    clawz::InputEvent events[4];
    const std::size_t drained = router.drain(events, 4);
    assert(drained == 2);
    assert(events[0].type == clawz::InputType::Touch);
    assert(events[1].type == clawz::InputType::Key);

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
