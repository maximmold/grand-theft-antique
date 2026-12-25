# Grand Theft Antique

![Grand Theft Antique Cover Art](assets/art/cover_art_vw_edition.jpg)

> *"Respect your elders. Especially when they have roof racks and an eye for Mid-Century Modern."*

**Grand Theft Antique** is a comedic, zero-gore open-world action-adventure & shop-empire indie game built for **Godot 4** (macOS, Windows, Linux, Console, and Mobile) — plus a full **Unreal Engine 5.9 Lumen Edition** in [`unreal/`](unreal/README_WINDOWS_UE5.md) for high-resolution Windows PC play with a 4× bigger 5-district open world! Inspired by classic *Grand Theft Auto* swagger and heist structure—without firearms or violence—you play as **Pappy**, a weathered, sharp-eyed antique hunter with scruffy salt-and-pepper hair under his rumpled Santa hat and a clean, loose, relaxed-fit faded sweatshirt, who dominates San Patina County's estate sales behind the wheel of patina'd vintage air-cooled **Volkswagen Bugs and Microbuses**.

> **Two Editions Included:**
> * **Mac / Lightweight Edition (Root folder — Godot 4.3+):** Fits easily on 32 GB Mac storage, runs in 2 seconds with `open -a Godot project.godot`.
> * **High-Res Windows PC Edition ([`unreal/README_WINDOWS_UE5.md`](unreal/README_WINDOWS_UE5.md) — Unreal Engine 5.9):** Real-time **Lumen GI**, **Volumetric Clouds**, **Dynamic 24-Hour Day/Night Cycle (`[N]`)**, **Procedural 1960s Beatles-Style Brit-Rock Radio (`[Tab]`)**, a **4× bigger 5-district open world (~1.2 km × 1.0 km)**, **10 drivable sculpted vintage VWs**, **one-command standalone `.exe` packaging (`PackageWindowsExe.ps1`)**, and plug-and-play **Blender / Fab / Mixamo** 3D mesh override slots!

---

## Meet Pappy

<p align="left">
  <img src="assets/art/pappy_portrait.jpg" alt="Pappy Character Portrait" width="320" />
</p>

* **Protagonist:** **Pappy** ("The Silver Fox of San Patina")
* **Signature Look:** Weathered mid-70s grin with sun spots & laugh lines, scruffy salt-and-pepper hair under his rumpled Santa hat, white goatee, wire-frame glasses, and a clean, loose-fitting faded charcoal sweatshirt & relaxed jeans
* **Signature Gear:** 10x Brass Jeweler's Loupe, Cream Leather Appraisal Lockbox, Thermos of Black Coffee, Pocket Tape Measure
* **Signature Ride:** `'65 Patina'd Turquoise-and-Cream Split-Window VW Kombi Bus` with a full-length chrome roof rack

---

## Core Gameplay Pillars

1. **High-Stakes Estate Sale & Flea Market "Heists"**  
   Scout mansions and county swap meets before the 6:00 AM opening bell, deploy non-violent distractions (free donut boxes, fake *"SOLD — HOLD FOR PAPPY"* tags, inescapable dad-story filibusters), and appraise priceless originals before rival flippers spot them.
2. **Vintage Air-Cooled VW Bugs, Buses & Comedic Low-Speed Getaways**  
   Collect, barn-find, restore, and tune classic **1960s–70s Volkswagen Beetles and Type 2 Microbuses** (`'63 Ragtop Bug`, `'67 Chrome-Bumper Bug`, `'71 Super Beetle Convertible`, `'73 Baja Bug`, `'62 23-Window Samba Bus`, `'65 Split-Window Kombi`, `'66 Single-Cab Flatbed`, `'74 Westy Camper`). Balance grandfather clocks and Tiffany lamps on your roof rack while evading **1–5 Stars of "Polite Heat"** from clipboard monitors, Segway mall guards, and HOA golf-cart roadblocks.
3. **Pappy's Antiques & Curiosities + Living Museum Empire**  
   Restore tarnished treasures at your workbench, haggle with VIP collectors, expand your brick-and-mortar shop, and curate a permanent **Living Heritage & Vintage Air-Cooled VW Museum**.

---

## Getting Started on macOS (Apple Silicon & Intel), Windows, & Linux

Godot 4.3+ runs natively on **macOS (M1/M2/M3/M4 Apple Silicon and Intel)** with Metal/Vulkan rendering and zero extra build dependencies.

