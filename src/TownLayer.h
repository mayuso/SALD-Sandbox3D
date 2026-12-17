#pragma once
#include "sald.h"
#include "Sald/Scene/Scene.h"

#include "BuildingCollision.h"
#include "Terrain.h"

#include <glm/glm.hpp>

#include <string>

// Walk around the town in Models/<name>.* (file formats in the README)
class TownLayer : public Sald::Layer
{
public:
    // Loads Models/<name>.obj, .spawn, .collision and .terrain (under the asset root)
    explicit TownLayer(const std::string &name);

    void OnUpdate(Sald::Timestep timestep) override;
    void OnRender() override;
    void OnEvent(Sald::Event &event) override;

private:
    bool OnKeyPressed(Sald::KeyPressedEvent &event);
    void SetCursorCaptured(bool captured);
    void LoadSpawn(const std::string &path);
    glm::mat4 CalculateShadowTransform(const glm::vec3 &player) const;

    BuildingCollision m_Buildings;
    Terrain m_Terrain;
    glm::vec3 m_SunDirection;

    // Its components own the town model
    Sald::Scene m_Scene;
    Sald::Entity m_CameraEntity;

    // Walkable area: half extents of the generated ground plane around the origin
    glm::vec2 m_HalfExtents = {0.0f, 0.0f};
    glm::vec3 m_Spawn = {0.0f, 0.0f, 0.0f};

    bool m_CursorCaptured = false;
};
