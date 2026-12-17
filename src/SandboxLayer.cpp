#include "SandboxLayer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace {
// Matches the old speed (0.1 degrees per scene draw, 5 draws per frame, 60 Hz)
constexpr GLfloat kBlackhawkDegreesPerSecond = 30.0f;
// World Y of the demo floor mesh (drawn translated by -2 on Y)
constexpr GLfloat kFloorHeight = -2.0f;

// The blackhawk circles the origin: not a translate * rotate * scale
glm::mat4 BlackhawkTransform(GLfloat angleDegrees) {
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::rotate(model, glm::radians(-angleDegrees),
                      glm::vec3(0.0f, 1.0f, 0.0f));
  model = glm::translate(model, glm::vec3(-8.0f, 1.0f, 0.0f));
  model = glm::rotate(model, glm::radians(-20.0f), glm::vec3(0.0f, 0.0f, 1.0f));
  model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
  model = glm::scale(model, glm::vec3(0.4f, 0.4f, 0.4f));
  return model;
}
} // namespace

SandboxLayer::SandboxLayer() : Layer("SandboxLayer") {
  // Paths are under the asset root (the executable's folder). The scene's
  // components share ownership of what they draw, so the layer keeps none.
  Sald::AssetManager &assets = Sald::Application::GetInstance().GetAssets();
  const std::vector<Sald::AssetHandle<Sald::Mesh>> meshes = CreateMeshes();
  const Sald::AssetHandle<Sald::Texture> brick =
      assets.Load<Sald::Texture>("Textures/brick.png");
  const Sald::AssetHandle<Sald::Texture> dirt =
      assets.Load<Sald::Texture>("Textures/dirt.png");
  const Sald::AssetHandle<Sald::Model> blackhawk =
      assets.Load<Sald::Model>("Models/uh60.obj");
  const Sald::AssetHandle<Sald::Model> xwing =
      assets.Load<Sald::Model>("Models/x-wing.obj");
  m_Scene.GetEnvironment().Sky =
      assets.LoadSkybox({"Textures/Skybox/cupertin-lake_rt.tga",
                         "Textures/Skybox/cupertin-lake_lf.tga",
                         "Textures/Skybox/cupertin-lake_up.tga",
                         "Textures/Skybox/cupertin-lake_dn.tga",
                         "Textures/Skybox/cupertin-lake_bk.tga",
                         "Textures/Skybox/cupertin-lake_ft.tga"});

  // The models bring their own textures
  const Sald::Material shinyMaterial{.SpecularIntensity = 1.0f,
                                     .Shininess = 32.0f};
  const Sald::Material shinyBrickMaterial{
      .SpecularIntensity = 1.0f, .Shininess = 32.0f, .Texture = brick};
  const Sald::Material shinyDirtMaterial{
      .SpecularIntensity = 1.0f, .Shininess = 32.0f, .Texture = dirt};
  const Sald::Material dullDirtMaterial{
      .SpecularIntensity = 0.3f, .Shininess = 4.0f, .Texture = dirt};

  // Walk on the floor by default: Tab toggles fly mode, Escape frees the cursor
  m_CameraEntity = m_Scene.CreateEntity();
  Sald::Camera &camera = m_CameraEntity.Add<Sald::Camera>(
      glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f);
  camera.SetPerspective(60.0f, 0.1f, 100.0f);
  Sald::CameraController &controller =
      m_CameraEntity.Add<Sald::CameraController>(4.0f, 10.0f);
  controller.SetGroundHeightFunction(
      [](float, float) { return kFloorHeight; });
  controller.SetRunMultiplier(3.0f);
  controller.SetMode(Sald::CameraController::Mode::Walk);
  m_Scene.SetPrimaryCamera(m_CameraEntity);

  // Lights are lit in creation order: sun, blue, green, then the torch
  m_Scene.CreateEntity().Add<Sald::DirectionalLight>(
      Sald::DirectionalLight{.Color = {1.0f, 0.53f, 0.3f},
                             .AmbientIntensity = 0.1f,
                             .DiffuseIntensity = 0.9f,
                             .Direction = {-10.0f, -12.0f, 18.5f}});
  m_Scene.CreateEntity().Add<Sald::PointLight>(
      Sald::PointLight{.Color = {0.0f, 0.0f, 1.0f},
                       .AmbientIntensity = 0.0f,
                       .DiffuseIntensity = 1.0f,
                       .Position = {1.0f, 2.0f, 0.0f},
                       .Constant = 0.3f,
                       .Linear = 0.2f,
                       .Exponent = 0.1f});
  m_Scene.CreateEntity().Add<Sald::PointLight>(
      Sald::PointLight{.Color = {0.0f, 1.0f, 0.0f},
                       .AmbientIntensity = 0.0f,
                       .DiffuseIntensity = 1.0f,
                       .Position = {-4.0f, 3.0f, 0.0f},
                       .Constant = 0.3f,
                       .Linear = 0.2f,
                       .Exponent = 0.1f});

  // Follows the camera (OnUpdate); L switches it on and off
  m_TorchEntity = m_Scene.CreateEntity();
  m_TorchEntity.Add<Sald::SpotLight>(
      Sald::SpotLight{.Color = {1.0f, 1.0f, 1.0f},
                      .AmbientIntensity = 0.0f,
                      .DiffuseIntensity = 2.0f,
                      .Constant = 1.0f,
                      .Linear = 0.0f,
                      .Exponent = 0.0f,
                      .Direction = {0.0f, -1.0f, 0.0f},
                      .EdgeDegrees = 20.0f});

  // Drawn in creation order
  auto addDrawable = [&](Sald::MeshRenderer renderer,
                         Sald::Transform transform) {
    Sald::Entity entity = m_Scene.CreateEntity();
    entity.Add<Sald::Transform>(std::move(transform));
    entity.Add<Sald::MeshRenderer>(std::move(renderer));
    return entity;
  };
  addDrawable({.Mesh = meshes[0], .Material = shinyBrickMaterial},
              {.Translation = {0.0f, 1.0f, -4.0f}});
  addDrawable({.Mesh = meshes[0], .Material = dullDirtMaterial},
              {.Translation = {-4.0f, 1.0f, -4.0f}});
  m_BlackhawkEntity =
      addDrawable({.Model = blackhawk, .Material = shinyMaterial},
                  {.Matrix = BlackhawkTransform(blackhawkAngle)});
  addDrawable({.Model = xwing, .Material = shinyMaterial},
              {.Translation = {-7.0f, 1.0f, 10.0f},
               .Scale = {0.006f, 0.006f, 0.006f}});
  addDrawable({.Mesh = meshes[1], .Material = shinyDirtMaterial},
              {.Translation = {0.0f, -2.0f, 0.0f}});

  SetCursorCaptured(true);
}

