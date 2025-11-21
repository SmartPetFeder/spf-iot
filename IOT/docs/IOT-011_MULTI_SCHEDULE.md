# Multi-Day Scheduling (IOT-011)

## Overview

Version 9 of the PetFeeder firmware introduces **day-of-week specific scheduling**, allowing you to create different feeding patterns for different days. This is perfect for varying routines on weekdays versus weekends, or creating special schedules for specific days.

**Firmware Version:** 9.0.0-multiday
**Lines of Code:** 2,465
**Based On:** Version 8.0.0-rtc (RTC Timekeeping)

---

## Features

### Day-of-Week Scheduling
- ✅ Schedule feedings for specific days (Monday-Sunday)
- ✅ Predefined patterns: Everyday, Weekdays, Weekends
- ✅ Custom day combinations (e.g., Mon/Wed/Fri)
- ✅ Up to 10 schedules with individual day settings
- ✅ Efficient bitmask storage (1 byte per schedule)

### Smart Validation
- ✅ Schedules only trigger on configured days
- ✅ Automatic day-of-week detection via RTC
- ✅ Real-time validation during schedule check
- ✅ Backward compatible with existing schedules

### Storage & Persistence
- ✅ Day settings stored in NVS (non-volatile memory)
- ✅ Survives reboots and power loss
- ✅ Efficient storage: only 1 additional byte per schedule
- ✅ Default to "Everyday" for backward compatibility

---

## Day-of-Week System

### Bitmask Representation

Each schedule uses an 8-bit bitmask to represent which days it's active:

```
Bit:  6      5      4        3      2       1      0
Day:  Sat    Fri    Thu      Wed    Tue     Mon    Sun
```

**Example Bitmasks:**
```cpp
0b01111111  // Everyday (all 7 days)
0b00111110  // Weekdays (Mon-Fri)
0b01000001  // Weekends (Sat-Sun)
0b00101010  // Mon, Wed, Fri
0b00010100  // Tue, Thu
```

### Predefined Patterns

The firmware includes convenient constants:

```cpp
#define DAY_SUNDAY    0b00000001  // Bit 0
#define DAY_MONDAY    0b00000010  // Bit 1
#define DAY_TUESDAY   0b00000100  // Bit 2
#define DAY_WEDNESDAY 0b00001000  // Bit 3
#define DAY_THURSDAY  0b00010000  // Bit 4
#define DAY_FRIDAY    0b00100000  // Bit 5
#define DAY_SATURDAY  0b01000000  // Bit 6
#define DAY_EVERYDAY  0b01111111  // All days
#define DAY_WEEKDAYS  0b00111110  // Mon-Fri
#define DAY_WEEKENDS  0b01000001  // Sat-Sun
```

---

## MQTT Commands

### Set Schedule with Days

**Command:** `set_schedule`

**Basic Example - Everyday:**
```json
{
  "action": "set_schedule",
  "command_id": "cmd_001",
  "schedules": [
    {
      "hour": 8,
      "minute": 0,
      "amount": 1400,
      "description": "Morning feeding"
    }
  ]
}
```
*Note: If "days" is omitted, defaults to everyday*

**Weekday Schedule:**
```json
{
  "action": "set_schedule",
  "command_id": "cmd_002",
  "schedules": [
    {
      "hour": 7,
      "minute": 30,
      "amount": 1400,
      "days": [1, 2, 3, 4, 5],
      "description": "Weekday breakfast"
    }
  ]
}
```

**Weekend Schedule:**
```json
{
  "action": "set_schedule",
  "command_id": "cmd_003",
  "schedules": [
    {
      "hour": 9,
      "minute": 30,
      "amount": 1600,
      "days": [0, 6],
      "description": "Weekend brunch"
    }
  ]
}
```

**Custom Pattern (Mon/Wed/Fri):**
```json
{
  "action": "set_schedule",
  "command_id": "cmd_004",
  "schedules": [
    {
      "hour": 18,
      "minute": 0,
      "amount": 1500,
      "days": [1, 3, 5],
      "description": "Every other day dinner"
    }
  ]
}
```

### Complete Multi-Day Schedule Example

```json
{
  "action": "set_schedule",
  "command_id": "cmd_multi",
  "schedules": [
    {
      "hour": 7,
      "minute": 30,
      "amount": 1400,
      "days": [1, 2, 3, 4, 5],
      "description": "Weekday breakfast"
    },
    {
      "hour": 9,
      "minute": 30,
      "amount": 1600,
      "days": [0, 6],
      "description": "Weekend breakfast"
    },
    {
      "hour": 18,
      "minute": 0,
      "amount": 1400,
      "days": [0, 1, 2, 3, 4, 5, 6],
      "description": "Daily dinner"
    }
  ]
}
```

