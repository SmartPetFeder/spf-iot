# BLE Provisioning Guide

Complete guide for setting up WiFi on PetFeeder devices using Bluetooth Low Energy (BLE) provisioning.

## Table of Contents

- [Overview](#overview)
- [How It Works](#how-it-works)
- [Mobile App Usage](#mobile-app-usage)
- [Technical Implementation](#technical-implementation)
- [Troubleshooting](#troubleshooting)
- [Security Considerations](#security-considerations)

---

## Overview

BLE Provisioning allows you to configure WiFi credentials on your PetFeeder device wirelessly using Bluetooth. This is the recommended method for setting up new devices as it doesn't require physical access to the device or manual configuration.

### Benefits

- ✅ **No Physical Access Required**: Configure devices remotely via Bluetooth
- ✅ **User-Friendly**: Simple 3-step process in the mobile app
- ✅ **Secure**: Credentials sent over encrypted BLE connection
- ✅ **Automatic Registration**: Device automatically registers with your account
- ✅ **Status Feedback**: Real-time connection status updates

---

## How It Works

### Process Flow

```
1. Device Powers On
   ↓
2. Device Enters Provisioning Mode (BLE advertising)
   ↓
3. Mobile App Discovers Device
   ↓
4. User Selects Device
   ↓
5. App Connects via BLE
   ↓
6. User Enters WiFi Credentials
   ↓
7. Credentials Sent to Device
   ↓
8. Device Connects to WiFi
   ↓
9. Device Registers with Backend
   ↓
10. Success! Device Ready to Use
```

### BLE Service Architecture

The PetFeeder device exposes a custom BLE GATT service with the following characteristics:

| Characteristic | UUID | Type | Purpose |
|----------------|------|------|---------|
| **Device Info** | `beb5483e-36e1-4688-b7f5-ea07361b26ab` | Read | Device ID, firmware version, hardware version |
| **WiFi SSID** | `beb5483e-36e1-4688-b7f5-ea07361b26a8` | Write | Network name |
| **WiFi Password** | `beb5483e-36e1-4688-b7f5-ea07361b26a9` | Write | Network password |
| **WiFi Status** | `beb5483e-36e1-4688-b7f5-ea07361b26aa` | Read/Notify | Connection status, IP address, errors |

**Service UUID**: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`

---

## Mobile App Usage

### Prerequisites

1. **Mobile App Installed**: PetFeeder app installed on your device
2. **Bluetooth Enabled**: Bluetooth must be enabled on your phone
3. **Location Permission**: Required for BLE scanning (Android)
4. **Device in Provisioning Mode**: PetFeeder device powered on and advertising

### Step-by-Step Guide

#### Step 1: Start Provisioning

1. Open the PetFeeder mobile app
2. Navigate to **Devices** tab
3. Tap the **Add Device** button
4. Tap **Scan for Devices** under "BLE Provisioning"

#### Step 2: Discover and Select Device

1. Wait for devices to appear (usually 2-10 seconds)
2. Look for device named `PetFeeder_XXXXXXXX`
3. Check signal strength indicator
4. Tap on your device to select it

**Signal Strength Guide:**
- 🟢 **Excellent** (-50 dBm or higher): Device very close
- 🔵 **Good** (-51 to -70 dBm): Device nearby
- 🟡 **Fair** (-71 to -85 dBm): Device at medium distance
- 🔴 **Weak** (-86 dBm or lower): Device far away or obstacles present

#### Step 3: Configure WiFi

1. Enter your **WiFi Network Name (SSID)**
   - Must match exactly (case-sensitive)
   - 2.4GHz networks only (5GHz not supported)

2. Enter your **WiFi Password**
   - Minimum 8 characters
   - Case-sensitive

3. Tap **Configure**

#### Step 4: Wait for Connection

The app will show real-time progress:

1. **Connecting to Device** (5-10 seconds)
   - Establishing BLE connection
   - Reading device information

2. **Configuring WiFi** (10-30 seconds)
   - Sending credentials to device
   - Device attempting WiFi connection

3. **Verifying Connection** (5-10 seconds)
   - Checking WiFi status
   - Retrieving IP address

4. **Registering Device** (5-10 seconds)
   - Adding device to your account
   - Syncing with backend

5. **Success!**
   - Device ready to use
   - Redirected to device list

**Total Time**: Typically 30-60 seconds

---

## Technical Implementation

### Mobile App (React Native)

#### BLE Service Module

Located at: `mobile/src/services/ble.ts`

**Key Features:**
- BLE Manager initialization
- Device scanning and discovery
- Connection management
- Characteristic read/write operations
- Notification handling
- Permission management

**Usage Example:**

```typescript
import { bleService } from '@/services/ble';

// Initialize
await bleService.initialize();

// Request permissions (Android)
const granted = await bleService.requestPermissions();

// Start scanning
await bleService.startScan((device) => {
  console.log('Found device:', device.name);
}, 30); // Scan for 30 seconds

// Connect to device
await bleService.connect(deviceId);

// Send WiFi credentials
await bleService.configureWiFi(deviceId, ssid, password);

// Monitor status
await bleService.startWiFiStatusNotifications(deviceId, (status) => {
  console.log('WiFi Status:', status);
});
```

#### Provisioning Screens

**1. BLEDiscoveryScreen** (`mobile/src/screens/provisioning/BLEDiscoveryScreen.tsx`)
- Scans for nearby PetFeeder devices
- Displays signal strength
- Handles permissions and Bluetooth state

**2. WiFiConfigurationScreen** (`mobile/src/screens/provisioning/WiFiConfigurationScreen.tsx`)
- Connects to selected device
- Collects WiFi credentials
- Validates input
- Sends credentials via BLE

**3. ProvisioningStatusScreen** (`mobile/src/screens/provisioning/ProvisioningStatusScreen.tsx`)
- Shows real-time progress
- Monitors WiFi connection status
- Registers device with backend
- Handles errors and retries

### ESP32 Firmware

#### BLE Provisioning Module

Located at: `IOT/src/ble_provisioning.cpp`

**Key Features:**
- BLE GATT server setup
- Characteristic callbacks
- WiFi connection handling
- Status notifications
- Automatic provisioning mode

**Initialization:**

```cpp
#include "ble_provisioning.h"

void setup() {
    // Initialize BLE provisioning
    BLEProvisioning::init();

    // Start advertising
    BLEProvisioning::start();
}

void loop() {
    // Handle BLE events
    BLEProvisioning::loop();
}
```

**Status Updates:**

```cpp
// Update WiFi connection status
BLEProvisioning::updateWiFiStatus(
    true,                           // connected
    "MyNetwork",                    // SSID
    "192.168.1.100",               // IP address
    ""                             // error (empty if no error)
);
```

**Device Information:**

```cpp
// Update device info characteristic
BLEProvisioning::updateDeviceInfo();
```

#### BLE Characteristics Data Format

**Device Info (Read):**
```json
{
  "device_id": "PETFEEDER_A1B2C3",
  "firmware_version": "v12.0.0",
  "hardware_version": "v1.0"
}
```

**WiFi Status (Read/Notify):**
```json
{
  "connected": true,
  "ssid": "MyNetwork",
  "ip": "192.168.1.100",
  "error": ""
}
```

**Error Example:**
```json
{
  "connected": false,
  "ssid": "MyNetwork",
  "error": "Connection failed. Please check SSID and password."
}
```

---

## Troubleshooting

### Common Issues

#### 1. No Devices Found

**Symptoms:** Scanning completes but no devices appear

**Solutions:**
- ✅ Ensure device is powered on
- ✅ Check that device is in provisioning mode (LED should be blinking)
- ✅ Enable Bluetooth on phone
- ✅ Grant location permissions (Android)
- ✅ Move closer to device
- ✅ Restart device and try again

#### 2. Cannot Connect to Device

**Symptoms:** Connection fails or times out

**Solutions:**
- ✅ Ensure device is within range (< 10 meters)
- ✅ Remove obstacles between phone and device
- ✅ Restart Bluetooth on phone
- ✅ Power cycle the device
- ✅ Forget device in Bluetooth settings and retry

#### 3. WiFi Connection Failed

**Symptoms:** Device cannot connect to WiFi network

**Solutions:**
- ✅ Verify SSID is correct (case-sensitive)
- ✅ Check password is correct (case-sensitive)
- ✅ Ensure using 2.4GHz network (5GHz not supported)
- ✅ Check WiFi router is powered on
- ✅ Verify device is in WiFi range
- ✅ Check router allows new connections
- ✅ Try WPA2 security (WEP/WPA3 may not work)

#### 4. Provisioning Timeout

**Symptoms:** Process takes longer than expected or times out

**Solutions:**
- ✅ Check internet connectivity
- ✅ Verify backend server is running
- ✅ Ensure phone has internet access
- ✅ Wait longer (can take up to 60 seconds)
- ✅ Retry provisioning process

#### 5. Permission Denied (Android)

**Symptoms:** App cannot scan for devices

**Solutions:**
- ✅ Grant Bluetooth permissions in app settings
- ✅ Grant location permissions (required for BLE)
- ✅ Enable location services
- ✅ For Android 12+, grant BLUETOOTH_SCAN and BLUETOOTH_CONNECT

### Debug Mode

#### Enable BLE Logging (Mobile App)

In the BLE service module, logs are automatically printed to console. Use:

```bash
# iOS
npx react-native log-ios

# Android
npx react-native log-android
```

#### Enable BLE Logging (ESP32)

Serial monitor shows BLE events:

```cpp
Serial.begin(115200);
// BLE logs will appear automatically
```

Look for:
- "BLE Client Connected"
- "Received SSID: ..."
- "Received Password: ********"
- "WiFi Connected!"

---

## Security Considerations

### Data Protection

1. **BLE Encryption**: Connections use BLE's built-in encryption
2. **No Password Storage**: Passwords only stored on device after successful connection
3. **Secure Transmission**: Credentials sent over encrypted BLE link
4. **Password Masking**: Password masked in UI and logs

### Best Practices

1. **✅ Use Strong WiFi Passwords**: Minimum 8 characters, mix of letters/numbers/symbols
2. **✅ WPA2/WPA3 Security**: Use modern WiFi security protocols
3. **✅ Provisioning in Private**: Configure devices in secure locations
4. **✅ Verify Device**: Check device name matches your PetFeeder
5. **✅ Disconnect After Setup**: BLE automatically disconnects after provisioning

### Privacy

- **No Data Logging**: WiFi credentials not logged to analytics
- **Local Storage Only**: Credentials stored only on device EEPROM
- **No Cloud Transmission**: Passwords never sent to backend server
- **Secure Deletion**: Credentials cleared from memory after use

---

## Advanced Configuration

### Custom Service UUID

To use custom UUIDs, modify both mobile app and firmware:

**Mobile App:** `mobile/src/services/ble.ts`
```typescript
const PETFEEDER_SERVICE_UUID = 'your-custom-uuid';
```

**ESP32 Firmware:** `IOT/src/ble_provisioning.cpp`
```cpp
#define SERVICE_UUID "your-custom-uuid"
```

### Timeout Configuration

**Mobile App:** Adjust polling interval in `ProvisioningStatusScreen.tsx`
```typescript
const pollInterval = setInterval(async () => {
  // Poll every 2 seconds
}, 2000);
```

**ESP32 Firmware:** Adjust connection timeout
```cpp
int attempts = 0;
while (WiFi.status() != WL_CONNECTED && attempts < 60) {
  delay(500);  // Wait 500ms between attempts
  attempts++;
}
```

---

## Supported Platforms

### Mobile App

| Platform | Version | Status |
|----------|---------|--------|
| iOS | 12.0+ | ✅ Supported |
| Android | 8.0+ (API 26+) | ✅ Supported |

### Device Firmware

| Hardware | Status |
|----------|--------|
| ESP32 | ✅ Fully Supported |
| ESP32-S2 | ✅ Supported |
| ESP32-C3 | ✅ Supported |

### WiFi Standards

| Standard | Band | Status |
|----------|------|--------|
| 802.11b/g/n | 2.4 GHz | ✅ Supported |
| 802.11a/ac | 5 GHz | ❌ Not Supported |

---

## FAQ

**Q: How long does provisioning take?**
A: Typically 30-60 seconds from scan to ready.

**Q: Can I use 5GHz WiFi?**
A: No, ESP32 only supports 2.4GHz networks.

**Q: What if my WiFi network is hidden?**
A: Enter the exact SSID manually (case-sensitive).

**Q: Can I provision multiple devices?**
A: Yes, repeat the process for each device.

**Q: What happens if provisioning fails?**
A: You can retry from the same screen or start over.

**Q: Does provisioning work without internet?**
A: BLE provisioning works offline, but registration requires internet.

**Q: Can I change WiFi later?**
A: Yes, re-enter provisioning mode or use web dashboard.

**Q: Is my WiFi password stored securely?**
A: Yes, stored encrypted on device EEPROM only.

---

## Support

For issues or questions:
1. Check [Troubleshooting](#troubleshooting) section
2. Review logs in mobile app and serial monitor
3. Create issue on GitHub with error details
4. Tag with `ble-provisioning` label

---

**Status**: ✅ Production Ready
**Version**: 1.0.0
**Last Updated**: 2025-11-18
