# UI toolkit research: Dear ImGui vs Nuklear vs Qt

Type: research
Status: resolved
Blocked by: —

## Question

Which UI toolkit should DefinEngine's editor be built on? Produce the facts a decision waits on, comparing at least **Dear ImGui** (docking branch), **Nuklear**, and **Qt**, on:

- licensing (MIT-style acceptable per map Notes; Qt's LGPL dynamic-linking implications for a shipped editor)
- integration effort with the existing stack: GLFW 3.4 + GLEW, OpenGL 3.3 core, C++17, CMake — note that Nuklear is already vendored and git-tracked at `engine/thirdparty/glfw-3.4/deps/nuklear.h`
- dockable layout / panel support (the MVP needs a dockspace, menu bar, and three dockable panels)
- maintenance state, community, and longevity
- suitability for the standing MVP: viewport, scene hierarchy, inspector with hand-rolled property rows

The map leans Dear ImGui but is fully open. Context and standing constraints live in `.scratch/editor-ui-setup/map.md` (read it first).

## Comments

## Answer

**Verdict of the research: Dear ImGui (docking branch) satisfies every standing constraint at the lowest cost; Nuklear fails the dockspace requirement; Qt is the heaviest integration and its license sits outside the map's MIT-style lean.** Full detail, sources and comparison table: branch **`research/ui-toolkit`**, remote `https://github.com/Bookfan97/DefinEngine`, file **`research/ui-toolkit-comparison.md`** (commit `6e6c39f`) — **push succeeded**.

Dense facts (all verified against primary sources 2026-12-23):

- **Licensing**: Dear ImGui is **MIT** (satisfies the map's MIT-style constraint). Nuklear is public-domain/MIT-equivalent — no friction either. Qt 6 is **LGPLv3 or commercial** (some modules GPLv3-only per doc.qt.io/qt-6/licensing.html): shippable via dynamic linking (ship replaceable Qt libs + notices; static linking drags object-file obligations), but not MIT-style.
- **Integration with GLFW 3.4 + GLEW + GL 3.3 core + C++17/CMake**: ImGui has first-party `imgui_impl_glfw` + `imgui_impl_opengl3` (embedded GL loader — coexists with GLEW; `#version 330`) and **no CMakeLists.txt upstream**, so ~10 hand-written CMake lines compile core + backends; days of work, zero engine re-architecture. Nuklear's vendored copy is **GLFW's demo snapshot** (`deps/nuklear.h`, 25,778 lines, git-tracked as noted) whose only bundled backend is `nuklear_glfw_gl2.h` — **GL2, unusable on a GL 3.3 core profile**; a GL3 renderer must come from upstream Nuklear demos or be hand-rolled. Qt owns the main loop/window and collides with GLFW — needs an architectural choice (replace GLFW / native-window embed / shared-context QOpenGLWidget), Qt installed in all three CI legs, and deploy tooling; weeks-to-months.
- **Dockable layout**: ImGui docking branch has dockspace, tabbed docking, splits, auto `imgui.ini` layout persistence + DockBuilder API; wiki calls it "fully maintained", tip committed same day (2026-12-23), both branches maintained. Qt has mature `QDockWidget` + `saveState()/restoreState()`. **Nuklear has no docking at all** — upstream issue #982 (open, 2026-08-10) is still only a feature request for it.
- **Maintenance**: ImGui v1.93.1 (2026-11-26), daily commits, 77.6k★ — caveat: single primary author (bus factor). Nuklear v4.13.4 (2026-10-31), commits 2026-12-13, 11.6k★, small team. Qt: Qt Company staff + KDE Free Qt Foundation backstop, 6.12 current / 6.8 LTS — best-funded.
- **MVP fit**: ImGui maps 1:1 onto the standing MVP — FBO viewport via documented `ImGui::Image((ImTextureID)tex, size)` pattern, `TreeNode` hierarchy, hand-rolled inspector rows (`InputText`/`DragFloat3`), `BeginMenuBar` in the dockspace, `io.WantCaptureMouse/Keyboard` for the open input-routing question. Nuklear could draw the three panels but the MVP's defining feature (dockspace) would be built from scratch; Qt delivers the widgets but via a different paradigm atop a re-architected windowing layer.
