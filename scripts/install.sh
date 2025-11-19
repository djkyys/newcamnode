#!/bin/bash
# Camera Node Installation Script
set -e

GREEN='\033[0;32m'
YELLOW='\033[0;33m'
RED='\033[0;31m'
NC='\033[0m'

echo -e "${GREEN}Camera Node Installation Script${NC}"
echo ""

# Check if running as pi user
if [ "$USER" != "pi" ]; then
    echo -e "${RED}Please run as pi user${NC}"
    exit 1
fi

# Check if camera is enabled
echo -e "${YELLOW}Checking camera...${NC}"
if ! libcamera-hello --list-cameras 2>/dev/null | grep -q "Available cameras"; then
    echo -e "${RED}Camera not detected!${NC}"
    echo "Please enable camera in raspi-config and reboot"
    exit 1
fi
echo -e "${GREEN}✓ Camera detected${NC}"

# Install dependencies
echo -e "${YELLOW}Installing dependencies...${NC}"
sudo apt-get update
sudo apt-get install -y libmicrohttpd-dev libjansson-dev ffmpeg build-essential
echo -e "${GREEN}✓ Dependencies installed${NC}"

# Build
echo -e "${YELLOW}Building camera-node...${NC}"
make clean
make
echo -e "${GREEN}✓ Build complete${NC}"

# Test
echo -e "${YELLOW}Testing build...${NC}"
if [ ! -f build/bin/camera-node ]; then
    echo -e "${RED}Build failed!${NC}"
    exit 1
fi
echo -e "${GREEN}✓ Binary created${NC}"

# Install
echo -e "${YELLOW}Installing as system service...${NC}"
make install
echo -e "${GREEN}✓ Installed${NC}"

# Create data directory
echo -e "${YELLOW}Creating data directory...${NC}"
mkdir -p /home/pi/data/{logs,recordings/{active,completed}}
echo -e "${GREEN}✓ Data directory created${NC}"

# Start service
echo -e "${YELLOW}Starting service...${NC}"
sudo systemctl start camera-node
sudo systemctl enable camera-node
sleep 2

# Check status
if sudo systemctl is-active --quiet camera-node; then
    echo -e "${GREEN}✓ Service is running${NC}"
else
    echo -e "${RED}✗ Service failed to start${NC}"
    echo "Check logs with: journalctl -u camera-node -n 50"
    exit 1
fi

# Test API
echo -e "${YELLOW}Testing API...${NC}"
if curl -s http://localhost:8080/status > /dev/null; then
    echo -e "${GREEN}✓ API is responding${NC}"
else
    echo -e "${RED}✗ API not responding${NC}"
    exit 1
fi

echo ""
echo -e "${GREEN}Installation complete!${NC}"
echo ""
echo "Service status: sudo systemctl status camera-node"
echo "View logs: journalctl -u camera-node -f"
echo "Test API: curl http://localhost:8080/status"
echo ""

