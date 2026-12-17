#pragma once
#include "sald.h"

#include <functional>

// Screen overlay drawn with Renderer2D over the 3D layer: a crosshair at the
// centre and, while the torch is on, a torch icon in the bottom-right corner.
// Push it with PushOverlay so it renders after (on top of) the scene.
class HudLayer : public Sald::Layer
{
public:
    // Whether the torch is on; empty: the scene has no torch (no icon)
    using TorchStateFn = std::function<bool()>;

    explicit HudLayer(TorchStateFn torchOn = {});

    void OnRender() override;

private:
    TorchStateFn m_TorchOn;
};
