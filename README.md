# Planet Explorer

A cross-platform ASCII space exploration game with procedural planet generation, written in C using SDL2.

![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Language](https://img.shields.io/badge/language-C11-orange)

## 🌌 Game Overview

Planet Explorer is a 2D ASCII-based space exploration game where you pilot a spaceship through a procedurally generated universe. Discover unique planets with different biomes, interact with their ecosystems, and leave your mark on the worlds you visit.

### Key Features

- **Procedural Universe Generation**: 64 unique planets per universe, each generated from a deterministic seed
- **6 Distinct Biomes**: Lush, Desert, Frozen, Toxic, Volcanic, and Oceanic worlds
- **Persistent Planet States**: Your actions are saved and persist between sessions
- **Real-time ASCII Graphics**: Smooth 30 FPS rendering with colored biome-specific visuals
- **Exploration Tools**: Scanning system to discover and navigate to distant planets

## 🎮 Screenshots

```
                                                                              MMMMM
                    .                                                       MMMAAAMM
                                                                          MMMAAA^^^AAM
                                                                          MAA     AAM
  .                                                                      MAA ..... AAM
                                 .                                       MA ....... AM
                                                                        MA ......... AM
                                                 .                      MA ......... AM
                                                                        MA .PX-6EA9. AM
                                                                        MA ......... AM
         .                                                              MA ......... AM
                                                                         MA ....... AM
                                                                        MAA ..... AAM
                                                                          MAA     AAM
                                          .           ^                   MMMAAA^^^AAM
                                                                            MMMAAAMM
                                                                              MMMMM

=== NEAREST: PX-6EA9  Distance: 4.20 units ===
Biome=Volcanic  Temp=62.34C  Var=0.167  Creatures: base=19 alive=19  (rocks=0 holes=0 deltas=0)
Near planet! [1]=kill [2]=rock [3]=dig [R]=reload

=== NEXT: PX-FE78  Distance: 212.04 units West ===
Biome=Toxic  Temp=41.20C

WASD=fly X=scan H=help Q=quit
```

## 🚀 Quick Start

### Prerequisites

Make sure you have the required dependencies installed:

**macOS (using Homebrew):**
```bash
brew install cmake sdl2 sdl2_ttf pkg-config
```

**Ubuntu/Debian:**
```bash
sudo apt install cmake libsdl2-dev libsdl2-ttf-dev pkg-config build-essential
```

**Fedora:**
```bash
sudo dnf install cmake SDL2-devel SDL2_ttf-devel pkgconfig gcc
```

### Build and Run

**Quick build:**
```bash
git clone <repository-url>
cd planet-explorer
./build.sh
```

**Manual build:**
```bash
mkdir build && cd build
cmake ..
make -j4
./planet_explorer
```

## 🎯 Game Controls

| Key | Action |
|-----|--------|
| **W/A/S/D** | Move spaceship (ship rotates to face direction) |
| **X** | Scan planets (cycles through all planets in universe) |
| **1** | Kill animal (when near a planet) |
| **2** | Add rock (when near a planet) |
| **3** | Dig hole (when near a planet) |
| **R** | Reload nearest planet (regenerate and reapply changes) |
| **H** | Toggle help display |
| **Q/Esc** | Quit game |

## 🪐 Planet System

### Biomes

Each planet belongs to one of six biome types, each with unique characteristics:

- **🌱 Lush**: Green worlds with abundant vegetation (20-25°C)
- **🏜️ Desert**: Sandy worlds with extreme heat (40-50°C)  
- **❄️ Frozen**: Ice worlds with sub-zero temperatures (-35 to -25°C)
- **☢️ Toxic**: Hazardous worlds with dangerous atmospheres (33-43°C)
- **🌋 Volcanic**: Molten worlds with extreme heat (55-65°C)
- **🌊 Oceanic**: Water worlds with moderate temperatures (7-17°C)

### Planet Interaction

When you approach within 8 units of a planet, you can:
- **Kill animals** - Reduce the creature population
- **Add rocks** - Place geological features
- **Dig holes** - Modify the terrain

All changes are saved per-planet and persist between game sessions.

## 🏗️ Project Structure

```
├── src/          # Source files
│   ├── main.c    # Entry point and main game loop
│   ├── common.c  # Utility functions (RNG, hash)
│   ├── planet.c  # Planet generation and universe management
│   ├── save.c    # Save/load system for persistent planet modifications
│   ├── display.c # SDL2 rendering and ASCII display
│   └── game.c    # Game state management and input handling
├── include/      # Header files
├── build/        # Build artifacts (created during compilation)
├── saves/        # Planet modification files (created during gameplay)
├── CMakeLists.txt
├── build.sh      # Convenient build script
└── README.md
```

## 🔧 Development

### Building for Debug

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j4
```

### Custom Universe Seeds

Generate reproducible universes with specific seeds:

```bash
./planet_explorer --universe 0x44A2F8B1E9CD2217
```

### Available Make Targets

```bash
make run           # Run with random seed
make run-seed      # Run with specific seed  
make clean-saves   # Remove all save files
sudo make install  # Install system-wide
```

## 🏛️ Architecture

The game is built with a modular architecture:

- **Planet Generation**: Deterministic procedural generation using xorshift64 RNG
- **Save System**: Delta-based action logging with integrity checking
- **Display System**: SDL2-based rendering with ASCII character output
- **Game State**: Centralized state management with clean input handling

## 🐛 Troubleshooting

**Build Issues:**
- Ensure all dependencies are installed
- Try `rm -rf build` and rebuild
- Check that pkg-config can find SDL2: `pkg-config --libs sdl2`

**Runtime Issues:**
- Make sure you're running from a directory where `saves/` can be created
- Check font availability (the game tries multiple fallback fonts)

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## 🙏 Acknowledgments

- SDL2 library for cross-platform graphics and input
- The ASCII art community for inspiration
- Dwarf Fortress for pioneering ASCII-based games

---

**Happy exploring!** 🚀✨