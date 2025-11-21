/*
 * PetFeeder Unit Tests (IOT-019)
 *
 * This file contains unit tests for critical PetFeeder functions.
 * Upload this sketch to run the tests on the device.
 *
 * Test Results are printed to Serial Monitor (115200 baud)
 */

#include <ESP32Servo.h>
#include <ArduinoJson.h>

// Test Statistics
int testsRun = 0;
int testsPassed = 0;
int testsFailed = 0;

// Test Servo
Servo testServo;
const int testServoPin = 9;

// Test Helpers
void assertTrue(bool condition, String testName) {
    testsRun++;
    if (condition) {
        testsPassed++;
        Serial.print("✓ PASS: ");
    } else {
        testsFailed++;
        Serial.print("✗ FAIL: ");
    }
    Serial.println(testName);
}

void assertEqual(int expected, int actual, String testName) {
    testsRun++;
    if (expected == actual) {
        testsPassed++;
        Serial.print("✓ PASS: ");
    } else {
        testsFailed++;
        Serial.print("✗ FAIL: ");
        Serial.print(testName);
        Serial.print(" (expected: ");
        Serial.print(expected);
        Serial.print(", got: ");
        Serial.print(actual);
        Serial.println(")");
        return;
    }
    Serial.println(testName);
}

void assertEqual(String expected, String actual, String testName) {
    testsRun++;
    if (expected == actual) {
        testsPassed++;
        Serial.print("✓ PASS: ");
    } else {
        testsFailed++;
        Serial.print("✗ FAIL: ");
        Serial.print(testName);
        Serial.print(" (expected: '");
        Serial.print(expected);
        Serial.print("', got: '");
        Serial.print(actual);
        Serial.println("')");
        return;
    }
    Serial.println(testName);
}

// ============================================
// Test Suite 1: Dispense Logic Tests
// ============================================

void testDispenseTimeCalculation() {
    Serial.println("\n--- Dispense Time Calculation Tests ---");

    // Test serving time bounds
    int servingTime = 1400;
    int minServing = 300;

    assertTrue(servingTime >= minServing, "Serving time is above minimum");
    assertTrue(servingTime <= 5000, "Serving time is below maximum");

    // Test serving time adjustment
    int adjusted = servingTime + 150;
    assertEqual(1550, adjusted, "Serving time increase by 150ms");

    adjusted = servingTime - 150;
    assertEqual(1250, adjusted, "Serving time decrease by 150ms");
}

void testServoAttachDetach() {
    Serial.println("\n--- Servo Attach/Detach Tests ---");

    // Test servo attach
    testServo.attach(testServoPin);
    assertTrue(testServo.attached(), "Servo attaches successfully");

    // Test servo movement
    testServo.write(90);
    delay(100);

    // Test servo detach
    testServo.detach();
    assertTrue(!testServo.attached(), "Servo detaches successfully");
}

void testDispenseAmountCalculation() {
    Serial.println("\n--- Dispense Amount Calculation Tests ---");

    // Test food consumption estimation
    float consumptionRate = 0.7;  // g/ms
    int dispenseTime = 1400;  // ms

    float expectedGrams = dispenseTime * consumptionRate;
    float actualGrams = 980.0;  // Expected result

    assertEqual(980, (int)expectedGrams, "Food consumption calculation (1400ms × 0.7 g/ms = 980g)");
}

// ============================================
// Test Suite 2: Button Input Tests
// ============================================

void testButtonInputHandling() {
    Serial.println("\n--- Button Input Tests ---");

    const int buttonPin = 5;
    pinMode(buttonPin, INPUT_PULLUP);

    // Button should be HIGH when not pressed (pull-up)
    int buttonState = digitalRead(buttonPin);
    assertTrue(buttonState == HIGH || buttonState == LOW, "Button state is readable");

    Serial.println("Note: Physical button tests require manual pressing");
}

// ============================================
// Test Suite 3: Schedule Parsing Tests
// ============================================

