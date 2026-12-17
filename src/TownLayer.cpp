#include "TownLayer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>

namespace {
constexpr float kNearPlane = 0.2f;
constexpr float kFarPlane = 1500.0f;
constexpr float kWalkSpeed = 4.0f;    // m/s; Left Shift multiplies it
constexpr float kRunMultiplier = 3.0f;
constexpr float kEyeHeight = 1.7f;
// How close the walker's eye can get to a wall
constexpr float kWalkerRadius = 0.35f;

// Sun shadows cover a square of 2 * kShadowRange metres around the player
constexpr GLuint kShadowMapSize = 4096;
constexpr float kShadowRange = 80.0f;

const glm::vec3 kSkyColor(0.70f, 0.78f, 0.86f);
// visibility = exp(-(distance * density)^2): about 5% left at 600 m
constexpr float kFogDensity = 0.0029f;
} // namespace

TownLayer::TownLayer(const std::string &name)
    : Layer("TownLayer"),
      m_SunDirection(glm::normalize(glm::vec3(0.45f, -1.0f, 0.35f))) {
  Sald::AssetManager &assets = Sald::Application::GetInstance().GetAssets();
  const std::string base = "Models/" + name;
  const Sald::AssetHandle<Sald::Model> town =
      assets.Load<Sald::Model>(base + ".obj");
  LoadSpawn(assets.Resolve(base + ".spawn").string());
  if (!m_Buildings.Load(assets.Resolve(base + ".collision").string()))
    SALD_WARN("No collision file for {0}; buildings can be walked through",
              name);
  if (!m_Terrain.Load(assets.Resolve(base + ".terrain").string()))
    SALD_WARN("No terrain file for {0}; walking on flat ground", name);

  // Sun only: no point or spot lights in the town
  m_Scene.CreateEntity().Add<Sald::DirectionalLight>(
      Sald::DirectionalLight{.Color = {1.0f, 0.97f, 0.9f},
                             .AmbientIntensity = 0.45f,
                             .DiffuseIntensity = 0.75f,
                             .Direction = m_SunDirection});

  // The component keeps the model alive
  Sald::Entity townEntity = m_Scene.CreateEntity();
  townEntity.Add<Sald::Transform>();
  townEntity.Add<Sald::MeshRenderer>(Sald::MeshRenderer{
      .Model = town,
      .Material = {.SpecularIntensity = 0.15f, .Shininess = 8.0f}});

  Sald::SceneEnvironment &environment = m_Scene.GetEnvironment();
  environment.Fog = {.Color = kSkyColor, .Density = kFogDensity};
  environment.Shadows.DirectionalMapSize = kShadowMapSize;

  // The sky is the clear colour (the fog fades to it)
  Sald::Application::GetInstance().SetClearColor(glm::vec4(kSkyColor, 1.0f));

  m_CameraEntity = m_Scene.CreateEntity();
  Sald::Camera &camera = m_CameraEntity.Add<Sald::Camera>(
      glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f);
  Sald::CameraController &controller =
      m_CameraEntity.Add<Sald::CameraController>(kWalkSpeed, 10.0f);
  m_Scene.SetPrimaryCamera(m_CameraEntity);

  controller.SetGroundHeightFunction(
      [this](float x, float z) { return m_Terrain.GetHeight(x, z); });
  // Keep the walker out of buildings and inside the generated area
  controller.SetCollisionFunction(
      [this](const glm::vec3 &, const glm::vec3 &to) {
        glm::vec2 ground =
            m_Buildings.Resolve(glm::vec2(to.x, to.z), kWalkerRadius);
        ground.x = std::clamp(ground.x, -m_HalfExtents.x, m_HalfExtents.x);
        ground.y = std::clamp(ground.y, -m_HalfExtents.y, m_HalfExtents.y);
        return glm::vec3(ground.x, to.y, ground.y);
      });
  camera.SetPerspective(60.0f, kNearPlane, kFarPlane);
  controller.SetEyeHeight(kEyeHeight);
  controller.SetRunMultiplier(kRunMultiplier);
  // Walking puts the eye on the ground from the first update
  controller.SetMode(Sald::CameraController::Mode::Walk);
  // The spawn point can sit on a wall (e.g. a path ending at a door)
  glm::vec2 spawn =
      m_Buildings.Resolve(glm::vec2(m_Spawn.x, m_Spawn.z), kWalkerRadius);
  camera.SetPosition(glm::vec3(spawn.x, 0.0f, spawn.y));
  // Face the centre of the area, where the town is
  if (glm::length(spawn) > 0.01f)
    camera.SetRotation(glm::degrees(std::atan2(-spawn.y, -spawn.x)), 0.0f);

  SetCursorCaptured(true);
}

