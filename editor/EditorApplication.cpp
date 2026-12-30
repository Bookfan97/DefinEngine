#include "EditorApplication.h"
#include "input/EditorInput.h"

#include <imgui.h>
#include <imgui_internal.h> // DockBuilder API — docking branch
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace
{
    // Editor owns all input (spec §7): chain ImGui, record editor state, never forward
    // to the engine's saved callbacks — InputManager stays empty in the editor process.
    void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
        if (key >= 0 && key < editor_input::kMaxKeys)
        {
            editor_input::keys[key] = (action != GLFW_RELEASE);
        }
    }

    void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
    {
        ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
        if (button >= 0 && button < 8)
        {
            editor_input::mouse[button] = (action != GLFW_RELEASE);
        }
    }

    void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
    {
        ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
        editor_input::cursor = glm::vec2((float)xpos, (float)ypos);
    }

    void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
    {
        ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
        editor_input::scrollDelta += (float)yoffset;
    }

    void CharCallback(GLFWwindow* window, unsigned int c)
    {
        ImGui_ImplGlfw_CharCallback(window, c);
    }

    // rotation row conversion — a proven matched pair (round-trip tested, §10.4):
    // write composes Y*X*Z from (pitch, yaw, roll) degrees; display extracts the same
    // convention via the quat's matrix elements. glm::eulerAngles uses a different
    // convention and does NOT invert this composition, so it is deliberately not used.
    glm::quat QuatFromEulerDegrees(const glm::vec3& degrees)
    {
        const glm::vec3 rad = glm::radians(degrees);
        const glm::quat q = glm::angleAxis(rad.y, glm::vec3(0.0f, 1.0f, 0.0f))
            * glm::angleAxis(rad.x, glm::vec3(1.0f, 0.0f, 0.0f))
            * glm::angleAxis(rad.z, glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::normalize(q);
    }

    glm::vec3 EulerDegreesFromQuat(const glm::quat& q)
    {
        const float x = q.x;
        const float y = q.y;
        const float z = q.z;
        const float w = q.w;
        const float r13 = 2.0f * (x * z + w * y);
        const float r33 = 1.0f - 2.0f * (x * x + y * y);
        const float r23 = 2.0f * (y * z - w * x);
        const float r21 = 2.0f * (x * y + w * z);
        const float r22 = 1.0f - 2.0f * (x * x + z * z);
        const float yaw = std::atan2(r13, r33);
        const float pitch = std::asin(glm::clamp(-r23, -1.0f, 1.0f));
        const float roll = std::atan2(r21, r22);
        return glm::degrees(glm::vec3(pitch, yaw, roll));
    }
}

bool EditorApplication::Init()
{
    // scene bootstrap: an empty scene so hierarchy/viewport/create-object have a home (spec §6)
    auto* scene = new eng::Scene();
    eng::Engine& engine = eng::Engine::GetInstance();
    engine.SetScene(scene);
    engine.SetWindowTitle("DefinEngine Editor");

    GLFWwindow* window = glfwGetCurrentContext();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // install_callbacks=false — the wrappers below are the only path events take
    ImGui_ImplGlfw_InitForOpenGL(window, false);
    ImGui_ImplOpenGL3_Init("#version 330");

    // replaces the engine's callbacks; the saved ones are never called (spec §7)
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorPosCallback);
    glfwSetScrollCallback(window, ScrollCallback);
    glfwSetCharCallback(window, CharCallback);
    return true;
}

void EditorApplication::Update(float dt)
{
    if (m_selection && !m_selection->IsAlive())
    {
        SetSelection(nullptr);
    }

    // edit mode ticks the scene every frame (spec §6) — MeshComponent submissions keep flowing
    if (auto* scene = eng::Engine::GetInstance().GetScene())
    {
        scene->Update(dt);
    }

    TickCamera(dt);
    editor_input::EndFrame();
}

void EditorApplication::Render(float)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    DrawDockspaceAndPanels();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // End-of-frame wiring (spec §5): arm the NEXT frame's scene pass with what this
    // frame's layout established. The viewport panel already sized the FBO during layout.
    eng::Engine& engine = eng::Engine::GetInstance();
    if (m_showViewport && m_pendingViewportSize.x >= 1.0f && m_pendingViewportSize.y >= 1.0f)
    {
        const float aspect = m_pendingViewportSize.x / m_pendingViewportSize.y;
        engine.SetCameraOverride(m_camera.View(), m_camera.Proj(aspect));
        engine.SetSceneRenderTarget(m_viewportFbo.FboId());
        glViewport(0, 0, (int)m_pendingViewportSize.x, (int)m_pendingViewportSize.y);
    }
    else
    {
        engine.ClearCameraOverride();
        engine.SetSceneRenderTarget(0);
        int fbw = 0;
        int fbh = 0;
        glfwGetFramebufferSize(glfwGetCurrentContext(), &fbw, &fbh);
        glViewport(0, 0, fbw, fbh);
    }
    m_pendingViewportSize = glm::vec2(0.0f);
}

