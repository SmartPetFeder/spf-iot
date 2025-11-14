# MQTT Integration Guide - PetFeeder

## Overview

This guide explains how to add **MQTT (Message Queuing Telemetry Transport)** cloud connectivity to your PetFeeder, enabling:

✅ **Real-time status updates** - Monitor device status remotely
✅ **Remote commands** - Control feeder from anywhere
✅ **Cloud integration** - Connect to IoT platforms (AWS IoT, Azure, etc.)
✅ **Mobile app backend** - Build custom apps
✅ **Data analytics** - Track feeding patterns over time
✅ **Offline buffering** - Messages queue when disconnected
✅ **Multiple device management** - Control fleet of feeders

## What is MQTT?

MQTT is a lightweight pub/sub messaging protocol perfect for IoT:

```
┌─────────────┐         ┌──────────────┐         ┌─────────────┐
│             │ Publish │              │Subscribe│             │
│  PetFeeder  ├────────►│ MQTT Broker  │◄────────┤  Your App   │
│   Device    │         │   (Server)   │         │  (Mobile)   │
│             │◄────────┤              ├────────►│             │
└─────────────┘Subscribe└──────────────┘ Publish └─────────────┘
```

**Benefits:**
- ⚡ Low bandwidth (bytes per message)
- 🔌 Persistent connections
- 📡 Real-time updates
- 🔄 Automatic reconnection
- 📦 Quality of Service (QoS) levels

## Prerequisites

### Hardware
- Arduino Nano ESP32 with WiFi working
- All sensors and servo connected

### Software
**Required Arduino Libraries:**
- PubSubClient (MQTT client)
- ArduinoJson (JSON parsing)
- All libraries from version 4

**Install via Arduino Library Manager:**
```
Sketch > Include Library > Manage Libraries
Search: "PubSubClient" by Nick O'Leary
Search: "ArduinoJson" by Benoit Blanchon
```

### MQTT Broker
Choose one:

| Option | Difficulty | Cost | Best For |
|--------|-----------|------|----------|
| **Local Mosquitto** | Easy | Free | Testing, local network |
| **HiveMQ Cloud** | Easy | Free tier | Quick start, cloud |
| **AWS IoT Core** | Medium | Free tier | Production, scaling |
| **Azure IoT Hub** | Medium | Free tier | Enterprise integration |
| **Self-hosted** | Hard | Free | Full control |

## Quick Start

### Option 1: Local Mosquitto Broker (Recommended for Testing)

#### Install Mosquitto

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install mosquitto mosquitto-clients
sudo systemctl enable mosquitto
sudo systemctl start mosquitto
```

**macOS:**
```bash
brew install mosquitto
brew services start mosquitto
```

**Windows:**
Download installer from: https://mosquitto.org/download/

#### Configure Mosquitto

Edit `/etc/mosquitto/mosquitto.conf`:

```conf
listener 1883
allow_anonymous true
```

Restart:
```bash
sudo systemctl restart mosquitto
```

#### Find Your Broker IP

```bash
# Linux/Mac
hostname -I