### Quick Start on Mac
1. **Install Godot 4.3+**:
   * Download the universal macOS app from [godotengine.org](https://godotengine.org/download/macos/), **or** install via Homebrew:
     ```bash
     brew install --cask godot
     ```
2. **Clone the repository**:
   ```bash
   git clone https://github.com/maximmold/grand-theft-antique.git
   cd grand-theft-antique
   ```
3. **Open & Playtest**:
   * Launch **Godot**, click **Import**, and select `project.godot` (or run `open -a Godot project.godot` from Terminal).
   * Press **`Cmd + B`** on Mac (or **`F5`** on Windows/Linux) to run the game immediately.

### Exporting Standalone Mac / Cross-Platform Builds
1. Inside Godot, open **Editor → Manage Export Templates…** and click **Download and Install**.
2. Open **Project → Export… → Add… → macOS** (or Windows / Linux / iOS / Android).
3. Export a standalone `Grand Theft Antique.app` / `.dmg` directly from your Mac.

---

## Milestone 1 Vertical Slice: "The Starburst Heist" (Playable Now!)

### What's Playable in San Patina, Pappy's Homestead & Whispering Hollow Cavern
* **Pappy's 1910 Hollow Road Homestead (Primary Residence, West of Town):** Start on the front porch of Pappy's classic two-story metal-roof farmhouse surrounded by wooded foothills. Do daily chores (*Chop Firewood*, *Sweep Porch*, *Tune Barn VW Engine*, *Pump Well Water*) for **Homestead Points**, plant/water/harvest **Heirloom Produce** (*Tomatoes, Sweet Corn, Giant Pumpkins*) & **State-Licensed Medicinal Marijuana** (*Blue Ridge Relief, Patina Kush, Mellow Maplewood CBD*), rummage through the **Storage Trailer Full of Stuff** beside the **Timber Barn**, and brew **Pappy's Chill Tea** (`[T]`) to cool down Polite Heat!
* **Secret Cave Level & Ancient Hieroglyphics Mystery (North Behind Pappy's Homestead):** Step into the torch-lit **Whispering Hollow Cavern** with Pappy's automatic brass cave lantern! Explore glowing turquoise crystal chambers, cross the subterranean river footbridge, uncover rare underground relics (*1888 Brass Cave Lantern*, *Cathedral Amethyst Geode*) & a legendary forgotten **`'55 Oval-Window Cave VW Bug`**, and decode **4 Ancient Hieroglyphic Stone Panels** in sequence to unlock the Sun-Stone Archway into the **Sanctuary of the Whispering Valley**—a peaceful, living Indigenous mountain civilization led by **Elder Tala**!
* **8 Drivable Air-Cooled VW Bugs & Buses:** `'65 Split-Window Kombi ("Turquoise Titan")` on your farmhouse gravel drive, `'71 Super Beetle Convertible` outside your timber barn, legendary `'55 Oval-Window Cave Bug` inside Whispering Hollow Cavern, plus `'67 Chrome-Bumper Bug`, `'74 Bay-Window Westy Camper`, `'63 Sunroof Bug`, `'73 Baja Bug`, and `'62 23-Window Samba Bus` in town!
* **Estate Sale Heist (NE Corner):** Appraise & snag the *1958 Atomic Brass Starburst Clock*, *1952 Cream Leather Lockbox*, *Tiffany Dragonfly Lamp*, *1895 Grandfather Clock*, and *1961 Porcelain VW Dealership Sign*—and watch them strap physically onto your VW roof rack!
* **Comedic HOA Golf Cart Pursuit & Pay 'n' Patina (NW Corner):** Evade patrolling HOA security carts with flashing amber beacons, distract them with **Glazed Donut Boxes**, freeze them with **Dad-Story Filibusters**, or cruise through **Pay 'n' Patina** for a fresh vintage VW paint job that wipes all Polite Heat stars.
* **Stylized GTA Comic-Ink Visuals & Full Animations:** Sculpted curved VW Bug & Microbus silhouettes with translucent cabins & seated Pappy behind the wheel, articulated skeletal animations for Pappy (walk, power-walk, crouched sneak, antique cradling, cave lantern hold, storytelling gestures, look-at, and floppy Santa hat inertia), steering/spinning whitewall wheels with torsion-bar suspension & exhaust puffs, animated HOA guards waving citation clipboards, comic-ink cel shaders & outlines, ACES golden-hour lighting with SSAO/bloom, flowing water & waterfall shaders, wind-swaying foliage, and instanced meadows.
* **Pappy's Antiques, Farm Stand, Workbench & Living Museum (SW Corner / `[M]`):** Bank your haul, sell fresh produce & licensed medical harvests, **Restore**, **Sell**, or **Curate** antiques in the museum, and redeem **Homestead Points** or cash for Pappy's 4 RPG stats.

### Controls

| Action | Key (Mac / PC) |
| :--- | :--- |
| Walk / Drive Vintage VW | `W A S D` or Arrow Keys |
| Power-Walk / Handbrake | `Shift` |
| Sneak Crouch (On Foot) | `C` |
| Interact (Chores / Crops / Trailer / Antiques / Enter & Exit VW / Rest on Porch) | `E` |
| Drop Glazed Donut Box Distraction | `Q` |
| Dad-Story Filibuster (Freezes Nearby HOA Guards) | `R` |
| Drink Pappy's Chill Tea (Cools 2★ Polite Heat!) | `T` |
| Honk Vintage VW Horn | `H` or `Space` |
| Switch Satirical In-Car Radio Station | `Tab` |
| Open Pappy's Homestead, Farm Stand, Shop & Museum Menu | `M` |
| Toggle Graphics Preset (High SSAO/Bloom vs Mac Balanced) | `F3` |
| Orbit 3D Camera | Click & Drag Mouse / Trackpad |

---

## Documentation

* [**Project Requirements Document (`docs/PRD.md`)**](docs/PRD.md) — Complete game design, Pappy character sheet, air-cooled VW vehicle roster, San Patina County world map, technical architecture, and 4-milestone roadmap.