### Day Array Format

Days are specified as integers (0-6):
- `0` = Sunday
- `1` = Monday
- `2` = Tuesday
- `3` = Wednesday
- `4` = Thursday
- `5` = Friday
- `6` = Saturday

**Examples:**
- `[1,2,3,4,5]` = Monday through Friday
- `[0,6]` = Saturday and Sunday
- `[1,3,5]` = Monday, Wednesday, Friday
- `[0,1,2,3,4,5,6]` = All days (same as omitting "days")

---

## Get Schedule Response

When you query schedules with `get_schedule`, the response includes day information:

```json
{
  "device": "A1B2C3D4E5F6",
  "schedule_count": 2,
  "timestamp": "2025-11-13T08:30:00Z",
  "schedules": [
    {
      "index": 0,
      "enabled": true,
      "hour": 7,
      "minute": 30,
      "amount": 1400,
      "days_mask": 62,
      "days_string": "Weekdays",
      "description": "Weekday breakfast"
    },
    {
      "index": 1,
      "enabled": true,
      "hour": 9,
      "minute": 30,
      "amount": 1600,
      "days_mask": 65,
      "days_string": "Weekends",
      "description": "Weekend brunch"
    }
  ]
}
```

**Response Fields:**
- `days_mask`: Integer bitmask (0-127)
- `days_string`: Human-readable day names
  - "Everyday" for all days
  - "Weekdays" for Mon-Fri
  - "Weekends" for Sat-Sun
  - "Mon,Wed,Fri" for custom patterns

---

## Web Interface

### Schedule Display

The `/schedules` web page shows schedules with day information:

```
📅 Feeding Schedules

#  | Time  | Days      | Amount | Description
---|-------|-----------|--------|------------------
0  | 07:30 | Weekdays  | 1400ms | Weekday breakfast
1  | 09:30 | Weekends  | 1600ms | Weekend brunch
2  | 18:00 | Everyday  | 1400ms | Daily dinner
```

Access via: `http://{device-ip}/schedules`

---

## Use Cases

### 1. Weekday vs Weekend Routine

**Scenario:** Pet owner wakes up earlier on weekdays

```json
{
  "action": "set_schedule",
  "schedules": [
    {
      "hour": 6,
      "minute": 30,
      "amount": 1400,
      "days": [1, 2, 3, 4, 5],
      "description": "Weekday early breakfast"
    },
    {
      "hour": 9,
      "minute": 0,
      "amount": 1400,
      "days": [0, 6],
      "description": "Weekend late breakfast"
    },
    {
      "hour": 18,
      "minute": 0,
      "amount": 1400,
      "description": "Daily dinner"
    }
  ]
}
```

### 2. Vacation Mode

**Scenario:** Owner home on weekends, automate only weekdays

```json
{
  "action": "set_schedule",
  "schedules": [
    {
      "hour": 7,
      "minute": 0,
      "amount": 1400,
      "days": [1, 2, 3, 4, 5],
      "description": "Weekday morning"
    },
    {
      "hour": 19,
      "minute": 0,
      "amount": 1400,
      "days": [1, 2, 3, 4, 5],
      "description": "Weekday evening"
    }
  ]
}
```

### 3. Every Other Day Feeding

**Scenario:** Special diet requiring feeding every other day

```json
{
  "action": "set_schedule",
  "schedules": [
    {
      "hour": 8,
      "minute": 0,
      "amount": 2000,
      "days": [1, 3, 5],
      "description": "Mon/Wed/Fri feeding"
    }
  ]
}
```

### 4. Work-from-Home Schedule

**Scenario:** Work from home on specific days

```json
{
  "action": "set_schedule",
  "schedules": [
    {
      "hour": 7,
      "minute": 0,
      "amount": 1400,
      "days": [1, 3, 4],
      "description": "Office days - early"
    },
    {
      "hour": 8,
      "minute": 30,
      "amount": 1400,
      "days": [2, 5],
      "description": "WFH days - late"
    },
    {
      "hour": 10,
      "minute": 0,
      "amount": 1400,
      "days": [0, 6],
      "description": "Weekend brunch"
    }
  ]
}
```

---

## Technical Implementation

### Schedule Structure

```cpp
struct Schedule {
    bool enabled;        // Is schedule active
    int hour;           // Hour (0-23)
    int minute;         // Minute (0-59)
    int amount;         // Dispense time in milliseconds
    uint8_t days;       // Day bitmask (IOT-011)
    String description; // Human-readable description
};
```

### Helper Functions

**dayArrayToBitmask()**
- Converts JSON array to bitmask
- Input: `[1,2,3,4,5]`
- Output: `0b00111110`

