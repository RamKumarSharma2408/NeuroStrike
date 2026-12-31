# NeuroStrike: Operation Blackout — Team Credits & Easter Eggs Guide

## Team & Project
- **Team:** Ram Kumar Sharma, Nidhish Kumar, Nishant Singh, Praveen Maurya
- **Class:** CSE (AIML), 2nd Year, 4th Semester
- **College:** Noida Institute of Engineering and Technology (NIET), Greater Noida
- **Project:** ESD Project

---

## Opening Splash & Scrolling Credits
- **Opening Splash (`ScreenMode::Splash`):** Plays automatically on game launch with `"Made by"` + all four names, `CSE (AIML), 2nd Year, 4th Semester`, `Noida Institute of Engineering and Technology (NIET), Greater Noida`, and `ESD Project`. Skippable with any key or mouse click.
- **Scrolling Credits (`ScreenMode::Credits`):** Accessible from the **CREDITS** button on the Main Menu; repeats the full team/college credits and displays `"SECRETS FOUND: X/24"`.

---

## All 24 Tracked Easter Eggs & Achievements

Every secret increments the **Secrets found** counter (`SECRETS: X/24` on the HUD, Main Menu, and Credits screen) and unlocks a corresponding achievement in `SaveData::achievements`.

### 1–5. Hidden Rooms (1 per Mission)
| # | Secret ID | Location | What's Inside / Trigger |
|---|-----------|----------|-------------------------|
| 1 | `secret_room_ram` | **Level 1** NW Guardhouse Annex `(4, 3)` | Ram's Strategy Corner (`A* + BFS = 100% Viva`) |
| 2 | `secret_room_nidhish` | **Level 2** NE Annex `(30, 3)` | Nidhish's Shader Den (`60 FPS Lightmap or Bust`) |
| 3 | `secret_room_nishant` | **Level 3** SW Annex `(4, 17)` | Nishant's AI Bunker (`Guard FSM: Idle -> Coffee -> Alert`) |
| 4 | `secret_room_praveen` | **Level 4** SE Annex `(32, 18)` | Praveen's Crypto Vault (`Caesar Cipher? Easy for CSE (AIML)`) |
| 5 | `secret_room_team` | **Level 5** NW Annex `(4, 3)` | ESD Project Time Capsule signed by all 4 teammates |

### 6–9. Team-Named Guards & Friendly Banter
Walk near these named guards (within `115px`) on Missions 1–4:
| # | Secret ID | Guard Name | Level | Banter |
|---|-----------|------------|-------|--------|
| 6 | `banter_ram` | **Officer Ram** | Level 1 | *"Did you push to v2 before the demo?"* |
| 7 | `banter_nidhish` | **Guard Nidhish** | Level 2 | *"My flashlight cone is clipping cleanly!"* |
| 8 | `banter_nishant` | **Guard Nishant** | Level 3 | *"My A\* path says coffee is 3 tiles away."* |
| 9 | `banter_praveen` | **Officer Praveen** | Level 4 | *"75% attendance? Better sprint to lecture!"* |

### 10–12. Campus Landmarks (NIET Signboard, AIML Lab, Canteen)
| # | Secret ID | Location | Effect |
|---|-----------|----------|--------|
| 10 | `landmark_niet_sign` | **Level 1** Central Plaza `(15, 10)` | NIET Greater Noida ESD Project signboard |
| 11 | `landmark_aiml_lab` | **Level 2** NE Server Room `(33, 4)` | CSE (AIML) 2nd Year 4th Semester Server Lab |
| 12 | `landmark_canteen` | **Level 3** Courtyard Canteen `(19, 12)` | NIET Canteen Samosa & Chai (**+25 HP** heal!) |

### 13–17. Posters & Terminal Jokes
| # | Secret ID | Location | Message |
|---|-----------|----------|---------|
| 13 | `poster_viva` | **Level 1** NE Bunker `(27, 3)` | Viva survival tip poster |
| 14 | `poster_attendance` | **Level 2** SW Barracks `(4, 20)` | *74.9% Attendance — Stealth Mode Engaged* |
| 15 | `poster_assignments` | **Level 3** NE Hangar `(31, 3)` | *Assignment due 11:59 PM \| Committed at 11:58 PM* |
| 16 | `poster_deadlines` | **Level 4** NW Lab `(5, 3)` | *Deadline Proximity: Alert Level Critical* |
| 17 | `poster_laptop` | **Level 5** NE Citadel `(35, 3)` | *Certified: It Works On My Laptop (TM)* |

### 18–22. Secret Codes Typed in Main Menu
Type any of these letters on the **Main Menu** (no text box needed):
| # | Secret ID | Code | Effect |
|---|-----------|------|--------|
| 18 | `code_ram` | **`RAM`** | +50 in-game coins & tactical boost |
| 19 | `code_nidhish` | **`NIDHISH`** | Toggles Neon Night Vision lightmap tint |
| 20 | `code_nishant` | **`NISHANT`** | Unlocks & equips the Plasma Knife |
| 21 | `code_praveen` | **`PRAVEEN`** | +20 Max Ammo Overcharge on next run |
| 22 | `code_niet` | **`NIET`** | Launches the **Secret Viva Boss Level** |

### 23. Secret "Viva Boss" Level
- **ID:** `viva_boss_clear`
- **How to Trigger:** Type **`NIET`** in the Main Menu to enter `data/levels/level6_viva.json`.
- **Gameplay:** Press `E` at all 3 AIML terminals to answer **BFS**, **A\***, and **State Machine** questions (`1`, `2`, or `3` keys). Solving all 3 drops the **Viva Examiner**'s shield so you can defeat them and extract!

### 24. Hidden Developer Room
- **ID:** `dev_room_visited`
- **How to Trigger:** Find all 23 other secrets (`SECRETS FOUND: 23/24`), then press **`D`** on the Main Menu to enter `data/levels/level7_devroom.json`, where all 4 teammate NPCs (**Ram**, **Nidhish**, **Nishant**, **Praveen**) celebrate with you!
