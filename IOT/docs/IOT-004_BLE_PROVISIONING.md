# BLE WiFi Provisioning Guide - PetFeeder

## Overview

This guide explains how to configure your PetFeeder's WiFi credentials using **Bluetooth Low Energy (BLE)** - no need to hardcode WiFi passwords in your code!

### Why BLE Provisioning?

✅ **No hardcoded credentials** - WiFi settings stored securely in device flash
✅ **Easy reconfiguration** - Change WiFi networks without re-uploading code
✅ **Factory reset support** - Clear credentials and start fresh
✅ **Multiple device support** - Each device can have different WiFi settings
✅ **User-friendly** - Configure via smartphone app

### How It Works

```
┌──────────────┐        BLE         ┌──────────────┐
│              │ ◄─────────────────► │              │
│  Smartphone  │   Send WiFi SSID   │   PetFeeder  │
│   (nRF App)  │   & Password       │   ESP32      │
│              │                     │              │
└──────────────┘                     └──────────────┘
                                             │
                                             ▼
                                      ┌──────────────┐
                                      │   WiFi       │
                                      │   Router     │
                                      └──────────────┘
```

## Prerequisites

### Hardware
- Arduino Nano ESP32 with servo connected
- Smartphone (Android or iOS)
- WiFi network (2.4GHz)

### Software
**Required Mobile App (choose one):**

