# Grand Theft Antique (UE 5.9) — Custom 3D Asset Pipeline & Upgrade Guide

Every C++ system in **Grand Theft Antique** (`FGTACustomAssetResolver`, `ASanPatinaWorldBuilder`, `AVintageVWVehicle`, `APappyCharacter`) **auto-discovers, auto-scales, auto-orients, and auto-grounds** 3D assets inside `Content/CustomAssets/` in Unreal Editor 5.9 — **zero Blueprint wiring and zero C++ edits required!**

---

## Instant 1-Click Upgrade (Included in Repo — Zero External Accounts!)

We generated a complete starter pack of **Catmull-Clark subdivided, PBR-shaded 3D assets** using our repeatable **Blender 4.0 (`bpy`) pipeline** (`unreal/Scripts/blender/`), already exported and committed in `unreal/RawAssets/BlenderExports/`:

- **1967 VW Beetle** (`Vehicles/Beetle/SM_VW_Beetle_67.glb`) — sculpted teardrop fenders, tinted glass greenhouse, chrome towel-bar bumpers, wide whitewalls
- **1965 Split-Window VW Bus** (`Vehicles/Bus/SM_VW_Bus_65.glb`) — two-tone turquoise/pearl-cream Type 2 body, chrome V-chevron, 3D VW roundel, split front windshield
- **Rigged Pappy + 4 Animations** (`Pappy/SK_Pappy.fbx` + `Anim_Pappy_{Idle,Walk,Run,Crouch}.fbx`) — clean charcoal crewneck sweatshirt, wire-frame glasses, salt-and-pepper hair, white mustache/goatee, Santa hat, relaxed jeans & sneakers
- **Blue Ridge Foliage & Rocks** (`Megascans/{Oaks,Pines,Rocks,Grass}/*.glb`) — green oak, autumn maple, drooping Appalachian pine, mossy limestone boulders & 3-tone GPU-instanced meadow grass clump

### Import Everything in 1 Click inside Unreal Editor 5.9:
1. Open `unreal\GrandTheftAntique.uproject` in Unreal Engine 5.9.
2. Go to **Tools → Execute Python Script…** *(if not visible, enable **Python Editor Script Plugin** in **Edit → Plugins** once)*.
3. Select **`unreal\Scripts\import_custom_assets.py`**.
4. Wait ~15 seconds for Unreal to import & save all 13 assets into `Content/CustomAssets/`.
5. Hit **Play (▶)** — Pappy, every VW, every Oak/Pine/Rock, and every Meadow Grass patch upgrades automatically!

> **Want to tweak or regenerate the Blender models?** Run any script under `unreal/Scripts/blender/` with Blender 4.0+:
> ```bash
> blender -b -P unreal/Scripts/blender/build_vw_vehicles.py
> blender -b -P unreal/Scripts/blender/build_pappy_rigged.py
> blender -b -P unreal/Scripts/blender/build_foliage_and_rocks.py
> ```

---

## Optional Tier-2 Photorealistic Upgrades (Fab Megascans / Hyper3D Rodin / MetaHuman)

Want to push any category even further later? Just replace the files inside the matching `Content/CustomAssets/` folder and hit **Play**!

> **Studio Image-to-3D Pack Included (`unreal/RawAssets/ImageTo3D/`):**
> For **10× sharper AI 3D models** than text prompts alone, drag these 3 pure-white-background studio renders straight into **Image-to-3D** on **Hyper3D Rodin (`hyper3d.ai`)** or **Meshy (`meshy.ai`)**:
> 1. `unreal/RawAssets/ImageTo3D/vw_beetle_67_for_rodin.jpg` → export `.fbx`/`.glb` → drop into `Content/CustomAssets/Vehicles/Beetle/`
> 2. `unreal/RawAssets/ImageTo3D/vw_bus_65_for_rodin.jpg` → export `.fbx`/`.glb` → drop into `Content/CustomAssets/Vehicles/Bus/`
> 3. `unreal/RawAssets/ImageTo3D/pappy_a_pose_for_meshy.jpg` → export `.fbx` → auto-rig on **Mixamo.com** → drop `SK_Pappy` + `Idle`/`Walk`/`Run` FBXs into `Content/CustomAssets/Pappy/`