# Windows
ipconfig
```

Example: `192.168.1.100`

### Option 2: HiveMQ Cloud (Free Tier)

1. Go to https://www.hivemq.com/mqtt-cloud-broker/
2. Click "Try for Free"
3. Create account
4. Create cluster (free tier)
5. Note credentials:
   - **Broker:** `your-cluster.hivemq.cloud`
   - **Port:** `8883` (TLS) or `1883`
   - **Username:** Generated
   - **Password:** Generated

### Option 3: AWS IoT Core

See AWS IoT Core section below for detailed setup.

## Configuration

### Step 1: Upload MQTT Firmware

1. Open Arduino IDE
2. Open `IOT/code/5_petfeeder_mqtt.ino`
3. Install required libraries:
   - PubSubClient
   - ArduinoJson
4. Upload to Nano ESP32

### Step 2: Configure via BLE

1. Open **nRF Connect** app
2. Scan and connect to `PetFeeder-XXXXXX`
3. Find service `4fafc201...`
4. You'll see **8 characteristics** now (4 new for MQTT):

#### WiFi Configuration (Required)

| Characteristic | UUID | Value |
|----------------|------|-------|
| WiFi SSID | `beb5483e...` | Your network name |
| WiFi Password | `1c95d5e3...` | Your network password |

#### MQTT Configuration (Required)

| Characteristic | UUID | Value | Example |
|----------------|------|-------|---------|
| MQTT Broker | `2d71f5a1...` | Broker hostname/IP | `192.168.1.100` or `broker.hivemq.com` |
| MQTT Port | `3e82f6b2...` | Port number | `1883` (standard) or `8883` (TLS) |
| MQTT User | `4f93g7c3...` | Username (optional) | `petfeeder_user` or blank |
| MQTT Pass | `5ga4h8d4...` | Password (optional) | `secret123` or blank |

#### Control

| Characteristic | UUID | Command |
|----------------|------|---------|
| Status | `d8de624e...` | Read status updates |
| Control | `a3c87500...` | Write `CONNECT` to connect |

### Step 3: BLE Configuration Example

**Example: Local Mosquitto (no auth)**

1. Write to MQTT Broker: `192.168.1.100`
2. Write to MQTT Port: `1883`
3. Leave MQTT User empty
4. Leave MQTT Pass empty
5. Write WiFi credentials
6. Write `CONNECT` to Control

**Example: HiveMQ Cloud (with auth)**

1. Write to MQTT Broker: `abc123.hivemq.cloud`
2. Write to MQTT Port: `8883`
3. Write to MQTT User: `your-username`
4. Write to MQTT Pass: `your-password`
5. Write WiFi credentials
6. Write `CONNECT` to Control

### Step 4: Verify Connection

Open Serial Monitor (115200 baud):

```
✓ WiFi connected
IP: 192.168.1.105
Connecting MQTT: 192.168.1.100:1883
✓ MQTT connected
✓ Subscribed to commands
✓ Status published
✓ Alert published

Ready!
```

## MQTT Topic Structure

All topics follow this pattern:
```
petfeeder/{device_id}/{topic}
```

Example device ID: `A1B2C3D4E5F6`

### Published Topics (Device → Cloud)

#### 1. Status Topic

**Topic:** `petfeeder/A1B2C3D4E5F6/status`
**Frequency:** Every 30 seconds
**QoS:** 0

**Payload:**
```json
{
  "device": "A1B2C3D4E5F6",
  "name": "PetFeeder-D4E5F6",
  "status": "online",
  "uptime": 3600,
  "timestamp": "2025-11-13T14:30:00Z",
  "wifi": {
    "rssi": -45,
    "ip": "192.168.1.105"
  },
  "mqtt": {
    "connected": true
  },
  "feedings": {
    "total": 42,
    "manual": 30,
    "auto": 12,
    "last": 120
  },
  "config": {
    "servingTime": 1400
  },
  "stats": {
    "mqttCommands": 5
  }
}
```

#### 2. Feeding Event Topic

**Topic:** `petfeeder/A1B2C3D4E5F6/feeding`
**Trigger:** Every feeding event
**QoS:** 0

**Payload:**
```json
{
  "device": "A1B2C3D4E5F6",
  "type": "manual",
  "amount": 1400,
  "timestamp": "2025-11-13T14:30:00Z",
  "total": 43
}
```

**Types:**
- `manual` - Button press
- `web` - Web interface
- `remote` - MQTT command
- `auto` - 12-hour timer

#### 3. Alert Topic

**Topic:** `petfeeder/A1B2C3D4E5F6/alert`
**Trigger:** Alerts and errors
**QoS:** 0

**Payload:**
```json
{
  "device": "A1B2C3D4E5F6",
  "type": "info",
  "message": "Device online",
  "timestamp": "2025-11-13T14:30:00Z"
}
```

**Alert Types:**
- `info` - Informational
- `warning` - Warnings
- `error` - Errors

#### 4. Last Will and Testament (LWT)

**Topic:** `petfeeder/A1B2C3D4E5F6/lwt`
**Trigger:** Unexpected disconnect
**QoS:** 1 (retained)

**Payload:**
```json
{
  "status": "offline",
  "device": "A1B2C3D4E5F6"
}
```

### Subscribed Topics (Cloud → Device)

#### 1. Command Topic

**Topic:** `petfeeder/A1B2C3D4E5F6/command`
**QoS:** 1

**Commands:**

**Dispense Food:**
```json
{
  "action": "dispense",
  "amount": 1400
}
```

**Buzz Servo:**
```json
{
  "action": "buzz"
}
```

**Request Status:**
```json
{
  "action": "status"
}
```

#### 2. Config Topic

**Topic:** `petfeeder/A1B2C3D4E5F6/config`
**QoS:** 1

**Update Serving Time:**
```json
{
  "servingTime": 1600
}
```

## Testing MQTT

### Method 1: MQTT Explorer (GUI - Recommended)

**Download:** http://mqtt-explorer.com/

1. Open MQTT Explorer
2. Click "+" to add connection
3. Name: `PetFeeder Local`
4. Protocol: `mqtt://`
5. Host: `192.168.1.100` (your broker)
6. Port: `1883`
7. Click "CONNECT"

