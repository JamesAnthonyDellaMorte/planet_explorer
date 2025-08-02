cmake_minimum_required(VERSION 3.16)
project(PlanetExplorer 
    VERSION 1.0.0
    DESCRIPTION "ASCII space exploration game with procedural planets"
    LANGUAGES C
)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Set build type if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_C_FLAGS_DEBUG "-g -O0 -DDEBUG")
set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")

# Add compiler warnings
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -pedantic -Werror)
endif()

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)

# Source files
set(SOURCES
    src/main.c
    src/common.c
    src/planet.c
    src/save.c
    src/display.c
    src/game.c
)

# Create executable
add_executable(planet_explorer ${SOURCES})

# Configure target properties
target_include_directories(planet_explorer PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_TTF_INCLUDE_DIRS}
)

# Link libraries - SDL2_TTF already includes SDL2 as dependency
target_link_directories(planet_explorer PRIVATE ${SDL2_TTF_LIBRARY_DIRS})
target_link_libraries(planet_explorer ${SDL2_TTF_LIBRARIES})

# Compiler-specific compile flags  
target_compile_options(planet_explorer PRIVATE ${SDL2_CFLAGS_OTHER} ${SDL2_TTF_CFLAGS_OTHER})

# Install targets
install(TARGETS planet_explorer 
    RUNTIME DESTINATION bin
    COMPONENT Applications
)

# Install documentation
install(FILES CLAUDE.md 
    DESTINATION share/doc/planet-explorer
    COMPONENT Documentation
    OPTIONAL
)

# Create saves directory in build
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/saves)

# Custom targets
add_custom_target(run
    COMMAND ${CMAKE_BINARY_DIR}/planet_explorer
    DEPENDS planet_explorer
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running Planet Explorer"
)

add_custom_target(run-seed
    COMMAND ${CMAKE_BINARY_DIR}/planet_explorer --universe 0x44A2F8B1E9CD2217
    DEPENDS planet_explorer
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running Planet Explorer with specific seed"
)

add_custom_target(clean-saves
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/saves
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/saves
    COMMENT "Cleaning save files"
)

# Print build information
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C compiler: ${CMAKE_C_COMPILER}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")