---

## Folder Layout (`Content/CustomAssets/`)

Running `import_custom_assets.py` (or `setup_custom_assets.py` if you just want empty folders) creates this exact plug-and-play tree:

```text
Content/CustomAssets/
├── Megascans/
│   ├── Oaks/       <- Deciduous oaks, maples, hickories (auto-scaled to ~7m, picks variations automatically!)
│   ├── Pines/      <- Evergreen Blue Ridge pines & spruces (auto-scaled to ~9m)
│   ├── Palms/      <- Bayside coastal palm trees
│   ├── Shrubs/     <- Farmhouse porch boxwoods & estate hedges
│   ├── Grass/      <- GPU-instanced photorealistic meadow grass clumps (1-2 fast ISM draw calls per meadow!)
│   ├── Rocks/      <- Blue Ridge limestone boulders, cavern walls & lighthouse rocks
│   └── Materials/  <- Optional Megascans PBR ground ("Grass"/"Ground"), road ("Asphalt"/"Road"), driveway ("Gravel"/"Dirt")
├── Vehicles/
│   ├── Beetle/     <- Default mesh for all VW Bugs ('67, '63, '71, '69, '55)
│   ├── Bus/        <- Default mesh for all VW Microbuses ('65 Kombi, etc.)
│   ├── Baja/       <- Optional override just for the '73 Sunburst Baja Bug
│   ├── Samba/      <- Optional override just for the '62 23-Window Samba Bus
│   ├── Westy/      <- Optional override just for the '74 Westy Camper
│   └── Pickup/     <- Optional override just for the '59 Single-Cab Pickup
└── Pappy/          <- Drop EITHER a MetaHuman Blueprint (BP_Pappy*) OR a Meshy+Mixamo SkeletalMesh + Idle/Walk/Run FBXs!
```

> **Automatic Packaging into `.exe`:** `unreal/Config/DefaultGame.ini` already includes `+DirectoriesToAlwaysCook=(Path="/Game/CustomAssets")`, so everything you import here is automatically bundled when you run `.\PackageWindowsExe.ps1`!

---

## Step 1 (15 Minutes): Quixel Megascans via Fab (Grass, Oaks, Pines & Rocks)

1. Inside Unreal Editor 5.9, open **Window → Fab** (sign in with your free Epic account).
2. Filter by **Quixel Megascans** and **Free**, then search & **Add to Project**:
   - **Meadow Grass:** Search `"Megascans Wild Grass"` or `"Meadow Grass"` → drag 1–2 grass clump `StaticMesh` assets into **`Content/CustomAssets/Megascans/Grass/`**.
     - *Result:* All 40+ meadows across Pappy's Homestead, Hollow Road, Maplewood, Gilded Hills, and the Hidden Sanctuary instantly switch to **GPU-instanced (`UInstancedStaticMeshComponent`) photorealistic Megascans grass**!
   - **Oaks & Maples:** Search `"European Oak"` or `"Black Alder"` or `"Maple Tree"` (Quixel / Fab Free Trees) → drag 1–3 tree `StaticMesh` assets into **`Content/CustomAssets/Megascans/Oaks/`**.
   - **Evergreen Pines:** Search `"Norway Spruce"` or `"Scots Pine"` → drag 1–2 `StaticMesh` assets into **`Content/CustomAssets/Megascans/Pines/`**.
   - **Rocks & Cliffs:** Search `"Megascans Mossy Limestone"` or `"Nordic Rock"` → drag 2–3 boulder `StaticMesh` assets into **`Content/CustomAssets/Megascans/Rocks/`**.
   - **Shrubs & Palms *(optional)*:** Drag any Megascans bush into `Megascans/Shrubs/` and coastal palm into `Megascans/Palms/`.
   - **Ground / Road PBR Materials *(optional)*:** Drag a Megascans grass surface `MaterialInstance` (name containing `Grass` or `Ground`) and/or `Asphalt` / `Gravel` material into **`Content/CustomAssets/Megascans/Materials/`**.
