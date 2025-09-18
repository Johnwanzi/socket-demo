#!/bin/bash

# Socket Communication Client Startup Script
# Author: Assistant
# Purpose: Start the socket communication client program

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

echo -e "${BLUE}=== Socket Communication Client Startup Script ===${NC}"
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

# Check if server is running
PORT=8080
SERVER_RUNNING=false

if netstat -tuln 2>/dev/null | grep -q ":$PORT "; then
    SERVER_RUNNING=true
    echo -e "${GREEN}✓ Server detected running (port $PORT)${NC}"
else
    echo -e "${YELLOW}⚠ Server not detected running${NC}"
    echo -e "${YELLOW}Please make sure to run ./start_server.sh first${NC}"
fi

echo
echo -e "${GREEN}Starting client...${NC}"
echo -e "${BLUE}Program path: $EXECUTABLE${NC}"
echo -e "${BLUE}Connection address: 127.0.0.1:$PORT${NC}"
echo
echo -e "${YELLOW}Usage instructions:${NC}"
echo -e "${YELLOW}  - Type messages and press Enter to send to server${NC}"
echo -e "${YELLOW}  - Type 'quit' to exit client${NC}"
echo -e "${YELLOW}  - Press Ctrl+C to force exit${NC}"
echo
echo "========================================"

# If server not running, ask if continue
if [ "$SERVER_RUNNING" = false ]; then
    echo -e "${YELLOW}Server seems not running, do you still want to start client? (y/N)${NC}"
    read -r response
    case "$response" in
        [yY][eE][sS]|[yY])
            echo -e "${YELLOW}Continuing to start client...${NC}"
            ;;
        *)
            echo -e "${RED}Client startup cancelled${NC}"
            echo -e "${YELLOW}Please run: ./start_server.sh first${NC}"
            exit 1
            ;;
    esac
fi

# Start client
"$EXECUTABLE" client
