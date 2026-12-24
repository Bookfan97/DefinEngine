# Editor architecture research: peer editor/runtime splits and MVP conventions

Type: research
Status: resolved
Blocked by: —

## Question

How do peer game engines structure the split between editor and runtime, and what does a minimal credible editor MVP include? Surface facts to inform two downstream decisions: editor topology (ticket 04) and MVP scope confirmation.

- **Structural patterns**: separate editor executable linking a shared core library vs. an editor mode/flag inside the single runtime binary vs. monolithic editor that embeds the runtime. Cover how Godot, Bevy (and its editor ecosystem), Unity, O3DE/Flax or similar actually do it, and the stated trade-offs (build graph, hot iteration, shipping a clean runtime).
- **MVP conventions**: which panels a first credible editor ships (dockspace/menu bar, viewport, hierarchy, inspector — is that the right core three?), what menu-bar actions are expected at minimum, and viewport interaction conventions (editor camera control, gizmo expectations vs. deliberately deferred).

Map context and standing decisions live in `.scratch/editor-ui-setup/map.md` (read it first). The existing engine surface: `eng::Application` is a pure `Init/Update/Destroy` interface, `Scene`/`GameObject` carry transform + name + components, there is no FBO code, no reflection, no serialization.

## Comments

## Answer

Researched against primary sources (official docs, engine repos, first-party design pages); full findings with URLs: branch `research/editor-architecture`, remote `https://github.com/Bookfan97/DefinEngine`, file `research/editor-architecture-patterns.md` — **push succeeded** (remote ref `7846807`).

**Structural patterns (peer editor/runtime splits):**
- **Godot** — one monolithic binary is editor + runtime; shipped games are export templates built from the same source with `tools=no` (editor code compiled out). Split = compile-time flag, not separate program. Best-in-class hot iteration; cost = editor code threaded behind flags + per-platform template distribution.
- **Bevy** — library with no first-party editor; official prototypes agree the editor will be "a binary application made using `bevy` and `bevy_ui`" living in-repo, with open questions on editor↔game communication (in-proc vs separate process), distribution, and undo/redo still unresolved. Ecosystem stopgaps (`bevy-inspector-egui`, `bevy_editor_pls`) are in-process and reflection-powered (`bevy_reflect` is what makes generic inspectors possible).
- **Unity** — one editor application embedding the runtime; Play Mode runs the project in-process, with optional domain/scene reload explicitly traded for iteration speed. Max iteration, heavy reload machinery.
- **O3DE** — separate `Editor` and `GameLauncher` executables sharing Gem MODULE libraries; editor-only `<Gem>.Editor` modules + `BuildGameEntity` formalize the editor/runtime data boundary. Cleanest shipping story, complex build graph.
- **Flax** — separate `FlaxEditor` executable built from engine source, editor logic layered in C#; bespoke editor UI framework. **Unreal (extra)** — separate editor/game/shipping targets sharing engine modules, with Editor-only modules excluded from shipping builds.
- **Hazel (open-source C++, closest analog)** — engine core as a static library; `Hazelnut` editor exe + `Sandbox` runtime exe, both linking the core — the simplest C++ expression of the shared-core pattern.

**Dominant trade-off axis:** C++ engines with something to ship pick *separate editor exe + shared core* (Unreal/O3DE/Flax/Hazel) for runtime cleanliness; whole-stack owners pick *one binary with an editor flag/mode* (Godot/Unity) for iteration speed. Bevy's forced choice shows the pattern follows from "are you a library".

**MVP conventions:**
- **Panels:** the core trio (dockspace+menu bar, viewport, hierarchy, inspector) matches Unity's "essential windows" (Scene/Hierarchy/Inspector, +Project) and Hazel's default ImGui docking layout; asset browser is the conventional fourth but is dependency-blocked here (no asset system), console is common but not load-bearing.
- **Menu bar minimum:** Unity's File/Edit/create/Window/Help shape; the shippable-at-MVP subset without serialization is create-object, panel toggles, Help/About — New/Open/Save-scene exist only where serialization exists (Hazel ships them because it has SceneSerializer).
- **Viewport/camera:** render scene to FBO → display via `ImGui::Image` is the invariant ImGui pattern (Hazel: editor framebuffer shown in viewport panel) — DefinEngine has no FBO code, so the viewport is secretly the first renderer task in any topology. Editor camera is scene-independent; conventional controls = F frame, RMB+WASD fly, Alt+orbit, wheel zoom (Unity), with Godot treating camera scheme as configurable.
- **Conventionally deferred:** gizmos (ImGuizmo-style add-on is step 2 after working panels), undo/redo (Bevy lists it as unsolved), scene save/load (serialization-gated), hot reload, multi-viewport, layout persistence, asset browser without an asset system.

**Implications (not the decision — ticket 04 decides topology):** both surveyed shapes fit `eng::Application`'s topology-neutral `Init/Update/Destroy`; absence of reflection confirms the hand-rolled narrow inspector as the only cheap option; absence of serialization bounds the File menu to the conventional non-save items; the MVP core three is exactly peer-conventional, and every deferral on the map matches what peers defer.
