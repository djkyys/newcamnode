# Camera Node

A lightweight video recording system for Raspberry Pi Zero with HTTP API control.

## Features

- 📹 H.264 video recording with rpicam-vid
- 🔄 Automatic MP4 conversion with ffmpeg
- ⏰ Scheduled recording support
- 🌐 RESTful HTTP API
- 💾 Storage management
- 📝 Metadata tracking with timestamps
- 🔧 Zero-config operation with sensible defaults

## Hardware Requirements

- Raspberry Pi Zero W/2W
- Camera module (v2 or v3)
- SD card with adequate space

## Quick Start

### 1. Install Dependencies

```bash
sudo apt-get update
sudo apt-get install libmicrohttpd-dev libjansson-dev ffmpeg build-essential
```

Or use the setup target:

```bash
make setup
```

### 2. Build

```bash
make
```

### 3. Run

```bash
# Local test (data in ./test_data)
make run

# Or specify data path
DATA_PATH=/home/pi/data ./build/bin/camera-node
```

### 4. Test API

```bash
curl http://localhost:8080/status
```

## Configuration

### Environment Variables

| Variable | Default | Description |
|----------|---------|-------------|
| DATA_PATH | /home/pi/data | Base directory for recordings |
| NODE_ID | camera_node | Node identifier |
| API_PORT | 8080 | HTTP API port |
| VIDEO_WIDTH | 1296 | Video width in pixels |
| VIDEO_HEIGHT | 972 | Video height in pixels |
| VIDEO_BITRATE | 3000000 | Video bitrate (bps) |
| MIN_SPACE_MB | 500 | Minimum free space (MB) |
| STOP_TIMEOUT | 5 | Graceful stop timeout (sec) |

### Example Configuration

```bash
# .env file
NODE_ID=camera_front_left
DATA_PATH=/home/pi/data
API_PORT=8080
VIDEO_WIDTH=1920
VIDEO_HEIGHT=1080
VIDEO_BITRATE=5000000
```

Load and run:

```bash
source .env
./build/bin/camera-node
```

## Installation as Service

### 1. Install

```bash
make install
```

### 2. Configure systemd service

```bash
sudo nano /etc/systemd/system/camera-node.service
# Edit Environment variables as needed
```

### 3. Start and enable

```bash
sudo systemctl start camera-node
sudo systemctl enable camera-node
sudo systemctl status camera-node
```

### 4. View logs

```bash
# Systemd journal
journalctl -u camera-node -f

# Application logs
tail -f /home/pi/data/logs/node.log
tail -f /home/pi/data/logs/video.log
```

## API Usage

See [API.md](API.md) for complete API reference.

### Basic Examples

#### Check status

```bash
curl http://localhost:8080/status
```

#### Start recording

```bash
curl -X POST http://localhost:8080/start
```

#### Stop recording

```bash
curl -X POST http://localhost:8080/stop
```

#### Schedule recording

```bash
TIMESTAMP=$(date -d '+1 minute' +%s)
curl -X POST "http://localhost:8080/start?scheduled=$TIMESTAMP"
```

#### List recordings

```bash
curl http://localhost:8080/recordings
```

## Directory Structure

```
/home/pi/data/
├── logs/
│   ├── node.log          # Application logs
│   └── video.log         # rpicam-vid/ffmpeg logs
└── recordings/
    ├── active/           # Currently recording
    │   └── session_YYYYMMDD_HHMMSS/
    │       ├── video.h264
    │       ├── timestamps.txt
    │       └── metadata.json
    └── completed/        # Finished recordings
        └── session_YYYYMMDD_HHMMSS/
            ├── video.h264
            ├── video.mp4
            ├── timestamps.txt
            └── metadata.json
```

## Metadata Format

Each recording includes a metadata.json file:

```json
{
  "session_id": "s_20250120_143022",
  "node_id": "camera_front_left",
  "start_time": 1737385822,
  "scheduled_time": 1737385800,
  "end_time": 1737385892,
  "duration": 70
}
```

## Troubleshooting

### Camera not detected

```bash
# Test camera
libcamera-hello --list-cameras

# Enable camera in raspi-config
sudo raspi-config
# -> Interface Options -> Camera
```

### Port already in use

```bash
# Change port
API_PORT=8081 ./build/bin/camera-node
```

### Insufficient storage

```bash
# Check space
df -h /home/pi/data

# Clean old recordings
find /home/pi/data/recordings/completed -mtime +7 -exec rm -rf {} \;
```

## Development

### Build and test

```bash
make clean
make
make run
```

### Test API endpoints

```bash
make test
```

## License

MIT License - See LICENSE file for details

## Support

For issues and questions, please open an issue on GitHub.

