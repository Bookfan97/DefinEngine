# UI toolkit comparison: Dear ImGui vs Nuklear vs Qt

Research artifact for wayfinder ticket `.scratch/editor-ui-setup/issues/01-ui-toolkit-research.md` (map: `.scratch/editor-ui-setup/map.md`). Facts and sources only — the decision is made by a later grilling ticket.

Research date: 2026-12-23. All "current" facts verified against live primary sources (GitHub API, official sites) on that date.

## Context: the stack and the MVP this must fit

From the repo (verified in-tree):

- Engine: C++17 (`set(CMAKE_CXX_STANDARD 17)` in root and `engine/CMakeLists.txt`), CMake build, OpenGL 3.3 core, GLEW vendored at `engine/thirdparty/glew` with `GLEW_NO_GLU` defined, GLFW **3.4.0** vendored at `engine/thirdparty/glfw-3.4`.
- Nuklear **is already vendored and git-tracked** at `engine/thirdparty/glfw-3.4/deps/nuklear.h` — 25,778 lines. Important nuance: this is *GLFW's demo copy*, and GLFW's `deps/` ships only `nuklear.h` + `nuklear_glfw_gl2.h` (an OpenGL **2** fixed-pipeline renderer). It is not a pinned release of upstream Nuklear, and the companion backend does not target a GL 3.3 core profile. GLFW's copy of `deps/nuklear.h` was last touched upstream 2025-07-05, for GLFW's own example.
- No ImGui or Qt code exists anywhere in the repo today (verified by file search).
- Standing decisions (map Notes): macOS primary, Windows/Linux must keep building; MVP = top dockspace + menu bar, viewport, scene hierarchy, inspector; inspector edits name + transform via **hand-rolled property rows** (no reflection); "MIT-style license is acceptable"; toolkit question leans Dear ImGui.

## Dear ImGui (docking branch)

**License — MIT.** `LICENSE.txt` in `ocornut/imgui`: "The MIT License (MIT), Copyright (c) 2014-2026 Omar Cornut". SPDX via GitHub API: `MIT`. Satisfies the map's MIT-style constraint with no obligations beyond retaining the notice.

**Integration with GLFW 3.4 + GLEW + GL 3.3 core + C++17/CMake — low.**

- First-party official backends ship in-tree: `backends/imgui_impl_glfw.{h,cpp}` and `backends/imgui_impl_opengl3.{h,cpp}` (verified via GitHub contents API). The GLFW backend attaches to an existing `GLFWwindow*` and forwards input callbacks; the OpenGL3 backend takes an GLSL version string, `"#version 330"` for a 3.3 core context.
- The OpenGL3 backend ships its **own embedded GL loader** (`backends/imgui_impl_opengl3_loader.h`, present in `master` as of 2026-12-23) — it does not depend on, and does not conflict with, the app's GLEW. Backend changelog entries (2024-2025) show the embedded loader is actively maintained.
- CMake: the official repo has **no `CMakeLists.txt`** at its root (verified via GitHub contents API: `imgui.cpp, imgui_draw.cpp, imgui_tables.cpp, imgui_widgets.cpp, imgui_demo.cpp, backends/, ...`). Integration is a hand-written ~10-line CMake block compiling those five files plus the two backend `.cpp`s into a static lib — the standard pattern, documented by the official wiki's Getting Started guide ("Pull the repository into a sub-module … or simply download/copy the repository in yours and commit it").
- The official wiki Getting Started page states: "`master` or `docking`, the latter adds support for Docking and Multi-Viewports. **Both branches are maintained**, you can easily switch anytime."

**Dockable layout — first-class, the reason the docking branch exists.**

- The docking branch provides a **dockspace** (host window), drag-and-drop tabbed docking, split panes, a built-in menu-bar region, and multi-viewports. The wiki Home page describes the `docking` branch as "**fully maintained**: include Docking + Multi-Viewports features."
- Dock layout persistence is built-in: the docking branch serializes the layout to `imgui.ini` automatically; a `DockBuilder` API exists for programmatic initial layouts.
- The docking branch is actively developed — branch tip committed **2026-12-23** (same day as this research), and it is regularly merged from `master`.

**Maintenance state / longevity.**

- Latest release **v1.93.1 (2026-11-26)**; commits daily (`master` tip 2026-12-23); **77.6k GitHub stars**; 1,194 open issues (high traffic, but the FAQ notes regressions "tend to be fixed fast when reported").
- Bus factor: effectively a single primary author (Omar Cornut), ten years running with no sign of stall. It is the de-facto standard immediate-mode toolkit for tooling and engine editors (see the official "Software using Dear ImGui" wiki page); ecosystem breadth (examples, forks, answers) is the largest of the three.

