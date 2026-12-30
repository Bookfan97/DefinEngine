# Hierarchy panel read API: Scene/GameObject accessors

Type: grilling
Status: resolved
Blocked by: —

## Question

The hierarchy panel (MVP core per map Notes) must render the scene as a tree and drive selection — but the engine exposes no confirmed read path for it. Decide:

- **Read API gap**: `Scene` keeps `m_objects` private with no public iteration or roots accessor visible (public surface seen so far: `CreateObject`, `SetParent`, `GetMainCamera`, `CollectLights`), and `GameObject` exposes `GetParent()` but a children getter was not confirmed. Verify what exists, then specify the minimal read-only accessors the engine gains (iterate objects / walk children) so the editor can draw the tree. Keep it read-only — edits stay on the existing setters per ticket 06.
- **Reparenting scope**: `GameObject::SetParent` / `Scene::SetParent` already exist. Does the MVP hierarchy include drag-to-reparent, or is it read + select only (reparenting out of scope until a later ticket)? Decide explicitly either way.
- **Selection binding**: clicking a tree row sets the editor-side selection (ticket 06); the inspector binds to the same state; input policy follows ticket 07.

Enablers are all resolved (03 toolkit, 04 topology, 05 viewport/frame hook, 06 rows).

## Answer

**Chosen: two zero-copy const-ref getters + drag-to-reparent in the MVP** — resolved by live grilling; user accepted both recommendations.

- **Read API (verified first)**: `m_objects` turned out to be **roots-only** — `Scene::SetParent` physically moves `unique_ptr`s between `m_objects` and `parent->m_children`, so roots + children walks the entire tree with no client-side rebuild. The engine gains exactly two one-line accessors: `Scene::GetRoots() const` and `GameObject::GetChildren() const`, each returning `const std::vector<std::unique_ptr<GameObject>>&` (zero-copy on the per-frame redraw path; `.get()` is already this codebase's idiom). **Rejected**: copy-out `std::vector<GameObject*>` (cleaner surface, needless per-frame alloc) and flat `GetObjects()` + `GetParent()` rebuild (invents a second tree). Convention: the panel filters `!IsAlive()` while drawing — dead objects purge on the next `Update`, which edit mode ticks every frame (05).
- **Reparenting: IN the MVP.** The engine side was verified already complete — ownership transfer between roots/children, an ancestor walk that refuses self/descendant cycles, and a `bool` result. The editor cost is ImGui drag-drop source/target wiring on tree rows; drop-on-root calls `SetParent(obj, nullptr)`; refused moves no-op via the existing `bool`. Runs entirely on editor-owned input (07) — **no new engine surface**. **Rejected**: read+select-only (a hierarchy that can't restructure a scene is half an authoring tool; the expensive half was already written).
- **Selection binding**: unchanged from 06/07 — click sets editor-side selection; inspector binds to the same state; input policy per 07.
- **Closing pass**: no fog graduated from this answer (console + asset browser remain stretch per charting rulings). All decision tickets are now resolved; the destination artifact sharpened into **09-assemble-spec**, the map's frontier.

## Comments
