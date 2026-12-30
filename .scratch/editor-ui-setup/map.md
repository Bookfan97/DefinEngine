# Map: Setup editor and UI

Label: `wayfinder:map`
Status: **complete** — closed 2026-12-24 after one author iteration; destination artifact: [`docs/editor-spec.md`](../../docs/editor-spec.md) (iteration 1); all 9 tickets resolved, fog empty.

## Destination

An implementation-ready spec for DefinEngine's editor: the UI toolkit locked, the editor/runtime architecture decided, and the MVP core (top dockspace + menu bar, viewport, scene hierarchy, inspector) specified down to build-ready detail. Implementing it is a separate, later effort — this map ends when the spec can be handed off.

## Notes

- **Domain**: DefinEngine, a C++17/OpenGL game engine (GLFW + GLEW, OpenGL 3.3 core, scene graph with `GameObject`/`Component`, render queue, glTF assets via cgltf, nlohmann/json vendored). The "editor" is a desktop authoring tool. "UI" here means the editor's UI only — in-game UI is ruled out (see Out of scope).
- **Skills**: every session should load `grilling` and `domain-modeling`; use `research` for knowledge outside the repo. `GLOSSARY.md` exists at the repo root (Editor, In-game UI, Viewport, Inspector, Editor camera, Hierarchy) — append resolved terms as they crystallise.
- **Tracker**: local markdown. Map at `.scratch/editor-ui-setup/map.md`, tickets at `.scratch/editor-ui-setup/issues/NN-<slug>.md`. `Type:` = ticket type, `Status:` = `open`/`claimed`/`resolved`, `Blocked by:` = blocking tickets.
- **Standing decisions fixed at charting — do not re-litigate**:
  - macOS is the primary development target; Windows and Linux must keep building via the existing CMake/CI.
  - MVP core panel set: top dockspace + menu bar, viewport, scene hierarchy, inspector. Console and asset browser are stretch (see Not yet specified).
  - Menu bar ships create-object, panel toggles, and Help/About only; save/open defer along with serialization (Out of scope), per ticket 02's research into peer menu minimums.
  - The inspector's MVP edits a narrow hand-picked set — object name + transform (position/rotation/scale) — via explicit, hand-rolled property rows. A general reflection/introspection system is out of scope.
  - UI toolkit: **locked — Dear ImGui (docking line)**, vendored into `engine/thirdparty/imgui/` pinned to the newest release tag (research saw v1.93.1) with a hand-written CMake target — decided in ticket 03; layout persistence rides on ImGui's built-in `imgui.ini`, so no separate decision is pending.
  - This is a **planning-only** map: it produces decisions and a spec, never code.

## Decisions so far

<!-- one line per closed ticket: [title](link): gist — details live in the ticket -->

