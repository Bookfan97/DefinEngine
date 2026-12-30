# Inspector property-row mechanism

Type: grilling
Status: resolved
Blocked by: 03

## Question

Decide the mechanism by which the inspector edits the hand-picked property set — object name and transform (position/rotation/scale) — as explicit, hand-rolled property rows, given the locked toolkit (03). Constraints from the engine: `Component` has only a type-id macro (no property enumeration), `GameObject` exposes transform/name via direct getters/setters, and a general reflection system is out of scope per map Notes. The answer must say how a row reads and writes a value, how changes propagate (transform dirtying, world transforms), and how far the pattern is allowed to extend without becoming reflection.

## Answer

**Chosen: explicit hand-rolled rows, write-through, hard reflection boundary** — resolved by live grilling; user accepted all three recommendations.

- **Row mechanism (how a row reads/writes)**: small editor-side helpers (`DrawVec3Row`, `DrawFloatRow`, `DrawStringRow`) plus one `DrawInspector(GameObject*)` that spells out every row — name → `SetName`, position `DragFloat3` → `SetPosition`, rotation **displayed as Euler degrees** (quat ↔ `glm::eulerAngles` conversion at the row boundary; the quat remains the stored truth) → `SetRotation`, scale → `SetScale`. Reads via existing getters, writes via the existing setters — all four exist today, so the MVP row set needs **zero engine changes**. Rejected: property-bag registration (reflection wearing a registry hat, one user) and engine-side field macros (the reflection Notes ruled out).
- **Write timing / propagation**: **write-through** — the setter fires every frame a widget changes the value. Propagation needs nothing added: there is **no dirty system** and none is required, because `GetWorldTransform()` already recomputes lazily by walking parents on every call; `PlayerControllerComponent` establishes per-frame setters as the engine's native rhythm. Rejected: commit-on-`DeactivatedAfterEdit` batching — machinery for undo, which is out of scope. *(Skipped: commit-on-deactivate is a two-line change if undo ever enters scope.)*
- **The reflection boundary (how far it extends)**: the engine gains **zero** inspector machinery — no registration tables, no macros, no property headers. Extending means writing another explicit row in editor code, hand-written per type. For any future *component* row, the engine's only involvement is an explicit per-field getter/setter pair where missing — evidence from this session: `CameraComponent` (fov/near/far) and `PlayerControllerComponent` expose **no setters at all**, `LightComponent` only color. **Selection** (the `GameObject*` the inspector binds to) lives entirely editor-side; no selection state in `Engine`.
- **Fact-check that shook loose new work**: `Scene` exposes no public object iteration for the hierarchy panel (private `m_objects`; only `CreateObject`/`SetParent`/`GetMainCamera`/`CollectLights` seen) and a `GameObject` children getter is unconfirmed — surfaced as ticket **08-hierarchy-read-api** (unblocked).

## Comments

Build-time amendment, slice 3 (2026-12-24): the rotation row's read path does **not** use `glm::eulerAngles` — measured, it fails to invert a Y\*X\*Z composition for all six axis orders (glm's extraction is its own convention). Replaced with a **matched pair**: `QuatFromEulerDegrees` (write) + `EulerDegreesFromQuat` (display, matrix-element YXZ extraction), proven by a 6-case round-trip test including near-gimbal (89° pitch) and yaw beyond ±90°. Spec §6's table cell updated; the quat-as-stored-truth boundary from this ticket's Answer is unchanged.