**MVP fit (viewport / hierarchy / inspector).**

- **Viewport**: the documented pattern is render the scene into an FBO, then `ImGui::Image((ImTextureID)tex, size)` inside a window (official wiki "Image Loading and Displaying Examples" — `ImTextureID` is a user `void*`; on GL the UVs are typically flipped `(0,1)→(1,0)`). Window size comes from `ImGui::GetContentRegionAvail()`.
- **Scene hierarchy**: built-in `TreeNode`/`Selectable` (+ drag-drop sources) map directly.
- **Inspector**: hand-rolled property rows are the ImGui bread-and-butter — `InputText` for name, `DragFloat3`/`InputFloat3` for transform, laid out with two-column `BeginTable` or cursor tricks. No reflection system needed (consistent with the standing decision).
- **Menu bar**: `BeginMenuBar()` inside the dockspace host — exactly the MVP's "top dockspace + menu bar".
- **Input routing** (an open map question): the backend exposes `io.WantCaptureMouse` / `io.WantCaptureKeyboard`, the standard signal for deciding whether the viewport or the UI consumes input.

## Nuklear

**License — public domain (README wording), effectively MIT-or-more permissive.** The upstream README describes it as "a single-header ANSI C immediate mode cross-platform GUI library … licensed under public domain" (GitHub license metadata is `NOASSERTION`, but the project's stated terms are public domain; it embeds public-domain `stb_*` libraries). No license friction either way.

**Integration — partially pre-vendored, but the vendored copy is the wrong backend.**

- Already in-tree at `engine/thirdparty/glfw-3.4/deps/nuklear.h` (git-tracked, as the ticket notes), so the header itself costs zero acquisition effort.
- However: GLFW's bundled companion renderer is `nuklear_glfw_gl2.h` — an **OpenGL 2** implementation, which does not run on the engine's GL 3.3 *core* profile. A GL3 renderer exists only in upstream Nuklear's own `demo/` directory (`nuklear_glfw_gl3.h`-style code), which is **not** vendored here; it would need to be pulled in or hand-written (immediate-mode vertex/uniform translation for core profile — moderate, known-shape work).
- The vendored header is GLFW's snapshot, updated only as GLFW's example needs it (last touched upstream 2025-07-05), not a pinned Nuklear release — drifting from upstream Nuklear (current release **v4.13.4, 2026-10-31**) is possible.
- C/C++ integration is otherwise simple: one header, define implementation in one TU, no CMake tooling beyond adding files. C++17-safe (it's ANSI C).

**Dockable layout — absent. This is the material gap.**

- Nuklear has movable/floating windows and fixed layout regions, but **no docking / dockspace / tabbed-panel system**. Upstream issue **#982 "Suggestions for new docking features" (open, filed 2026-08-10)** explicitly asks for "a window docking feature like ImGui's docking branch … would be a huge help" — i.e. the feature does not exist and is only being requested.
- Building the MVP's dockspace (drag panels, split, tab, re-dock) on Nuklear would be hand-rolled from scratch — a substantial project on its own, and the map notes layout persistence is toolkit-dependent: Nuklear's ini persistence covers floating window positions only, nothing dock-related.

**Maintenance state / longevity.**

- Active but smaller-scale: latest release **v4.13.4 (2026-10-31)**, commits as recent as 2026-12-13, **11.6k stars**, 329 open issues. Maintained by a small contributor team; healthy, not abandoned.
- Community is real but far thinner than ImGui's for engine-editor use cases; fewer worked editor examples to crib from.

**MVP fit.**

- Hierarchy (`nk_tree`), menu-ish headers, and hand-rolled property rows are all doable; the widget set is adequate but leaner (no built-in rich table/list conveniences like ImGui's).
- Viewport embedding works the same way (FBO texture → `nk_image`), but **the dockable-panel requirement is unmet**, so the standing MVP shape can't be assembled from what Nuklear provides.

## Qt

**License — LGPLv3 (open-source builds) or commercial; not MIT-style.**

- Official Qt 6 licensing page (doc.qt.io/qt-6/licensing.html, header "Qt 6.12"): "Qt licensed under commercial licenses is appropriate for … proprietary/commercial software where you do not want to share any source … Qt licensed under the GNU LGPL version 3 is appropriate … provided you can comply with the terms and conditions of the GNU LGPL version 3."
- Some open-source-only modules are **GPLv3-only** (official list includes Qt Quick 3D, Qt GRPC, Qt MQTT, Qt Wayland Compositor, etc. — Widgets/OpenGLWidgets are LGPL, not in the GPL list).
- LGPLv3 implications for a *shipped* editor: dynamic linking is the compliant path — ship Qt as shared libraries the user can replace (relink), include Qt license texts and notices; **static** linking triggers the obligation to provide Qt's object files/source so users can relink. Workable, but it is a compliance burden and outside the map's stated MIT-style lean.

**Integration with GLFW 3.4 + GLEW + GL 3.3 + C++17/CMake — high, the dominant cost.**

- Qt is retained-mode with its own `QApplication` event loop, own windowing, and own GL context management — it wants to own the main loop that GLFW already owns. There is no drop-in coexistence; the realistic options are all architectural:
  1. Replace GLFW entirely in the editor with Qt windowing/input (largest change; engine input code reworked),
  2. Embed the native GLFW window inside a Qt widget (`QWindow::fromWinId`) — known-fragile across platforms, especially macOS,
  3. Keep GLFW and render the engine into a `QOpenGLWidget` with a shared GL context — workable but context-sharing/porting effort on all three OSes.
- CMake support itself is excellent (`find_package(Qt6 …)`, `CMAKE_AUTOMOC`), but CI on macOS/Windows/Linux must gain a Qt installation (a large new system dependency for all three build legs), plus deployment tooling (`windeployqt`, `macdeployqt`, Linux packaging) at ship time.

**Dockable layout — mature and built-in.**

- `QMainWindow` + `QDockWidget` is a decades-old, battle-tested docking system: dock, split, tabify, floating — with `saveState()`/`restoreState()` providing layout persistence out of the box. Strongest of the three on raw widget maturity.

**Maintenance state / longevity.**

- Backed by The Qt Company with paid full-time staff; regular releases (current docs are Qt 6.12; 6.8 is an LTS line); the KDE Free Qt Foundation guarantees LGPL availability if Qt Company stewardship ever fails. Best-funded, longest-horizon project of the three — but historically subject to the company's commercial licensing shifts (e.g. 2020 licensing policy changes).

**MVP fit.**

- Widgets cover everything (`QTreeWidget` hierarchy, form-based inspector with `QDoubleSpinBox` rows, embedded viewport) and would look OS-native — a different aesthetic from the immediate-mode engine-editor look, but functional.
- The cost is not widgets, it's the paradigm and integration: signals/slots, `moc`, object ownership, and re-architecting windowing/GL/input around Qt, versus ~3 small panels written in straight-line C++ on top of the engine that already runs.

## Comparison table

| Criterion | Dear ImGui (docking) | Nuklear | Qt |
|---|---|---|---|
| License | **MIT** (satisfies map lean) | Public domain / MIT-equivalent | LGPLv3 or commercial; some modules GPLv3-only — **not** MIT-style; dynamic-link compliance required |
| Vendored already? | No — copy/submodule + ~10-line CMake block | **Yes**, but it's GLFW's snapshot and its bundled backend is **GL2, not GL3.3-core** | No — plus full SDK/CI/tooling install on 3 OSes |
| Integration with GLFW 3.4 + GLEW + GL 3.3 core + C++17 | **First-party `imgui_impl_glfw` + `imgui_impl_opengl3`** (embedded GL loader, coexists with GLEW, `#version 330`) | Header trivial; **GL3 core-profile renderer must come from upstream demo or be hand-rolled** | Fights GLFW's main loop/window; needs architectural choice (replace GLFW / native embed / shared-context widget) |
| Dockable layout (dockspace, tabs, splits, persistence) | **Yes, built-in on the docking branch** ("fully maintained" per wiki); auto layout persistence + DockBuilder | **None** — open feature request #982; hand-roll the whole dockspace | Yes — `QDockWidget` mature, `saveState()/restoreState()` built in |
| Menu bar / MVP panels | Built-in `BeginMenuBar`, `TreeNode`, hand-rolled rows | Feasible (`nk_tree`, manual rows) but thinner widget set | First-class widgets, but via Qt paradigms (moc/signals) |
| Viewport embedding | Documented: FBO → `ImGui::Image((ImTextureID)tex, size)` | Same FBO → `nk_image` pattern | `QOpenGLWidget` (+ shared context with engine) |
| Maintenance / community | Daily commits; release v1.93.1 (2026-11-26); 77.6k★; docking tip committed 2026-12-23; single-primary-author bus factor | Releases v4.13.4 (2026-10-31); commits 2026-12-13; 11.6k★; small maintainer team | Qt Company staff + KDE Free Qt Foundation backstop; 6.12 current, 6.8 LTS; best-funded |
| Integration effort estimate for this repo | **Days** (vendored sources + 2 backends + FBO viewport) | Weeks (GL3 renderer + **hand-built dockspace**) | Weeks-to-months (windowing/GL re-architecture + Qt in all CI legs) |

## Recommendation (for the grilling ticket — not the decision itself)

The facts point the same direction the map already leans:

1. **Dear ImGui on the docking branch** is the only candidate that satisfies every standing constraint simultaneously: MIT license, first-party GLFW/GLEW/GL 3.3 core backends with zero architectural change to the engine, a built-in dockspace + menu bar + layout persistence matching the MVP shape exactly, a documented viewport-as-FBO-texture pattern, trivial hand-rolled inspector rows, and demonstrably active maintenance (daily commits, releases weeks old).
2. **Nuklear** is attractive only because it's already in-tree — but that copy is GLFW's demo snapshot with a GL2-only backend, and Nuklear has **no docking at all** (upstream still treats it as a feature request). Choosing it means hand-building the MVP's defining feature (the dockspace) and porting a GL3 renderer, i.e. more work than ImGui for a smaller widget/community base. It would only win if the dockspace requirement were dropped.
3. **Qt** has the best raw widget maturity, funding, and built-in docking, but costs the most: it collides with the existing GLFW main loop, forces an architectural decision before the first panel, adds a heavy dependency to all three CI legs and deployment, and its LGPLv3 terms sit outside the map's stated MIT-style preference. It's the right tool for a shipped end-user application, not for this MVP atop an existing GLFW/GL engine.

Open risk to weigh in the decision regardless of choice: Dear ImGui's single-primary-maintainer bus factor is the main longevity caveat (offset by its huge ecosystem and the fact the engine could vendor a pinned version); the map's open "input routing" and "layout persistence" questions both have standard answers under ImGui (`io.WantCaptureMouse/Keyboard`, `imgui.ini` dock settings).

## Sources

- Dear ImGui license (MIT): https://github.com/ocornut/imgui/blob/master/LICENSE.txt
- Dear ImGui repo root contents (no CMakeLists.txt; backends present): https://api.github.com/repos/ocornut/imgui/contents/ (2026-12-23)
- Dear ImGui latest release v1.93.1 (2026-11-26): https://api.github.com/repos/ocornut/imgui/releases/latest
- Dear ImGui repo metadata (stars, activity, MIT SPDX): https://api.github.com/repos/ocornut/imgui (2026-12-23)
- Dear ImGui docking branch tip committed 2026-12-23: https://api.github.com/repos/ocornut/imgui/branches/docking
- Dear ImGui wiki — Getting Started ("Both branches are maintained"): https://github.com/ocornut/imgui/wiki/Getting-Started
- Dear ImGui wiki — Home ("`docking` branch (fully maintained): include Docking + Multi-Viewports"): https://github.com/ocornut/imgui/wiki/Home
- Dear ImGui wiki — Image Loading and Displaying Examples (`ImTextureID` viewport pattern): https://github.com/ocornut/imgui/wiki/Image-Loading-and-Displaying-Examples
- Dear ImGui OpenGL3 backend + embedded loader: https://github.com/ocornut/imgui/tree/master/backends (files `imgui_impl_opengl3.cpp`, `imgui_impl_opengl3_loader.h`)
- Dear ImGui FAQ (branch choice, fast regression fixes): https://github.com/ocornut/imgui/blob/master/docs/FAQ.md
- Nuklear README (public domain, single-header): https://github.com/Immediate-Mode-UI/Nuklear
- Nuklear release v4.13.4 (2026-10-31) + repo metadata: https://api.github.com/repos/Immediate-Mode-UI/Nuklear (2026-12-23)
- Nuklear docking feature request, issue #982 (open, 2026-08-10): https://github.com/Immediate-Mode-UI/Nuklear/issues/982
- Vendored copy in this repo: `engine/thirdparty/glfw-3.4/deps/nuklear.h` (+ `nuklear_glfw_gl2.h` in GLFW upstream deps): https://api.github.com/repos/glfw/glfw/contents/deps ; GLFW's `deps/nuklear.h` last commit 2025-07-05: https://api.github.com/repos/glfw/glfw/commits?path=deps/nuklear.h
- Qt licensing (LGPLv3 / commercial / GPL-only module list): https://doc.qt.io/qt-6/licensing.html
- Qt LGPL obligations (official): https://qt.io/development/open-source-lgpl-obligations
- Qt repo metadata (qt/qtbase, activity): https://api.github.com/repos/qt/qtbase (2026-12-23)
- LGPLv3 text (dynamic-linking/relinking terms): https://www.gnu.org/licenses/lgpl-3.0.html
- Repo facts: `CMakeLists.txt`, `engine/CMakeLists.txt`, `engine/thirdparty/glfw-3.4/include/GLFW/glfw3.h` (GLFW 3.4.0), `engine/thirdparty/glew` — inspected in the DefinEngine working tree 2026-12-23.
