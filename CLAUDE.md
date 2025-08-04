# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Structure

```
├── src/          # Source files
│   ├── main.c    # Entry point and main game loop
│   ├── common.c  # Utility functions (RNG, hash)
│   ├── planet.c  # Planet generation and universe management
│   ├── save.c    # Save/load system for persistent planet modifications
│   ├── display.c # SDL2 rendering and ASCII display
│   └── game.c    # Game state management and input handling
├── include/      # Header files
│   ├── common.h  # Common utilities and configuration
│   ├── planet.h  # Planet and universe types/functions
│   ├── save.h    # Save system interface
│   ├── display.h # Display and rendering interface
│   └── game.h    # Game state and main functions
├── build/        # Build artifacts (created during compilation)
├── cmake/        # CMake modules and find scripts
├── saves/        # Planet modification files (created during gameplay)
├── CMakeLists.txt # Main CMake configuration
├── build.sh      # Convenient build script
├── .gitignore    # Git ignore patterns
└── README.md     # Public documentation
```

## Build and Run Commands

The project uses CMake for cross-platform building.

**Quick build (recommended):**
```bash
./build.sh
```

**Manual CMake build:**
```bash
# Create and enter build directory
mkdir build && cd build

# Configure (Release build)
cmake ..

# Or configure for Debug build
cmake .. -DCMAKE_BUILD_TYPE=Debug

# Build
make -j4

# Or use cmake to build
cmake --build .
```

**Run the program:**
```bash
# From build directory:
./planet_explorer

# Or with specific universe seed:
./planet_explorer --universe 0x44A2F8B1E9CD2217

# Or use CMake targets:
make run           # Run with random seed
make run-seed      # Run with specific seed
```

**Install system-wide:**
```bash
sudo make install
# Installs to /usr/local/bin by default
```

**Clean build:**
```bash
make clean         # Remove build artifacts
make clean-saves   # Remove save files (careful!)
rm -rf build       # Complete clean
```

## Code Style and Conventions

### Type Aliases
This project uses type aliases for all primitive types to improve code clarity and consistency. **ALWAYS use these type aliases instead of standard C types:**

```c
// Integer types
u32  // uint32_t (primary seed/hash type)
i32  // int32_t
u16  // uint16_t
i16  // int16_t
u8   // uint8_t
i8   // int8_t

// Floating point types
f32  // float
f64  // double
```

**Note**: This project uses 32-bit seeds and hashing with `xorshift32()` and `fnv1a32()` for better performance and memory efficiency.

**Examples:**
```c
// CORRECT:
i32 count = 0;
f32 distance = 10.5f;
u32 seed = 0x12345678;

// INCORRECT - DO NOT USE:
int count = 0;
float distance = 10.5f;
unsigned long long seed = 0x12345678;
```

All type aliases are defined in `include/common.h`. When adding new code or modifying existing code, ensure you use these aliases consistently.

## Architecture Overview

This is an SDL2-based ASCII space exploration game written in modular C. The game features:

### Core Systems

1. **Planet Generation System** (`planet.c`): Deterministic procedural generation using xorshift64 RNG
   - 6 biome types: Lush, Desert, Frozen, Toxic, Volcanic, Oceanic
   - Unique characteristics: temperature, terrain variance, creature count
   - Consistent seed-based regeneration

2. **Save System** (`save.c`): Persistent planet modifications
   - Delta-based action logging (kill/add/dig operations)
   - Seed verification for data integrity
   - Per-planet save files in `./saves/` directory

3. **Display System** (`display.c`): SDL2-based ASCII rendering
   - Colored biome-specific planet visuals
   - Real-time HUD with planet information
   - Smooth 30 FPS rendering without terminal flickering

4. **Game State Management** (`game.c`): Input handling and game logic
   - Ship movement and orientation
   - Planet interaction system
   - Scan functionality for exploration

### Dependencies

- **CMake** 3.16+ (build system)
- **SDL2** (graphics and windowing)
- **SDL2_ttf** (font rendering)
- **pkg-config** (dependency detection)
- Standard C libraries

**Installation on macOS:**
```bash
brew install cmake sdl2 sdl2_ttf pkg-config
```

**Installation on Ubuntu/Debian:**
```bash
sudo apt install cmake libsdl2-dev libsdl2-ttf-dev pkg-config build-essential
```

**Installation on Fedora:**
```bash
sudo dnf install cmake SDL2-devel SDL2_ttf-devel pkgconfig gcc
```

### Game Controls
- **W/A/S/D**: Move spaceship (ship rotates to face direction)
- **X**: Scan planets (cycles through all planets)
- **1/2/3**: When near a planet: kill animal / add rock / dig hole
- **R**: Reload nearest planet
- **H**: Toggle help display
- **Q/ESC**: Quit game

The modular design separates concerns clearly, making the codebase maintainable and extensible.

## Recent Improvements

- **CMake Build System**: Modern cross-platform build system replacing Make
- **Build Script**: Convenient `./build.sh` script with colored output
- **Clean Linking**: Fixed duplicate library warnings in CMake configuration
- **Documentation**: Comprehensive README.md for public documentation
- **Git Integration**: Proper .gitignore for CMake projects

## Development Notes

- The project builds cleanly without warnings when using the CMake configuration
- SDL2_ttf automatically provides SDL2 dependency, so explicit SDL2 linking is not needed
- All builds are out-of-source in the `build/` directory
- The build system supports both Debug and Release configurations
- Custom CMake targets provide convenient shortcuts for running and testing