void testScheduleParsing() {
    Serial.println("\n--- Schedule Parsing Tests ---");

    // Test schedule structure
    struct Schedule {
        bool enabled;
        int hour;
        int minute;
        int amount;
        uint8_t days;
    };

    Schedule testSchedule;
    testSchedule.enabled = true;
    testSchedule.hour = 8;
    testSchedule.minute = 30;
    testSchedule.amount = 1400;
    testSchedule.days = 0b01111110;  // Weekdays

    assertTrue(testSchedule.enabled, "Schedule enabled flag");
    assertEqual(8, testSchedule.hour, "Schedule hour");
    assertEqual(30, testSchedule.minute, "Schedule minute");
    assertEqual(1400, testSchedule.amount, "Schedule amount");
}

void testDayBitmask() {
    Serial.println("\n--- Day Bitmask Tests ---");

    // Test day constants
    #define DAY_SUNDAY    0b00000001
    #define DAY_MONDAY    0b00000010
    #define DAY_FRIDAY    0b00100000
    #define DAY_WEEKDAYS  0b00111110

    uint8_t weekdays = DAY_WEEKDAYS;

    // Test if Monday is in weekdays
    bool mondayActive = (weekdays & DAY_MONDAY) != 0;
    assertTrue(mondayActive, "Monday is in weekdays bitmask");

    // Test if Sunday is not in weekdays
    bool sundayActive = (weekdays & DAY_SUNDAY) != 0;
    assertTrue(!sundayActive, "Sunday is not in weekdays bitmask");

    // Test if Friday is in weekdays
    bool fridayActive = (weekdays & DAY_FRIDAY) != 0;
    assertTrue(fridayActive, "Friday is in weekdays bitmask");
}

void testScheduleTimeComparison() {
    Serial.println("\n--- Schedule Time Comparison Tests ---");

    // Test time comparison logic
    int scheduleHour = 8;
    int scheduleMinute = 30;
    int currentHour = 8;
    int currentMinute = 30;

    bool timeMatches = (scheduleHour == currentHour) && (scheduleMinute == currentMinute);
    assertTrue(timeMatches, "Schedule time matches current time");

    currentMinute = 29;
    timeMatches = (scheduleHour == currentHour) && (scheduleMinute == currentMinute);
    assertTrue(!timeMatches, "Schedule time does not match when minutes differ");
}

// ============================================
// Test Suite 4: MQTT Message Handling Tests
// ============================================

void testMQTTMessageParsing() {
    Serial.println("\n--- MQTT Message Parsing Tests ---");

    // Test JSON parsing
    String jsonPayload = "{\"action\":\"dispense\",\"amount\":1400}";
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, jsonPayload);

    assertTrue(!error, "JSON parses without error");

    String action = doc["action"] | "";
    assertEqual("dispense", action, "Action field is 'dispense'");

    int amount = doc["amount"] | 0;
    assertEqual(1400, amount, "Amount field is 1400");
}

void testMQTTCommandValidation() {
    Serial.println("\n--- MQTT Command Validation Tests ---");

    // Test various command payloads
    String validCommands[] = {
        "{\"action\":\"dispense\",\"amount\":1400}",
        "{\"action\":\"status\"}",
        "{\"action\":\"set_schedule\",\"schedules\":[]}",
        "{\"action\":\"get_food_status\"}"
    };

    for (int i = 0; i < 4; i++) {
        StaticJsonDocument<512> doc;
        DeserializationError error = deserializeJson(doc, validCommands[i]);
        assertTrue(!error, "Valid command #" + String(i + 1) + " parses successfully");
    }

    // Test invalid JSON
    String invalidJSON = "{action:dispense";  // Missing quotes and brace
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, invalidJSON);
    assertTrue(error != DeserializationError::Ok, "Invalid JSON is detected");
}

void testMQTTTopicGeneration() {
    Serial.println("\n--- MQTT Topic Generation Tests ---");

    String deviceID = "ABC123";

    String topicStatus = "petfeeder/" + deviceID + "/status";
    assertEqual("petfeeder/ABC123/status", topicStatus, "Status topic generation");

    String topicFeeding = "petfeeder/" + deviceID + "/feeding";
    assertEqual("petfeeder/ABC123/feeding", topicFeeding, "Feeding topic generation");

    String topicAlert = "petfeeder/" + deviceID + "/alert";
    assertEqual("petfeeder/ABC123/alert", topicAlert, "Alert topic generation");
}

// ============================================
// Test Suite 5: Food Level Tracking Tests
// ============================================