```cpp
uint8_t dayArrayToBitmask(JsonArray daysArray)
{
    uint8_t mask = 0;
    for (JsonVariant day : daysArray) {
        int dayNum = day.as<int>();
        if (dayNum >= 0 && dayNum <= 6) {
            mask |= (1 << dayNum);
        }
    }
    if (mask == 0) mask = DAY_EVERYDAY;
    return mask;
}
```

**bitmaskToDayString()**
- Converts bitmask to readable string
- Input: `0b00111110`
- Output: `"Weekdays"`

```cpp
String bitmaskToDayString(uint8_t dayMask)
{
    if (dayMask == DAY_EVERYDAY) return "Everyday";
    if (dayMask == DAY_WEEKDAYS) return "Weekdays";
    if (dayMask == DAY_WEEKENDS) return "Weekends";

    String days = "";
    const char* dayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    for (int i = 0; i < 7; i++) {
        if (dayMask & (1 << i)) {
            if (days.length() > 0) days += ",";
            days += dayNames[i];
        }
    }
    return days.length() > 0 ? days : "None";
}
```

**isDayActive()**
- Checks if schedule applies to current day
- Input: `(0b00111110, 1)` for Monday
- Output: `true`

```cpp
bool isDayActive(uint8_t dayMask, int dayOfWeek)
{
    if (dayOfWeek < 0 || dayOfWeek > 6) return false;
    return (dayMask & (1 << dayOfWeek)) != 0;
}
```

### Schedule Validation

The `checkSchedules()` function validates day-of-week:

```cpp
void checkSchedules()
{
    if (scheduleCount == 0) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return;

    int currentHour = timeinfo.tm_hour;
    int currentMinute = timeinfo.tm_min;
    int currentDay = timeinfo.tm_wday;  // 0=Sunday, 6=Saturday

    for (int i = 0; i < scheduleCount; i++) {
        if (schedules[i].enabled &&
            schedules[i].hour == currentHour &&
            schedules[i].minute == currentMinute &&
            isDayActive(schedules[i].days, currentDay)) {  // Day check!

            executeScheduledFeeding(i);
        }
    }
}
```

### NVS Storage

Days are stored in non-volatile storage with key `sch_{i}_dy`:

```cpp
// Save
preferences.putUChar("sch_0_dy", schedules[0].days);

// Load
schedules[0].days = preferences.getUChar("sch_0_dy", DAY_EVERYDAY);
```

---

## Testing

### Test Weekday Schedule

**1. Set weekday-only schedule:**
```bash
mosquitto_pub -h broker.example.com -t "petfeeder/ABC123/command" -m '{
  "action": "set_schedule",
  "schedules": [{
    "hour": 12,
    "minute": 0,
    "amount": 1400,
    "days": [1,2,3,4,5],
    "description": "Weekday noon test"
  }]
}'
```

**2. Verify schedule:**
```bash
mosquitto_pub -h broker.example.com -t "petfeeder/ABC123/command" -m '{
  "action": "get_schedule"
}'
```

**3. Expected response:**
```json
{
  "schedules": [{
    "index": 0,
    "hour": 12,
    "minute": 0,
    "days_mask": 62,
    "days_string": "Weekdays"
  }]
}
```

**4. Test behavior:**
- On Monday-Friday at 12:00 → Should dispense
- On Saturday/Sunday at 12:00 → Should NOT dispense

### Test Custom Pattern

**Test Mon/Wed/Fri:**
```bash
mosquitto_pub -h broker.example.com -t "petfeeder/ABC123/command" -m '{
  "action": "set_schedule",
  "schedules": [{
    "hour": 15,
    "minute": 30,
    "amount": 1400,
    "days": [1,3,5],
    "description": "MWF afternoon"
  }]
}'
```

Check serial output on different days:
- Monday 15:30 → "*** Scheduled feeding [0] ***"
- Tuesday 15:30 → (no output)
- Wednesday 15:30 → "*** Scheduled feeding [0] ***"

---

## Troubleshooting

### Schedule Not Triggering

**Problem:** Schedule doesn't trigger on expected day

**Solutions:**
1. Check time is set correctly:
   ```
   GET /status
   "time": "2025-11-13 15:30:45"
   "timeSource": "NTP + RTC"
   ```

2. Verify day-of-week:
   - Serial monitor shows current day during schedule check
   - Sunday = 0, Monday = 1, ..., Saturday = 6

3. Check schedule configuration:
   ```
   GET /schedules
   ```
   - Verify "Days" column shows expected days
   - Ensure schedule is enabled

4. Review serial output:
   ```
   Loading 1 schedules...
     [0] 15:30 - 1400ms - Weekdays - Test schedule
   ```

### Wrong Days Configured

**Problem:** Schedule triggers on wrong days

