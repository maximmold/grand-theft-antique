# Grand Theft Antique — Project Requirements Document (PRD)

> **Tagline:** *"Respect your elders. Especially when they have roof racks and an eye for Mid-Century Modern."*  
> **Document Version:** 1.0  
> **Target Engine:** Godot 4.x (Cross-platform: PC, Console, Mobile; modular data architecture compatible with Unity)  
> **Target Rating:** ESRB E10+ / T (Comedic Mischief, Zero Gore, No Firearms)

![Grand Theft Antique — Key Art featuring Pappy & Vintage Air-Cooled VW Fleet](../assets/art/cover_art_vw_edition.jpg)

---

## 1. Executive Summary & Vision

**Grand Theft Antique (GTA)** reimagines the open-world sandbox thrill, swagger, satirical radio stations, and multi-stage heist structure of *Grand Theft Auto*—replacing gunfights and street crime with **high-stakes antique hunting, estate-sale sneaking, vintage air-cooled Volkswagen getaways, and building a legendary antique shop & museum empire**.

Players step into the broken-in sneakers of **Pappy**: an authentic, lived-in mid-70s dad and granddad with weathered, sun-spotted skin, scruffy salt-and-pepper hair curling under his rumpled red-and-white Santa hat, wire-frame glasses, a white goatee, and a clean, loose, relaxed-fit faded charcoal sweatshirt. Armed with a 10x jeweler's loupe, encyclopedic knowledge of craftsmanship, dad jokes that disarm uptight auctioneers, and a yard full of classic patina'd **Volkswagen Bugs and VW Microbuses**, Pappy takes on pretentious syndicate appraisers and overzealous HOA patrols across the sun-drenched sprawl of **San Patina**.

**Core Tone Rule — Swagger Without Violence:** *Grand Theft Antique* preserves 100% of the *Grand Theft Auto* attitude (dramatic comic-ink loading screens, heist planning boards, getaway driving physics, 5-star pursuit escalation, talk-radio satire) with **zero firearms, zero gore, and zero lethality**. Conflict is resolved through stealth, fast-talking charm, distraction gadgets, and physics-based low-speed driving.

---

## 2. Hero Profile: Pappy

<p align="left">
  <img src="../assets/art/pappy_portrait.jpg" alt="Pappy Character Portrait" width="280" />
</p>

| Attribute | Specification |
| :--- | :--- |
| **Name** | **Pappy** ("The Silver Fox of San Patina") |
| **Age & Likeness Art Direction** | Authentic mid-70s build and lived-in character texture—**never airbrushed or overly smooth**. Deep laugh lines, crow's feet, forehead creases, and natural sun/age spots on his cheeks, temples, and the backs of his weathered working hands |
| **Hair & Facial Hair** | Scruffy **salt-and-pepper hair** (dark charcoal-brown mixed with silver strands) curling out around his ears and nape under his slightly rumpled red-and-white Santa hat, paired with a fuller white mustache and goatee |
| **Wardrobe Fit & Wear** | Comfortable, casual, **loose-fitting, and clean (zero dirt or stains)**: an oversized, soft faded charcoal crewneck sweatshirt with dropped shoulders, loose bunched sleeves, and relaxed cuffs, paired with loose-fitting casual faded jeans |
| **Signature Props** | Brass 10x Jeweler's Loupe, Cream Leather Appraisal Lockbox, Thermos of Black Coffee, Pocket Tape Measure |
| **Holy Grail Relics** | **The 1958 Atomic Brass Starburst Wall Clock** & **The Mystery Cream Leather Lockbox** |
| **Personality** | Warm, unflappable, mischievously clever, allergic to paying retail, able to spot dovetail joinery or an original 1965 VW split-window transaxle from fifty yards away |

### Pappy's Core Stats (RPG Progression)
1. **Appraisal Eye:** Unlocks real-time X-ray value hints, counterfeit detection, and hidden maker's marks.
2. **Dad Charm (Haggling):** Increases discount multipliers, diffuses grumpy estate-sale hosts, and talks down Level 1–2 HOA security citations.
3. **Lift & Strap:** Determines how quickly Pappy loads heavy armoires and how securely fragile Tiffany lamps stay strapped to a VW Bus roof rack during sharp turns.
4. **Air-Cooled Wrenching:** Boosts acceleration, hill-climb torque, and custom tuning on vintage Volkswagen Beetles and Buses.

