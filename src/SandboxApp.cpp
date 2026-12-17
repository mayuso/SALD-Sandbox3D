#include "SandboxApp.h"
#include "HudLayer.h"
#include "SandboxLayer.h"
#include "TownLayer.h"

#include <filesystem>

namespace {
// Bundled town asset; the demo scene is used when it is missing
constexpr const char *kTownName = "town";
} // namespace

SandboxApp::SandboxApp(bool forceDemo, const Sald::ApplicationOptions &options)
    : Sald::Application(1280, 720, options)
{
    std::filesystem::path townModel =
        GetAssets().Resolve(std::string("Models/") + kTownName + ".obj");
    if (!forceDemo && std::filesystem::exists(townModel))
    {
        PushLayer(new TownLayer(kTownName));
        PushOverlay(new HudLayer()); // the town has no torch
    }
    else
    {
        SandboxLayer *sandbox = new SandboxLayer();
        PushLayer(sandbox);
        // The layer stack owns both and deletes the HUD after the sandbox,
        // but the HUD only asks while the app runs
        PushOverlay(new HudLayer([sandbox] { return sandbox->IsTorchOn(); }));
    }
}