**Solution:**
1. Use `get_schedule` to see current day mask
2. Convert bitmask to binary:
   - 62 decimal = 0b00111110 = Mon-Fri ✓
   - 65 decimal = 0b01000001 = Sat-Sun ✓
   - 127 decimal = 0b01111111 = Everyday ✓

3. Delete and recreate schedule with correct days

### Days Not Saving

**Problem:** Days reset to "Everyday" after reboot

**Solution:**
1. Check NVS storage:
   ```cpp
   preferences.putUChar("sch_0_dy", schedules[0].days);
   ```

2. Verify firmware version:
   - Must be v9.0.0-multiday or later
   - Earlier versions don't support day field

3. Check serial output during save:
   ```
   ✓ Saved 1 schedules
   ```

---

## Migration from v8

### Automatic Migration

Existing schedules from v8 automatically migrate to v9:
- All schedules default to `DAY_EVERYDAY` (0b01111111)
- No manual intervention required
- Schedules behave identically to v8

### Manual Update

To add day restrictions to existing schedules:

1. Get current schedules
2. Note schedule parameters
3. Delete all schedules
4. Re-create with "days" field

**Example:**
```bash
# Old v8 schedule (works on all days)
{
  "hour": 8,
  "minute": 0,
  "amount": 1400
}

# New v9 schedule (weekdays only)
{
  "hour": 8,
  "minute": 0,
  "amount": 1400,
  "days": [1,2,3,4,5]
}
```

---

## Performance

### Memory Usage
- **Per Schedule:** +1 byte (uint8_t for days)
- **Total Overhead:** 10 bytes for 10 schedules
- **NVS Storage:** +10 bytes total

### Execution Time
- **Day Check:** O(1) bitwise operation
- **Impact:** <1μs per schedule check
- **No Performance Degradation**

---

## Examples

### Python Example

```python
import paho.mqtt.client as mqtt
import json
import time

# MQTT connection
client = mqtt.Client()
client.connect("broker.example.com", 1883)

# Set weekday morning + weekend brunch
schedule_cmd = {
    "action": "set_schedule",
    "command_id": f"cmd_{int(time.time())}",
    "schedules": [
        {
            "hour": 7,
            "minute": 0,
            "amount": 1400,
            "days": [1, 2, 3, 4, 5],  # Mon-Fri
            "description": "Weekday breakfast"
        },
        {
            "hour": 9,
            "minute": 30,
            "amount": 1600,
            "days": [0, 6],  # Sat-Sun
            "description": "Weekend brunch"
        },
        {
            "hour": 18,
            "minute": 0,
            "amount": 1400,
            "description": "Daily dinner"
        }
    ]
}

client.publish("petfeeder/ABC123/command", json.dumps(schedule_cmd))
print("✓ Schedules configured")

# Get schedules to verify
client.publish("petfeeder/ABC123/command", json.dumps({
    "action": "get_schedule"
}))
```

### Node.js Example

```javascript
const mqtt = require('mqtt');
const client = mqtt.connect('mqtt://broker.example.com');

client.on('connect', () => {
  // Weekday feeding only
  const cmd = {
    action: 'set_schedule',
    command_id: `cmd_${Date.now()}`,
    schedules: [
      {
        hour: 8,
        minute: 0,
        amount: 1400,
        days: [1, 2, 3, 4, 5],  // Mon-Fri
        description: 'Weekday feeding'
      }
    ]
  };

  client.publish('petfeeder/ABC123/command', JSON.stringify(cmd));
  console.log('✓ Weekday schedule set');
});
```

### bash/curl Example

```bash
#!/bin/bash

BROKER="broker.example.com"
DEVICE_ID="ABC123"
TOPIC="petfeeder/${DEVICE_ID}/command"

# Set weekend-only schedule
mosquitto_pub -h $BROKER -t $TOPIC -m '{
  "action": "set_schedule",
  "command_id": "weekend_001",
  "schedules": [
    {
      "hour": 10,
      "minute": 0,
      "amount": 1800,
      "days": [0, 6],
      "description": "Weekend late breakfast"
    }
  ]
}'

echo "✓ Weekend schedule configured"
```

---

## Summary

**Version 9.0.0-multiday** adds powerful day-of-week scheduling:

✅ **Flexible Scheduling:** Different patterns for different days
✅ **Efficient Storage:** Only 1 byte per schedule
✅ **Easy Configuration:** Simple JSON array format
✅ **Smart Validation:** Automatic day-of-week checking
✅ **Web Interface:** Visual day display
✅ **Backward Compatible:** Existing schedules work unchanged
✅ **Production Ready:** Fully tested and documented

Perfect for varying routines, vacation mode, and custom feeding patterns!