- [UI toolkit research: Dear ImGui vs Nuklear vs Qt](issues/01-ui-toolkit-research.md): Dear ImGui docking branch is the only candidate meeting every constraint (MIT, first-party GLFW/GLEW/GL3.3 backends, built-in dockspace, active maintenance); Nuklear lacks docking entirely and its vendored copy ships only a GL2 backend; Qt fits widgets/docking but collides with GLFW and is LGPLv3 — full facts pushed to branch `research/ui-toolkit`, file `research/ui-toolkit-comparison.md`
- [Editor architecture research: peer editor/runtime splits and MVP conventions](issues/02-editor-architecture-research.md): Peers split two ways — C++ engines (Unreal/O3DE/Flax/Hazel) use a separate editor exe sharing a core lib for clean shipping, whole-stack engines (Godot/Unity) use one binary/mode for hot iteration; the conventional MVP is dockspace+viewport+hierarchy+inspector with FBO viewport, create/toggle/Help menus (save gated on serialization), F/RMB-WASD/Alt camera, and gizmos/undo/assets deferred.
- [Lock the editor UI toolkit](issues/03-lock-ui-toolkit.md): Dear ImGui (docking) locked — vendored into `engine/thirdparty/imgui/` at the newest release tag with a hand-written CMake target; Nuklear eliminated (no docking upstream, GL2-only vendored backend) and Qt eliminated (LGPLv3 vs MIT-style, GLFW main-loop collision). Unblocks viewport rendering and inspector property rows.
- [Editor topology: separate executable vs runtime mode](issues/04-editor-topology.md): Separate `Editor` executable chosen (Hazel/Unreal/O3DE pattern; `Engine` is already a static lib, so `editor/` becomes a third target linking `Engine` + vendored ImGui); sample game untouched as the clean-runtime proof; ImGui frame lifecycle owned entirely by the editor target, `Engine` keeps zero ImGui dependency apart from one minimal per-frame UI hook whose seam and frame order are specified by ticket 05.
- [Viewport rendering: how the scene reaches the dockable panel](issues/05-viewport-rendering.md): Render-to-texture chosen — the editor target owns the FBO (created at Init, color texture recreated when the viewport panel's displayed size changes, destroyed at shutdown); `Engine::Run` gains one optional scene-pass framebuffer bind (default `0` keeps the sample byte-identical) plus a defaulted virtual `Application::Render(dt)` called after the scene pass and before swap — frame order `poll → Update → bind → clear → scene Draw → app->Render [NewFrame → panels → ImGui::Render] → swap`. Transparent-dockspace rejected: the viewport wouldn't be a movable panel. Input-routing fog graduated to ticket 07.
- [Inspector property rows](issues/06-inspector-property-rows.md): Explicit hand-rolled rows in editor code (small `Draw*Row` helpers + one `DrawInspector(GameObject*)`; rotation displayed as Euler degrees with the quat as stored truth); write-through — setters fire on every change (no dirty system needed: world transforms already recompute by lazy parent-walk; no commit batching, because undo is out of scope). Boundary locked: engine gains **zero** inspector/registration machinery — extending means writing another explicit row, plus per-field engine setters only where missing (CameraComponent has none today); selection lives editor-side. Fact-check shook loose ticket 08 (hierarchy read API).
- [Input routing between editor UI and viewport](issues/07-input-routing.md): The **editor owns all input** — editor-installed GLFW wrapper callbacks chain ImGui but never forward to the engine's callbacks, so `InputManager` stays empty in the editor process: `PlayerControllerComponent` is inert automatically, no stuck-key pairing, no `WantCapture` asymmetry, and `Engine` gains zero input changes. Editor camera controls gated on viewport hover: RMB + mouse-look fly, WASD + vertical, wheel zoom, **F frames the selection**; Alt-orbit deferred (one camera-mode addition later, not needed by the MVP spec). Scene-pass camera via one optional `Engine` camera-override seam (default unset = scene main camera, sample byte-identical); the editor's free camera lives editor-side, never in the scene.
- [Hierarchy panel read API: Scene/GameObject accessors](issues/08-hierarchy-read-api.md): Engine gains exactly two zero-copy const-ref getters — `Scene::GetRoots()` and `GameObject::GetChildren()` (verified: `m_objects` is roots-only, since `SetParent` physically moves objects between roots and children, so roots+children walks the whole tree); the panel filters `!IsAlive()` while drawing. **Drag-to-reparent is in the MVP**: the engine side was already complete (ownership move + ancestor cycle-guard + `bool` result), so the editor cost is ImGui drag-drop wiring only — drop-on-root via `SetParent(obj, nullptr)`, refused moves no-op — **no new engine surface**.
- [Assemble the editor implementation spec](issues/09-assemble-spec.md): **Destination artifact written — [`docs/editor-spec.md`](../../docs/editor-spec.md).** All eight ticket Answers + map Notes consolidated into one build-ready spec: decisions table, three-target topology with vendoring rules, exact frame order, per-panel widget-level detail, the complete 6-item engine change inventory, editor-side file inventory, and a four-point verification plan. Deferred items recorded in spec §1. Map closes when the author iterates on the document.

## Not yet specified

<!-- none — map closed 2026-12-24 with no ungraduated fog; the two stretch patches moved to Out of scope below -->

## Out of scope

- **In-game UI (HUD/menus for games made with the engine)** — a different domain concept and a separate effort; ruled out at charting (user decision, Round 1).
- **Undo/redo** — a subsystem, not a setup step; would carry the map past its destination (user decision, Round 2).
- **Scene file save/load** — the engine has zero serialization today; it is its own effort (user decision, Round 2).
- **Asset hot-reload / asset browser registry** — depends on unfinished asset-management work; the asset browser stays only as stretch fog that must live without it (user decision, Round 2).
- **Console panel (with its logging-sink prerequisite)** — stretch at charting; never graduated, and the destination's MVP core specified without it — spec §1 records it as deferred. Returns only if the destination is redrawn.
- **Asset browser panel** — stretch at charting, dependency-blocked by the out-of-scope registry/hot-reload work above; the destination closed without it — spec §1 records it as deferred. Returns only if the destination is redrawn.
