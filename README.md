# 🗡️ Shadow Grid

A lightweight, terminal-based grid dungeon and treasure hunt game written in pure **C**. Navigate through walls, collect hidden gems, dodge traps and patrol enemies, unlock the exit door across multiple levels, save high scores via File I/O, and explore under Fog of War.

---

## 🎮 Gameplay Overview

You control the adventurer (`@`) inside a 2D grid dungeon. Collect all gems (`*`) to unlock the exit (`E`), advance through levels, survive hazards (`^`) and patrol enemies (`G`), and explore hidden areas revealed by Fog of War.

### Map Legend
| Symbol | Meaning | Status |
| :---: | :--- | :--- |
| `@` | Player | Active |
| `G` | Patrol Enemy (Turn-based movement; -1 HP on contact) | Active |
| `#` | Wall (Impassable) | Active |
| `.` | Open Floor | Active |
| `*` | Gem (+10 points; clears tile once collected) | Active |
| `^` | Trap / Hazard (-1 HP; disarms once triggered) | Active |
| `E` | Exit Door (+50 bonus; unlocks once all `*` gems are collected) | Active |

---

## 🕹️ Controls

| Key | Action |
| :---: | :--- |
| `W` | Move Up |
| `A` | Move Left |
| `S` | Move Down |
| `D` | Move Right |
| `F` | Toggle Fog of War |
| `Q` | Quit Game |

*(Note: Press `Enter` after each key input.)*

---

## 🛠️ Roadmap & Features

- [x] **Stage 1:** 2D grid rendering, `WASD` movement, and wall/boundary collision detection
- [x] **Stage 2:** Collectible gems (`*`), live score & remaining gem counter, tile clearing, and gem-gated exit (`E`)
- [x] **Stage 3:** Traps (`^`), player health (`HP`), and Game Over / Victory screens
- [x] **Stage 4:** Moving patrol enemies (`G`) with turn-based AI
- [x] **Stage 5:** Multiple levels and persistent high-score saving via File I/O (`highscore.txt`)
- [x] **Stage 6:** Fog of War (line-of-sight exploration with toggle support)

---

## 🚀 How to Compile & Run

### Prerequisites
Make sure you have a C compiler installed, such as **GCC** or **Clang**.

### Steps
1. **Clone the repository:**
   ```bash
   git clone [https://github.com/AmeerKhasru/shadow-grid.git](https://github.com/AmeerKhasru/shadow-grid.git)
   cd shadow-grid
