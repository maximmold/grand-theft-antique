# Grand Theft Antique — Agent Context & Project Rules

This file transfers full context from our remote design & engineering sessions into any local Antigravity session (Mac or Windows PC).

## 1. Game Identity & Non-Negotiable Guardrails
* **Concept:** *Grand Theft Antique* is a comedic, **strictly zero-violence** GTA-inspired open-world antique heist, vintage air-cooled VW getaway, homestead, and mystery adventure game starring **Pappy** (the user's dad).
* **Zero Violence / Comedic Tone:** No weapons, no blood, no combat, no pedestrian injury. Instead of police chases, Pappy gets **1–5 Stars of "Polite Heat"** from HOA Security Golf Carts and clipboard monitors, using **Glazed Donut Boxes (`Q`)**, **Dad-Story Filibusters (`R`)**, **Pappy's Chill Tea (`T`)** brewed from state-licensed medicinal cannabis, and **Pay 'n' Patina** VW resprays to cool off heat.
* **Pappy's Locked-In Character Look:**
  * Mid-70s, weathered skin with sun spots and warm laugh lines (not airbrushed).
  * Scruffy **salt-and-pepper hair**, full **white mustache and goatee**, **wire-frame glasses**, and a **rumpled red-and-white Santa hat** with pom-pom.
  * Clothes: **CLEAN** (never dirty, muddy, or stained!), **loose, relaxed-fit faded charcoal crewneck sweatshirt**, relaxed faded blue jeans, and classic walking sneakers.
* **Privacy & Safety Rules:**
  * Keep the repository **private** (`maximmold/grand-theft-antique`).
  * Only commit **stylized illustrated/3D art** (`assets/art/`)—never commit raw personal family photos.
  * **Never** commit real street addresses, house numbers, or ZIP codes anywhere in code, comments, or docs (the Homestead layout uses generic Blue Ridge Virginia rural farmhouse inspiration only).
* **Signature Vehicles:** Lots of classic air-cooled **Volkswagen Bugs & Type 2 Microbuses** (`'55 Oval-Window Cave Bug`, `'62 23-Window Samba`, `'63 Ragtop Bug`, `'65 Split-Window Kombi`, `'67 Chrome Bug`, `'71 Super Beetle`, `'73 Baja Bug`, `'74 Westy Camper`, plus `'59 Single-Cab Pickup` and `'69 Cruiser` in the UE5 edition).

---

## 2. Two Editions in This Repository

### A. Godot 4.3+ Edition (Repo Root — Lightweight Mac Edition)
Designed to run fast on the user's Mac (which has ~32 GB free disk space, so Godot stays the lightweight Mac build).
* **Run on Mac:** `open -a Godot project.godot` then press **`Cmd + B`**. Press **`F3`** in-game to toggle High (SSAO + Bloom) vs. Mac Balanced graphics.
* **Entry Point:** `scenes/main.tscn` → `scripts/world/san_patina_world.gd`.
* **Autoloads (`project.godot`):** `GameManager`, `HeatManager`, `EconomyManager`, `HomesteadManager`, `CavernManager`, `SoundFX`.
* **Key Scripts:**
  * `scripts/player/pappy_controller.gd` — Articulated procedural skeletal rig + animations (walk, power-walk, crouched sneak, antique carry, cave lantern hold, interact reach, Dad-Story waving, look-at, hat inertia).
  * `scripts/vehicles/vintage_vw_controller.gd` — Arcade VW driving, front-wheel steering, 4-wheel spin, torsion-bar suspension bounce/roll, seated Pappy inside, exhaust puffs, working headlights & brake lights, roof-rack cargo stability, Pay 'n' Patina respray.
  * `scripts/ai/hoa_patrol_cart.gd` — Animated HOA golf cart + clipboard-waving security guard.
  * `scripts/world/mesh_factory.gd` & `scripts/world/material_library.gd` — Sculpted lofted/lathed geometry + cached procedural textures.
  * `scripts/world/pappys_homestead.gd` — 1910 Virginia farmhouse, timber barn, packed junk trailer, daily chores, produce & state-licensed medicinal marijuana garden (`crop_plot.gd`).
  * `scripts/world/whispering_cavern.gd` — Subterranean cavern level, 4 sequential Ancient Hieroglyphic panels (`hieroglyph_panel.gd`), `'55 Cave VW Bug`, and the hidden living Indigenous civilization (**Sanctuary of the Whispering Valley**, **Elder Tala** in `sanctuary_elder.gd`).
  * `shaders/` — `comic_toon.gdshader`, `comic_outline.gdshader`, `water_flow.gdshader`, `foliage_wind.gdshader`.
  * `data/` — `vehicles.json`, `antiques.json`, `crops.json`, `clues.json`.
* **Godot 4.3+ Pitfalls Already Solved (Don't Regress):**
  * Use explicit types on loop vars (`for x: float in [...]`) and cast `Node` (`var n3d := node as Node3D`) before using `:=` so strict GDScript type inference passes cleanly.
  * Use `FastNoiseLite.RETURN_DISTANCE2_SUB` (not `CELLULAR_RETURN_DISTANCE2_SUB`).
  * Always `add_child(node)` before setting `global_position` (or set `.position` before `add_child`).

### B. Unreal Engine 5.4+ Lumen Edition (`unreal/` — High-Res Windows PC Edition)
Designed for the user's son's Windows PC at 1080p / 1440p / 4K with full UE5 Lumen GI, Volumetric Clouds, Virtual Shadow Maps, and DX12 SM6.
* **Project File:** `unreal/GrandTheftAntique.uproject` (compatible with UE 5.4, 5.5, 5.6, 5.7+ via in-place version switch + Visual Studio 2022 Community).
* **Guide:** See `unreal/README_WINDOWS_UE5.md` for Windows setup, controls (`WASD`, free mouse-look, scroll zoom, `[V]` 4 camera modes, `[M]` menu with `[1]`–`[9]` shortcuts), and AAA mesh replacement instructions.
* **World Scale (~1.2 km × 1.0 km, 5 Districts):**
  1. Pappy's 1910 Blue Ridge Homestead (`X = -26000 cm`)
  2. Old Town Maplewood, Pappy's Antiques, Pay 'n' Patina, Chrome Diner & Starburst Theater
  3. Gilded Hills Estate Mansions (2 mansions, 10 collectible antiques, 4 patrolling HOA carts)
  4. Bayside Coastal Swap Meet, Boardwalk Pier & San Patina Lighthouse
  5. Whispering Hollow Cavern (`Z = -6000 cm`) & Sanctuary of the Whispering Valley (`Y = -48000 cm`)
* **Plug-and-Play AAA 3D Asset Slots:**
  * `APappyCharacter::CustomPappyMesh` (`USkeletalMesh`) — auto-hides procedural rig when assigned (ready for Meshy/Tripo3D + Mixamo rigged Pappy).
  * `AVintageVWVehicle::CustomVehicleMesh` (`UStaticMesh`) — ready for Fab / Sketchfab vintage VW Bug & Bus meshes.
* **First-Build Note:** The UE5 C++ source (`unreal/Source/GrandTheftAntique/`) was statically audited in a Linux cloud VM without Unreal Build Tool installed. When opening for the first time on Windows PC, compile in VS 2022 / UE5 Editor and fix any minor MSVC or newer-UE5-version API adjustments immediately.

---

## 3. Recommended Next Steps in a Local Session
1. **On the Windows PC (UE5):** Compile and launch `unreal/GrandTheftAntique.uproject`, verify first-run visuals & driving feel, then swap in real sculpted 3D assets from **Fab / Quixel Megascans / Mixamo / Sketchfab** into `CustomPappyMesh`, `CustomVehicleMesh`, and world props to achieve studio-grade visuals.
2. **On the Mac (Godot 4):** Optionally bring the `[V]` camera-mode switcher, free mouse-look, 5-district coastal lighthouse expansion, and a `.glb`/Mixamo drop-in asset loader into the Godot 4 edition.
3. **Workflow Preference:** Prefer clean feature branches and PRs into `main`; ask before merging major changes unless the user requests an immediate merge.
