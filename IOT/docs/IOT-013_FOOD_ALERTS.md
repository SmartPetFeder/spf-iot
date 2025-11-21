# Low Food Level Alerts (IOT-013)

## Overview

Version 11 of the PetFeeder firmware introduces **low food level alerts**, providing continuous monitoring of food levels, automatic alerts when food is low, and refill detection. This software-based tracking system estimates food consumption and can be upgraded to use hardware sensors in the future.

**Firmware Version:** 11.0.0-food-alerts
**Lines of Code:** ~2,900
**Based On:** Version 10.0.0-history (Feeding History Tracking)

---

## Features

### Food Level Monitoring
- ✅ Software-based percentage tracking (0-100%)
- ✅ Automatic level decrease after each feeding
- ✅ Configurable food capacity in grams
- ✅ Consumption rate estimation (grams per millisecond)
- ✅ Persistent storage across reboots

### Alert System
- ✅ Configurable low food threshold (default: 10%)
- ✅ MQTT alert messages when food is low
- ✅ Daily alert repetition until refilled
- ✅ Visual LED indication (5 blinks)
- ✅ Alert state tracking in NVS

### Refill Detection
- ✅ Automatic detection of significant level increases
- ✅ Refill confirmation messages via MQTT
- ✅ Alert reset on refill
- ✅ Visual LED confirmation (3 blinks)

### Remote Management
- ✅ Manual food level adjustment via MQTT
- ✅ Get current food status command
- ✅ Configure alert threshold remotely
- ✅ Real-time status in web interface

---

## Configuration

### Default Settings

```cpp
float foodLevelPercentage = 100.0;       // Start at full (100%)
float foodCapacityGrams = 2000.0;        // 2kg default capacity
float foodConsumptionRate = 0.7;         // 0.7g per millisecond
float lowFoodThreshold = 10.0;           // Alert at 10%
```

### Storage (NVS Keys)

- `food_level` - Current food level percentage (float)
- `food_capacity` - Total capacity in grams (float)
- `food_threshold` - Alert threshold percentage (float)
- `food_rate` - Consumption rate g/ms (float)
- `last_alert` - Last alert timestamp (unsigned long)
- `alert_active` - Alert active state (bool)

**Total NVS Usage:** ~24 bytes

---

## MQTT Commands

### Set Food Level

Manually set the current food level (typically after refilling).

**Command:** `set_food_level`

```json
{
  "action": "set_food_level",
  "command_id": "food_001",
  "percentage": 100.0
}
```

**Response:**
```json
{
  "command_id": "food_001",
  "status": "success",
  "data": {
    "food_level": 100.0,
    "capacity_grams": 2000.0,
    "estimated_grams": 2000.0
  }
}
```

**Notes:**
- Percentage must be 0-100
- Increase of >20% triggers refill confirmation
- Resets alert state on refill

---

### Get Food Status

Retrieve current food level and alert status.

**Command:** `get_food_status`

```json
{
  "action": "get_food_status",
  "command_id": "food_002"
}
```

**Response:**
```json
{
  "command_id": "food_002",
  "status": "success",
  "data": {
    "food_level": 45.3,
    "capacity_grams": 2000.0,
    "threshold": 10.0,
    "alert_active": false,
    "estimated_grams": 906.0,
    "consumption_rate": 0.7
  }
}
```

---

### Set Food Threshold

Configure the low food alert threshold.

**Command:** `set_food_threshold`

```json
{
  "action": "set_food_threshold",
  "command_id": "food_003",
  "threshold": 15.0
}
```

**Response:**
```json
{
  "command_id": "food_003",
  "status": "success",
  "data": {
    "threshold": 15.0,
    "current_level": 45.3,
    "alert_would_trigger": false
  }
}
```

**Notes:**
- Threshold must be 0-100
- New threshold saved to NVS
- Immediately checks if alert should trigger

---

## MQTT Alert Messages

### Low Food Alert

Published to: `petfeeder/{device_id}/alert`

```json
{
  "device": "ABC123",
  "type": "low_food",
  "severity": "warning",
  "message": "Food level is low - please refill",
  "timestamp": "2025-11-17T10:30:00Z",
  "food_level": 8.5,
  "threshold": 10.0,
  "estimated_grams": 170.0,
  "capacity_grams": 2000.0
}
```

**Trigger Conditions:**
- Food level ≤ threshold percentage
- No alert sent in last 24 hours (for repeats)

**Alert Repetition:**
- Repeats every 24 hours while food is low
- Stops when food level rises above threshold

---

### Refill Confirmation

Published to: `petfeeder/{device_id}/alert`

