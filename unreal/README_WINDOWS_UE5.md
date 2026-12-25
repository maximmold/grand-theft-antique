# Grand Theft Antique — Unreal Engine 5.9 (Windows Setup, Build, `.exe` Packaging & Hosting Guide)

Welcome to **Grand Theft Antique**, a comedic, zero-violence open-world antique-hunting, homesteading, and vintage air-cooled Volkswagen adventure built in **Unreal Engine 5.9 (C++ / Lumen GI / Volumetric Clouds / Dynamic 24-Hour Day-Night Cycle / Procedural 1960s Brit-Rock Radio)**!

Step into the retro sneakers of **Pappy** in scenic **San Patina County** (~1.2 km × 1.0 km): tend your 1910 Blue Ridge farmhouse and garden, cruise **10 drivable air-cooled Volkswagens**, groove to 3 synthesized 1960s Liverpool Brit-Rock radio stations, outsmart polite HOA golf cart patrols with glazed donuts and dad charm, restore rare mid-century collectibles for Pappy's Antiques & Museum, and decode four ancient cavern hieroglyphics to uncover the **Hidden Sanctuary of the Whispering Valley**.

---

## 1. Full Windows PC Prerequisites (Fresh Machine Setup)

Follow these steps once on any Windows 10/11 64-bit PC:

1. **Install Git for Windows**
   - Download and install from [git-scm.com/download/win](https://git-scm.com/download/win) (default options are fine).
   - *(Optional, for publishing GitHub Releases from PowerShell)* Install GitHub CLI: `winget install GitHub.cli`
2. **Install Visual Studio Community (2022 or 2026 — Free)**
   - Download the [Visual Studio Installer](https://visualstudio.microsoft.com/downloads/) and install **Visual Studio Community**.
   - Under **Workloads**, check:
     - **Game development with C++**
     - **.NET desktop development** *(required by UnrealBuildTool)*
   - Under **Individual Components**, verify these are checked:
     - **MSVC C++ x64/x86 build tools (Latest)** *(verified with MSVC 14.52 / VS 2026 Community and VS 2022 v143)*
     - **Windows 11 SDK** *(e.g. `10.0.26100.0`)* or **Windows 10 SDK**
     - **C++ profiling tools** & **NuGet package manager**
3. **Install Unreal Engine 5.9**
   - Install the [Epic Games Launcher](https://store.epicgames.com/en-US/download) → **Unreal Engine** → **Library** → click **`+`** next to *Engine Versions* → choose **5.9** and install.
   - Note your install folder (commonly `C:\Program Files\Epic Games\UE_5.9` or `C:\Users\<YourName>\Epic Games\UE_5.9`).
4. **Recommended Hardware & Drivers**
   - Windows 10 (64-bit) or Windows 11
   - DirectX 12 GPU (Shader Model 6, 6+ GB VRAM recommended — verified on NVIDIA RTX 4060 8 GB) with up-to-date GPU drivers
   - 16+ GB RAM & ~35 GB free disk space (mostly for Unreal Engine 5.9 itself; this repo is <25 MB)

---

## 2. Clone, Compile & Run on Windows (PowerShell)

### First-Time Clone & Build
Open **PowerShell** and run:

```powershell
# 1. Clone the repository (authenticate with GitHub when prompted for private repo access)
git clone https://github.com/maximmold/grand-theft-antique.git
cd grand-theft-antique\unreal

# 2. Point to your UE 5.9 install folder (adjust path if installed under Program Files)
$UE = "C:\Users\$env:USERNAME\Epic Games\UE_5.9"
if (-not (Test-Path "$UE\Engine\Build\BatchFiles\Build.bat")) {
    $UE = "C:\Program Files\Epic Games\UE_5.9"
}

# 3. Compile the C++ Editor module
& "$UE\Engine\Build\BatchFiles\Build.bat" GrandTheftAntiqueEditor Win64 Development "$PWD\GrandTheftAntique.uproject" -waitmutex
```

Wait for `Result: Succeeded` (first build takes ~1–2 minutes; incremental rebuilds take ~5–20 seconds).

### Launch & Play in Unreal Editor
1. Double-click **`unreal\GrandTheftAntique.uproject`** (or launch it via Epic Games Launcher).
2. Wait for initial shader compilation on first launch.
3. *(Recommended — 15 seconds, one-time)* Click **Tools → Execute Python Script…** and run **`unreal\Scripts\import_custom_assets.py`** to auto-import all included Blender PBR 3D assets (1967 VW Beetle, 1965 Split-Window VW Bus, rigged Pappy + 4 animations, Blue Ridge oaks/pines, mossy boulders, and meadow grass) into `Content/CustomAssets/`. See [`unreal/ASSET_UPGRADE_GUIDE.md`](ASSET_UPGRADE_GUIDE.md) for optional Fab Megascans, Hyper3D Rodin/Meshy, and MetaHuman swaps.
4. Click the green **Play (▶)** button (or press **`Alt + P`**) — `ASanPatinaWorldBuilder` constructs the entire 5-district Lumen open world, spawns Pappy on his 1910 farmhouse porch, starts the 1960s Brit-Rock radio, and parks all 10 vintage Volkswagens!
5. Press **`Enter`** or **`E`** on the title overlay to start playing.

---

## 3. Pulling Updates & Rebuilding Later

Whenever new updates are merged to `main`:

1. **Close Unreal Editor completely first** (Windows locks the compiled `.dll` while Editor is open, and `DefaultEngine.ini` changes only load on restart).
2. Run in **PowerShell**:

```powershell
cd C:\Users\$env:USERNAME\grand-theft-antique
git checkout main
git pull
cd unreal
$UE = "C:\Users\$env:USERNAME\Epic Games\UE_5.9"
if (-not (Test-Path "$UE\Engine\Build\BatchFiles\Build.bat")) {
    $UE = "C:\Program Files\Epic Games\UE_5.9"
}
& "$UE\Engine\Build\BatchFiles\Build.bat" GrandTheftAntiqueEditor Win64 Development "$PWD\GrandTheftAntique.uproject" -waitmutex
```

3. Reopen **`GrandTheftAntique.uproject`** and hit **Play**.

---

## 4. Packaging a Standalone Windows `.exe` (No Unreal Engine Needed to Play!)

You can package *Grand Theft Antique* into a self-contained Windows `.exe` folder (and shareable `.zip`) that runs on **any** DirectX 12 Windows PC — players do **not** need Unreal Engine or Visual Studio installed!

### Option A — One-Command PowerShell Packager (Recommended)
Close Unreal Editor, open **PowerShell**, and run:

```powershell
cd C:\Users\$env:USERNAME\grand-theft-antique\unreal
.\PackageWindowsExe.ps1
```

*(If UE 5.9 is installed in a custom path, run `.\PackageWindowsExe.ps1 -UEDir "D:\Epic Games\UE_5.9"`.)*

This script (`unreal/PackageWindowsExe.ps1`):
- Compiles the **Win64 Shipping** C++ binary (`GrandTheftAntique.exe`)
- Cooks `/Engine/Maps/Entry` plus the pinned Engine BasicShapes meshes & material (`ASanPatinaWorldBuilder`) into a compressed `.pak`
- Bundles the UE Prerequisites installer (`Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe`)
- Outputs a ready-to-share zip archive at:
  `unreal\Dist\GrandTheftAntique-Win64-Shipping.zip` *(typically ~250–600 MB zipped because the world & audio are 100% procedural C++!)*

### Option B — Package from Inside Unreal Editor
1. Open **`GrandTheftAntique.uproject`** in Unreal Editor.
2. In the top toolbar, click **Platforms → Windows → Shipping** *(or Development)*.
3. Click **Platforms → Windows → Package Project** and choose an output folder (e.g., `unreal\Dist\Win64_Shipping`).
4. Zip the generated **`Windows`** folder to share it.

### Running the Packaged `.exe` on Another Windows PC
1. Unzip **`GrandTheftAntique-Win64-Shipping.zip`** into any folder (e.g., `C:\Games\GrandTheftAntique`).
2. Double-click **`GrandTheftAntique.exe`**.
   - **Windows SmartScreen prompt:** Because indie `.exe` builds aren't signed with a paid EV code-signing certificate, Windows may show *"Windows protected your PC"*. Click **More info → Run anyway**.
   - **First-time VC++ / DirectX redistributables:** If a fresh PC asks for a missing runtime DLL, run `Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe` inside the unzipped folder once.

---

## 5. How to Host & Share the `.exe`

Because a packaged Unreal Engine 5 game is a Windows native folder (`GrandTheftAntique.exe` + `.pak` + `Engine/` DLLs, ~250–600 MB zipped), here are the best ways to host it depending on who you want to share it with:

| Hosting Option | Cost | Max File Size | Access Control | Best For |
| :--- | :--- | :--- | :--- | :--- |
| **1. GitHub Releases** *(built right into this repo!)* | **Free** | **2 GB per file** | Private (repo collaborators) or Public | Easiest dev-to-tester workflow; upload directly from PowerShell via `gh release create` |
| **2. itch.io** *(Private / Password-Protected Page)* | **Free** | **1 GB web** *(or 30+ GB via `butler` CLI)* | Unlisted link + optional password | **Best for family & friends** — gives a polished game page with cover art, screenshots, and a 1-click Download button (no GitHub account needed!) |
| **3. Google Drive / OneDrive / Dropbox** | **Free** *(up to plan quota)* | 15 GB+ | Anyone-with-link or specific emails | Fastest zero-setup private link for sending a `.zip` to family |
| **4. Cloudflare R2** *(Direct Static Download URL)* | **Free** *(10 GB storage, $0 egress!)* | 5 TB | Public direct URL or presigned links | Direct fast CDN download links on your own website with zero bandwidth bills |
| **5. Cloud GPU Pixel Streaming** *(Play in Browser — No Download!)* | Paid per hour (~$0.50–$1.50/hr active) | N/A (runs on cloud GPU) | Shareable browser URL | Letting anyone play the full UE 5.9 Lumen build in **Chrome/Safari on Mac, iPad, or Chromebook** without downloading the `.exe` |

> **Important Note on "Running a `.exe` Directly in a Browser":**
> Web browsers cannot execute native Windows `.exe` / DirectX 12 binaries locally (Unreal Engine 5 does not export to HTML5/WebGL). You have two great browser options if you ever want zero-download web play:
> 1. **Full UE 5.9 Lumen in Browser via Pixel Streaming:** Enable Unreal's built-in **Pixel Streaming** plugin and host the packaged `.exe` on a streaming provider like **Vagon Streams**, **Eagle 3D Streaming**, or **Arcware** (or self-host from a Windows RTX PC). Players open a URL and play live over WebRTC.
> 2. **Lightweight Browser Edition via Godot 4:** The Godot 4 edition in the root of this repo can export directly to **HTML5 / WebAssembly** and be hosted free on **itch.io** or **GitHub Pages**!

### Quick Example: Upload Your Packaged `.zip` to a GitHub Release in 1 Command
After running `.\PackageWindowsExe.ps1`, run this in PowerShell (requires `gh auth login` once):

```powershell
gh release create v0.6.0-win64 ".\Dist\GrandTheftAntique-Win64-Shipping.zip" `
    --title "Grand Theft Antique v0.6.0 (Windows 64-bit)" `
    --notes "Standalone UE 5.9 Win64 Shipping build. Unzip and double-click GrandTheftAntique.exe!"
```

---

## 6. Full Controls Reference

| Input | Action |
| :--- | :--- |
| **`W` `A` `S` `D`** or **Arrow Keys** | Walk / Run as Pappy, or Steer & Drive Vintage VW |
| **Mouse Move** | Smooth Free-Look Orbit Camera (on foot & in vehicle) |
| **Mouse Scroll Wheel** | Zoom Camera In / Out smoothly (close-up inspection down to 115 cm) |
| **`V`** | Cycle Camera Modes (Classic Chase, Close Scenic, Hood/Wide Cruise) |
| **`E`** | Interact: Pick Up Antiques, Enter/Exit VW, Farm Crops, Do Chores, Decode Glyphs, Enter Portals |
| **`Left Shift`** | Sprint (on foot) / Air-Cooled Turbo Boost (in VW) |
| **`C`** | Polite Sneak (reduces HOA detection radius) |
| **`Q`** | Deploy Box of Glazed Donuts (distracts pursuing HOA Patrol Carts) |
| **`R`** | Dad Charm Talkdown (cools 1 Polite Heat Star with folksy banter) |
| **`T`** | Sip Pappy's Chill Tea (cools 2 Polite Heat Stars & clears Citation Pressure) |
| **`H`** or **`Space`** | Synthesized Vintage VW Bosch `"MEEP-MEEP!"` Horn |
| **`Tab`** | Cycle Procedural 1960s Beatles-Style Brit-Rock Radio (`FM 64.5 Merseybeat Gold`, `FM 67.0 Pepper Lane`, `FM 101.3 Blue Ridge Mersey Folk`, `Radio Off`) |
| **`N`** | Skip Time of Day (+3 hours) — watch Dawn, Noon, Golden Sunset, Starry Night, Harvest Moon, Streetlamps & VW Headlights |
| **`M`** | Open/Close Pappy's Shop, Farm Stand, Clue Journal & RPG Upgrade Menu |
| **`1` – `9`** *(while `[M]` open)* | Quick-execute Shop Restore/Sell/Curate, Farm Stand, Chill Tea Brew & Stat Upgrades |
| **`Enter`** or **`E`** *(on Title)* | Dismiss Title Screen and start playing |

---

## 7. Windows Troubleshooting

- **`Your local changes to ... would be overwritten by merge` on `git pull`:**
  Run `git restore .` (or `git stash`) before `git pull`.
- **`.dll` locked during `Build.bat`:**
  Close Unreal Editor completely before running `Build.bat` or `PackageWindowsExe.ps1`.
- **`Generate Visual Studio project files` fails with `Unexpected ProjectFileFormat 'Default'`:**
  Skip right-click project generation and compile directly using `Build.bat` (Section 2 above) — it works cleanly with Visual Studio 2022 and 2026 on UE 5.9.
- **GPU / D3D12 Stability:**
  `unreal/Config/DefaultEngine.ini` is pre-tuned for smooth NVIDIA/AMD DX12 stability with UE 5.9 Lumen (`r.Shadow.Virtual.Enable=0` Cascaded Shadow Maps, `r.RDG.AsyncCompute=0`, `r.Lumen.ScreenProbeGather.RadianceCache=0`). If a very old GPU lacks DX12 SM6 support, launch `GrandTheftAntique.exe -dx11`.

---

## 8. The 5 Districts of San Patina County

1. **Pappy's 1910 Blue Ridge Homestead** *(West Foothills, centered near `X = -26000`)* — White clapboard 2-story farmhouse with standing-seam metal roof, porch rocking chairs, **Rest & Sweep** chore, Timber Barn & VW Workshop, Junk Trailer, firewood chopping block, fenced **Produce & State-Licensed Medicinal Garden**, and boulder-framed **Whispering Hollow Cavern** entrance.
2. **Old Town Maplewood & Pappy's Antiques** *(Central-South, `X = -8000 .. +8000`)* — Vintage boulevards with auto-lit night streetlamps, Town Square Fountain, **Pappy's Antiques & Curiosities**, **Pay 'n' Patina** neon VW respray bay, **Patina's Pancakes** chrome diner, and **The Starburst Theater**.
3. **Gilded Hills Estate Mansions** *(North-East, `X = +12000 .. +24000`)* — Two Mid-Century Estate Sale Mansions, 10 rare antiques on draped tables, and 4 patrolling HOA Golf Carts.
4. **Bayside Coastal Swap Meet, Boardwalk & Lighthouse Pier** *(Far East Coast, `X = +26000 .. +42000`)* — Sandy beach, pop-up swap meet tents, timber pier, **San Patina Coastal Lighthouse**, and Vintage VW Car Show.
5. **Whispering Hollow Cavern & Hidden Sanctuary of the Whispering Valley** — Underground teal-lit crystal cavern (`Z = -6000`) with 4 ancient **Hieroglyph Monoliths**, forgotten **'55 Oval-Window Cave VW Bug**, and the locked Sun-Stone Archway leading into the sunlit mountain **Sanctuary** with **Elder Tala**.

---

## 9. All 10 Drivable Vintage Air-Cooled Volkswagens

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

## 10. Photorealistic 3D Asset Upgrades (Quixel Megascans, Rodin/Meshy VWs & MetaHuman/Mixamo Pappy)

**Grand Theft Antique** includes a **zero-wiring automatic asset pipeline** (`FGTACustomAssetResolver`) that auto-discovers, auto-scales, auto-orients, and auto-grounds external 3D assets dropped into `Content/CustomAssets/` (and auto-cooks them into standalone `.exe` builds!):

- **Step 1 — Quixel Megascans (via Fab in UE 5.9):** Drop oaks, pines, palms, shrubs, grass clumps (GPU-instanced via `UInstancedStaticMeshComponent`), rocks, and optional PBR ground/road materials into `Content/CustomAssets/Megascans/`.
- **Step 2 — Hyper3D Rodin / Meshy / Fab Vintage VWs:** Drop `.fbx`/`.glb` models into `Content/CustomAssets/Vehicles/Beetle/` and `Content/CustomAssets/Vehicles/Bus/` (auto-rotated to `+X`, auto-scaled to real 408 cm / 435 cm VW length, and roof-rack height adjusted automatically!).
- **Step 3 — MetaHuman Creator OR Meshy + Mixamo Pappy:** Drop a MetaHuman Blueprint (`BP_Pappy*`) OR a Mixamo-rigged `USkeletalMesh` + `Idle`/`Walk`/`Run` `.fbx` loops into `Content/CustomAssets/Pappy/` (auto-plays animations even without creating an Animation Blueprint!).

See the full step-by-step playbook with exact Fab queries & Rodin/Meshy prompts in **[`ASSET_UPGRADE_GUIDE.md`](ASSET_UPGRADE_GUIDE.md)**, and run **`Scripts/setup_custom_assets.py`** inside Unreal Editor (**Tools → Execute Python Script…**) to create all folders in 1 click!
