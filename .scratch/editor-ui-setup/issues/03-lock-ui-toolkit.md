# Lock the editor UI toolkit

Type: grilling
Status: resolved
Blocked by: 01

## Question

Lock the editor's UI toolkit: Dear ImGui vs Nuklear vs Qt (or something the research surfaced), given the findings in ticket 01's Answer and the standing constraints in `.scratch/editor-ui-setup/map.md`. This decision unblocks viewport rendering (05) and the inspector property-row mechanism (06), both of which are toolkit-specific.

## Answer

**Locked: Dear ImGui, docking line.** Resolved by live grilling (user accepted all three recommendations).

- **Choice**: Dear ImGui (docking) over Nuklear and Qt. Nuklear is eliminated by two hard facts from ticket 01's research: no docking anywhere upstream (feature request #982 still open) and the vendored copy's only backend is GL2, unusable on this GL 3.3 core stack. Qt is eliminated by the license constraint (LGPLv3, not MIT-style) and its collision with the existing GLFW main loop (architectural rework + Qt in all three CI legs). ImGui meets every standing constraint: MIT, first-party GLFW + OpenGL3 backends coexisting with GLEW, dockspace/menu bar, built-in layout persistence, documented FBO→`ImGui::Image` viewport pattern, hand-rolled inspector rows as its native idiom. Accepted caveat: single-primary-author bus factor — mitigated because the source is vendored MIT code.
- **Entry into the repo**: vendor the full source into `engine/thirdparty/imgui/` with a hand-written CMake target (~10 lines; upstream ships no `CMakeLists.txt`), matching the house convention that every dependency is vendored source. No submodule, no FetchContent.
- **Version pin**: newest tagged release of the docking line at vendoring time — research saw **v1.93.1** (2026-11-26); if a newer tag exists when vendoring, take that and record the exact tag in the spec.
- **Consequences**: layout persistence uses ImGui's built-in `imgui.ini` (no separate decision — retired from the map's fog). Unblocks: `05-viewport-rendering`, `06-inspector-property-rows`.
- **Research pointer**: ticket 01 `## Answer`; branch `research/ui-toolkit`, file `research/ui-toolkit-comparison.md` on `https://github.com/Bookfan97/DefinEngine`.

## Comments

Vendoring record (2026-12-24, slice 2): pinned to tag **`v1.93.1-docking`** at `144727fad6ded3055d388dadc4072c9c25ee1891` (`IMGUI_VERSION "1.93.1"`) in `engine/thirdparty/imgui/` — upstream tags the docking line separately as `vX.Y.Z-docking`; the newest docking tag at vendoring was `v1.93.1-docking`. Recorded in spec §3.