```json
{
  "device": "ABC123",
  "type": "refilled",
  "severity": "info",
  "message": "Food has been refilled",
  "timestamp": "2025-11-17T11:00:00Z",
  "food_level": 100.0,
  "previous_level": 8.5,
  "estimated_grams": 2000.0,
  "capacity_grams": 2000.0
}
```

**Trigger Conditions:**
- Food level increases by >20 percentage points
- Typically via `set_food_level` command

---

## Status Publishing

Food level information is included in the status message published every 30 seconds.

**Topic:** `petfeeder/{device_id}/status`

```json
{
  "device": "ABC123",
  "firmware": "11.0.0-food-alerts",
  "status": "online",
  // ... other status fields ...
  "food": {
    "level_percent": 45.3,
    "capacity_grams": 2000.0,
    "threshold": 10.0,
    "alert_active": false,
    "estimated_grams": 906.0
  }
}
```

---

## Web Interface

### Main Dashboard

The main web interface at `/` now displays a Food Level Status box:

**When Food is OK (>threshold):**
```
🍽️ Food Level Status
Food Level: 45.3%
Estimated: 906g / 2000g
Alert Threshold: 10.0%
Status: ✅ OK
```
- Green background (#e8f5e9)
- Green left border (#4caf50)

**When Food is Low (≤threshold):**
```
🍽️ Food Level Status
Food Level: 8.5%
Estimated: 170g / 2000g
Alert Threshold: 10.0%
Status: ⚠️ LOW - Please refill!
```
- Red background (#ffebee)
- Red left border (#f44336)

### JSON Status Endpoint

**Endpoint:** `GET /status`

Returns JSON with food level fields:
```json
{
  "deviceId": "ABC123",
  "firmware": "11.0.0-food-alerts",
  // ... other fields ...
  "foodLevel": 45.3,
  "foodCapacity": 2000.0,
  "foodThreshold": 10.0,
  "foodAlertActive": false
}
```

---

## Implementation Details

### Food Level Calculation

```cpp
// After each dispense:
1. Estimate grams dispensed = dispensedMs × consumptionRate
2. Calculate current grams = (foodLevelPercentage / 100) × capacity
3. Subtract dispensed grams
4. Update percentage = (currentGrams / capacity) × 100
5. Clamp to 0-100%
6. Save to NVS
```

**Example:**
```
Initial: 50% of 2000g = 1000g
Dispense: 1400ms × 0.7 g/ms = 980g
Remaining: 1000g - 980g = 20g
New level: (20g / 2000g) × 100 = 1.0%
```

### Alert Logic

```cpp
void checkFoodLevel() {
  if (foodLevelPercentage <= lowFoodThreshold) {
    if (!lowFoodAlertActive) {
      // First alert
      publishLowFoodAlert();
      lowFoodAlertActive = true;
    } else if (now - lastLowFoodAlert >= 24 hours) {
      // Repeat alert
      publishLowFoodAlert();
    }
  } else {
    // Clear alert state
    lowFoodAlertActive = false;
  }
}
```

### Refill Detection

```cpp
void setFoodLevel(float percentage) {
  previousFoodLevel = foodLevelPercentage;
  foodLevelPercentage = percentage;

  if (foodLevelPercentage > previousFoodLevel + 20.0) {
    // Significant increase = refill
    publishRefillConfirmation();
    lowFoodAlertActive = false;
    lastLowFoodAlert = 0;
  }
}
```

---

## Calibration

### Adjusting Consumption Rate

The default consumption rate (0.7 g/ms) is an estimate. To calibrate:

1. **Measure actual consumption:**
   ```
   - Fill container with known amount (e.g., 500g)
   - Dispense for known time (e.g., 1400ms)
   - Weigh remaining food
   - Calculate: consumed = initial - remaining
   ```

2. **Calculate rate:**
   ```
   rate = consumed_grams / dispense_time_ms
   Example: 980g / 1400ms = 0.7 g/ms
   ```

3. **Update in code or via MQTT:**
   ```cpp
   foodConsumptionRate = 0.7;  // Your measured value
   saveFoodLevelConfig();
   ```

### Adjusting Capacity

Set the container capacity to match your hardware:

```cpp
foodCapacityGrams = 2000.0;  // Adjust to your container size
```

Or via MQTT config topic.

---

## Hardware Sensor Integration

This implementation is designed to be compatible with future hardware sensors (IOT-005: Load Cell, IOT-006: Ultrasonic).

### Migration Path

When hardware sensors are added:

1. **Read sensor value**
2. **Calculate actual percentage**
3. **Call `setFoodLevel(percentage)`**
4. **Existing alert logic works unchanged**

### Recommended Sensors

**Load Cell (IOT-005):**
- HX711 amplifier + 5kg load cell
- Direct weight measurement
- Most accurate method

**Ultrasonic (IOT-006):**
- HC-SR04 sensor
- Distance-to-level conversion
- Good for cylindrical containers

---

## Troubleshooting

### Food Level Dropping Too Fast

**Cause:** Consumption rate too high
**Fix:** Calibrate consumption rate with actual measurements

```cpp
// Reduce rate if dropping too fast
foodConsumptionRate = 0.5;  // From default 0.7
```

### Food Level Dropping Too Slow

**Cause:** Consumption rate too low
**Fix:** Increase consumption rate

```cpp
// Increase rate if not dropping enough
foodConsumptionRate = 0.9;  // From default 0.7
```

### Alerts Not Triggering

**Check:**
1. Food level below threshold?
2. MQTT connected?
3. Alert interval (24h) elapsed?

```cpp
Serial.print("Food level: ");
Serial.println(foodLevelPercentage);
Serial.print("Threshold: ");
Serial.println(lowFoodThreshold);
Serial.print("Alert active: ");
Serial.println(lowFoodAlertActive);
```

### False Refill Detections

**Cause:** Small increases triggering refill logic
**Fix:** Increase refill detection threshold (currently 20%)

```cpp
// In setFoodLevel():
if (foodLevelPercentage > previousFoodLevel + 30.0) {  // Changed from 20.0
  publishRefillConfirmation();
}
```

---

## Memory Usage

### RAM
- Food level variables: ~60 bytes
- Alert tracking: ~20 bytes
- **Total:** ~80 bytes

### Flash (NVS)
- Configuration: 24 bytes
- **Total:** 24 bytes

### Code Size
- New functions: ~500 lines
- **Total firmware:** ~2,900 lines

---

## Performance

### Periodic Checks
- Food level check: Every 5 minutes
- Alert repetition: Every 24 hours
- Status publishing: Every 30 seconds (includes food level)

### Impact
- Minimal CPU usage (<0.1%)
- No noticeable delay in operations
- NVS writes only on changes

---

## Testing

### Test Alert System

1. **Manually trigger low food:**
   ```json
   {"action": "set_food_level", "percentage": 5.0}
   ```

2. **Verify alert published** to `alert` topic

3. **Verify LED blinks** 5 times

4. **Check web interface** shows red warning

### Test Refill Detection

1. **Set low level:**
   ```json
   {"action": "set_food_level", "percentage": 8.0}
   ```

2. **Refill:**
   ```json
   {"action": "set_food_level", "percentage": 100.0}
   ```

3. **Verify refill confirmation** published

4. **Verify alert cleared**

5. **Verify LED blinks** 3 times

### Test Daily Repetition

1. Set to low level
2. Wait for alert
3. Advance system time by 24+ hours (or modify `lowFoodAlertInterval`)
4. Verify alert repeats

---

## Future Enhancements

### IOT-005: Load Cell Integration
- Replace estimated tracking with actual weight
- Precise gram measurements
- Automatic calibration

### IOT-006: Ultrasonic Sensor
- Alternative to load cell
- Distance-based level detection
- Suitable for specific container shapes

### Mobile App Integration
- Push notifications for low food alerts
- Food level trends and graphs
- Consumption analytics

### Predictive Alerts
- Estimate days until empty
- "Refill by" date calculation
- Usage pattern analysis

---

## API Summary

### New MQTT Commands
| Command | Purpose | Parameters |
|---------|---------|------------|
| `set_food_level` | Set current food level | `percentage` (0-100) |
| `get_food_status` | Get food status | None |
| `set_food_threshold` | Set alert threshold | `threshold` (0-100) |

### New MQTT Topics
| Topic | Type | Content |
|-------|------|---------|
| `petfeeder/{id}/alert` | Publish | Low food alerts, refill confirmations |

### New Status Fields
| Field | Type | Description |
|-------|------|-------------|
| `food.level_percent` | float | Current food level (0-100%) |
| `food.capacity_grams` | float | Total capacity in grams |
| `food.threshold` | float | Alert threshold (0-100%) |
| `food.alert_active` | bool | Alert currently active |
| `food.estimated_grams` | float | Estimated food remaining |

---

## Conclusion

IOT-013 provides a complete food level monitoring and alerting system that:
- ✅ Tracks food consumption automatically
- ✅ Alerts when food is low
- ✅ Detects refills
- ✅ Integrates with existing MQTT infrastructure
- ✅ Works without additional hardware
- ✅ Ready for hardware sensor upgrade

This foundation enables better pet care by ensuring food is always available and reducing the risk of running out unexpectedly.
