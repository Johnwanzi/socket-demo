#!/bin/bash

# Socket communication process and port cleanup script
# Author: Assistant
# Purpose: Clean up all socket_comm related processes and port usage

# Set color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Project port
PORT=8080

echo -e "${BLUE}=== Socket Communication Cleanup Script ===${NC}"
echo

# 1. Check and display current socket_comm processes
echo -e "${YELLOW}1. Checking current socket_comm processes...${NC}"
PROCESSES=$(ps aux | grep socket_comm | grep -v grep | grep -v cleanup.sh)
if [ -n "$PROCESSES" ]; then
    echo -e "${RED}Found the following socket_comm processes:${NC}"
    echo "$PROCESSES"
    echo
else
    echo -e "${GREEN}✓ No socket_comm processes found${NC}"
fi

# 2. Check port usage
echo -e "${YELLOW}2. Checking port $PORT usage...${NC}"
PORT_USAGE=$(netstat -tuln | grep ":$PORT ")
if [ -n "$PORT_USAGE" ]; then
    echo -e "${RED}Port $PORT is occupied:${NC}"
    echo "$PORT_USAGE"
    echo
    
    # Display detailed port usage information
    echo -e "${YELLOW}Detailed port usage information:${NC}"
    lsof -i:$PORT 2>/dev/null || echo "Unable to get detailed information"
    echo
else
    echo -e "${GREEN}✓ Port $PORT is available${NC}"
fi

# 3. Clean up socket_comm processes
echo -e "${YELLOW}3. Cleaning up socket_comm processes...${NC}"
PIDS=$(pgrep -f socket_comm)
if [ -n "$PIDS" ]; then
    echo -e "${BLUE}Terminating processes: $PIDS${NC}"
    pkill -f socket_comm
    sleep 2
    
    # Check if there are any remaining processes
    REMAINING_PIDS=$(pgrep -f socket_comm)
    if [ -n "$REMAINING_PIDS" ]; then
        echo -e "${RED}Processes still remaining, force terminating: $REMAINING_PIDS${NC}"
        pkill -9 -f socket_comm
        sleep 1
    fi
    
    echo -e "${GREEN}✓ socket_comm processes have been cleaned up${NC}"
else
    echo -e "${GREEN}✓ No socket_comm processes need to be cleaned up${NC}"
fi

# 4. Clean up port usage
echo -e "${YELLOW}4. Cleaning up port $PORT usage...${NC}"
PORT_PIDS=$(lsof -ti:$PORT 2>/dev/null)
if [ -n "$PORT_PIDS" ]; then
    echo -e "${BLUE}Terminating processes occupying the port: $PORT_PIDS${NC}"
    echo "$PORT_PIDS" | xargs kill -9 2>/dev/null || true
    sleep 1
    echo -e "${GREEN}✓ Port $PORT has been cleaned up${NC}"
else
    echo -e "${GREEN}✓ Port $PORT is not occupied${NC}"
fi

# 5. Verify cleanup results
echo -e "${YELLOW}5. Verifying cleanup results...${NC}"

# Check processes
FINAL_PROCESSES=$(pgrep -f socket_comm)
if [ -z "$FINAL_PROCESSES" ]; then
    echo -e "${GREEN}✓ All socket_comm processes have been cleaned up${NC}"
else
    echo -e "${RED}❌ socket_comm processes still remaining: $FINAL_PROCESSES${NC}"
fi

# Check port
FINAL_PORT=$(netstat -tuln | grep ":$PORT ")
if [ -z "$FINAL_PORT" ]; then
    echo -e "${GREEN}✓ Port $PORT has been released${NC}"
else
    echo -e "${RED}❌ Port $PORT is still occupied${NC}"
    echo "$FINAL_PORT"
fi

echo
echo -e "${BLUE}=== Cleanup Complete ===${NC}"

# 6. Display usage suggestions
echo -e "${YELLOW}Usage suggestions:${NC}"
echo "  - After cleanup, you can restart the server: ./start_server.sh"
echo "  - Or run directly: ./build/bin/socket_comm server"
echo "  - If problems persist, please check firewall settings"
echo

# 7. Optional: Display system resource usage
if command -v ss >/dev/null 2>&1; then
    echo -e "${YELLOW}Current TCP connection status statistics:${NC}"
    ss -s | grep TCP || echo "Unable to get TCP statistics"
fi
