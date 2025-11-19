# Camera Node API Reference

Base URL: `http://localhost:8080`

All responses are JSON format.

---

## Endpoints

### GET /ready

Check if system is ready to start a new recording.

**Response 200 OK:**

```json
{
  "ready": true,
  "state": "idle"
}
```

**Response 200 OK (Busy):**

```json
{
  "ready": false,
  "state": "recording",
  "session_id": "s_20250120_143022",
  "duration": 45
}
```

**States:**

- `idle` - Ready for new recording
- `recording` - Currently recording
- `converting` - Converting H264 to MP4
- `scheduled` - Recording scheduled for future

---

### GET /status

Get current system status.

**Response 200 OK:**

```json
{
  "state": "idle",
  "recording": false,
  "storage": {
    "total_mb": 30000,
    "free_mb": 15000,
    "used_percent": 50
  }
}
```

**Response 200 OK (Recording):**

```json
{
  "state": "recording",
  "recording": true,
  "session_id": "s_20250120_143022",
  "duration": 45,
  "storage": {
    "total_mb": 30000,
    "free_mb": 14500,
    "used_percent": 52
  }
}
```

---

### GET /recordings

List all completed recordings.

**Response 200 OK:**

```json
{
  "count": 2,
  "recordings": [
    {
      "session_id": "s_20250120_143022",
      "node_id": "camera_front",
      "start_time": 1737385822,
      "end_time": 1737385892,
      "duration": 70,
      "h264_size": 15728640,
      "mp4_size": 15200000,
      "has_mp4": true
    },
    {
      "session_id": "s_20250120_120000",
      "node_id": "camera_front",
      "start_time": 1737378000,
      "end_time": 1737378120,
      "duration": 120,
      "h264_size": 26214400,
      "mp4_size": 25600000,
      "has_mp4": true
    }
  ]
}
```

---

### POST /start

Start recording immediately or schedule for later.

**Parameters:**

| Parameter | Type | Required | Description |
|-----------|------|----------|-------------|
| session_id | string | No | Custom session ID (auto-generated if omitted) |
| scheduled | integer | No | Unix timestamp for scheduled start |

**Immediate Recording:**

Request:

```bash
curl -X POST http://localhost:8080/start
```

Response 200 OK:

```json
{
  "status": "started",
  "session_id": "s_20250120_143022"
}
```

**Scheduled Recording:**

Request:

```bash
TIMESTAMP=$(date -d '+1 hour' +%s)
curl -X POST "http://localhost:8080/start?scheduled=$TIMESTAMP&session_id=my_recording"
```

Response 200 OK:

```json
{
  "status": "scheduled",
  "session_id": "my_recording"
}
```

**Error Responses:**

400 Bad Request - Invalid parameters:

```json
{
  "error": "Scheduled time is in the past"
}
```

409 Conflict - System busy:

```json
{
  "error": "System is busy"
}
```

507 Insufficient Storage:

```json
{
  "error": "Insufficient disk space"
}
```

---

### POST /stop

Stop current recording.

**Request:**

```bash
curl -X POST http://localhost:8080/stop
```

**Response 200 OK:**

```json
{
  "status": "stopped"
}
```

**Error Responses:**

400 Bad Request:

```json
{
  "error": "Not currently recording"
}
```

---

### DELETE /scheduled

Cancel scheduled recording.

**Request:**

```bash
curl -X DELETE http://localhost:8080/scheduled
```

**Response 200 OK:**

```json
{
  "status": "cancelled"
}
```

**Error Responses:**

400 Bad Request:

```json
{
  "error": "No scheduled recording"
}
```

---

### DELETE /recordings/{session_id}

Delete a completed recording.

**Request:**

```bash
curl -X DELETE http://localhost:8080/recordings/s_20250120_143022
```

**Response 200 OK:**

```json
{
  "status": "deleted"
}
```

**Error Responses:**

404 Not Found:

```json
{
  "error": "Recording not found"
}
```

---

## Error Codes

| Code | Meaning |
|------|---------|
| 200 | Success |
| 400 | Bad Request (invalid parameters) |
| 404 | Not Found |
| 409 | Conflict (system busy) |
| 500 | Internal Server Error |
| 507 | Insufficient Storage |

---

## Examples

### Complete Recording Workflow

```bash
# 1. Check if ready
curl http://localhost:8080/ready

# 2. Start recording
curl -X POST http://localhost:8080/start

# 3. Check status while recording
curl http://localhost:8080/status

# 4. Wait some time...
sleep 60

# 5. Stop recording
curl -X POST http://localhost:8080/stop

# 6. Wait for conversion
sleep 10

# 7. List recordings
curl http://localhost:8080/recordings

# 8. Download video (use session_id from step 7)
# Access via file system or add download endpoint
```

### Scheduled Recording

```bash
# Schedule for tomorrow at 2 PM
TOMORROW_2PM=$(date -d 'tomorrow 14:00' +%s)
curl -X POST "http://localhost:8080/start?scheduled=$TOMORROW_2PM&session_id=scheduled_recording"

# Check scheduled recording
curl http://localhost:8080/status

# Cancel if needed
curl -X DELETE http://localhost:8080/scheduled
```

### Storage Management

```bash
# Check storage
curl http://localhost:8080/status | jq '.storage'

# List all recordings
curl http://localhost:8080/recordings | jq '.recordings[].session_id'

# Delete old recordings
for id in $(curl -s http://localhost:8080/recordings | jq -r '.recordings[].session_id'); do
  curl -X DELETE http://localhost:8080/recordings/$id
done
```

