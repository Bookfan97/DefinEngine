# Input routing between editor UI and viewport

Type: grilling
Status: resolved
Blocked by: —

## Question

Decide the input-routing policy now that every enabler exists (toolkit locked in 03, topology in 04, frame hook + viewport in 05):

- **Coexistence**: the engine installs GLFW key/mouse/cursor callbacks at `Init` feeding `InputManager`; ImGui's GLFW backend wants those events too (callback chaining via `install_callbacks` / save-restore). Decide the chain order and whether `InputManager` state is suppressed while `io.WantCaptureMouse` / `io.WantCaptureKeyboard` is true (the standard convention — decide yes/no, don't inherit it silently).
- **Viewport vs panels**: when does the editor's camera/controller receive input — viewport panel hovered? focused? always? — and when does input fall through to the app/game underneath. Engine facts: `InputManager` carries key/mouse-button state + cursor position, updated from GLFW callbacks and re-based each frame in `Run`; `PlayerControllerComponent` exists in the engine.
- **Consequences to respect**: the editor target owns ImGui (04), and the frame order is `poll → Update → bind → clear → scene Draw → app->Render → swap` (05) — note `glfwPollEvents` runs *before* `Update`, so WantCapture gates must be consulted at callback time, not after.

## Answer

**Chosen: editor owns all input; hover-gated minimal-plus camera controls; one optional camera-override seam** — resolved by live grilling; user accepted all three recommendations.

- **Consumption model**: the editor installs its GLFW wrapper callbacks (chaining ImGui's handler) and **never forwards to the engine's callbacks**. `InputManager` therefore stays empty in the editor process — and since its only reader is `PlayerControllerComponent` (verified: the engine itself never reads input), gameplay input is inert *automatically*, with no suppression machinery. The press/release stuck-key pairing bug and the `WantCapture` asymmetry cannot exist because nothing is conditionally forwarded. **Rejected**: gated coexistence (feed `!WantCapture` to engine callbacks) — machinery to feed a consumer that shouldn't consume in an edit-only MVP. Engine gains **zero** input changes; the sample exe's callback path is untouched (separate process, engine callbacks unchanged).
- **Editor camera controls** (viewport-hover gated): RMB + mouse-look fly, WASD + vertical movement, wheel zoom, **F frames the selected object** (selection from 06/08). **Deferred**: Alt-orbit pivot mode — one camera-mode addition later, needed by no MVP panel. *(Skipped: orbit anchoring machinery.)*
- **Scene-pass camera**: one optional `Engine` camera-override seam consulted by `Run` before falling back to `m_currentScene->GetMainCamera()` — default unset keeps the sample byte-identical, mirroring the FBO-bind doctrine from ticket 05. The editor's free camera lives editor-side, **never in the scene**. **Rejected**: mutating the scene's main camera (pollutes the scene, fights `PlayerController`) and a hidden editor-managed camera node (ghost object in every scene's hierarchy).
- **Panel input**: panels consume events per ImGui `io` (`WantCapture*` consulted at callback time, since `pollEvents` precedes `Update`); editor-side hover state routes camera controls only while the viewport panel is hovered.

## Comments

Spec-iteration 1 (2026-12-24, user decision): **Esc does not quit** — window-close only (focused text fields must not trigger it); **Q/E** are the vertical fly keys (down/up) alongside WASD. Folded into `docs/editor-spec.md` §7.