**View Messages:**
- Expand `petfeeder` → `[device_id]`
- See real-time status updates
- View feeding events

**Send Command:**
1. Click on `petfeeder/A1B2C3D4E5F6/command`
2. In "Publish" section, enter:
   ```json
   {"action":"dispense","amount":1400}
   ```
3. Click "PUBLISH"
4. Watch feeder dispense!

### Method 2: Mosquitto CLI

**Subscribe to all topics:**
```bash
mosquitto_sub -h 192.168.1.100 -t "petfeeder/#" -v
```

**Subscribe to specific device:**
```bash
mosquitto_sub -h 192.168.1.100 -t "petfeeder/A1B2C3D4E5F6/status" -v
```

**Send dispense command:**
```bash
mosquitto_pub -h 192.168.1.100 \
  -t "petfeeder/A1B2C3D4E5F6/command" \
  -m '{"action":"dispense","amount":1400}'
```

**Update config:**
```bash
mosquitto_pub -h 192.168.1.100 \
  -t "petfeeder/A1B2C3D4E5F6/config" \
  -m '{"servingTime":1600}'
```

### Method 3: Python Script

```python
import paho.mqtt.client as mqtt
import json

BROKER = "192.168.1.100"
DEVICE_ID = "A1B2C3D4E5F6"

def on_connect(client, userdata, flags, rc):
    print(f"Connected: {rc}")
    client.subscribe(f"petfeeder/{DEVICE_ID}/#")

def on_message(client, userdata, msg):
    print(f"{msg.topic}: {msg.payload.decode()}")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.connect(BROKER, 1883, 60)

# Send command
command = {"action": "dispense", "amount": 1400}
client.publish(f"petfeeder/{DEVICE_ID}/command", json.dumps(command))

client.loop_forever()
```

## Offline Message Queue

The device buffers up to **20 messages** when MQTT is offline:

```
WiFi OK, MQTT Offline → Messages queue
                       ↓
MQTT Reconnects → Queue processes automatically
                ↓
All buffered messages published
```

**Serial Monitor:**
```
⚠ MQTT reconnecting...
✗ MQTT failed, rc=-2
✓ Queued (1)
✓ Queued (2)
...
✓ MQTT connected
✓ Queue sent (19 left)
✓ Queue sent (18 left)
...
```

## AWS IoT Core Integration

### Setup AWS IoT Core

1. **Create Thing**
   ```bash
   aws iot create-thing --thing-name PetFeeder-A1B2C3D4E5F6
   ```

2. **Create & Download Certificates**
   - Download: device certificate
   - Download: private key
   - Download: root CA

3. **Create Policy**
   ```json
   {
     "Version": "2012-10-17",
     "Statement": [{
       "Effect": "Allow",
       "Action": ["iot:*"],
       "Resource": ["*"]
     }]
   }
   ```

4. **Get Endpoint**
   ```bash
   aws iot describe-endpoint --endpoint-type iot:Data-ATS
   ```
   Example: `a1b2c3d4e5f6.iot.us-east-1.amazonaws.com`

### Configure Device for AWS IoT

**Note:** Standard PubSubClient doesn't support TLS easily on ESP32.

**Options:**
1. Use AWS IoT SDK for Arduino (recommended)
2. Use WiFiClientSecure + certificates
3. Use IoT Core MQTT bridge

**Basic AWS IoT Topics:**
```
$aws/things/PetFeeder-A1B2C3D4E5F6/shadow/update
petfeeder/A1B2C3D4E5F6/status
```

## Mobile App Integration Example

### Node.js Backend

```javascript
const mqtt = require('mqtt');
const express = require('express');

const app = express();
const client = mqtt.connect('mqtt://192.168.1.100:1883');

client.on('connect', () => {
    console.log('MQTT Connected');
    client.subscribe('petfeeder/+/status');
    client.subscribe('petfeeder/+/feeding');
});

client.on('message', (topic, message) => {
    const data = JSON.parse(message.toString());
    console.log(`${topic}:`, data);
    // Store in database, send push notification, etc.
});

// API endpoint to trigger feeding
app.post('/feed/:deviceId', (req, res) => {
    const { deviceId } = req.params;
    const command = {
        action: 'dispense',
        amount: 1400
    };

    client.publish(
        `petfeeder/${deviceId}/command`,
        JSON.stringify(command)
    );

    res.json({ success: true });
});

app.listen(3000, () => {
    console.log('API running on port 3000');
});
```