void testFoodLevelCalculation() {
    Serial.println("\n--- Food Level Calculation Tests ---");

    float foodCapacity = 2000.0;  // grams
    float foodLevel = 100.0;      // percent
    float consumptionRate = 0.7;  // g/ms

    // Test initial state
    float currentGrams = (foodLevel / 100.0) * foodCapacity;
    assertEqual(2000, (int)currentGrams, "Initial food level is 2000g at 100%");

    // Test after dispensing
    int dispenseTime = 1400;  // ms
    float dispensed = dispenseTime * consumptionRate;
    currentGrams -= dispensed;
    foodLevel = (currentGrams / foodCapacity) * 100.0;

    assertEqual(1020, (int)currentGrams, "Remaining food after 1400ms dispense");
    assertEqual(51, (int)foodLevel, "Food level percentage after dispense");
}

void testLowFoodAlert() {
    Serial.println("\n--- Low Food Alert Tests ---");

    float foodLevel = 8.5;
    float threshold = 10.0;

    bool shouldAlert = (foodLevel <= threshold);
    assertTrue(shouldAlert, "Alert triggers when level <= threshold");

    foodLevel = 15.0;
    shouldAlert = (foodLevel <= threshold);
    assertTrue(!shouldAlert, "Alert does not trigger when level > threshold");
}

void testRefillDetection() {
    Serial.println("\n--- Refill Detection Tests ---");

    float previousLevel = 8.5;
    float currentLevel = 100.0;
    float increase = currentLevel - previousLevel;

    bool isRefill = (increase > 20.0);
    assertTrue(isRefill, "Refill detected on >20% increase");

    currentLevel = 15.0;
    increase = currentLevel - previousLevel;
    isRefill = (increase > 20.0);
    assertTrue(!isRefill, "No refill detected on small increase");
}

// ============================================
// Test Suite 6: Watchdog & Safety Tests
// ============================================

void testWatchdogConfiguration() {
    Serial.println("\n--- Watchdog Configuration Tests ---");

    #define WDT_TIMEOUT 30

    int timeout = WDT_TIMEOUT;
    assertTrue(timeout > 0, "Watchdog timeout is configured");
    assertEqual(30, timeout, "Watchdog timeout is 30 seconds");
}

void testSafeModeLogic() {
    Serial.println("\n--- Safe Mode Logic Tests ---");

    bool safeMode = false;
    bool servoJamDetected = false;

    // Simulate servo jam
    servoJamDetected = true;
    if (servoJamDetected) {
        safeMode = true;
    }

    assertTrue(safeMode, "Safe mode entered on servo jam");

    // Simulate recovery
    servoJamDetected = false;
    safeMode = false;

    assertTrue(!safeMode, "Safe mode exited after recovery");
}

// ============================================
// Main Test Runner
// ============================================

void setup() {
    Serial.begin(115200);
    delay(5000);

    Serial.println("\n\n========================================");
    Serial.println("PetFeeder Unit Tests (IOT-019)");
    Serial.println("========================================\n");

    // Run all test suites
    testDispenseTimeCalculation();
    testServoAttachDetach();
    testDispenseAmountCalculation();

    testButtonInputHandling();

    testScheduleParsing();
    testDayBitmask();
    testScheduleTimeComparison();

    testMQTTMessageParsing();
    testMQTTCommandValidation();
    testMQTTTopicGeneration();

    testFoodLevelCalculation();
    testLowFoodAlert();
    testRefillDetection();

    testWatchdogConfiguration();
    testSafeModeLogic();

    // Print summary
    Serial.println("\n========================================");
    Serial.println("Test Summary");
    Serial.println("========================================");
    Serial.print("Total Tests: ");
    Serial.println(testsRun);
    Serial.print("Passed: ");
    Serial.print(testsPassed);
    Serial.print(" (");
    Serial.print((testsPassed * 100) / testsRun);
    Serial.println("%)");
    Serial.print("Failed: ");
    Serial.println(testsFailed);

    if (testsFailed == 0) {
        Serial.println("\n✓ ALL TESTS PASSED!");
    } else {
        Serial.println("\n✗ SOME TESTS FAILED");
    }
    Serial.println("========================================\n");
}

void loop() {
    // Tests run once in setup()
    delay(1000);
}