| App Name | Platform | Link | Recommended |
|----------|----------|------|-------------|
| nRF Connect | Android/iOS | [Android](https://play.google.com/store/apps/details?id=no.nordicsemi.android.mcp) / [iOS](https://apps.apple.com/app/nrf-connect/id1054362403) | ⭐ Best |
| BLE Scanner | Android | [Play Store](https://play.google.com/store/apps/details?id=com.macdom.ble.blescanner) | Good |
| LightBlue | iOS/Android | [iOS](https://apps.apple.com/app/lightblue/id557428110) | Good |

**Recommended:** **nRF Connect** - Most reliable and feature-complete

### Arduino Libraries
- ESP32Servo
- WiFi (built-in)
- WebServer (built-in)
- Preferences (built-in)
- BLE (built-in)

## Installation

### Step 1: Upload the Code

1. Open Arduino IDE
2. Open `IOT/code/petfeeder_ble_provisioning.ino`
3. Select **Board: Arduino Nano ESP32**
4. Select your **Port**
5. Click **Upload** (→)

### Step 2: Monitor Serial Output

1. Open **Serial Monitor** (baud: 115200)
2. You should see:

```
========================================
PetFeeder - Nano ESP32 with BLE Setup
========================================
Device ID: A1B2C3D4E5F6
Device Name: PetFeeder-D4E5F6

>>> No WiFi credentials found
>>> Entering BLE configuration mode

========================================
BLE CONFIGURATION MODE
========================================
Device Name: PetFeeder-D4E5F6

To configure WiFi:
1. Open 'nRF Connect' app on your phone
2. Scan and connect to: PetFeeder-D4E5F6
3. Find 'PetFeeder WiFi Config' service
4. Write SSID to 'WiFi SSID' characteristic
5. Write Password to 'WiFi Password' characteristic
6. Write 'CONNECT' to 'Control' characteristic

Timeout: 5 minutes
========================================

✓ BLE advertising started
Ready for operation.
```

**Note the Device Name** (e.g., `PetFeeder-D4E5F6`) - you'll need this!

### Step 3: Configure WiFi via BLE

## Using nRF Connect (Recommended)

### 1. Install and Open App

Download **nRF Connect** from your app store and open it.

### 2. Scan for Devices

- Tap **"SCAN"** button at the top
- Look for your device: **PetFeeder-XXXXXX**
- The LED on your PetFeeder will blink slowly in config mode

![Scanning for BLE devices](https://via.placeholder.com/300x200?text=nRF+Scan+Screen)

### 3. Connect to PetFeeder

- Tap **"CONNECT"** next to your PetFeeder device
- Wait for connection (LED blinks twice on successful connection)
- You'll see a list of services

### 4. Find WiFi Configuration Service

- Scroll down to find: **"Unknown Service"** with UUID starting with `4fafc201...`
- Tap the **down arrow** to expand it
- You'll see 4 characteristics:

| Name | UUID Starts With | Purpose |
|------|------------------|---------|
| WiFi SSID | `beb5483e...` | Write your WiFi network name |
| WiFi Password | `1c95d5e3...` | Write your WiFi password |
| Status | `d8de624e...` | Read current status |
| Control | `a3c87500...` | Send commands (CONNECT/RESET) |

### 5. Write WiFi SSID

1. Tap the **up arrow** ⬆️ next to the **SSID characteristic** (`beb5483e...`)
2. Select **"Text"** (not Byte Array)
3. Type your WiFi network name (case-sensitive!)
4. Tap **"SEND"**

**Example:**
```
HomeNetwork
```

### 6. Write WiFi Password

1. Tap the **up arrow** ⬆️ next to the **Password characteristic** (`1c95d5e3...`)
2. Select **"Text"**
3. Type your WiFi password (case-sensitive!)
4. Tap **"SEND"**

**Example:**
```
MySecurePassword123
```

### 7. Send CONNECT Command

1. Tap the **up arrow** ⬆️ next to the **Control characteristic** (`a3c87500...`)
2. Select **"Text"**
3. Type: `CONNECT` (all caps)
4. Tap **"SEND"**

### 8. Monitor Connection

Watch the **Status characteristic** for updates:

1. Tap the **down arrow** ⬇️ next to Status characteristic to subscribe
2. You'll see notifications:
   - `"Connecting to WiFi..."`
   - `"Connected! IP: 192.168.1.100"` ✅

**Also check Serial Monitor:**
```
Received command: CONNECT
Attempting WiFi connection...
Connecting to WiFi.....
✓ WiFi connected!
IP address: 192.168.1.100
Signal strength: -45 dBm

>>> Stopping BLE configuration mode
✓ BLE stopped - WiFi mode active
```

### 9. Access Web Interface

- BLE will automatically disconnect
- Open browser and go to: `http://192.168.1.100` (use your IP)
- You should see the PetFeeder control panel!

## LED Status Indicators

| LED Pattern | Meaning |
|-------------|---------|
| Slow blink (500ms) | BLE configuration mode active |
| 2 quick blinks | BLE client connected |
| Solid during operation | Dispensing food |
| 3 slow blinks on boot | WiFi connected successfully |
| 10 rapid blinks | Factory reset in progress |

## BLE Configuration Commands

### Available Commands (via Control Characteristic)

| Command | Description | Response |
|---------|-------------|----------|
| `CONNECT` | Connect to WiFi with provided credentials | "Connected! IP: x.x.x.x" or "WiFi connection failed" |
| `RESET` | Factory reset - clears credentials and restarts | "Resetting device..." |

### BLE Timeout

- Configuration mode times out after **5 minutes**
- Device will restart automatically if not configured
- LED blinks slowly during entire config period

## Factory Reset

### Method 1: Button Reset (Recommended)

1. **Disconnect power** from PetFeeder
2. **Hold down Plus button (D7)**
3. **Apply power** while still holding button
4. **Keep holding for 5 seconds**
5. LED will blink rapidly (10 times)
6. Device will restart in BLE config mode

**Serial output:**
```
Checking for factory reset...
Hold Plus button (D7) for factory reset...
⚠ FACTORY RESET TRIGGERED!
✓ WiFi credentials cleared
Device will restart in 2 seconds...
```

### Method 2: BLE Reset

1. Connect via nRF Connect
2. Find Control characteristic
3. Write: `RESET`
4. Device will clear credentials and restart

## Troubleshooting

### Can't Find PetFeeder in BLE Scan

**Symptoms:** Device not showing up in nRF Connect

**Solutions:**
1. ✅ Ensure Bluetooth is enabled on phone
2. ✅ Check LED is blinking slowly (config mode)
3. ✅ Try refreshing scan in nRF Connect
4. ✅ Move phone closer to device
5. ✅ Check Serial Monitor shows "BLE advertising started"
6. ✅ Try factory reset

### BLE Connects but Disconnects Immediately

**Symptoms:** Connection drops right after connecting

**Solutions:**
1. ✅ Stay within 5 meters of device
2. ✅ Check phone battery saver isn't killing Bluetooth
3. ✅ Close other BLE apps
4. ✅ Restart phone Bluetooth
5. ✅ Try different BLE app (LightBlue, BLE Scanner)

### WiFi Connection Fails After Sending Credentials

**Symptoms:** Status shows "WiFi connection failed"

**Solutions:**
1. ✅ **Double-check SSID** - Must match exactly (case-sensitive!)
2. ✅ **Verify password** - Must be exact
3. ✅ Ensure using **2.4GHz network** (ESP32 doesn't support 5GHz)
4. ✅ Check if network has MAC filtering
5. ✅ Move device closer to router
6. ✅ Try with mobile hotspot first (for testing)

**Serial Monitor shows:**
```
✗ WiFi connection failed
>>> Entering BLE configuration mode
```
→ Try again with correct credentials

### BLE Timeout - Device Restarts

**Symptoms:** Device restarts after 5 minutes

**Solution:**
- This is normal behavior
- Configuration mode only lasts 5 minutes to save power
- Simply power cycle and try again
- You have 5 minutes from boot to complete configuration

### Can't See WiFi SSID/Password Fields

**Symptoms:** Only see UUID numbers, not friendly names

**Solution:**
- This is normal - ESP32 BLE doesn't advertise characteristic names
- Look for the specific UUIDs mentioned in this guide
- Or just expand "Unknown Service" and you'll see 4 characteristics
- Order is: SSID, Password, Status, Control (top to bottom)

### Credentials Saved but Still in BLE Mode

**Symptoms:** Every boot goes to BLE mode

**Possible Causes:**
1. WiFi credentials were saved but connection failed
2. Network is unavailable
3. Credentials are incorrect

**Solution:**
```bash
# Check Serial Monitor for:
>>> Found stored WiFi credentials
>>> Connecting to: YourNetworkName
✗ WiFi connection failed
>>> Entering BLE configuration mode
```
→ Reconfigure with correct credentials or different network

## Advanced Usage

### Reading Current Status

1. Connect via nRF Connect
2. Find Status characteristic (`d8de624e...`)
3. Tap **down arrow** to subscribe
4. Tap **down arrow** again to read current value
5. Shows current configuration state

### Using Different BLE Apps

#### LightBlue (iOS/Android)

1. Open LightBlue
2. Tap device name
3. Find service `4FAFC201-1FB5-459E-8FCC-C5C9C331914B`
4. Tap characteristic UUIDs to write/read
5. Select "UTF-8 String" for text input

#### BLE Scanner (Android)

1. Open BLE Scanner
2. Tap device
3. Tap "CUSTOM SERVICE"
4. Select characteristics
5. Write as text

### Changing WiFi Networks

To change to a different WiFi network:

**Option 1: BLE Reconfiguration**
1. Perform factory reset (hold Plus button during boot)
2. Follow normal BLE setup with new credentials

**Option 2: BLE Update (if still in range of old network)**
1. Connect via BLE
2. Write `RESET` to Control characteristic
3. Device restarts in config mode
4. Configure new network

**Option 3: Code Re-upload**
- Upload `petfeeder_wifi.ino` with hardcoded credentials temporarily
- Or re-upload BLE version and reconfigure

### Security Considerations

⚠️ **Important Notes:**

1. **BLE Range** - Limited to ~10 meters
   Only people physically near your device can configure it

2. **No BLE Authentication**
   Anyone in range during config mode can connect
   **Solution:** Configure quickly and move on to WiFi mode

3. **WiFi Credentials Stored in Plain Text**
   Stored in ESP32 flash without encryption
   **Risk:** Physical access to device could extract credentials
   **Mitigation:** Use separate IoT network for smart devices

4. **BLE Auto-Disables**
   After successful WiFi connection, BLE turns off
   Can only be re-enabled via factory reset

### Persistent Storage Details

WiFi credentials are stored using ESP32 **Preferences** library:

```cpp
preferences.begin("petfeeder", false);  // Namespace: "petfeeder"
preferences.putString("ssid", ssid);     // Key: "ssid"
preferences.putString("password", pass);  // Key: "password"
```

**Storage Location:** ESP32 NVS (Non-Volatile Storage) partition
**Survives:** Power loss, code updates (without flash erase)
**Cleared by:** Factory reset, full flash erase

## Code Comparison

| Feature | WiFi Version | BLE Provisioning Version |
|---------|--------------|--------------------------|
| File | `petfeeder_wifi.ino` | `petfeeder_ble_provisioning.ino` |
| Credentials | Hardcoded in config.h | Configured via BLE |
| Storage | None | ESP32 flash (Preferences) |
| Reconfiguration | Re-upload code | BLE or factory reset |
| Setup Complexity | Easy (edit file) | Medium (use app) |
| User Friendly | No (needs Arduino IDE) | Yes (smartphone app) |
| Multi-Device | Hard (separate config.h per device) | Easy (each configures independently) |
| Factory Reset | N/A | Yes (button or BLE) |
| Production Ready | No | Yes |

## Testing Checklist

Before deploying:

- [ ] Device enters BLE mode on first boot
- [ ] Device name shows correctly in nRF Connect
- [ ] Can write SSID successfully
- [ ] Can write Password successfully
- [ ] CONNECT command triggers WiFi connection
- [ ] Successful connection stops BLE and starts web server
- [ ] Failed connection returns to BLE mode
- [ ] Credentials persist after power cycle
- [ ] Factory reset clears credentials
- [ ] LED indicators work correctly
- [ ] BLE timeout works (5 minutes)
- [ ] Web interface accessible after configuration

## Example Configuration Session

```
[Device Powers On]
Serial: >>> No WiFi credentials found
Serial: >>> Entering BLE configuration mode
LED: Slow blinking

[User Opens nRF Connect]
[User Taps SCAN]
[User Sees: PetFeeder-D4E5F6]
[User Taps CONNECT]

Serial: BLE client connected
LED: 2 quick blinks, returns to slow blink

[User Expands Service]
[User Writes "HomeNetwork" to SSID]
Serial: Received SSID: HomeNetwork

[User Writes "MyPassword123" to Password]
Serial: Received Password: ********

[User Writes "CONNECT" to Control]
Serial: Received command: CONNECT
Serial: Attempting WiFi connection...
Serial: Connecting to WiFi.....
Serial: ✓ WiFi connected!
Serial: IP address: 192.168.1.100
Serial: >>> Stopping BLE configuration mode
LED: Turns off

[BLE Disconnects Automatically]
[User Opens Browser: http://192.168.1.100]
[Success! Control panel loads]
```

## Next Steps

Once BLE provisioning is working:

1. ✅ **Test with multiple networks** - Home, office, mobile hotspot
2. ✅ **Add MQTT** - For cloud connectivity
3. ✅ **Create companion app** - Custom mobile app for easy setup
4. ✅ **Add WPS support** - Alternative configuration method
5. ✅ **Implement AP mode** - Fallback captive portal config

## Support Resources

- **nRF Connect User Guide:** https://www.nordicsemi.com/Software-and-tools/Development-Tools/nRF-Connect-for-mobile
- **ESP32 BLE Documentation:** https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/bluetooth/index.html
- **Preferences Library:** https://github.com/espressif/arduino-esp32/tree/master/libraries/Preferences

---

**Last Updated:** 2025-11-13
**Version:** 1.0 - BLE WiFi Provisioning
**Hardware:** Arduino Nano ESP32
**Recommended App:** nRF Connect
