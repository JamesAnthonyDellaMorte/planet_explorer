#!/bin/bash

# Build script for Planet Explorer
set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Building Planet Explorer...${NC}"

# Create build directory
if [ ! -d "build" ]; then
    echo -e "${YELLOW}Creating build directory...${NC}"
    mkdir build
fi

# Configure and build
cd build
echo -e "${YELLOW}Configuring with CMake...${NC}"
cmake .. -DCMAKE_BUILD_TYPE=Release

echo -e "${YELLOW}Building...${NC}"
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

if [ $? -eq 0 ]; then
    echo -e "${GREEN}Build successful!${NC}"
    echo -e "${GREEN}Executable: ${PWD}/planet_explorer${NC}"
    echo -e "${YELLOW}Run with: ${PWD}/planet_explorer${NC}"
else
    echo -e "${RED}Build failed!${NC}"
    exit 1
fi