# Rimmed World

A scalable 2D open-world simulation engine built with C++20, SDL3, EnTT (ECS), and Dear ImGui. Inspired by RimWorld's architecture.

## Tech Stack

| Library | Purpose |
|---------|---------|
| **SDL3** | Windowing, rendering, input handling |
| **EnTT** | Entity Component System (ECS) |
| **Dear ImGui** | Dev console overlay, debug UI, minimap |
| **nlohmann/json** | Save/load serialization |

## Releases

| Version | Description |
|---------|-------------|
| **v1** | Core engine, tilemap, A* pathfinding, building system |
| **v2** | Realistic time pacing, keyframe-based day/night cycle, minimap |

## Project Structure

```
Rim World/
├── main.cpp                          # Entry point
├── Core/
│   ├── Engine.h / Engine.cpp         # Central engine, SDL3 lifecycle, main loop
│   ├── GameState.h / GameState.cpp   # Stack-based state machine (MainMenu/Playing/Paused)
│   ├── TimeSystem.h / TimeSystem.cpp # DeltaTime + WorldClock (configurable pacing)
│   ├── DayNightSystem.h / .cpp       # Keyframe-based RGBA color interpolation overlay
│   ├── DevConsole.h / DevConsole.cpp # ImGui overlay (commands, log, stats, time slider)
│   ├── Logger.h / Logger.cpp         # Thread-safe logging system
│   ├── AssetManager.h / .cpp         # Texture caching with procedural fallback
│   ├── Camera2D.h / Camera2D.cpp     # 2D camera with pan, zoom, bounds clamping
│   ├── TileMap.h / TileMap.cpp       # 50x50 tile grid with walkability, dynamic editing
│   ├── SaveSystem.h / SaveSystem.cpp # nlohmann/json save/load serialization
│   └── Pathfinding.h / .cpp          # A* pathfinding with 8-directional movement
└── ECS/
    ├── WorldManager.h / .cpp         # EnTT registry wrapper
    └── Components.h                  # Transform, Sprite, Tile, MovableObject, Pawn, Speed, PathComponent
```

## Setup

### Prerequisites

- **Visual Studio 2022+** with MSVC (C++20 support)
- **vcpkg** installed globally

### Install Dependencies

```powershell
vcpkg install sdl3:x64-windows
vcpkg install entt:x64-windows
vcpkg install "imgui[sdl3-binding,sdl3-renderer-binding]:x64-windows"
vcpkg install nlohmann-json:x64-windows
vcpkg integrate install
```

### Build

1. Open `Rim World.slnx` in Visual Studio
2. Set platform to **x64**
3. Build (Ctrl+Shift+B)
4. Run — the engine launches at 1280x720

### vcpkg Path Configuration

If headers are not found, update the `VcpkgRoot` macro in `Rim World.vcxproj`:

```xml
<VcpkgRoot>C:\path\to\vcpkg\installed\x64-windows</VcpkgRoot>
```

## Controls

### Global

| Key | Action |
|-----|--------|
| **`~`** (tilde) | Toggle Dev Console |
| **Escape** | Pause (in-game) / Resume (paused) / Quit (main menu) |

### In-Game

| Key | Action |
|-----|--------|
| **WASD** | Pan camera |
| **Arrow keys** | Move selected object (camera follows) |
| **+ / -** | Zoom in/out |
| **Q / W / E** | Switch tool (Select / Build Wall / Build Floor) |
| **Left-click** | Select/drag objects, or build tiles |
| **Right-click** | Pan camera (build mode) / Set A* path (select mode) |
| **Right-drag** | Pan camera with mouse |

## Dev Console Commands

Open with `~`, then type:

| Command | Description |
|---------|-------------|
| `help` | List all available commands |
| `time_scale <value>` | Set simulation speed (0 = paused, 1 = normal, 2 = 2x) |
| `state <menu\|play\|pause>` | Switch game state |
| `spawn_item <name> [count]` | Spawn items (placeholder) |
| `save <name>` | Save current game state |
| `load <name>` | Load a saved game |
| `list_saves` | List all save files |
| `clear` | Clear log window |