---

## 3. Core Gameplay Pillars & Loop

```mermaid
flowchart LR
    A["Scout & Tip-Offs (Classifieds, Radio, Barn Rumors)"] --> B["Estate Sale / Flea Market Heist (Infiltrate, Appraise, Outsmart Rivals)"]
    B --> C["Comedic VW Getaway (Roof-Rack Physics & Polite Heat)"]
    C --> D["Workshop & Garage (Restore Antiques & Tune Old VWs)"]
    D --> E["Pappy's Antiques & Museum (Curate Displays, VIP Auctions, Expand)"]
    E --> A
```

### Pillar 1: High-Stakes Estate Sale & Flea Market "Heists"
* **Pre-Bell Reconnaissance:** Arrive at 5:45 AM outside gated cul-de-sacs, dusty county fairgrounds, or eccentric billionaire mansions. Scope entry points, locate high-value targets, and place number-in-line lawn chairs.
* **Tactical Non-Violent Gadgets:**
  * *Free Donut Box / Fresh Coffee Carafe:* Lures rival flippers and security guards away from prized display rooms.
  * *Fake "SOLD — HOLD FOR PAPPY" Stickers:* Temporarily reserves oversized furniture while Pappy backs his VW Bus up to the porch.
  * *Dad-Story Filibuster:* Launches an inescapable 45-second anecdote about 1970s highway mileage that locks an NPC rival in polite conversation.
  * *Squeaky Toy / Winding Cuckoo Clock:* Audio distraction to slip into "Staff & VIP Preview Only" attics.
* **Spot-the-Gem Mini-Game:** Rotate items in 3D, check patina with the jeweler's loupe, test drawer joints, and distinguish priceless originals from cheap reproductions under time pressure.

### Pillar 2: Vintage Air-Cooled Volkswagens & Comedic Low-Speed Getaways

![Estate Sale & Golf Cart Getaway Concept](../assets/art/concept_estate_getaway.jpg)

* **Heavy Emphasis on Classic VW Bugs & VW Buses:** San Patina's roads, beach highways, barns, and flea markets teem with air-cooled Volkswagens—both as street traffic/barn-finds and as Pappy's primary customizable fleet.
* **Roof-Rack Cargo Physics:** Strapping a grandfather clock, stained-glass lamps, and mid-century teak chairs onto the chrome roof rack of a **1965 VW Split-Window Bus** or towing a utility trailer behind a **1967 VW Beetle** shifts the vehicle's center of gravity. Corner too hard and cargo wobbles; drive smoothly to preserve the **Mint Condition Bonus**.
* **"Polite Heat" (5-Star Citation System):** Breaking estate-sale etiquette (cutting the early-bird line, driving across manicured HOA lawns, sneaking backstage at posh auctions, double-parking the VW Bus in a loading zone) triggers escalating comedic pursuit:

| Stars | Pursuers | Tactics & Consequences |
| :--- | :--- | :--- |
| **1 Star** | Clipboard Estate Monitor | Power-walks after Pappy shouting *"Sir! Numbers 1 through 10 only!"* |
| **2 Stars** | Mall & Flea Market Segways | Flashing amber beacons; tries to slap parking boot stickers on Pappy's VW bumper. |
| **3 Stars** | Gated-Community HOA Golf Carts | Coordinated golf-cart roadblocks with traffic cones and leaf-blower smoke screens. |
| **4 Stars** | Municipal Parking Enforcement & Tow Trucks | Attempts to hook Pappy's slow-moving vehicle; deploys collapsible speed bumps. |
| **5 Stars** | **The Heritage Preservation Task Force** | Helicopter spotlight megaphone (*"PUT DOWN THE CHIPPENDALE CHAIR!"*) and luxury SUVs trying to box in Pappy's air-cooled getaway van. |

* **Cited State (Zero Violence "Busted"):** If boxed in until the Citation Meter fills, Pappy isn't harmed—he receives a stern HOA lecture, pays a municipal fine (\$150), and forfeits unbanked contraband antiques from that run before spawning outside Town Hall holding a cup of coffee.
* **Pay 'n' Patina Garages:** Duck into an air-cooled VW paint & decal shop to swap two-tone pastel paint jobs, add vintage roof racks, and instantly clear all Polite Heat stars.

