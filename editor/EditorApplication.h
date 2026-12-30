#pragma once
#include <eng.h>
#include "render/ViewportFramebuffer.h"
#include "camera/EditorCamera.h"

// Owns the entire ImGui lifecycle, the scene, selection, and every editor panel (spec §4, §9).
class EditorApplication : public eng::Application
{
public:
    bool Init() override;
    void Update(float deltaTime) override;
    void Render(float deltaTime) override;
    void Destroy() override;

private:
    void DrawDockspaceAndPanels();
    void DrawViewport();
    void DrawHierarchy();
    void DrawHierarchyNode(eng::GameObject* object);
    void DrawInspector();
    void CreateUniqueObject();
    void SetSelection(eng::GameObject* object);
    void TickCamera(float dt);

    editor::ViewportFramebuffer m_viewportFbo;
    editor::EditorCamera m_camera;
    eng::GameObject* m_selection = nullptr;
    eng::GameObject* m_nameBufferFor = nullptr;
    char m_nameBuffer[256] = {};
    glm::vec2 m_pendingViewportSize{0.0f, 0.0f};
    bool m_viewportHovered = false;
    bool m_fWasDown = false;
    bool m_showViewport = true;
    bool m_showHierarchy = true;
    bool m_showInspector = true;
};
