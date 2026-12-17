#pragma once
#include "sald.h"
#include "Sald/Scene/Scene.h"

#include <glm/glm.hpp>

#include <vector>

class SandboxLayer : public Sald::Layer
{
public:
    SandboxLayer();

    void OnUpdate(Sald::Timestep timestep) override;
    void OnRender() override;
    void OnEvent(Sald::Event &event) override;

    // The camera's spot light (L toggles it)
    bool IsTorchOn() const;

private:
    void CalcAverageNormals(unsigned int *indices, unsigned int indiceCount, GLfloat *vertices, unsigned int verticeCount,
                            unsigned int vLength, unsigned int normalOffset);
    // The pyramid and the floor
    std::vector<Sald::AssetHandle<Sald::Mesh>> CreateMeshes();
    bool OnKeyPressed(Sald::KeyPressedEvent &event);
    // Captured: cursor hidden and mouse turns the camera
    void SetCursorCaptured(bool captured);

    Sald::Scene m_Scene;
    Sald::Entity m_CameraEntity;
    // The spot light that follows the camera
    Sald::Entity m_TorchEntity;
    Sald::Entity m_BlackhawkEntity;

    // Degrees; advanced once per frame in OnUpdate
    GLfloat blackhawkAngle = 0.0f;

    bool m_CursorCaptured = false;
};