std::vector<Sald::AssetHandle<Sald::Mesh>> SandboxLayer::CreateMeshes() {
  unsigned int indices[] = {0, 3, 1, 1, 3, 2, 2, 3, 0, 0, 1, 2};

  GLfloat vertices[] = {
      //  x      y      z     u     v     nx    ny    nz
      -1.0f, -1.0f, -0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
       0.0f, -1.0f,  1.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f,
       1.0f, -1.0f, -0.6f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
       0.0f,  1.0f,  0.0f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f};

  unsigned int floorIndices[] = {0, 2, 1, 1, 2, 3};

  GLfloat floorVertices[] = {
      //   x      y      z      u      v     nx     ny    nz
      -10.0f, 0.0f, -10.0f,  0.0f,  0.0f, 0.0f,  1.0f, 0.0f,
       10.0f, 0.0f, -10.0f, 10.0f,  0.0f, 0.0f,  1.0f, 0.0f,
      -10.0f, 0.0f,  10.0f,  0.0f, 10.0f, 0.0f,  1.0f, 0.0f,
       10.0f, 0.0f,  10.0f, 10.0f, 10.0f, 0.0f,  1.0f, 0.0f};

  CalcAverageNormals(indices, 12, vertices, 32, 8, 5);

  // [0] pyramid (drawn twice with different transforms), [1] floor
  return {Sald::AssetHandle<Sald::Mesh>::Create(vertices, indices, 32u, 12u, true),
          Sald::AssetHandle<Sald::Mesh>::Create(floorVertices, floorIndices,
                                                32u, 6u, true)};
}

