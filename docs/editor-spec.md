# DefinEngine Editor — Implementation Spec

**Status:** build-ready draft, iteration 1 folded in (2026-12-24), awaiting author sign-off. Produced by the wayfinder map at `.scratch/editor-ui-setup/` (2026-12-23); every claim traces to a resolved ticket there. Research source material: branches `research/ui-toolkit` (commit `6e6c39f`) and `research/editor-architecture` (ref `7846807`) on `https://github.com/Bookfan97/DefinEngine` — never merged, reference only. Domain vocabulary: `GLOSSARY.md`.

## 1. Scope

**In (MVP core):** a separate editor executable whose window contains a top dockspace + menu bar and three dockable panels — **viewport, hierarchy, inspector** — with create-object, selection, transform/name editing, and drag-to-reparent, driven by an editor-owned camera. macOS is the primary development target; Windows and Linux must keep building.

**Out (ruled out of this effort, see map):** in-game UI, undo/redo, scene save/load, asset hot-reload/registry. **Deferred (consciously, may re-enter):** Alt-orbit camera mode, commit-on-deactivate edit batching (for future undo), gizmos, play mode, console panel (needs a logging sink first), asset browser (stretch), multi-viewport.

## 2. Decisions at a glance

| Area | Decision | Source |
|---|---|---|
| UI toolkit | Dear ImGui, docking line, vendored, MIT | 01, 03 |
| Topology | Separate `Editor` exe; sample untouched; editor owns ImGui entirely | 02, 04 |
| Frame seam | Defaulted `Application::Render(dt)`; FBO bind; camera override — all defaulted, sample byte-identical | 05, 07 |
| Viewport | Render-to-texture; editor-owned FBO | 05 |
| Inspector | Explicit hand-rolled rows, write-through, zero engine inspector machinery | 06 |
| Input | Editor owns all input; never forwards to engine callbacks | 07 |
| Editor camera | Scene-independent, hover-gated controls, engine override seam | 07 |
| Hierarchy | `GetRoots()`/`GetChildren()` const-ref; drag-to-reparent in MVP | 08 |
| Menu set | Create-object, panel toggles, Help/About (no save/open — serialization-gated) | Notes, 02 |

## 3. Repository & build topology

Three targets; changes are **additive**:

- **`Engine`** — existing static lib (`engine/`). Keeps zero ImGui, zero editor, zero input-policy changes.
- **`GameDevelopmentProject`** — existing sample exe (`source/`). **Untouched; it is the clean-runtime proof.**
- **`Editor`** — new top-level `editor/` directory: its own `main()` + `EditorApplication : eng::Application` (mirroring `source/Game`), linking `Engine` and the new ImGui target.

**ImGui vendoring:** copy upstream Dear ImGui source into `engine/thirdparty/imgui/`, pinned to the **newest docking-line release tag at vendoring time** — **actual pin: tag `v1.93.1-docking`, commit `144727fad6ded3055d388dadc4072c9c25ee1891`, `IMGUI_VERSION "1.93.1"`, vendored 2026-12-24** (upstream tags the docking line separately as `vX.Y.Z-docking`; re-check on any upgrade). Upstream ships no `CMakeLists.txt`: write a small `add_library(imgui …)` compiling core + `imgui_impl_glfw.cpp` + `imgui_impl_opengl3.cpp` (~10 lines), wired via `add_subdirectory` from the **root** CMakeLists so `Engine` never links it; only `Editor` links `imgui`. No submodule, no FetchContent (house convention: every dependency is vendored source). The OpenGL3 backend's embedded loader coexists with GLEW; target `#version 330`.

## 4. Frame lifecycle

`Engine::Run` becomes, in order:

```
glfwPollEvents
app->Update(dt)
bind scene-pass framebuffer        // new: default 0 (backbuffer)
clear                              // existing — clears whatever is bound
RenderQueue::Draw(scene camera)    // existing
bind default framebuffer (0)       // UI pass must not inherit the scene-pass target
app->Render(dt)                    // new hook — editor: ImGui NewFrame → panels → ImGui::Render
glfwSwapBuffers
input rebase                       // existing
```

