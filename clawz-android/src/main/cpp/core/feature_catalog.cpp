#include "feature_catalog.hpp"

namespace clawz {
namespace {
// Upstream GDK registry contains 51 modules; FEATURES.md prose says 47 but its table lists 51.
constexpr FeatureDescriptor kFeatures[] = {
    {"Watermark", FeatureCategory::Hud, "UI-only candidate; Android overlay pending"},
    {"Module List", FeatureCategory::Hud, "UI-only candidate; Android overlay pending"},
    {"FPS Counter", FeatureCategory::Hud, "Needs verified frame timing source"},
    {"Ping", FeatureCategory::Hud, "Needs Android NetherNet/network adapter"},
    {"Server Info", FeatureCategory::Hud, "Needs Android server/session adapter"},
    {"CPS Counter", FeatureCategory::Hud, "Needs Android touch/input adapter"},
    {"Coordinates", FeatureCategory::Hud, "Needs verified local-player adapter"},
    {"Keystrokes", FeatureCategory::Hud, "Needs Android key/game-input adapter"},
    {"Armor HUD", FeatureCategory::Hud, "Needs inventory component adapter"},
    {"Item Counter", FeatureCategory::Hud, "Needs inventory component adapter"},
    {"Combo Counter", FeatureCategory::Hud, "Needs verified hit-event adapter"},
    {"Hive Stats", FeatureCategory::Hud, "Needs server protocol adapter"},
    {"Tab List", FeatureCategory::Hud, "Needs player-list adapter"},
    {"Custom Crosshair", FeatureCategory::Hud, "Needs overlay + touch-aware game input"},
    {"Center Crosshair", FeatureCategory::Hud, "Needs overlay + verified screen state"},
    {"Hotbar Animations", FeatureCategory::Hud, "Needs hotbar render adapter"},
    {"Game Chat", FeatureCategory::Hud, "Needs chat UI adapter"},

    {"Fullbright", FeatureCategory::Render, "Needs RenderDragon Android material/light adapter"},
    {"Motion Blur", FeatureCategory::Render, "Needs Android render-pass integration"},
    {"Saturation", FeatureCategory::Render, "Needs Android post-process integration"},
    {"Hit Color", FeatureCategory::Render, "Needs Android material/render adapter"},
    {"Aspect Ratio", FeatureCategory::Render, "Needs verified viewport adapter"},
    {"Fog", FeatureCategory::Render, "Needs Android RenderDragon fog adapter"},
    {"No Render", FeatureCategory::Render, "Needs verified Android render-stage hooks"},
    {"Third Person Nametag", FeatureCategory::Render, "Needs Android entity/name-tag adapter"},

    {"Toggle Sneak", FeatureCategory::Movement, "Needs Android player-input adapter"},
    {"Toggle Sprint", FeatureCategory::Movement, "Needs Android player-input adapter"},
    {"Auto Sprint", FeatureCategory::Movement, "Needs Android player-input adapter"},

    {"Zoom", FeatureCategory::Player, "Needs camera/input adapter"},
    {"Freelook", FeatureCategory::Player, "Needs camera/input adapter"},
    {"FOV Changer", FeatureCategory::Player, "Needs Android camera adapter"},
    {"Static FOV", FeatureCategory::Player, "Needs Android camera adapter"},
    {"Smooth Camera", FeatureCategory::Player, "Needs Android camera adapter"},
    {"China Hat", FeatureCategory::Player, "Needs Android player-render adapter"},
    {"Jump Circles", FeatureCategory::Player, "Needs Android player/render adapter"},
    {"No Hurt Cam", FeatureCategory::Player, "Needs Android camera adapter"},
    {"Viewmodel", FeatureCategory::Player, "Needs Android hand-render adapter"},
    {"Swing", FeatureCategory::Player, "Needs Android animation adapter"},

    {"Time Changer", FeatureCategory::World, "Needs verified level-time adapter"},
    {"Weather Changer", FeatureCategory::World, "Needs Android weather adapter"},
    {"Hitboxes", FeatureCategory::World, "Needs entity geometry adapter"},
    {"Waypoints", FeatureCategory::World, "Needs player position + overlay adapter"},
    {"Block Overlay", FeatureCategory::World, "Needs block selection/render adapter"},
    {"Break Progress", FeatureCategory::World, "Needs block progress adapter"},
    {"Item Physics", FeatureCategory::World, "Needs item entity physics adapter"},

    {"Entity Smoothing", FeatureCategory::Misc, "Needs Android entity interpolation adapter"},
    {"Unlock FPS", FeatureCategory::Misc, "Needs Android presentation/frame-pacing adapter"},
    {"Pause FPS Limit", FeatureCategory::Misc, "Needs Android lifecycle/frame-pacing adapter"},
    {"No Auto Offhand", FeatureCategory::Misc, "Needs inventory/input adapter"},
    {"Anti-AFK", FeatureCategory::Misc, "Needs player input/tick adapter"},
    {"Hive Utils", FeatureCategory::Misc, "Needs server and player adapters"},
};
} // namespace

const FeatureDescriptor* featureCatalog(std::size_t& count) noexcept {
    count = sizeof(kFeatures) / sizeof(kFeatures[0]);
    return kFeatures;
}

const char* categoryName(FeatureCategory category) noexcept {
    switch (category) {
        case FeatureCategory::Hud: return "HUD";
        case FeatureCategory::Render: return "Render";
        case FeatureCategory::Movement: return "Movement";
        case FeatureCategory::Player: return "Player";
        case FeatureCategory::World: return "World";
        case FeatureCategory::Misc: return "Misc";
    }
    return "Unknown";
}

} // namespace clawz
