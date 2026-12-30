# Editor topology: separate executable vs runtime mode

Type: grilling
Status: resolved
Blocked by: 02

## Question

Decide how the editor sits in the build and process topology: a **separate editor executable** linking the engine as a library (the charting lean: an `editor/` target implementing `eng::Application`) vs. an **editor mode** inside the single runtime binary vs. a **shared-core-lib** split (clean runtime + editor shell). Decide with ticket 02's research in hand; the answer fixes the repo layout and CMake changes the spec must describe. The answer must also state where the ImGui frame lifecycle (context init, `NewFrame`, `Render`, backend shutdown) hooks in — that ownership follows from the topology choice.

## Answer

**Chosen: separate editor executable (option a)** — resolved by live grilling; user accepted both recommendations.

- **Repo/build shape**: three targets — `Engine` (existing static lib, role unchanged), `GameDevelopmentProject` (sample exe at `source/`, **untouched** — it stays as the proof that the runtime builds and runs clean without the editor), `Editor` (new top-level `editor/` directory: its own `main()` plus `EditorApplication : eng::Application` mirroring how `Game` works, linking `Engine` and the vendored `engine/thirdparty/imgui/` CMake target). Purely additive. Option (c), a shared-core restructure, collapses into this — the build is already core-plus-shells (research: Hazel the closest analog; Unreal/O3DE/Flax concur).
- **ImGui frame lifecycle ownership**: owned **entirely by the `Editor` target** — context + backend init in `EditorApplication::Init`, `NewFrame` → panels → `Render` per frame, shutdown in `Destroy`. `Engine` gains **zero** ImGui dependency, keeping the shipped runtime path clean — the point of choosing (a).
- **Engine consequence (delegated to ticket 05)**: `eng::Application` exposes only `Init/Update/Destroy` today, so the engine's frame loop needs one minimal per-frame UI hook (a `Render`/UI callback alongside `Update`) for the editor's sequencing. The exact seam and frame order (FBO pass → NewFrame → panels → ImGui Render → swap) is specified by **05-viewport-rendering**, which owns the integration mechanics.
- **Why not (b)**: a single-binary editor mode ships ImGui and every editor module inside the code the game links; research ties that pattern to GC whole-stack engines (Godot/Unity), not C++ engines shipping clean binaries.

## Comments