- **`eng::Application` gains `virtual void Render(float deltaTime) {}`** — non-pure with empty default, so `Game` compiles unchanged. The editor's whole ImGui lifecycle (context + backend init in `Init`, NewFrame/panels/Render per frame here, shutdown in `Destroy`) lives in `EditorApplication::Render` and `Init`/`Destroy` — **`Engine` never references ImGui**.

## 5. Rendering

**Viewport = render-to-texture.** The **editor target owns the FBO** (create in `EditorApplication::Init`; recreate the color texture whenever the viewport panel's displayed size changes — panel content-region size, not window size; destroy in `Destroy`). Engine-side, one optional seam: `Engine::SetSceneRenderTarget(GLuint fbo)` — default `0` keeps the sample byte-identical; `Run` binds it before clear. The panel shows it via `ImGui::Image((ImTextureID)tex, panelSize)`.

**Camera override.** `Run` currently derives view/projection from `m_currentScene->GetMainCamera()`. Add one optional override consulted **first**: when set (editor sets it every frame from the editor camera), `Run` uses its matrices and skips the scene-camera/aspect block entirely — the editor camera computes its own projection at **panel aspect**, so the image fills the FBO exactly. When unset, behavior is unchanged. The editor's free camera is a plain editor-side struct — **never a scene object**.

## 6. Panels

**Dockspace + menu bar.** Full-viewport dockspace with `BeginMenuBar`. **Default layout** (first run, no `imgui.ini` present): seeded via the `DockBuilder` API — **hierarchy docked left, viewport center, inspector right**; after first run, `imgui.ini` owns the layout. Menu set: **create-object** — parented **under the current selection** when one exists, else at scene root, with the name uniquified against existing objects (`GameObject`, `GameObject 2`, …); **panel toggles** (viewport/hierarchy/inspector visibility); **Help/About**. No New/Open/Save — serialization does not exist. Layout persistence: ImGui's built-in `imgui.ini`, defaults accepted.

**Viewport.** Displays the FBO (§5). Hover state drives input routing (§7). Renders the scene every frame — edit mode **ticks the scene** in `EditorApplication::Update` as the sample does (`MeshComponent::Update` is what submits render commands; pausing blanks the view). Dead objects purge naturally on the tick.

**Hierarchy.** Walks `Scene::GetRoots()` → `GameObject::GetChildren()`, filtering `!IsAlive()`. Click a row → editor-side selection (the same state the inspector binds to). **Drag-to-reparent:** ImGui drag-drop on rows; drop calls `GameObject::SetParent(target)`; drop on the root area calls `SetParent(obj, nullptr)`; the engine's existing ancestor cycle-guard refuses invalid moves via its `bool` — invalid drops simply no-op. Entirely within editor-owned input; no engine changes. **Empty state:** one disabled hint line (`Scene is empty`), never a blank panel.

**Inspector.** Bound to editor-side selection; **empty state: one disabled hint line (`Select an object to inspect`)** — a blank panel reads as broken. One explicit `DrawInspector(GameObject*)` in editor code, rows hand-written:

| Row | Widget | Read | Write |
|---|---|---|---|
| Name | `InputText` | `GetName()` | `SetName()` |
| Position | `DragFloat3` | `GetPosition()` | `SetPosition()` — write-through |
| Rotation | `DragFloat3` (Euler **degrees**) | matched YXZ extraction — `EulerDegreesFromQuat` (`glm::eulerAngles` uses a different convention and does **not** invert the write path; round-trip test-proven, incl. near-gimbal) | degrees → Y\*X\*Z quat composition + normalize → `SetRotation()` |
| Scale | `DragFloat3` | `GetScale()` | `SetScale()` |

The quat remains the stored truth; there is no dirty system to maintain (world transforms recompute by lazy parent-walk). **Boundary:** the engine gains zero registration tables/macros/property headers; a new property means a new explicit row; component rows beyond transform require explicit per-field engine setters first (e.g. `CameraComponent` has none today).

## 7. Input & editor camera

**Model: the editor owns all input.** `EditorApplication::Init` installs GLFW wrapper callbacks (key/mouse/cursor) that chain ImGui's handlers and **never forward to the engine's saved callbacks**. Consequently `InputManager` stays empty in the editor process — `PlayerControllerComponent` and any gameplay input are inert automatically, no capture-gating machinery exists or is needed, and no stuck-key pairing can occur (nothing is conditionally forwarded). `WantCapture*` is consulted at callback time (`pollEvents` precedes `Update`). The sample exe's input path is untouched (separate process).

**Editor camera controls** (all gated on viewport-panel hover): **RMB + mouse-look fly**, **WASD** horizontal + **Q/E** down/up vertical, **wheel zoom**, **F frames the selected object**. Alt-orbit deferred. **Esc does not quit** — quitting is window-close only (a focused inspector text field would otherwise eat Esc, and accidental quits are the classic editor sin); GLFW window close works natively.

## 8. Engine change inventory (complete)

| # | File | Change |
|---|---|---|
| 1 | `engine/source/Application.h` | `virtual void Render(float deltaTime) {}` (defaulted) |
| 2 | `engine/source/Engine.h/.cpp` | `SetSceneRenderTarget(GLuint)` — default `0`, bound before clear |
| 3 | `engine/source/Engine.h/.cpp` | optional camera-override (view/proj) consulted before scene main camera |
| 4 | `engine/source/Engine.cpp` | call `m_application->Render(dt)` between scene draw and `SwapBuffers` |
| 5 | `engine/source/scene/Scene.h` | `const std::vector<std::unique_ptr<GameObject>>& GetRoots() const` |
| 6 | `engine/source/scene/GameObject.h` | `const std::vector<std::unique_ptr<GameObject>>& GetChildren() const` |
| 7 | `engine/source/Engine.h/.cpp` | `SetWindowTitle(const char*)` → `glfwSetWindowTitle`; the sample never calls it, so its default title is unchanged (amended 2026-12-24 after slice 2 found the editor inheriting `"GameDevelopmentProject"`) |

Everything else — input callbacks, `InputManager`, `SetParent`, all transform/name setters, `RenderQueue`, the sample `source/` — **stays exactly as it is.**

## 9. Editor-side inventory (new code, nothing in `Engine`)

`editor/main.cpp` · `EditorApplication` (Init/Update/Render/Destroy owning the ImGui lifecycle, scene ticking, FBO, editor camera, selection) · `editor/render/ViewportFramebuffer` (create/resize/destroy, raw GL) · `editor/input/` (wrapper callbacks + hover-aware editor input state) · `editor/camera/EditorCamera` (fly controls, frame-selected) · `panels/` dockspace, viewport, hierarchy, inspector · selection context (editor-side `GameObject*`, cleared if the object dies) · vendored ImGui target per §3.

## 10. Verification

1. Sample `GameDevelopmentProject` builds and runs **behavior-identically** (default FBO `0`, no camera override, defaulted `Render`, unchanged callbacks) on macOS, Windows, Linux — existing CI must stay green.
2. `Editor` builds on macOS (primary); launches to a dockspace with three dockable panels **seeded at the default layout (hierarchy left, viewport center, inspector right)**; layout persists via `imgui.ini`.
3. Scene renders inside the viewport panel; FBO follows panel resize; editor camera flies on hover only; sample-style scenes with `PlayerControllerComponent` do **not** respond in the editor. **Automated portion:** the `SeamSmoke` target (`editor/seam_smoke.cpp`) drives three frames headlessly and reads FBO pixels — zero-matrix override must draw nothing (proves the camera-override seam), real camera must draw into the FBO (proves render-to-texture routing). Run: `./build/editor_build/SeamSmoke` (verified PASS, 246 px, 2026-12-25). Hover-gating and inertness of gameplay input remain interactive checks.
4. Hierarchy shows the scene tree (dead objects filtered), empty-scene hint present; click selects; drag-reparent works, self/descendant drops no-op; create-object parents under selection with uniquified names; inspector edits name/transform write-through with empty-state hint, rotation round-trips without snapping.

## Appendix — source map

Map: `.scratch/editor-ui-setup/map.md` · Tickets 01–09 (Answers hold detail, rejections and why) · Research branches (reference-only): `research/ui-toolkit`, `research/editor-architecture` · Glossary: `GLOSSARY.md`.