3. Hit **Play (▶)** — `ASanPatinaWorldBuilder` automatically scales every tree, rock, and grass clump to exact real-world proportions and grounds them at `Z = 0`!

---

## Step 2 (20 Minutes): Hyper3D Rodin or Meshy (or Fab `.fbx`) — Real `'67 VW Beetle` & `'65 VW Bus`

### Generating Clean Models on Hyper3D Rodin (`hyper3d.ai`) or Meshy (`meshy.ai`)
Use these exact prompts for crisp, game-ready single-mesh exports (`.fbx` or `.glb`, **PBR textures enabled**):

- **Prompt 1 — 1967 VW Beetle (`Content/CustomAssets/Vehicles/Beetle/`):**
  > `1967 classic Volkswagen Beetle Type 1 vintage car, authentic curved teardrop fenders, round chrome headlights, domed fastback roof, chrome towel-bar bumpers, wide whitewall tires with chrome hubcaps, clean vintage cherry red paint with subtle patina, complete 4 wheels resting flat on ground plane, realistic automotive PBR textures, game-ready 3D model, no stand, no background`
- **Prompt 2 — 1965 Split-Window VW Bus (`Content/CustomAssets/Vehicles/Bus/`):**
  > `1965 classic Volkswagen Type 2 Split-Window Microbus Kombi van, iconic bowed front V-nose with round headlights and chrome emblem, split front windshield, two-tone seafoam turquoise lower body and pearl cream upper body, chrome bumpers, wide whitewall tires, complete 4 wheels resting flat on ground plane, realistic automotive PBR textures, game-ready 3D model, no stand, no background`

*(Tip: You can also search **Fab** or **Sketchfab** for free/CC-BY `"1967 VW Beetle"` and `"VW T1 Bus"` `.fbx`/`.glb` models!)*