### Pillar 3: Pappy's Antiques & Museum Empire
* **Storefront Management:** Start with a humble corner shop (*Pappy's Antiques & Curiosities*) and expand into a multi-wing regional landmark and playable **Living Heritage Museum**.
* **Restoration Workbench:** Clean tarnish off brass starburst clocks, re-veneer walnut credenzas, and rewire vintage jukeboxes to multiply sale prices by 3x–10x.
* **Sell vs. Curate Dilemma:** Sell restored treasures to walk-in collectors and VIP bidders for immediate cash, or place one-of-a-kind artifacts in **Pappy's Museum** (including a dedicated **Vintage Air-Cooled VW Hall**) for permanent passive ticket revenue and town prestige.

---

## 4. Featured Vehicle Roster (The Air-Cooled VW Collection & Classics)

**Barn-Find Restoration System:** Beyond buying or borrowing street vehicles, Pappy can discover rusted, ivy-covered **Volkswagen Bugs and Buses** hidden in carports, desert sheds, and estate garages—towing them home to restore into permanent garage legends.

| Vehicle ID | Vehicle Name | Inspiration / Era | Class | Cargo Slots | Signature Quirks & Upgrades |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `vw_bug_63_ragtop` | **'63 Sunroof Bug ("Little Pea")** | 1963 Ragtop VW Beetle | Compact Scout | 2 Small + 1 Roof | Nimble alley-squeezer; turns on a dime through crowded flea-market aisles; distinctive air-cooled flat-four purr. |
| `vw_bug_67_chrome` | **'67 Chrome-Bumper Bug ("Cherry Bomb")** | 1967 1500cc VW Beetle | Getaway Coupe | 2 Small + 1 Medium | Upgraded dual-carb flat-four; peppy uphill getaway car with chrome bumpers and rally stripes. |
| `vw_super_beetle_71` | **'71 Super Beetle Convertible** | 1971 Curved-Windshield Cabriolet | Cruiser | 2 Small + 1 Tall | Drop the convertible top to haul an upright grandfather clock sticking straight out of the back seat. |
| `vw_baja_bug_73` | **'73 Baja Bug ("Desert Picker")** | Custom Off-Road Baja VW Beetle | Off-Road Scout | 2 Small + 1 Basket | Raised suspension, knobby tires, exposed rear engine; shortcuts straight across sandy washes and country estates. |
| `vw_bus_62_samba` | **'62 23-Window Samba Bus ("The Holy Grail")** | 1962 VW Type 2 Deluxe Microbus | Prestige Hauler | 4 Med + 2 Roof | Two-tone sealing-wax red & cream, skylight windows, safari windshield, maximum Dad Charm bonus. |
| `vw_bus_65_kombi` | **'65 Split-Window Kombi ("Turquoise Titan")** | 1965 VW Type 2 Split-Window Bus | Primary Heist Van | 4 Med + 3 Roof | Pappy's flagship turquoise-and-cream workhorse with full-length chrome roof rack and bungee-cord physics. |
| `vw_pickup_66_singlecab` | **'66 VW Single-Cab Pickup ("Das Hauler")** | 1966 VW Type 2 Single-Cab Flatbed | Heavy Utility | 2 Giant + 2 Med | Drop-side flatbed built specifically for hauling clawfoot tubs, pinball machines, and jukeboxes. |
| `vw_bus_74_westy` | **'74 Bay-Window Westy Camper ("Early Bird")** | 1974 Pop-Top VW Camper Van | Mobile Base | 3 Med + Bunk | Lets Pappy camp overnight outside next-day estate sales to claim the #1 spot in line at dawn. |
| `estate_wagon_78` | **'78 Wood-Panel Station Wagon** | Late-70s American Estate Wagon | Heavy Cruiser | 3 Med + 2 Roof | Boat-like drift physics, faux-wood paneling, rear-facing third-row seat. |
| `golf_cart_72v` | **Souped-Up 72V Golf Cart ("Whisper")** | Modified Retirement-Village Cart | Stealth Path | 2 Small + 1 Med | Near-silent electric motor; legal on pedestrian swap-meet promenades and country-club paths. |

---

## 5. World Design: San Patina County & Pappy's Homestead

### Pappy's Primary Residence: Hollow Road Homestead (Outside of Town)
Tucked along a wooded country road just west of San Patina on a cleared ~4.8-acre foothill parcel, **Pappy's Homestead** is where every morning begins before heading into town:
* **1910 Two-Story Metal-Roof Farmhouse:** Classic clapboard country home with a stone foundation and wrap-around wooden porch where Pappy spawns, rests to advance the day, and checks morning classifieds.
* **Daily Chores for Homestead Points:** Complete rural chores around the property—**Chop & Stack Firewood**, **Tune the Barn VW Engine**, **Sweep the Front Porch**, and **Pump Garden Water**—to earn **Homestead Points** redeemable for Pappy's RPG skill upgrades (*Appraisal Eye*, *Dad Charm*, *Lift & Strap*, *Air-Cooled Wrenching*).
* **Produce & Legal Medicinal Marijuana Garden:** Fenced sunlit raised beds behind the farmhouse (with a posted **State Licensed Medical Grower Permit**) where Pappy plants, waters, and harvests:
  * **Heirloom Produce:** Tomatoes, Sweet Corn, and Giant Pumpkins (sellable at the roadside farm stand or Pappy's Shop).
  * **Legal Medicinal Cannabis:** *Blue Ridge Relief*, *Patina Kush*, and *Mellow Maplewood CBD* (harvested legally for high-margin stand sales or brewed into **Pappy's Chill Tea** to cool down Polite Heat).
* **Detached Timber Barn & VW Workshop:** Houses a classic barn-find VW Beetle project, hay bales, and Pappy's wrenching bench.
* **Storage Trailer Full of Stuff:** A long parked utility/box trailer near the barn overflowing with vintage lamps, antique chairs, wooden crates, and spare VW hubcaps—Pappy can **rummage the trailer daily** for surprise antiques, cash, and vintage parts.

### Secret Cave Level & Ancient Mystery: Whispering Hollow Cavern
Hidden in the rocky wooded hillside just north of Pappy's Homestead lies a torch-lit cavern archway leading into a full subterranean exploration level:
* **Atmospheric Multi-Chamber Cavern:** Pappy's warm headlamp automatically illuminates dark limestone chambers, stalactites, glowing turquoise crystal clusters, an underground river footbridge, rare subterranean relics (*1888 Brass Miner's Lantern*, *Blue Ridge Amethyst Geode*), and a legendary forgotten **1955 Oval-Window VW Bug** stashed inside a side grotto.
* **4-Clue Ancient Hieroglyphics Chain:** Using his 10x jeweler's loupe, Pappy discovers and decodes four ancient carved hieroglyphic/petroglyph stone panels in sequence—each giving a spatial riddle pointing to the next chamber:
  1. *The Sun & Three Peaks Glyph* (Entrance Chamber)
  2. *The Water Serpent & Corn Glyph* (Crystal River Crossing)
  3. *The Starburst Sky & Bear Paw Glyph* (Starburst Chamber)
  4. *The Great Owl & Living Flame Glyph* (Grotto of the Great Owl)
* **The Secret Living Civilization ("Sanctuary of the Whispering Valley"):** Decoding all four hieroglyphics unlocks the **Ancient Sun-Stone Archway**, revealing a peaceful, thriving hidden Indigenous mountain-hollow civilization that has endured off the grid for centuries—complete with painted cedar lodges, waterfalls, council hearth, and **Elder Tala**, who rewards Pappy's respect for history with a ceremonial peace tapestry for his Living Museum, +150 Homestead Points, and an *Appraisal Eye* blessing.

### Town Districts
1. **Old Town Maplewood (Starter Town District):** Brick main street home to *Pappy's Antiques & Curiosities*, cozy bungalows, weekend church rummage sales, and friendly 1-star neighborhood watch.
2. **Bayside & Surf Highway:** Winding coastal cliffs (ideal for sunset cruises in a two-tone VW Bus), boardwalk swap meets, mid-century beach bungalows, and dozens of parked surfer VW Bugs and Campers.
3. **The Gilded Cul-de-Sacs (Velvet-Rope HOA):** Manicured mansions, strict 15-mph speed signs, patrol golf carts, and ultra-rare Mid-Century Modern & Art Deco estate sales.
4. **Rustbelt Meadows & County Fairgrounds:** Sprawling Sunday flea market (200+ stalls), gravel dirt roads for the Baja Bug, and hidden barn-find VW chassis waiting in old sheds.
5. **Downtown Auction Row:** High-rise galleries run by main rival **Sterling Vance**, curator of *Vance Luxury Acquisitions*, culminating in the Grand Holiday Charity Auction heist.

### Satirical In-Car Radio Stations
* **KPAP 94.5 "Classic Dad Rock & Traffic":** Yacht rock, surf guitar, and obsessive commentary on alternate highway routes that save 90 seconds.
* **AM 820 "Appraisal Talk Live":** Heated call-in debates over whether chalk-painting solid mahogany furniture should be a felony.
* **KVWB 101.9 "Air-Cooled FM":** 1960s–70s sunshine pop, garage rock, and classified ads for 1600cc dual-port VW engines and split-window safari frames.

---

## 6. Technical Architecture

* **Primary Engine:** **Godot 4.3+** (Forward+ on PC/Console, Mobile renderer on iOS/Android/Switch).
* **Visual Shader Pipeline:** Stylized cel-shaded materials with screen-space ink outlines, warm golden-hour lighting, and comic-panel loading transitions.
* **Modular Data Catalogs:** All vehicles (`data/vehicles.json`), antiques (`data/antiques.json`), and heist missions use engine-agnostic JSON schemas so content scales cleanly and remains portable across tools.
* **Autoload Core Singletons:**
  * `GameManager`: Save/load state, Pappy's RPG skill progression, time-of-day clock, and JSON data catalogs.
  * `HeatManager`: 1–5 Star Polite Heat tracking, line-of-sight cooldowns, Pay 'n' Patina resets, and HOA pursuer spawning.
  * `EconomyManager`: Antique appraisal calculations, restoration workbench multipliers, shop sales, and museum passive ticket income.

---

## 7. Production Roadmap & Milestones

| Milestone | Duration | Key Deliverables | Acceptance Criteria |
| :--- | :--- | :--- | :--- |
| **M1: Vertical Slice ("The Starburst Heist")** | Weeks 1–6 | Playable Pappy character, 1 suburban block, `'65 Split-Window VW Bus` + `'67 VW Bug` driving & roof-rack physics, 1 complete Estate Sale heist (The 1958 Atomic Brass Starburst Clock), 2-star HOA golf-cart chase, basic shop loop. | 15-minute repeatable gameplay loop running at 60 FPS on PC & Steam Deck. |
| **M2: Open-World Neighborhood & Shop Empire** | Weeks 7–14 | Old Town Maplewood + Bayside districts, full 5-star Polite Heat system, Restoration Workbench, 6 air-cooled VW variants, Barn-Find towing, 25+ unique antiques. | Full economic loop from barn/estate acquisition to shop sale & museum display. |
| **M3: Full San Patina & Story Campaign** | Weeks 15–24 | All 5 districts, 10+ vehicles (complete VW Bug & Bus collection), 3 satirical radio stations, 12 story heists vs. Sterling Vance, Museum VW Hall. | Feature-complete campaign playable start-to-finish with save/load persistence. |
| **M4: Polish, Mobile/Console Optimization & Launch** | Weeks 25–30 | Controller haptics, mobile touch controls, cel-shader & authentic flat-four audio polish, accessibility options, store builds. | Stable 60 FPS target, zero soft-locks, full ESRB E10+/T compliance audit. |

---

## 8. Non-Functional Requirements & Guardrails
* **Strict Content Guardrail:** No weapons, no blood/gore, no pedestrian injury—pedestrians comically dive onto soft hedges or wave their fists shouting *"Watch the begonias!"* if Pappy clips a curb in his VW Bus.
* **Privacy Guardrail:** Only stylized illustrated/3D character art of Pappy is stored in version control and game assets; zero raw personal family photos are committed.
* **Performance Targets:** 60 FPS at 1080p+ on mid-range PC / Steam Deck; 60 FPS (or 30 FPS battery-saver) on modern iOS/Android devices.