### React Native App

```javascript
import mqtt from 'react-native-mqtt';

const BROKER = 'mqtt://192.168.1.100:1883';
const DEVICE_ID = 'A1B2C3D4E5F6';

// Connect
const client = mqtt.connect(BROKER);

client.on('connect', () => {
    console.log('Connected');
    client.subscribe(`petfeeder/${DEVICE_ID}/status`);
});

client.on('message', (topic, message) => {
    const data = JSON.parse(message);
    updateUI(data);
});

// Feed pet button
function feedPet() {
    const command = {
        action: 'dispense',
        amount: 1400
    };

    client.publish(
        `petfeeder/${DEVICE_ID}/command`,
        JSON.stringify(command)
    );
}
```

## Troubleshooting

### MQTT Connection Failed

**Symptom:** `✗ MQTT failed, rc=-2`

**Solutions:**
1. ✅ Verify broker IP/hostname correct
2. ✅ Check port (1883 for non-TLS, 8883 for TLS)
3. ✅ Ensure broker is running: `sudo systemctl status mosquitto`
4. ✅ Check firewall: `sudo ufw allow 1883`
5. ✅ Test broker: `mosquitto_sub -h 192.168.1.100 -t test`
6. ✅ Verify credentials if using authentication

**Error Codes:**
- `-2` - Network failed
- `-4` - Timeout
- `5` - Authentication failed

### Messages Not Received

**Symptom:** No messages in MQTT Explorer

**Solutions:**
1. ✅ Check device is publishing: Serial Monitor shows "✓ Status published"
2. ✅ Verify subscribed to correct topic
3. ✅ Use wildcard: `petfeeder/#`
4. ✅ Check device ID matches
5. ✅ Ensure QoS levels compatible

### Commands Not Working

**Symptom:** Publish command but device doesn't respond

**Solutions:**
1. ✅ Verify JSON format correct
2. ✅ Check topic matches device ID
3. ✅ Ensure device subscribed: Serial shows "✓ Subscribed"
4. ✅ Watch Serial Monitor for ">>> MQTT:" messages
5. ✅ Test with known-good command first

### Offline Queue Full

**Symptom:** `⚠ Queue full, dropping oldest`

**Solutions:**
1. ✅ Fix MQTT connection issue (queue drains when online)
2. ✅ Reduce status publish frequency
3. ✅ Increase `MAX_QUEUE_SIZE` in code (default 20)

### TLS/SSL Issues

**Symptom:** Can't connect to port 8883

**Note:** Current version uses WiFiClient (no TLS)

**For TLS:**
1. Use WiFiClientSecure instead
2. Load certificates
3. Set certificate validation
4. Use port 8883

## Performance & Limits

| Metric | Value |
|--------|-------|
| Status interval | 30 seconds |
| Reconnect interval | 5 seconds |
| Message queue size | 20 messages |
| Max message size | 512 bytes |
| QoS level | 0 (status/feeding), 1 (commands) |
| Keep-alive | 15 seconds |
| Connection timeout | 5 seconds |

## Security Considerations

⚠️ **Current Implementation:**
- No TLS encryption
- Optional basic authentication
- Suitable for local networks only

🔒 **Production Recommendations:**
1. Use TLS/SSL (port 8883)
2. Use client certificates
3. Implement authentication
4. Use ACLs on broker
5. Isolate MQTT network
6. Regular credential rotation

## Next Steps

Once MQTT is working:

1. ✅ **Build mobile app** - Control from phone
2. ✅ **Add database** - Store feeding history
3. ✅ **Implement alerts** - Push notifications
4. ✅ **Cloud dashboards** - Grafana, Node-RED
5. ✅ **Multi-device management** - Control multiple feeders
6. ✅ **Analytics** - Feeding patterns, trends

## Resources

- **MQTT.org:** https://mqtt.org/
- **Mosquitto:** https://mosquitto.org/
- **HiveMQ:** https://www.hivemq.com/
- **MQTT Explorer:** http://mqtt-explorer.com/
- **PubSubClient Library:** https://github.com/knolleary/pubsubclient
- **AWS IoT Core:** https://aws.amazon.com/iot-core/

---

**Last Updated:** 2025-11-13
**Version:** 5.0 - MQTT Integration
**Hardware:** Arduino Nano ESP32
**Libraries:** PubSubClient, ArduinoJson