void EditorApplication::Destroy()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    m_viewportFbo.Destroy();
}

void EditorApplication::TickCamera(float dt)
{
    using namespace editor_input;

    const bool fDown = keys[GLFW_KEY_F];
    const bool fPressed = fDown && !m_fWasDown;
    m_fWasDown = fDown;

    // controls are viewport-hover gated (spec §7)
    if (!m_viewportHovered)
    {
        return;
    }

    if (mouse[GLFW_MOUSE_BUTTON_RIGHT])
    {
        const glm::vec2 delta = cursor - cursorPrev;
        m_camera.yaw += delta.x * 0.15f;
        m_camera.pitch = glm::clamp(m_camera.pitch - delta.y * 0.15f, -89.0f, 89.0f);
    }

    const glm::vec3 forward = m_camera.Forward();
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    const float speed = 6.0f * dt;
    if (keys[GLFW_KEY_W]) m_camera.position += forward * speed;
    if (keys[GLFW_KEY_S]) m_camera.position -= forward * speed;
    if (keys[GLFW_KEY_D]) m_camera.position += right * speed;
    if (keys[GLFW_KEY_A]) m_camera.position -= right * speed;
    if (keys[GLFW_KEY_E]) m_camera.position.y += speed;
    if (keys[GLFW_KEY_Q]) m_camera.position.y -= speed;

    m_camera.position += forward * scrollDelta * 0.5f; // wheel zoom

    if (fPressed && m_selection)
    {
        // F frames the selection (spec §7): park 5 units back along the current view
        m_camera.position = m_selection->GetWorldPosition() - forward * 5.0f;
    }
}

void EditorApplication::SetSelection(eng::GameObject* object)
{
    m_selection = object;
    if (m_nameBufferFor != object)
    {
        m_nameBufferFor = object;
        m_nameBuffer[0] = '\0';
        if (object)
        {
            std::snprintf(m_nameBuffer, sizeof(m_nameBuffer), "%s", object->GetName().c_str());
        }
    }
}

void EditorApplication::CreateUniqueObject()
{
    auto* scene = eng::Engine::GetInstance().GetScene();
    if (!scene)
    {
        return;
    }

    // uniquified names against every live object (spec §6): GameObject, GameObject 2, …
    std::vector<std::string> used;
    std::function<void(eng::GameObject*)> collect = [&](eng::GameObject* object) {
        if (!object->IsAlive())
        {
            return;
        }
        used.push_back(object->GetName());
        for (auto& child : object->GetChildren())
        {
            collect(child.get());
        }
    };
    for (auto& root : scene->GetRoots())
    {
        collect(root.get());
    }

    std::string name = "GameObject";
    for (int i = 2; std::find(used.begin(), used.end(), name) != used.end(); ++i)
    {
        name = "GameObject " + std::to_string(i);
    }

    // parented under the current selection when one exists, else scene root (spec §6)
    auto* object = scene->CreateObject(name, m_selection);
    SetSelection(object);
}

