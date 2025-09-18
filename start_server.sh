#!/bin/bash

# Socket Communication Server Startup Script
# Author: Assistant
# Purpose: Start the socket communication server program

# Set color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Get script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
EXECUTABLE="$BUILD_DIR/bin/socket_comm"

echo -e "${BLUE}=== Socket Communication Server Startup Script ===${NC}"
echo

# Check if executable exists, auto-compile if not found
if [ ! -f "$EXECUTABLE" ]; then
    echo -e "${YELLOW}Executable not found, starting automatic compilation...${NC}"
    echo
    
    # Create build directory
    if [ ! -d "$BUILD_DIR" ]; then
        echo -e "${BLUE}Creating build directory: $BUILD_DIR${NC}"
        mkdir -p "$BUILD_DIR"
    fi
    
    # Enter build directory and compile
    cd "$BUILD_DIR" || {
        echo -e "${RED}Error: Cannot enter build directory $BUILD_DIR${NC}"
        exit 1
    }
    
    echo -e "${BLUE}Running cmake...${NC}"
    if ! cmake ..; then
        echo -e "${RED}Error: cmake configuration failed${NC}"
        echo -e "${YELLOW}Please check if cmake and necessary build tools are installed${NC}"
        exit 1
    fi
    
    echo -e "${BLUE}Running make...${NC}"
    if ! make; then
        echo -e "${RED}Error: compilation failed${NC}"
        echo -e "${YELLOW}Please check source code for syntax errors${NC}"
        exit 1
    fi
    
    # Return to original directory
    cd "$SCRIPT_DIR" || exit 1
    
    # Check executable again
    if [ ! -f "$EXECUTABLE" ]; then
        echo -e "${RED}Error: executable not found after compilation${NC}"
        exit 1
    fi
    
    echo -e "${GREEN}✓ Compilation successful!${NC}"
    echo
fi

# Check if port is occupied
PORT=8080
if netstat -tuln 2>/dev/null | grep -q ":$PORT "; then
    echo -e "${YELLOW}Warning: Port $PORT may be occupied${NC}"
    echo -e "${YELLOW}If startup fails, please check if other programs are using this port${NC}"
    echo
fi

echo -e "${GREEN}Starting server...${NC}"
echo -e "${BLUE}Program path: $EXECUTABLE${NC}"
echo -e "${BLUE}Listening port: $PORT${NC}"
echo
echo -e "${YELLOW}Tips: Press Ctrl+C to stop the server${NC}"
echo -e "${YELLOW}Tips: Run ./start_client.sh in another terminal to connect client${NC}"
echo
echo "========================================"

# Start server
"$EXECUTABLE" server
