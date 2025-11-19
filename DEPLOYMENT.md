# Deployment Guide

## System Requirements
- Raspberry Pi Zero W/2W
- Raspberry Pi OS Lite (64-bit recommended)
- Camera Module v2 or v3
- 16GB+ SD card
- Network connectivity

## Pre-Installation

### 1. Enable Camera
```bash
sudo raspi-config
# Navigate to: Interface Options -> Camera -> Enable
sudo reboot
```

### 2. Test Camera
```bash
libcamera-hello --list-cameras
# Should show camera detected
libcamera-hello -t 2000
# Should show 2-second preview
```

### 3. Update System
```bash
sudo apt-get update
sudo apt-get upgrade -y
```

## Installation

### Method 1: From Source
```bash
# 1. Clone repository
cd /home/pi
git clone <repository-url> camera-node
cd camera-node

# 2. Install dependencies
make setup

# 3. Build
make

# 4. Test locally
make run

# In another terminal:
curl http://localhost:8080/status

# 5. Install as service
make install

# 6. Start service
sudo systemctl start camera-node
sudo systemctl enable camera-node

# 7. Check status
sudo systemctl status camera-node
```

### Method 2: Using Install Script
```bash
cd /home/pi
git clone <repository-url> camera-node
cd camera-node
bash scripts/install.sh
```

## Configuration

### Environment Variables
Edit service file:
```bash
sudo nano /etc/systemd/system/camera-node.service
```

Add/modify Environment lines:
```ini
[Service]
Environment="NODE_ID=camera_front_left"
Environment="DATA_PATH=/home/pi/data"
Environment="API_PORT=8080"
Environment="VIDEO_WIDTH=1920"
Environment="VIDEO_HEIGHT=1080"
Environment="VIDEO_BITRATE=5000000"
```

Reload and restart:
```bash
sudo systemctl daemon-reload
sudo systemctl restart camera-node
```

### Data Directory
Create custom data directory:
```bash
sudo mkdir -p /mnt/usb/camera-data
sudo chown pi:pi /mnt/usb/camera-data
```

Update service:
```bash
sudo nano /etc/systemd/system/camera-node.service
# Change: Environment="DATA_PATH=/mnt/usb/camera-data"
```

## Multiple Cameras

### Option 1: Different Ports
Run multiple instances on different ports:

```bash
# Create separate service files
sudo cp /etc/systemd/system/camera-node.service \
        /etc/systemd/system/camera-node-front.service
sudo cp /etc/systemd/system/camera-node.service \
        /etc/systemd/system/camera-node-rear.service

# Edit each service
sudo nano /etc/systemd/system/camera-node-front.service
# Environment="NODE_ID=camera_front"
# Environment="API_PORT=8081"
# Environment="DATA_PATH=/data/front"

sudo nano /etc/systemd/system/camera-node-rear.service
# Environment="NODE_ID=camera_rear"
# Environment="API_PORT=8082"
# Environment="DATA_PATH=/data/rear"

# Start both
sudo systemctl start camera-node-front
sudo systemctl start camera-node-rear
```

### Option 2: Template Service
Create template service:
```bash
sudo nano /etc/systemd/system/camera-node@.service
```

Content:
```ini
[Unit]
Description=Camera Node %i
After=network.target

[Service]
Type=simple
User=pi
Group=pi
EnvironmentFile=/home/pi/camera-node/config-%i.env
ExecStart=/usr/local/bin/camera-node
Restart=on-failure
RestartSec=10

[Install]
WantedBy=multi-user.target
```

Create config files:
```bash
# /home/pi/camera-node/config-front.env
NODE_ID=camera_front
API_PORT=8081
DATA_PATH=/data/front

# /home/pi/camera-node/config-rear.env
NODE_ID=camera_rear
API_PORT=8082
DATA_PATH=/data/rear
```

Start instances:
```bash
sudo systemctl start camera-node@front
sudo systemctl start camera-node@rear
sudo systemctl enable camera-node@front
sudo systemctl enable camera-node@rear
```

## Monitoring

### View Logs
```bash
# Systemd journal
journalctl -u camera-node -f

# Application logs
tail -f /home/pi/data/logs/node.log

# Video process logs
tail -f /home/pi/data/logs/video.log
```

### Check Status
```bash
# Service status
sudo systemctl status camera-node

# API status
curl http://localhost:8080/status | jq

# Storage
df -h /home/pi/data
```

### Health Check Script
Create `/home/pi/check-camera.sh`:
```bash
#!/bin/bash
STATUS=$(curl -s http://localhost:8080/ready | jq -r '.ready')
if [ "$STATUS" != "true" ]; then
    echo "Camera node not ready!"
    # Send alert or restart service
    sudo systemctl restart camera-node
fi
```

Add to crontab:
```bash
crontab -e
# Check every 5 minutes
*/5 * * * * /home/pi/check-camera.sh
```

## Maintenance

### Log Rotation
Create `/etc/logrotate.d/camera-node`:
```
/home/pi/data/logs/*.log {
    daily
    rotate 7
    compress
    missingok
    notifempty
    create 0644 pi pi
}
```

### Automatic Cleanup
Add to crontab:
```bash
crontab -e
# Delete recordings older than 7 days (daily at 2 AM)
0 2 * * * find /home/pi/data/recordings/completed -mtime +7 -exec rm -rf {} \;
# Clean logs older than 30 days
0 3 * * * find /home/pi/data/logs -name "*.log" -mtime +30 -delete
```

### Backup Configuration
```bash
# Backup script
tar -czf camera-node-backup-$(date +%Y%m%d).tar.gz \
    /home/pi/camera-node \
    /etc/systemd/system/camera-node*.service \
    /home/pi/data/logs \
    --exclude=/home/pi/data/recordings
```

## Troubleshooting

### Service Won't Start
```bash
# Check logs
journalctl -u camera-node -n 50

# Check binary
ls -l /usr/local/bin/camera-node

# Test manually
/usr/local/bin/camera-node
```

### Camera Not Working
```bash
# Test camera
libcamera-hello --list-cameras
libcamera-vid -t 5000 -o test.h264

# Check permissions
sudo usermod -aG video pi

# Reboot
sudo reboot
```

### Port In Use
```bash
# Find process using port
sudo netstat -tlnp | grep 8080

# Kill process
sudo kill <PID>

# Or change port in service config
```

### Disk Full
```bash
# Check space
df -h

# Find large files
du -sh /home/pi/data/recordings/completed/*

# Delete old recordings
find /home/pi/data/recordings/completed -mtime +1 -exec rm -rf {} \;
```

## Uninstallation
```bash
cd /home/pi/camera-node
make uninstall

# Remove data (optional)
rm -rf /home/pi/data
```

## Security (Optional)

### Firewall
```bash
# Install ufw
sudo apt-get install ufw

# Allow SSH
sudo ufw allow 22

# Allow API only from local network
sudo ufw allow from 192.168.1.0/24 to any port 8080

# Enable
sudo ufw enable
```

### HTTPS (Advanced)
For HTTPS support, use nginx as reverse proxy:
```bash
sudo apt-get install nginx certbot
# Configure nginx to proxy to camera-node
# See nginx documentation for details
```