void EditorApplication::DrawDockspaceAndPanels()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    const ImGuiWindowFlags hostFlags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_MenuBar
        | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("EditorHost", nullptr, hostFlags);
    ImGui::PopStyleVar(3);

    // default layout on first run only (spec §6): hierarchy left, viewport center, inspector right
    const ImGuiID dockspaceId = ImGui::GetID("EditorDockspace");
    if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
    {
        ImGui::DockBuilderRemoveNode(dockspaceId);
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);
        ImGuiID center = dockspaceId;
        const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.20f, nullptr, &center);
        const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.25f, nullptr, &center);
        ImGui::DockBuilderDockWindow("Hierarchy", left);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("Viewport", center);
        ImGui::DockBuilderFinish(dockspaceId);
    }
    ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("GameObject"))
        {
            if (ImGui::MenuItem("Create Object", "—"))
            {
                CreateUniqueObject();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Window"))
        {
            ImGui::MenuItem("Viewport", nullptr, &m_showViewport);
            ImGui::MenuItem("Hierarchy", nullptr, &m_showHierarchy);
            ImGui::MenuItem("Inspector", nullptr, &m_showInspector);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("About"))
            {
                ImGui::OpenPopup("AboutDefinEngineEditor");
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    if (ImGui::BeginPopupModal("AboutDefinEngineEditor", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("DefinEngine Editor");
        ImGui::Text("Spec: docs/editor-spec.md");
        if (ImGui::Button("Close", ImVec2(120, 0)))
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::End(); // host window

    if (m_showViewport)
    {
        DrawViewport();
    }
    if (m_showHierarchy)
    {
        DrawHierarchy();
    }
    if (m_showInspector)
    {
        DrawInspector();
    }
}

void EditorApplication::DrawViewport()
{
    ImGui::Begin("Viewport", &m_showViewport);
    m_viewportHovered = ImGui::IsWindowHovered();

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x >= 1.0f && avail.y >= 1.0f)
    {
        m_pendingViewportSize = glm::vec2(avail.x, avail.y);
        m_viewportFbo.Ensure((int)avail.x, (int)avail.y); // recreate on panel resize (spec §5)
        ImGui::Image((ImTextureID)(intptr_t)m_viewportFbo.ColorTexture(), avail);
    }
    ImGui::End();
}

void EditorApplication::DrawHierarchy()
{
    ImGui::Begin("Hierarchy", &m_showHierarchy);

    auto* scene = eng::Engine::GetInstance().GetScene();
    bool anyAlive = false;
    if (scene)
    {
        for (auto& root : scene->GetRoots())
        {
            if (root->IsAlive())
            {
                anyAlive = true;
                break;
            }
        }
    }
    if (!anyAlive)
    {
        ImGui::TextDisabled("Scene is empty");
    }
    else
    {
        for (auto& root : scene->GetRoots())
        {
            DrawHierarchyNode(root.get());
        }
    }

    // drop on empty space reparents to root (spec §6); rows take precedence when hovered
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENGOBJ"))
        {
            auto* dragged = *(eng::GameObject**)payload->Data;
            dragged->SetParent(nullptr);
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::End();
}

void EditorApplication::DrawHierarchyNode(eng::GameObject* object)
{
    if (!object->IsAlive())
    {
        return;
    }

    bool hasAliveChild = false;
    for (auto& child : object->GetChildren())
    {
        if (child->IsAlive())
        {
            hasAliveChild = true;
            break;
        }
    }

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (!hasAliveChild)
    {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }
    if (m_selection == object)
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    const bool open = ImGui::TreeNodeEx((void*)object, flags, "%s", object->GetName().c_str());
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
    {
        SetSelection(object);
    }

    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("ENGOBJ", &object, sizeof(eng::GameObject*));
        ImGui::TextUnformatted(object->GetName().c_str());
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENGOBJ"))
        {
            auto* dragged = *(eng::GameObject**)payload->Data;
            if (dragged != object)
            {
                // engine's cycle-guard refuses invalid moves via bool — invalid drops no-op (spec §6)
                dragged->SetParent(object);
            }
        }
        ImGui::EndDragDropTarget();
    }

    if (open)
    {
        for (auto& child : object->GetChildren())
        {
            DrawHierarchyNode(child.get());
        }
        ImGui::TreePop();
    }
}

void EditorApplication::DrawInspector()
{
    ImGui::Begin("Inspector", &m_showInspector);

    eng::GameObject* object = m_selection;
    if (!object)
    {
        ImGui::TextDisabled("Select an object to inspect");
    }
    else
    {
        if (m_nameBufferFor != object)
        {
            SetSelection(object); // re-sync the edit buffer (handles external selection changes)
        }

        if (ImGui::InputText("Name", m_nameBuffer, sizeof(m_nameBuffer)))
        {
            object->SetName(m_nameBuffer); // write-through (spec §6)
        }

        glm::vec3 position = object->GetPosition();
        if (ImGui::DragFloat3("Position", &position.x, 0.05f))
        {
            object->SetPosition(position);
        }

        // displayed as Euler degrees; quat stays the stored truth (spec §6)
        glm::vec3 euler = EulerDegreesFromQuat(object->GetRotation());
        if (ImGui::DragFloat3("Rotation", &euler.x, 0.5f))
        {
            object->SetRotation(QuatFromEulerDegrees(euler));
        }

        glm::vec3 scale = object->GetScale();
        if (ImGui::DragFloat3("Scale", &scale.x, 0.01f))
        {
            object->SetScale(scale);
        }
    }

    ImGui::End();
}