### Importing into UE 5.9 (30 Seconds)
1. Drag your downloaded Beetle `.fbx` or `.glb` into **`Content/CustomAssets/Vehicles/Beetle/`** (check **Combine Meshes = True** and **Import Materials / Textures = True**).
2. Drag your downloaded Bus `.fbx` or `.glb` into **`Content/CustomAssets/Vehicles/Bus/`**.
3. Hit **Play (▶)**!
   - `AVintageVWVehicle` **automatically**:
     - Detects if the model exported sideways (`+Y` instead of `+X`) and rotates it cleanly to face forward!
     - Scales it to exact real-world VW length (**408 cm** Beetle / **435 cm** Bus)!
     - Grounds the bottom of all 4 tires flush onto the road!
     - Places the roof-rack antique cargo mount right on top of the imported roof!
     - Hides procedural double-wheels and keeps driving physics, suspension, headlights, horn, and Brit-Rock radio 100% intact!
   - *(If an AI model exported facing 180° backward instead of forward, simply re-import with `Import Rotation Yaw = 180` in UE5's Static Mesh Asset Details, or set `CustomMeshYawOffsetDeg = 180`.)*

---

## Step 3 (25 Minutes): MetaHuman Creator OR Meshy + Mixamo for Pappy

Pick whichever path feels faster — **both** are 100% auto-wired in `APappyCharacter`!

### Path A — Meshy + Mixamo (Fastest, 100% Custom Pappy Outfit Including His Santa Hat!)
1. **Generate Pappy on Meshy (`meshy.ai`) or Hyper3D Rodin (`hyper3d.ai`)** in a **clean A-pose or T-pose** using this exact prompt:
   > `Friendly mid-70s grandfather character standing straight in symmetrical T-pose, weathered smiling face with laugh lines, scruffy salt-and-pepper hair, white mustache and short white goatee, thin gold wire-frame glasses, rumpled red-and-white fleece Santa hat, clean loose-fitting faded charcoal crewneck sweatshirt over white undershirt collar, relaxed blue jeans with brown leather belt, classic white and navy retro sneakers, realistic stylized PBR textures, full body standing flat on feet, game-ready character`
2. Export as **`.fbx`** (or `.obj`) and upload to **[Mixamo.com](https://www.mixamo.com/)** (free Adobe login):
   - Place the Chin, Wrists, Elbows, Knees, and Groin auto-rigger markers → click **Next** (rigged in 60 seconds!).
   - Download **4 FBX files** (`Format: FBX Binary (.fbx)`, `Frames per Second: 30`):
     1. **T-Pose / Character Mesh:** `With Skin` → rename to **`SK_Pappy.fbx`**
     2. **Idle** (search `"Breathing Idle"`): `Without Skin` → rename to **`Anim_Pappy_Idle.fbx`**
     3. **Walk** (search `"Walking"` — check **"In Place"**!): `Without Skin` → rename to **`Anim_Pappy_Walk.fbx`**
     4. **Run** (search `"Jogging"` or `"Running"` — check **"In Place"**!): `Without Skin` → rename to **`Anim_Pappy_Run.fbx`**
     *(Optional: also download `"Crouched Walking"` In Place as `Anim_Pappy_Crouch.fbx`!)*
3. **Import into UE 5.9:**
   - First drag **`SK_Pappy.fbx`** into **`Content/CustomAssets/Pappy/`** (`Skeletal Mesh = True`, `Import Mesh = True`).
   - Next drag **`Anim_Pappy_Idle.fbx`**, **`Anim_Pappy_Walk.fbx`**, and **`Anim_Pappy_Run.fbx`** into **`Content/CustomAssets/Pappy/`** and select **`SK_Pappy_Skeleton`** as the target Skeleton!
4. **Hit Play (▶)!**
   - `APappyCharacter` automatically discovers `SK_Pappy`, auto-scales him to **178 cm**, grounds his sneakers onto the porch, AND automatically loops **Idle / Walk / Run / Crouch** based on your movement speed — **no Animation Blueprint needed!**

### Path B — Native UE 5.9 MetaHuman Creator (Photorealistic Face & Groom Hair)
1. In UE 5.9, open **MetaHuman Creator** (or download via Quixel Bridge / Fab MetaHumans):
   - Choose an older male preset (~70s weathered skin with laugh lines & warm expression).
   - Set **Hair** to short scruffy salt-and-pepper (`Melanin` low + `Greyness` high), **Mustache + Goatee** white/silver.
   - Dress in **Clean Charcoal Sweatshirt / Crewneck**, **Relaxed Blue Jeans**, and **Retro Sneakers** (and add wire-frame glasses + optional Santa hat prop attached to the head socket!).
2. Assemble/Import the MetaHuman into your project and place or move its Actor Blueprint (`BP_Pappy` or `BP_PappyMetaHuman`) into **`Content/CustomAssets/Pappy/`** *(or name the MetaHuman `Pappy` inside `Content/MetaHumans/Pappy/`)*.
3. **Hit Play (▶)!**
   - `APappyCharacter` automatically detects the MetaHuman Actor Blueprint, attaches it cleanly at Pappy's feet (`Z = -88 cm`), hides the procedural rig, and automatically hides/shows the MetaHuman whenever you hop in and out of any Vintage VW!

---

## Verifying Your Upgrades in Output Log
Open **Window → Output Log** in UE 5.9 and filter for **`GTA Custom Assets`** right after hitting Play. You'll see an instant status readout confirming every detected Megascans mesh, VW car mesh, and Pappy MetaHuman/Mixamo rig!