void TownLayer::LoadSpawn(const std::string &path) {
  // "<spawn x> <spawn z> <half extent x> <half extent z>" (format in the README)
  std::ifstream file(path);
  float x = 0.0f, z = 0.0f, hx = 0.0f, hz = 0.0f;
  if (file >> x >> z >> hx >> hz) {
    m_Spawn = glm::vec3(x, 0.0f, z);
    m_HalfExtents = glm::vec2(hx, hz);
  } else {
    SALD_ERROR("Could not read spawn file {0}; starting at the origin", path);
    m_HalfExtents = glm::vec2(1.0e6f);
  }
}

void TownLayer::OnUpdate(Sald::Timestep timestep) {
  m_Scene.OnUpdate(timestep);
  // The sun's shadows follow the player
  const Sald::Camera &camera = m_CameraEntity.Get<Sald::Camera>();
  m_Scene.GetEnvironment().Shadows.DirectionalTransform =
      CalculateShadowTransform(camera.GetCameraPosition());
}

void TownLayer::OnRender() { m_Scene.OnRender(); }

glm::mat4 TownLayer::CalculateShadowTransform(const glm::vec3 &player) const {
  // Move the shadow area in whole shadow-map texels so shadow edges do not
  // crawl while walking
  float texel = 2.0f * kShadowRange / (float)kShadowMapSize;
  glm::vec3 center(std::floor(player.x / texel) * texel, 0.0f,
                   std::floor(player.z / texel) * texel);

  glm::mat4 projection = glm::ortho(-kShadowRange, kShadowRange, -kShadowRange,
                                    kShadowRange, 1.0f, 600.0f);
  glm::vec3 up = std::abs(m_SunDirection.y) > 0.99f
                     ? glm::vec3(0.0f, 0.0f, 1.0f)
                     : glm::vec3(0.0f, 1.0f, 0.0f);
  glm::mat4 view = glm::lookAt(center - m_SunDirection * 300.0f, center, up);
  return projection * view;
}

bool TownLayer::OnKeyPressed(Sald::KeyPressedEvent &event) {
  if (event.IsRepeat())
    return false;

  switch (event.GetKeyCode()) {
  case Sald::Key::Tab: {
    Sald::CameraController &controller =
        m_CameraEntity.Get<Sald::CameraController>();
    controller.SetMode(controller.GetMode() ==
                               Sald::CameraController::Mode::Walk
                           ? Sald::CameraController::Mode::Fly
                           : Sald::CameraController::Mode::Walk);
    return true;
  }
  case Sald::Key::Escape:
    SetCursorCaptured(!m_CursorCaptured);
    return true;
  default:
    return false;
  }
}

void TownLayer::OnEvent(Sald::Event &event) {
  Sald::EventDispatcher dispatcher(event);
  dispatcher.Dispatch<Sald::KeyPressedEvent>(BIND_EVENT_FN(OnKeyPressed));
}

void TownLayer::SetCursorCaptured(bool captured) {
  m_CursorCaptured = captured;
  Sald::Application::GetInstance().GetWindow()->SetCursorEnabled(!captured);
  m_CameraEntity.Get<Sald::CameraController>().SetMouseLookEnabled(captured);
}
