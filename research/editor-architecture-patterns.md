# Editor architecture patterns: how peer engines split editor and runtime, and what a first editor MVP ships

Research for wayfinder ticket `02-editor-architecture-research` (editor-ui-setup map). Scope: factual survey of peer-engine editor/runtime topologies and first-editor MVP conventions, with sources, to inform (not decide) two downstream decisions: editor topology and MVP scope confirmation. DefinEngine context: C++17/OpenGL 3.3 (GLFW + GLEW), `eng::Application` is a pure `Init/Update/Destroy` interface, `Scene`/`GameObject` carry transform + name + components, and there is **no FBO code, no reflection, and no serialization** today. Planned MVP core (already decided): top dockspace + menu bar, viewport, scene hierarchy, inspector; UI toolkit leans Dear ImGui.

## Structural patterns

### Godot — one binary; editor code compiled out of shipped templates

- Godot is a **monolithic single binary**: the same `godot` executable opens the editor, runs the project manager, and runs games (editor builds are `*.tools.*` binaries; see the Windows compilation doc describing building "editor and export template binaries"). Running a project from CLI is `godot --path <project>` — the game runs inside the same binary that is also the editor. ([command line tutorial](https://docs.godotengine.org/en/stable/tutorials/editor/command_line_tutorial.html), [compiling for Windows](https://docs.godotengine.org/en/stable/contributing/development/compiling/compiling_for_windows.html))
- Shipped games use **export templates**, which are always built with `tools=no`, disabling editor functionality; templates use `target=release` / `target=release_debug`. So the split is a **compile-time flag inside one codebase**, not a separate editor program. ([Exporting projects](https://docs.godotengine.org/en/stable/tutorials/export/exporting_projects.html))
- **Trade-off (as evidenced):** zero build-graph duplication and instant hot iteration (editor and runtime are the same code path — what you edit is what runs), at the cost of carrying editor code behind flags throughout the engine, and requiring a second distribution artifact (templates) per platform/version.

### Bevy — library today; official direction is an editor as its own binary app made from Bevy itself

- Bevy ships **no first-party editor**; it is consumed as a crate. The official prototypes state the agreed direction plainly: "the Bevy editor is a **binary application made using `bevy` and `bevy_ui`**", eventually living in the main Bevy repo (currently developed out-of-tree in `bevyengine/bevy_editor_prototypes`, tracking `main`). ([Designing the Bevy Editor — Architecture](https://bevyengine.github.io/bevy_editor_prototypes/architecture.html), [prototypes repo](https://github.com/bevyengine/bevy_editor_prototypes/))
- Same page lists the architecture **open questions**: how to distribute the editor (does the user need a Rust toolchain?), **how the editor communicates with the Bevy game** (in-process vs separate process is unresolved), and **how undo/redo should be handled**. Community discussion additionally argues a separate process suits prebuilt-binary distribution and improves crash resilience. ([Bevy Editor Requirements Collection, bevy discussion #7100](https://github.com/bevyengine/bevy/discussions/7100))
- The prototypes' README draws a hard line: "the editor itself has **no knowledge of your live game**" — editing operates on scene/ECS data, not on a running game, with live editing deferred to future BSN/hot-patching work. ([prototypes repo](https://github.com/bevyengine/bevy_editor_prototypes/))
- **Ecosystem stopgaps** are in-process: [`bevy-inspector-egui`](https://crates.io/crates/bevy-inspector-egui) renders generic inspectors **from `bevy_reflect` data** (reflection is what makes a generic inspector possible), and [`bevy_editor_pls`](https://github.com/jakobhellermann/bevy_editor_pls) is an in-app editor/inspector overlay. ([inspector repo](https://github.com/jakobhellermann/bevy-inspector-egui))
- **Trade-off (as stated):** because Bevy is a library, "editor as a separate binary linking the same engine crate" is the only first-party shape on the table; the open questions (IPC vs in-process, distribution) are exactly the costs that pattern incurs.

### Unity — one editor application that embeds the runtime; Play Mode runs in-process

- The Unity Editor is a single application in which **Play Mode runs the project directly inside the Editor** ("switching from Edit mode to Play mode is one of Unity's core features… run your project directly inside the Editor"). Player/runtime code executes in the editor's process. ([Configurable enter Play mode](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/code-reload-serialization/code-reload/code-reloading-editor/configurable-enter-play-mode))
- Entering Play Mode traditionally triggers a **domain reload** (and scene reload) to reset state; Unity later made both disableable explicitly **to trade simulation accuracy for iteration speed** — an official acknowledgment that in-process play has a reload cost. ([Domain reloading](https://docs.unity.com/en-us/engine/6000.3/manual/programming-environment/code-reload-serialization/code-reloading/domain-reloading))
- **Trade-off (as evidenced):** unbeatable hot iteration (one click to play, editor UI inspecting live objects) in exchange for heavy reload machinery, editor carrying the runtime, and play-state leakage risks between runs.

### O3DE — separate `Editor` and `GameLauncher` executables sharing Gem modules

- O3DE is a multi-project CMake build with **distinct build targets**: e.g. `cmake --build … --target MyProject.GameLauncher Editor`, and the docs note "**the GameLauncher doesn't depend on the Editor target**" — each is its own executable. ([Building O3DE (Windows)](https://docs.o3de.org/docs/welcome-guide/setup/setup-from-github/building-windows/))
- Code is shared through **Gems**: in the default permutation "all gem modules are built as MODULE library targets which are dynamically loaded by the O3DE Gem System"; with `LY_MONOLITHIC_GAME=1` gems build as STATIC libraries linking directly into the GameLauncher/ServerLauncher. Gems can contain an **editor-only module** built as `<Gem Name>.Editor`, so editor code never enters the runtime launcher. ([Code Gem Specifications](https://docs.o3de.org/docs/user-guide/programming/gems/code-gems))
- O3DE also formalizes the **editor/runtime data boundary**: editor components implement `BuildGameEntity` to transform editor-only data into game-ready entities. ([Code Gem Specifications](https://docs.o3de.org/docs/user-guide/programming/gems/code-gems))
- **Trade-off (as evidenced):** the cleanest "ship a runtime with zero editor baggage" story and per-target builds, paid for with a complex build graph (permutations, editor-side gem modules) — a scale of machinery aimed at AAA teams.

### Flax Engine — separate editor executable built from the engine source, editor logic layered in C#

- Flax ships a **separate `FlaxEditor` executable** (e.g. `Binaries/Editor/Linux/Development/FlaxEditor`) built from the same engine source, alongside game builds. ([Getting started on Linux](https://docs.flaxengine.com/manual/get-started/linux.html))
- The editor is implemented **on top of the engine** with editor-specific code kept out of the runtime; Flax deliberately **moved editor logic to C#** (scripts layer) while the engine core stays C++. ([Flax Facts #2 — Moving Editor to C#](https://flaxengine.com/blog/flax-facts-2), [Extending the Flax Editor](https://docs.flaxengine.com/manual/editor/advanced/extending-editor.html))
- Dear ImGui is available to Flax games/editor as a plugin (debug GUI), but Flax's editor UI is its own framework. ([FlaxEngine/ImGui](https://github.com/FlaxEngine/ImGui))
- **Trade-off (as evidenced):** separate executable keeps shipped games lean and lets editor iterate in its own language layer, at the cost of maintaining a bespoke editor UI framework.

### Unreal (extra data point) — separate editor and game targets sharing engine modules

- Unreal builds a separate **UnrealEditor** target vs game targets; code is organized as modules where "**Editor**" modules are "only compiled for editor builds… without bloating runtime (shipping) builds", and "**Developer**" modules are "used by both the editor and engine". ([Unreal Engine Modules documentation](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-modules))
- Shipping configuration "strips out console commands, stats, and profiling tools." ([Installed Build documentation](https://dev.epicgames.com/documentation/unreal-engine/create-an-installed-build-of-unreal-engine))
- **Trade-off:** same shape as O3DE — maximum shipping cleanliness and parallel editor/runtime targets, with a large module-taxonomy build system to maintain.

### A quick comparison

| Engine | Pattern | Sharing mechanism | Main trade-off |
|---|---|---|---|
| Godot | Single binary is editor + runtime; shipped templates are flag-stripped builds | Same codebase, `tools=no` compile flag | Simplest hot iteration; editor code threaded through engine, second artifact to distribute |
| Bevy | Library today; official plan = editor as its own binary app built with `bevy` | Same crate(s) linked into editor binary | Clean separation; open questions on editor↔game communication and distribution |
| Unity | One editor app embedding the runtime; Play Mode in-process | Runtime compiled into editor domain; domain reload on play | One-click play and live inspection; heavy reload machinery |
| O3DE | Separate `Editor` / `GameLauncher` executables | Gem MODULE libraries (+ optional `.Editor` gem modules) | Lean runtime and clear editor/runtime data boundary; complex build graph |
| Flax | Separate `FlaxEditor` executable from engine source | Shared engine core; editor logic in C# layer | Lean shipped games; bespoke editor UI framework to maintain |
| Unreal | Separate editor / game / shipping targets | Engine modules split into Runtime/Developer/Editor | Shipping builds free of editor weight; large module build taxonomy |
| Hazel (open-source C++) | Separate editor exe (`Hazelnut`) + runtime exe (`Sandbox`) | Core engine as a **static library** linked by both | Simplest C++ shape with clean shipping; editor and runtime link separately |

## MVP conventions

### Panel set — the core trio is right; asset browser is the conventional fourth, console is optional

- Unity's manual calls out "the **essential windows** in the Unity Editor, including the **Scene view, Hierarchy, Inspector, and Project window**" — viewport + hierarchy + inspector, plus the asset/project browser as the fourth. ([Unity Editor windows and views reference](https://docs.unity.com/en-us/engine/7000.0/manual/unity-editor/editor-windows-views-reference))
- The canonical open-source ImGui precedent, TheCherno's **Hazel**, ships with a dockspace whose default layout is **viewport + Scene Hierarchy + Inspector + Content Browser + Toolbar** (plus settings/stats panels) on ImGui's docking branch. ([Hazelnut EditorLayer.cpp](https://github.com/TheCherno/Hazel/blob/1feb7057/Hazelnut/src/EditorLayer.cpp#L19-L25), [Hazel repo](https://github.com/TheCherno/Hazel))
- **Reading:** dockspace + menu bar / viewport / hierarchy / inspector is the correct *core* three; the asset browser is the conventional *fourth* panel but is exactly what DefinEngine defers (no asset registry yet — same dependency that makes it a stretch). A console panel is common but not load-bearing for credibility; Unity's "essential" list doesn't include one.

### Minimum menu-bar actions

- Unity's main menu is `File, Edit, Assets, GameObject, Component, Window, Help`; the **File** menu is what "open and save scenes" lives in, GameObject/Component menus create content, Window toggles panels, Help has About/docs. ([Unity Manual — Main menu](https://docs.unity3d.com/Manual/MainMenus.html))
- **Reading for a no-serialization engine:** the conventionally *shippable-at-MVP* menu items are the non-serialization ones — create object(s), toggle panels (Window/View), and Help/About. New/Open/Save scene are the standard File items but are **gated on serialization existing** (Hazel ships New/Open/Save because it has a `SceneSerializer` from early on — [SceneSerializer.cpp](https://github.com/TheCherno/Hazel/blob/1feb7057/Hazel/src/Hazel/Scene/SceneSerializer.cpp#L170-L602)); DefinEngine has none, so those items are conventionally deferred, not missing.

### Viewport and editor-camera conventions

- **Render-to-FBO then show in an ImGui Image is the standard ImGui-editor pattern:** Hazel's editor workflow renders the scene "to an editor framebuffer", and "the rendered framebuffer is then displayed in the viewport panel during ImGui rendering" ([EditorLayer.cpp](https://github.com/TheCherno/Hazel/blob/1feb7057/Hazelnut/src/EditorLayer.cpp#L262-L343)). DefinEngine has no FBO code yet — this is new required work for any viewport MVP.
- **The editor camera is not a scene camera.** Unity's Scene view is a dedicated editing camera with its own navigation, separate from game cameras; Bevy's design says "the editor itself has no knowledge of your live game" ([prototypes repo](https://github.com/bevyengine/bevy_editor_prototypes/)).
- **Navigation conventions (Unity, the most-copied set):** **F** = frame/focus the selection; **right-mouse + WASD** = flythrough; **Alt + drag** = orbit; **zoom** = mouse wheel or Alt + right-drag. ([Scene view navigation](https://docs.unity3d.com/Manual/SceneViewNavigation.html))
- Godot deliberately offers Blender/Maya/Modo **navigation schemes** as an editor setting (defaults are Blender-like), i.e. matching an existing tool's camera feel is a recognized, configurable convention rather than a fixed standard. ([EditorSettings — 3D navigation scheme](https://docs.godotengine.org/en/stable/classes/class_int.html#class-editorsettings-property-editors-3d-navigation-navigation_scheme))

### Gizmos vs. deferred work

- **Transform gizmos are conventionally the step after the panel MVP, not part of it.** In the ImGui world they arrive via the separate [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) integration ("visual gizmos for translation, rotation, and scaling") — a distinct add-on layer on top of an already-working viewport/hierarchy/inspector (as in Hazel's editor). Selecting in the viewport + editing numbers in the inspector works before any gizmo exists.
- **Conventionally deferred from a first editor:** undo/redo (listed by Bevy itself as an unsolved "pressing" architecture question — [architecture page](https://bevyengine.github.io/bevy_editor_prototypes/architecture.html)); scene save/load (needs serialization); hot reload / live game editing (Bevy defers to future BSN/hot-patching); multi-viewport and layout persistence (ImGui docking features used later, [imgui docking branch](https://github.com/ocornut/imgui/tree/docking)); asset browser without an asset system; transform gizmos (ImGuizmo step 2).

## What this suggests for DefinEngine

Implications only — the topology choice (ticket 04) and final MVP scope are deliberately **not** decided here.

1. **Two shapes dominate, split by language ecosystem:** C++ engines with something to ship overwhelmingly choose **a separate editor executable linking a shared core** (Unreal, O3DE, Flax, Hazel) because it makes "clean runtime" trivial; engines that own their whole stack and optimize for iteration choose **one binary with the editor behind a flag or mode** (Godot, Unity). Bevy — a library — is forced into the first shape too. DefinEngine (C++ engine, runtime meant to ship clean) sits squarely where the separate-executable pattern is the norm, but the survey shows the single-binary pattern is also real and trades distribution cleanliness for iteration speed.
2. **The ImGui toolkit question and the topology question are loosely coupled:** every ImGui-based editor (Hazel above all) uses dockspace + FBO-viewport + hierarchy + inspector regardless of whether the editor exe is separate; the viewport pattern (render scene to FBO, display via `ImGui::Image`) is invariant. Since DefinEngine has **no FBO code**, "viewport" is secretly the first renderer task in any topology — that cost is paid either way.
3. **No reflection ⇒ the hand-rolled inspector is confirmed as the only cheap option:** both Bevy's generic inspectors and Unity's Inspector exist *because* reflection exists (`bevy_reflect`, serialized script data). Absent reflection, a generic inspector isn't reachable, which matches the standing decision: hand-rolled rows for name + transform only.
4. **No serialization ⇒ File-menu scope is bounded by convention, not ambition:** peers treat New/Open/Save-scene as the standard File items but they exist only where serialization exists (Hazel). DefinEngine's MVP menu can conventionally ship create-object, panel toggles, and Help/About, with save/load arriving with serialization later — that reads as normal, not incomplete.
5. **MVP core trio matches peer conventions** (viewport + hierarchy + inspector ≈ Unity's "essential windows" minus the asset browser, ≈ Hazel's default layout minus content browser); deferring console and asset browser is consistent with peers' load-bearing set. The asset browser is the conventional fourth but is dependency-blocked here, same as peers would be without an asset system.
6. **Editor camera should be a scene-independent camera** with the conventional control set (F frame, RMB+WASD fly, Alt+orbit, wheel zoom); gizmos (ImGuizmo-style) are conventionally a post-MVP step and can be deferred without losing credibility.
7. **`eng::Application`'s `Init/Update/Destroy` shape is topology-neutral** — both a standalone editor exe and an editor mode inside one binary can be expressed as "an application that owns a loop and a scene"; no interface change is implied by either pattern at this level of survey.
8. **Undo/redo, hot reload, layout persistence, multi-viewport** are all things the surveyed engines themselves defer or mark open — DefinEngine excluding them from MVP matches convention exactly.

## Sources

- Godot — Exporting projects (export templates built with `tools=no`): https://docs.godotengine.org/en/stable/tutorials/export/exporting_projects.html
- Godot — Command line tutorial (`godot --path` runs the project): https://docs.godotengine.org/en/stable/tutorials/editor/command_line_tutorial.html
- Godot — Compiling for Windows (editor vs export-template binaries): https://docs.godotengine.org/en/stable/contributing/development/compiling/compiling_for_windows.html
- Godot — EditorSettings 3D navigation scheme (Blender/Maya/Modo): https://docs.godotengine.org/en/stable/classes/class_int.html#class-editorsettings-property-editors-3d-navigation-navigation_scheme
- Bevy — Designing the Bevy Editor, Architecture: https://bevyengine.github.io/bevy_editor_prototypes/architecture.html
- Bevy — bevy_editor_prototypes repo ("no knowledge of your live game"): https://github.com/bevyengine/bevy_editor_prototypes/
- Bevy — Editor Requirements Collection (discussion #7100): https://github.com/bevyengine/bevy/discussions/7100
- Bevy ecosystem — bevy-inspector-egui (reflection-driven inspectors): https://crates.io/crates/bevy-inspector-egui · https://github.com/jakobhellermann/bevy-inspector-egui
- Bevy ecosystem — bevy_editor_pls: https://github.com/jakobhellermann/bevy_editor_pls
- Unity — Windows and views reference (essential windows): https://docs.unity.com/en-us/engine/7000.0/manual/unity-editor/editor-windows-views-reference
- Unity — Scene view navigation (F / flythrough / orbit / zoom): https://docs.unity3d.com/Manual/SceneViewNavigation.html
- Unity — Main menu: https://docs.unity3d.com/Manual/MainMenus.html
- Unity — Configurable enter Play mode (Play Mode runs in-editor): https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/code-reload-serialization/code-reload/code-reloading-editor/configurable-enter-play-mode
- Unity — Domain reloading (disable for iteration speed): https://docs.unity.com/en-us/engine/6000.3/manual/programming-environment/code-reload-serialization/code-reloading/domain-reloading
- O3DE — Building (Editor vs GameLauncher targets): https://docs.o3de.org/docs/welcome-guide/setup/setup-from-github/building-windows/
- O3DE — Code Gem Specifications (Gem modules, `.Editor` modules, `BuildGameEntity`): https://docs.o3de.org/docs/user-guide/programming/gems/code-gems
- Flax — Getting started on Linux (FlaxEditor executable): https://docs.flaxengine.com/manual/get-started/linux.html
- Flax — Flax Facts #2, Moving Editor to C#: https://flaxengine.com/blog/flax-facts-2
- Flax — Extending the Flax Editor: https://docs.flaxengine.com/manual/editor/advanced/extending-editor.html
- Flax — ImGui plugin: https://github.com/FlaxEngine/ImGui
- Unreal — Unreal Engine Modules (Editor/Developer modules): https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-modules
- Unreal — Installed Build / configurations: https://dev.epicgames.com/documentation/unreal-engine/create-an-installed-build-of-unreal-engine
- Hazel — premake5.lua (static lib + editor/runtime executables, ImGui docking): https://github.com/TheCherno/Hazel/blob/1feb7057/Hazel/premake5.lua#L1-L118
- Hazel — EditorLayer.cpp (default panels, editor framebuffer → viewport): https://github.com/TheCherno/Hazel/blob/1feb7057/Hazelnut/src/EditorLayer.cpp
- Hazel — SceneSerializer.cpp (save/load existing alongside File menu): https://github.com/TheCherno/Hazel/blob/1feb7057/Hazel/src/Hazel/Scene/SceneSerializer.cpp#L170-L602
- ImGuizmo (transform gizmos as an add-on): https://github.com/CedricGuillemet/ImGuizmo
- Dear ImGui docking branch (dockspace, multi-viewport, layout persistence features): https://github.com/ocornut/imgui/tree/docking

*Compiled from the sources above via web search + first-party page retrieval; claims not traceable to a listed source were dropped rather than asserted.*