### Debug Stats Slider

In the Dev Console's Debug Stats window, a **"Seconds Per Game Day"** slider lets you dynamically adjust time pacing from 10 seconds (fast testing) to 1200 seconds (20 minutes per game day).

## Architecture

### Engine

Central hub that owns the SDL3 window/renderer and runs the main loop. Delegates to subsystems via composition. ImGui is initialized with SDL3 + SDL_Renderer3 backends. Mouse events are guarded with null checks and blocked when the DevConsole is open.

### Game State Machine

Stack-based design allows pushing `Paused` on top of `Playing` without destroying game state. Each state has `Enter()`, `Exit()`, `Update()`, `Render()` lifecycle. Null-safe state creation.

```
[MainMenu]           ← Initial state
[Playing]            ← After "New Game"
[Playing] → [Paused] ← Press Escape
```

### Time System

Dual-time tracking decoupled from framerate:

- **Real Time**: DeltaTime for frame-independent updates
- **World Clock**: Minute-based tracking (4 ticks/minute), starts at Day 1 06:00
- **Configurable pacing**: `REAL_SECONDS_PER_GAME_DAY` (default 600s = 10 real minutes per game day)
- **`GetTimeOfDayFraction()`**: Returns 0.0 (midnight) to 1.0 (end of day) for smooth color interpolation

### Day/Night Cycle

Keyframe-based RGBA color interpolation with 5 color keyframes:

| Time | Fraction | Color | Alpha |
|------|----------|-------|-------|
| Midnight | 0.00 | Deep indigo (15,15,60) | 200 |
| Dawn (6 AM) | 0.25 | Warm orange (220,140,80) | 80 |
| Noon (12 PM) | 0.50 | Clear (255,255,255) | 0 |
| Dusk (6 PM) | 0.75 | Deep red-orange (200,80,40) | 100 |
| Midnight | 1.00 | Deep indigo (15,15,60) | 200 |

Smooth linear interpolation between keyframes, with correct wraparound across the midnight boundary. Full-screen overlay drawn over tilemap but under ImGui.

### Dev Console

ImGui overlay with four panels:

1. **Command Input** — Text box for typing commands
2. **Engine Log** — Scrolling log with auto-scroll toggle
3. **Debug Stats** — FPS, active entities, world time, time scale, seconds-per-day slider
4. **DockSpace** — Panels can be rearranged

Blocks game updates when open (game effectively pauses).

### Logger

Thread-safe singleton using `std::mutex` + `std::deque`. Returns copies of history to prevent data races. Caps at 1000 entries with O(1) front removal.

### Camera2D

Pan (WASD/Arrows/right-drag), zoom (+/-, clamped 0.25x–4x), bounds clamping to map edges. World↔screen coordinate conversion. Visible bounds calculation for frustum culling.

### TileMap

50x50 grid with organic noise generation, 5 tile types (grass/dirt/stone/wall/water), `isWalkable` flags, `SetTile()` for dynamic editing, frustum-culled rendering.

### A* Pathfinding

8-directional movement with diagonal cost (14 vs 10), corner-cutting prevention, bounds-checked neighbor generation, flat parent array for clean path reconstruction. Empty path protection.

### Build System

Tool enum (Select/BuildWall/BuildFloor), Q/W/E hotkeys, Build Menu ImGui window, hover preview (green=walkable, red=blocked), left-click to place tiles.

### Save/Load System

nlohmann/json serialization — camera pos/zoom, world time, tilemap data, object positions. Save files stored in `saves/` directory.

## What's Next

- [ ] Minimap improvements (click to teleport camera)
- [ ] Multiple entity types with sprite sheets
- [ ] Collision detection between objects
- [ ] Entity selection box (marquee)
- [ ] Resource system (wood, stone, food inventory)
- [ ] AI behavior trees
- [ ] Performance profiler window
- [ ] Actual asset loading from .png files

## License

MIT
