# Grand Theft Antique

![Grand Theft Antique Cover Art](assets/art/cover_art_vw_edition.jpg)

> *"Respect your elders. Especially when they have roof racks and an eye for Mid-Century Modern."*

**Grand Theft Antique** is a comedic, zero-gore open-world action-adventure & shop-empire indie game built for **Godot 4** (PC, Console, and Mobile). Inspired by classic *Grand Theft Auto* swagger and heist structure—without firearms or violence—you play as **Pappy**, a weathered, sharp-eyed antique hunter with scruffy salt-and-pepper hair under his rumpled Santa hat and a baggy, faded garage sweatshirt, who dominates San Patina County's estate sales behind the wheel of patina'd vintage air-cooled **Volkswagen Bugs and Microbuses**.

---

## Meet Pappy

<p align="left">
  <img src="assets/art/pappy_portrait.jpg" alt="Pappy Character Portrait" width="320" />
</p>

* **Protagonist:** **Pappy** ("The Silver Fox of San Patina")
* **Signature Look:** Weathered mid-70s grin with sun spots & laugh lines, scruffy salt-and-pepper hair under his rumpled Santa hat, white goatee, wire-frame glasses, and a loose, faded, garage-worn charcoal sweatshirt & faded work jeans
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

## Repository Structure

```text
grand-theft-antique/
├── assets/
│   └── art/                         # Stylized GTA-inspired cover & character art of Pappy
├── data/
│   ├── antiques.json                # Data-driven catalog of antiques, eras, & restoration multipliers
│   └── vehicles.json                # Vintage VW Bugs, VW Buses, station wagons, & golf carts
├── docs/
│   └── PRD.md                       # Full Project Requirements Document (v1.0)
├── scenes/
│   └── main.tscn                    # Godot 4 starter entry scene ("San Patina Vertical Slice")
├── scripts/
│   ├── core/
│   │   ├── economy_manager.gd       # Shop inventory, restoration multipliers, & museum passive income
│   │   ├── game_manager.gd          # Autoload game state, Pappy RPG stats, & data loader
│   │   └── heat_manager.gd          # 1-5 Star "Polite Heat" HOA & Heritage Task Force system
│   ├── player/
│   │   └── pappy_controller.gd      # Pappy movement, stealth, loupe appraisal, & Dad Charm skills
│   └── vehicles/
│       └── vintage_vw_controller.gd # Air-cooled VW physics & roof-rack antique cargo stability
└── project.godot                    # Godot 4.3 cross-platform project configuration
```

---

## Getting Started (Godot 4.3+)

1. Install [Godot Engine 4.3+](https://godotengine.org/).
2. Open Godot Project Manager, click **Import**, and select `project.godot`.
3. Press **F5** (Run Project) to boot the starter simulation scene (`scenes/main.tscn`), which loads Pappy's stats, the vintage VW Bug/Bus vehicle catalog, and the antique heist inventory system.

---

## Documentation

* [**Project Requirements Document (`docs/PRD.md`)**](docs/PRD.md) — Complete game design, Pappy character sheet, air-cooled VW vehicle roster, San Patina County world map, technical architecture, and 4-milestone roadmap.
