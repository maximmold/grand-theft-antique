# Grand Theft Antique — Unreal Engine 5 (Windows PC Edition)

Welcome to **Grand Theft Antique**, an open-world, zero-violence vintage antique-hunting, homesteading, and air-cooled Volkswagen adventure built in **Unreal Engine 5 (C++ / Lumen / Volumetric Clouds / Sky Atmosphere)**!

Step into the well-worn leather boots of **Pappy** in scenic **San Patina County** (~1.2 km × 1.0 km): tend your 1910 Blue Ridge farmhouse and garden, cruise 10 drivable air-cooled Volkswagens, outsmart polite HOA golf cart patrols with glazed donuts and dad charm, restore rare mid-century collectibles for Pappy's Antiques & Museum, and decode four ancient cavern hieroglyphics to uncover the Hidden Sanctuary of the Whispering Valley.

---

## 1. Prerequisites (Windows 10 / 11 PC)

1. **Unreal Engine 5.4 or 5.5**
   - Install via the [Epic Games Launcher](https://www.epicgames.com/store/en-US/download) → **Unreal Engine** → **Library** → `+` Engine Version (`5.4.x` or `5.5.x`).
   - Make sure **Engine Source** is optional, but **Editor symbols for debugging** is helpful.
2. **Visual Studio 2022 Community (Free)**
   - Install via [Visual Studio Installer](https://visualstudio.microsoft.com/downloads/) with the following workload & components:
     - **Game development with C++**
     - **MSVC v143 - VS 2022 C++ x64/x86 build tools (Latest)**
     - **Windows 10 SDK** or **Windows 11 SDK**
     - **.NET Desktop Development** (for UnrealBuildTool)
3. **Recommended Hardware**
   - DirectX 12 GPU (Shader Model 6 / DX12) with 6+ GB VRAM for UE5 **Lumen Global Illumination**, **Virtual Shadow Maps**, and **Volumetric Clouds**.

---

## 2. How to Build & Run on Windows

1. **Clone or pull the repository** onto your Windows PC:
   ```powershell
   git clone https://github.com/maximmold/grand-theft-antique.git
   cd grand-theft-antique\unreal
   ```
2. **Generate Visual Studio Project Files**:
   - Right-click **`GrandTheftAntique.uproject`** in Windows Explorer → **Show more options** → **Generate Visual Studio project files**.
   - *(Tip: If you don't see that option, open `GrandTheftAntique.uproject` directly with Unreal Engine 5 and click **Yes** when prompted to rebuild the `GrandTheftAntique` C++ module!)*
3. **Compile in Visual Studio 2022** *(recommended for cleanest first build)*:
   - Open the generated **`GrandTheftAntique.sln`** in Visual Studio 2022.
   - Set Solution Configuration to **`Development Editor`** and Solution Platform to **`Win64`**.
   - Press **`Ctrl + Shift + B`** (or right-click `GrandTheftAntique` → **Build**).
4. **Launch & Play**:
   - Press **`F5`** in Visual Studio (or double-click `GrandTheftAntique.uproject`) to open the Unreal Editor.
   - The project opens cleanly on `/Engine/Maps/Entry` with `GTAGameMode` configured as the default GameMode.
   - Click the green **Play (▶)** button (or press **`Alt + P`**) — `ASanPatinaWorldBuilder` automatically constructs the entire 5-district Lumen open world, places Pappy on his 1910 farmhouse porch, and spawns all 10 vintage Volkswagens!
   - Press **`Enter`** or **`E`** on the title overlay to jump straight in!

---

## 3. Full Controls Reference

| Input | Action |
| :--- | :--- |
| **`W` `A` `S` `D`** or **Arrow Keys** | Walk / Run as Pappy, or Steer & Drive Vintage VW |
| **Mouse Move** | Smooth Free-Look Orbit Camera (on foot & in vehicle) |
| **Mouse Scroll Wheel** | Zoom Camera In / Out smoothly |
| **`V`** | Cycle Camera Modes (Classic Chase, Close Scenic, Hood/Wide Cruise) |
| **`E`** | Interact: Pick Up Antiques, Enter/Exit VW, Farm Crops, Do Chores, Decode Glyphs, Enter Portals |
| **`Left Shift`** | Sprint (on foot) / Air-Cooled Turbo Boost (in VW) |
| **`C`** | Polite Sneak (reduces HOA detection radius) |
| **`Q`** | Deploy Box of Glazed Donuts (distracts pursuing HOA Patrol Carts) |
| **`R`** | Dad Charm Talkdown (cools 1 Polite Heat Star with folksy banter) |
| **`T`** | Sip Pappy's Chill Tea (cools 2 Polite Heat Stars & clears Citation Pressure) |
| **`H`** or **`Space`** | Friendly Air-Cooled VW Horn |
| **`Tab`** | Cycle Vintage VW Dash Radio (K-RUST Rock, Estate Sale Talk, Blue Ridge Folk) |
| **`M`** | Open/Close Pappy's Shop, Farm Stand, Clue Journal & RPG Upgrade Menu |
| **`1` – `9`** *(while `[M]` open)* | Quick-execute Shop Restore/Sell/Curate, Farm Stand, Chill Tea Brew & Stat Upgrades |
| **`Enter`** or **`E`** *(on Title)* | Dismiss Title Screen and start playing |

---

## 4. The 5 Districts of San Patina County

1. **Pappy's 1910 Blue Ridge Homestead** *(West Foothills, centered near `X = -26000`)*
   - Curving gravel driveway off Hollow Road, rural mailbox, white clapboard 2-story 1910 Virginia farmhouse with standing-seam metal roof, brick chimney, dormer, rocking chairs, and **Rest & Sweep** porch chore.
   - Detached weathered Timber Barn & VW Workshop with **Tune VW** workbench, **Junk Trailer** to rummage daily, firewood chopping block, and a split-rail fenced **Produce & State-Licensed Medicinal Garden** (Heirloom Tomatoes, Sweet Corn, Giant Pumpkins, Blue Ridge Relief, Patina Kush, Mellow Maplewood CBD + Hand Well Pump).
   - Boulder-framed **Whispering Hollow Cavern Entrance** nestled in the southern ridge!
2. **Old Town Maplewood & Pappy's Antiques** *(Central-South, `X = -8000 .. +8000`)*
   - Wide boulevards with curbs, sidewalks, crosswalks, vintage streetlamps, palms, and the **Maplewood Town Square Fountain**.
   - **Pappy's Antiques & Curiosities** brick storefront (drop-off zone to bank roof-rack hauls), **Pay 'n' Patina** neon VW respray drive-through (instantly clears Polite Heat!), **Patina's Pancakes** chrome mid-century diner, and **The Starburst Theater** art-deco cinema.
3. **Gilded Hills Estate Mansions** *(North-East, `X = +12000 .. +24000, Y = -22000 .. -8000`)*
   - Two grand Mid-Century Estate Sale Mansions (**West Villa** & **Grand Hilltop Estate**) ringed by manicured lawns, begonia flowerbeds, HOA lawn violation zones, **10 rare collectible antiques** on draped tables, and **4 patrolling HOA Golf Carts**.
4. **Bayside Coastal Swap Meet, Boardwalk & Lighthouse Pier** *(Far East Coast, `X = +26000 .. +42000`)*
   - Golden sandy beach overlooking the open Pacific bay, peaked pop-up Swap Meet tents, a timber boardwalk pier stretching over the water, the towering red-and-white **San Patina Coastal Lighthouse** with an HDR spinning beacon, and the **Vintage Air-Cooled VW Club Car Show**.
5. **Whispering Hollow Cavern & Hidden Sanctuary of the Whispering Valley** *(Subterranean Cavern & Sunlit Mountain Bowl)*
   - **Whispering Hollow Cavern** (`Z = -6000`): Enclosed limestone caverns with dynamic teal fog lighting, turquoise crystal clusters, amber torches, underground river & planked footbridge, 4 ancient **Hieroglyph Monoliths**, 2 cavern relics, a dusty **'55 Oval-Window Cave VW Bug**, and the locked **Sun-Stone Archway**.
   - **Hidden Sanctuary of the Whispering Valley**: Unlock all 4 hieroglyphics to enter a sunlit cliff-ringed valley featuring a cascading waterfall, crystal pool, three painted cedar longhouses, council hearth fire, **Elder Tala**, and shortcut portals back to the Cavern and Homestead.

---

## 5. All 10 Drivable Vintage Air-Cooled Volkswagens

| # | Vehicle | Location |
| :-: | :--- | :--- |
| 1 | **'65 Split-Window VW Bus ("Turquoise Titan")** | Pappy's Homestead Driveway |
| 2 | **'71 Super Beetle Convertible** | Pappy's Homestead Timber Barn |
| 3 | **'67 Chrome-Bumper VW Bug ("Cherry Bomb")** | Pappy's Antiques Storefront |
| 4 | **'74 Bay-Window Westy Camper** | Old Town Maplewood Boulevard |
| 5 | **'63 Sunroof Ragtop VW Bug** | Bayside Coastal Swap Meet |
| 6 | **'73 Sunburst Baja Bug** | Bayside Golden Beach |
| 7 | **'62 23-Window Samba Microbus** | Bayside Boardwalk Pier |
| 8 | **'59 Single-Cab VW Transporter Pickup** | Gilded Hills Mansion Drive |
| 9 | **'69 Vintage Coastal VW Cruiser** | Maplewood Chrome Diner |
| 10 | **'55 Oval-Window Cave VW Bug** | Inside Whispering Hollow Cavern |

---

## 6. Upgrading to AAA Sculpted Meshes (Fab / Quixel Megascans / Mixamo)

Everything runs out of the box with zero external asset downloads using procedural UE5 meshes and HDR Lumen materials (`FGTAMeshHelper`). Whenever you want to swap in photorealistic **Fab**, **Quixel Megascans**, or **Mixamo** assets, the C++ classes include drop-in mesh hooks:

### Custom Character Mesh for Pappy (`APappyCharacter::CustomPappyMesh`)
1. Download a rigged character FBX from **Mixamo** or **Fab** and import it into `Content/Characters/Pappy/` as a `USkeletalMesh`.
2. Create a Blueprint subclass of `APappyCharacter` (e.g., `BP_PappyCharacter`) or edit the default class in `GTAGameMode`.
3. In the Details panel, assign your imported `USkeletalMesh` to **`CustomPappyMesh`** (and optionally attach an Animation Blueprint). When populated, `APappyCharacter` automatically hides the procedural Pappy rig and displays your sculpted Skeletal Mesh!

### Custom Vintage VW Mesh (`AVintageVWVehicle::CustomVehicleMesh`)
1. Import a high-detail vintage VW Beetle, Split-Window Bus, or Samba `UStaticMesh` from **Fab** into `Content/Vehicles/`.
2. Select any spawned `AVintageVWVehicle` (or create a Blueprint subclass per model) and assign your `UStaticMesh` to **`CustomVehicleMesh`**.
3. The procedural body automatically steps aside while preserving the driving physics, roof-rack antique mounting, headlights, horn, radio, and Pay 'n' Patina respray support.

### Environment Upgrades (Quixel Megascans & Foliage)
- Open the **Fab** plugin inside UE5 (`Window → Fab`) to drag-and-drop **Nanite** Blue Ridge limestone cliffs, weathered clapboard textures, Megascans oak/maple trees, and ocean water shaders right onto the world!
