#include "HudLayer.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
// Sizes in pixels at a 720-pixel-high framebuffer; they scale with its
// height so the HUD keeps its proportions at any window size or DPI
constexpr float kReferenceHeight = 720.0f;
constexpr float kCrosshairLength = 16.0f;
constexpr float kCrosshairThickness = 2.0f;
constexpr float kIconSize = 24.0f;
constexpr float kIconMargin = 16.0f;

const glm::vec4 kCrosshairColor(1.0f, 1.0f, 1.0f, 1.0f);
const glm::vec4 kTorchColor(1.0f, 0.85f, 0.35f, 1.0f); // warm torch light
} // namespace

HudLayer::HudLayer(TorchStateFn torchOn)
    : Layer("HudLayer"), m_TorchOn(std::move(torchOn)) {}

void HudLayer::OnRender() {
  const glm::uvec2 framebuffer = Sald::Renderer::GetFramebufferSize();
  const glm::vec2 size(framebuffer);
  // Whole pixels, so the bars stay crisp at every scale
  const float scale = size.y / kReferenceHeight;
  auto pixels = [scale](float value) {
    return std::max(1.0f, std::round(value * scale));
  };

  // One unit per framebuffer pixel, y down
  const Sald::OrthographicCamera camera(0.0f, size.x, size.y, 0.0f);
  Sald::Renderer2D::BeginScene(camera);

  // Crosshair: a horizontal and a vertical bar crossing at the centre
  const float length = pixels(kCrosshairLength);
  const float thickness = pixels(kCrosshairThickness);
  const glm::vec2 centre = glm::floor(size * 0.5f);
  Sald::Renderer2D::DrawQuad(
      centre - glm::vec2(std::floor(length * 0.5f), std::floor(thickness * 0.5f)),
      {length, thickness}, 0.0f, nullptr, kCrosshairColor);
  Sald::Renderer2D::DrawQuad(
      centre - glm::vec2(std::floor(thickness * 0.5f), std::floor(length * 0.5f)),
      {thickness, length}, 0.0f, nullptr, kCrosshairColor);

  // Torch icon, bottom-right corner
  if (m_TorchOn && m_TorchOn()) {
    const float icon = pixels(kIconSize);
    const float margin = pixels(kIconMargin);
    Sald::Renderer2D::DrawQuad(size - glm::vec2(margin + icon), {icon, icon},
                               0.0f, nullptr, kTorchColor);
  }

  Sald::Renderer2D::EndScene();
}
