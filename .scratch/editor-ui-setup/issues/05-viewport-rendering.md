# Viewport rendering: how the scene reaches the dockable panel

Type: grilling
Status: resolved
Blocked by: 03

## Question

Decide how the rendered scene reaches the dockable viewport panel. Options: **render-to-texture** (FBO whose color attachment the panel samples — the charting lean; note the engine has zero framebuffer code today, so the spec must describe adding that layer) vs. **scene behind a transparent dockspace** (scene draws to the backbuffer, UI composites over it — simpler, but the viewport is then not a movable/dockable panel). Decide once the toolkit (03) is locked, since the sampling/integration mechanics differ per toolkit.

## Answer

**Chosen: render-to-texture (option a), specified end-to-end** — resolved by live grilling; user accepted both recommendations.

- **Mechanism**: the **editor target owns the FBO** — created in `EditorApplication::Init`, its color texture recreated whenever the viewport panel's displayed size changes (panel content-region size, not window size), destroyed in `Destroy`. The viewport panel displays it via `ImGui::Image(fboTexture, panelSize)`. Rejected: transparent-dockspace — the viewport would be the window background, unable to move, dock elsewhere, or resize independently, breaking the MVP's core dockable panel.
- **Engine seam (one bind)**: `Engine::Run` gains an optional scene-pass framebuffer bind, **default `0` = backbuffer**, so the sample game's behavior is byte-identical; clear + `RenderQueue::Draw` happen exactly as today. The engine stays FBO-agnostic — no FBO type or ownership in `Engine`, consistent with ticket 04's doctrine.
- **Frame hook**: non-pure virtual `Application::Render(float deltaTime)` with an empty default body, called after the scene pass and before `glfwSwapBuffers`. Sample `Game` inherits the default, untouched. Rejected: `SetUIHook` callback registration (indirection without gain) and an editor-owned loop (forks `Engine::Run`, contradicts ticket 04).
- **Full frame order**: `pollEvents → app->Update(dt) → bind scene target → clear → RenderQueue::Draw → app->Render(dt)` (editor override: `ImGui NewFrame → build panels → ImGui::Render`) `→ SwapBuffers → input rebase`.
- **Graduated**: the input-routing fog patch is now specifiable and lives as ticket **07-input-routing** (unblocked — every enabler is resolved).

## Comments

Build-time amendment, slice 1 (2026-12-24): `Engine::Run` rebinds the **default framebuffer (0) after the scene draw, before `app->Render`** — the scene-pass FBO must not still be bound when the UI pass starts, because ImGui's OpenGL3 backend renders to whatever framebuffer is bound. Folded into spec §4; the engine line shipped in slice 1 alongside the six seams.