void SandboxLayer::CalcAverageNormals(unsigned int *indices,
                                      unsigned int indiceCount,
                                      GLfloat *vertices,
                                      unsigned int verticeCount,
                                      unsigned int vLength,
                                      unsigned int normalOffset) {
  for (size_t i = 0; i < indiceCount; i += 3) {
    unsigned int in0 = indices[i] * vLength;
    unsigned int in1 = indices[i + 1] * vLength;
    unsigned int in2 = indices[i + 2] * vLength;
    glm::vec3 v1(vertices[in1] - vertices[in0],
                 vertices[in1 + 1] - vertices[in0 + 1],
                 vertices[in1 + 2] - vertices[in0 + 2]);
    glm::vec3 v2(vertices[in2] - vertices[in0],
                 vertices[in2 + 1] - vertices[in0 + 1],
                 vertices[in2 + 2] - vertices[in0 + 2]);
    // Outward normal for this mesh's winding
    glm::vec3 normal = glm::cross(v2, v1);
    normal = glm::normalize(normal);

    in0 += normalOffset;
    in1 += normalOffset;
    in2 += normalOffset;

    vertices[in0] += normal.x;
    vertices[in0 + 1] += normal.y;
    vertices[in0 + 2] += normal.z;

    vertices[in1] += normal.x;
    vertices[in1 + 1] += normal.y;
    vertices[in1 + 2] += normal.z;

    vertices[in2] += normal.x;
    vertices[in2 + 1] += normal.y;
    vertices[in2 + 2] += normal.z;
  }
  for (size_t i = 0; i < verticeCount / vLength; i++) {
    unsigned int nOffset = i * vLength + normalOffset;
    glm::vec3 vec(vertices[nOffset], vertices[nOffset + 1],
                  vertices[nOffset + 2]);
    vec = glm::normalize(vec);
    vertices[nOffset] = vec.x;
    vertices[nOffset + 1] = vec.y;
    vertices[nOffset + 2] = vec.z;
  }
}

void SandboxLayer::OnUpdate(Sald::Timestep timestep) {
  m_Scene.OnUpdate(timestep);

  blackhawkAngle = std::fmod(
      blackhawkAngle + kBlackhawkDegreesPerSecond * (float)timestep, 360.0f);

  m_BlackhawkEntity.Get<Sald::Transform>().Matrix =
      BlackhawkTransform(blackhawkAngle);

  // Keep the spot light attached to the camera before any pass uses it
  const Sald::Camera &camera = m_CameraEntity.Get<Sald::Camera>();
  Sald::SpotLight &torch = m_TorchEntity.Get<Sald::SpotLight>();
  glm::vec3 lowerLight = camera.GetCameraPosition();
  lowerLight.y -= 0.2f;
  torch.Position = lowerLight;
  torch.Direction = camera.GetCameraDirection();
}

void SandboxLayer::OnRender() { m_Scene.OnRender(); }

bool SandboxLayer::IsTorchOn() const {
  return m_TorchEntity.Get<Sald::SpotLight>().Enabled;
}

bool SandboxLayer::OnKeyPressed(Sald::KeyPressedEvent &event) {
  // Event based (not polled each frame) so holding the key toggles only once
  if (event.IsRepeat())
    return false;

  switch (event.GetKeyCode()) {
  case Sald::Key::L: {
    Sald::SpotLight &torch = m_TorchEntity.Get<Sald::SpotLight>();
    torch.Enabled = !torch.Enabled;
    return true;
  }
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

void SandboxLayer::SetCursorCaptured(bool captured) {
  m_CursorCaptured = captured;
  Sald::Application::GetInstance().GetWindow()->SetCursorEnabled(!captured);
  m_CameraEntity.Get<Sald::CameraController>().SetMouseLookEnabled(captured);
}

void SandboxLayer::OnEvent(Sald::Event &event) {
  Sald::EventDispatcher dispatcher(event);
  dispatcher.Dispatch<Sald::KeyPressedEvent>(BIND_EVENT_FN(OnKeyPressed));
}
