# Assemble the editor implementation spec

Type: task
Status: resolved
Blocked by: —

## Question

Assemble the map's destination artifact: **one implementation-ready spec document** for the editor, consolidating every locked decision so a builder (human or agent) can implement without re-reading the map:

- toolkit vendoring + version pin (01, 03) · repo topology + CMake targets + ImGui lifecycle ownership (02, 04) · frame order, FBO ownership/resize, camera-override seam (05, 07) · inspector rows + reflection boundary (06) · input routing + editor camera controls (07) · hierarchy accessors + drag-to-reparent (08) · MVP panel set, menu-bar set, platform priority (map Notes) · deferred items recorded as deferred (Alt-orbit, commit-on-deactivate, console, asset browser).

Source material: tickets 01–08 Answers, map Notes, research branches `research/ui-toolkit` and `research/editor-architecture` on origin. Proposed location: `docs/editor-spec.md` (user decides). This is the destination — when this spec exists and the user has iterated on it, the map closes.

## Answer

**Spec assembled at [`docs/editor-spec.md`](../../../docs/editor-spec.md)** — AFK task, agent-driven; all eight ticket Answers (including the two researcher-authored ones, zoomed before writing) plus map Notes consolidated into one build-ready document at the proposed location.

Contents: scope in/out/deferred · decisions-at-a-glance table with source tickets · repo/build topology (three targets, vendoring + CMake rules) · exact frame order with the three engine seams · render-to-texture + camera-override spec · all four panels down to widget/row level · the editor-owns-all input model and hover-gated camera controls · **complete engine change inventory (6 items — everything else stays)** · editor-side file inventory · four-point verification plan · appendix pointing back at the map, tickets, research branches and glossary.

Every deferred item from the map is recorded as deferred inside §1; both stretch fog patches (console, asset browser) are named there too. The map closes when the author iterates on this document.

## Comments

Spec-iteration 1 (2026-12-24, user decisions, all accepted): default dock layout seeded via `DockBuilder` — hierarchy left, viewport center, inspector right; empty-state hint lines in hierarchy and inspector; create-object parents under the current selection (else root) with uniquified names; Esc/Q-E rulings recorded on ticket 07. Folded into `docs/editor-spec.md` §6/§7/§10 as iteration 1.

Spec amendment, slice 3 close (2026-12-24, user decision): **added engine seam row 7** — `Engine::SetWindowTitle(const char*)`, defaulted behavior for the sample; editor sets `"DefinEngine Editor"`. Discovered in slice 2 when the editor window inherited the hardcoded sample title. Spec §8 inventory updated; engine-side code rides with the mixed-WIP files still pending the author's landing decision.
