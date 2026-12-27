# fullLife — Architecture & Engineering Rules

## 1. Core Philosophy & Scope
- **Single-Player Only:** No Client/Server split. Single deterministic loop: `FixedUpdate (60Hz)` then `Render`.
- **Vertical Slice First:** First milestone is strictly **2 rooms + 1 weapon (pistol) + 1 enemy**. No feature expansion before this slice works end-to-end.
- **Stable Entity IDs:** Every Entity gets a stable string `id` (e.g., `door_airlock_01`) from day one, used for event targeting and saving.

## 2. Level Pipeline: `.glb` vs `.json` (Single Source of Truth)
- **`.glb` (Sole source for geometry, transforms, entities, and lights):**
  - Static room geometry with PBR materials, `UV0` (textures), and `UV1` (Baked Lightmap).
  - **Blender Empties** with **Custom Properties** (read from `glTF extras`):
    - Doors & Buttons (`id`, `type`, `target`, `move_offset`, `speed`).
    - Pickups (`id`, `type="medkit"` / `"ammo"`, `amount`).
    - Triggers & Ladders (`id`, `type="trigger_once"` / `"ladder"`, `target`).
    - Navigation Waypoints (`id="nav_01"`, `type="waypoint"`, `links="nav_02,nav_03"`).
    - Light Probes (`type="light_probe"`, `color=[r,g,b]`, `intensity=1.0`).
    - Dynamic Point/Spot Lights (exported directly from Blender — never duplicated in JSON).
- **`.json` (Complementary level metadata only — no geometry, transforms, or lights):**
  - Path to the main `.glb` file and its `.hdr` Lightmap texture.
  - **Scripted Sequences** (timed chains of actions targeting entities by `id`).
  - Next map name for `level_transition`.

## 3. Physics, Collision & Trigger Detection (Jolt v5.2.0)
- **Jolt Version:** **Jolt Physics v5.2.0** (or latest stable `v5.x`).
- **Collision Generation (`CollisionBuilder`):**
  - Static geometry (`COL_*` or room mesh): `JPH::MeshShapeSettings` (Static).
  - Doors & moving objects: `JPH::BoxShape` (Kinematic).
  - Triggers & Ladders (`TriggerVolume`): `JPH::BoxShape` with **`mIsSensor = true`**, MotionType set to **`EMotionType::Kinematic`**, activated on creation, and **`mAllowSleeping = false`** (so they reliably detect the player's inner body even if inactive; test from day one).
- **Player Controller (`JPH::CharacterVirtual`):**
  - Uses **`mInnerBodyShape`** (capsule matching player dimensions) on `Layers::PLAYER`.
  - **Crouching:** When switching between standing and crouching, update BOTH the character shape and the inner body via **`SetInnerBodyShape`**.
- **Raycast Filtering (`Raycast`):**
  - Hitscan shots and `E` interaction rays originate from the camera (inside the player's inner body). The Raycast filter MUST explicitly ignore `Layers::PLAYER` / the player's `InnerBody` to prevent self-hits.
- **Thread-Safe Contact Events (`ContactListener`):**
  - Jolt invokes `OnContactAdded` / `OnContactRemoved` from multiple worker threads.
  - **Rule:** Never execute gameplay events or mutate physics state inside `ContactListener`. Push `(trigger_id, other_id, enter/exit)` into a mutex-protected queue and flush/execute it on the main thread **after** `PhysicsSystem::Update`.

## 4. Lighting, HDR Lightmaps & Light Probes
- **Static Geometry (Rooms):**
  - Uses **Baked Lightmaps in `.hdr`** (Radiance RGBE) exported from Blender on `UV1`.
  - Loaded via `stbi_loadf` and uploaded as `DXGI_FORMAT_R16G16B16A16_FLOAT`, combined with up to **8 Dynamic Point/Spot Lights** from Blender.
- **Dynamic / Skinned Meshes (Enemy & Viewmodel):**
  - **No Lightmap.**
  - Ambient lighting is sampled from nearest **Light Probes** (Blender Empties, Inverse-Distance Weighting of nearest 2–4 probes) plus Dynamic Point/Spot Lights.
- No Skybox, no Directional Shadow Map, and no Spot Shadow Maps in v1.

## 5. Animation & AI Navigation
- **Animation:** Load `skins` and `animations` from `.glb` via `cgltf`. `Animator` supports simple **Crossfade** between 2 clips (e.g., Idle to Run over 0.15s) and uploads up to 64 bone matrices to `skinned_vs.hlsl` and `viewmodel_vs.hlsl`.
- **Navigation (`NavGraph`):** Waypoint graph (from Blender Empties) with simple A* pathfinding + Jolt Raycast **Line of Sight** checks.

## 6. QuickSave Schema (`quicksave.json`)
Stores only the **Delta State** keyed by stable Entity `id`:
- **Header:** `version` (schema version int) and `map_name` (current level identifier).
- **Player:** position, yaw/pitch, health, armor, current weapon, magazine & reserve ammo.
- **Enemies:** per `id` — position, rotation, health, AI state, alive/dead.
- **Interactables:** per `id` — door/button state and `progress (0..1)`.
- **Pickups:** list of `consumed_pickups` (`id`s of collected health/ammo boxes).
- **Events & Sequences:** `fired_triggers` (list of one-shot trigger `id`s) and `active_sequences` (each running sequence `id` with its `elapsed_time`).

## 7. Build, Linking & Shutdown
- **Jolt Integration (`JoltSettings.props`):** Jolt is built as a `Static Library` inside `fullLife.sln`. Both projects share `JoltSettings.props` to guarantee identical:
  - **Runtime Library:** `/MDd` (Debug) and `/MD` (Release).
  - **Preprocessor Defines:** `JPH_DEBUG_RENDERER`, `JPH_PROFILE_ENABLED` (Debug only), `JPH_OBJECT_STREAM`, and SIMD flags (`JPH_USE_AVX2` matched on both).
- **Shutdown Order:**
  `Scene → Audio → Physics → ImGui → Renderer → Window`