/*
 * PetFeeder - Arduino Nano ESP32 with WiFi
 *
 * Hardware: Arduino Nano ESP32
 * Features:
 * - Servo-based food dispensing
 * - WiFi connectivity
 * - Web interface for monitoring
 * - NTP time synchronization
 * - Remote control capabilities
 *
 * Pin Connections:
 * - Servo Motor: D9 (GPIO9)
 * - Dispense Button: D5 (GPIO5) - with internal pull-up
 * - Plus Button: D7 (GPIO7) - with internal pull-up
 * - Minus Button: D6 (GPIO6) - with internal pull-up
 * - Status LED: D13 (built-in LED)
 */

#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>
#include <time.h>
#include "config.h"  // WiFi credentials

// Time definitions
#define second 1000
#define minute 60000
#define hour 3600000

// Servo configuration
Servo servo;
const int servoPin = 9;  // D9 on Nano ESP32

// Button pins (with internal pull-up resistors)
const int buttonDispensePin = 5;  // D5 - Manual dispense
const int buttonMinusPin = 6;     // D6 - Decrease serving
const int buttonPlusPin = 7;      // D7 - Increase serving

// Servo timing parameters
const int minMoveTime = 130;      // Minimum movement time (ms)
const int minServing = 300;       // Minimum serving time (ms)
const int ledPin = 13;            // Built-in LED (D13)

// Adjustable parameters
int servingTime = 1400;           // Default serving time (~14g)
int servingDelta = 150;           // Adjustment increment
int jerkPeriod = 700;             // Anti-clog jerk period
unsigned long lastFeeding = 0;    // Last feeding timestamp

// WiFi and networking
WebServer server(80);
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 30000;  // Check WiFi every 30 seconds
bool wifiConnected = false;
int wifiRetryCount = 0;
const int maxWifiRetries = 5;

// NTP Configuration
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;      // Adjust for your timezone
const int daylightOffset_sec = 0;   // Adjust for daylight saving

// Statistics
unsigned long totalFeedings = 0;
unsigned long manualFeedings = 0;
unsigned long autoFeedings = 0;

// Device information
String deviceID = "";

// Function prototypes
void connectToWiFi();
void checkWiFiConnection();
void setupWebServer();
void handleRoot();
void handleStatus();
void handleDispense();
void handleConfig();
void handleNotFound();
void blinkLED(int times, int delayMs);
String getTimeString();

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);
    delay(100);
    Serial.println("\n\n========================================");
    Serial.println("PetFeeder - Arduino Nano ESP32 WiFi");
    Serial.println("========================================");

    // Generate device ID from MAC address
    uint8_t mac[6];
    WiFi.macAddress(mac);
    deviceID = String(mac[0], HEX) + String(mac[1], HEX) +
               String(mac[2], HEX) + String(mac[3], HEX) +
               String(mac[4], HEX) + String(mac[5], HEX);
    deviceID.toUpperCase();
    Serial.print("Device ID: ");
    Serial.println(deviceID);

    // Configure LED
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);

    // Configure buttons with internal pull-up resistors
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);

    // Allow ESP32Servo to allocate timers
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // Startup feedback
    buzz();

    // Connect to WiFi
    Serial.println("\n>>> Connecting to WiFi...");
    connectToWiFi();

    if (wifiConnected) {
        // Initialize NTP time
        Serial.println("\n>>> Synchronizing time with NTP...");
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        delay(2000);  // Wait for time sync

        // Setup web server
        setupWebServer();

        Serial.println("\n>>> Web server started");
        Serial.print(">>> Access at: http://");
        Serial.println(WiFi.localIP());

        blinkLED(3, 200);  // Success indicator
    } else {
        Serial.println("\n>>> WiFi connection failed - running in offline mode");
        blinkLED(5, 100);  // Error indicator
    }

    Serial.println("\n========================================");
    Serial.println("Setup complete!");
    Serial.println("----------------------------------------");
    Serial.println("Controls:");
    Serial.println("- D5: Manual Dispense");
    Serial.println("- D7: Increase Serving (hold 1 sec)");
    Serial.println("- D6: Decrease Serving (hold 1 sec)");
    Serial.println("----------------------------------------");
    Serial.print("Current serving time: ");
    Serial.print(servingTime);
    Serial.println(" ms");
    Serial.println("Ready for operation.\n");
}

void loop()
{
    // Handle web server requests
    if (wifiConnected) {
        server.handleClient();
    }

    // Periodic WiFi connection check
    if (millis() - lastWiFiCheck > wifiCheckInterval) {
        checkWiFiConnection();
        lastWiFiCheck = millis();
    }

    // Check for manual dispense button
    int dispenseVal = digitalRead(buttonDispensePin);
    if (dispenseVal == LOW) {
        Serial.println("\n*** Manual dispense button pressed ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        manualFeedings++;
        digitalWrite(ledPin, LOW);
        delay(500);  // Debounce delay
    }

    // Check for plus button (increase serving size)
    int plusVal = digitalRead(buttonPlusPin);
    if (plusVal == LOW) {
        delay(1000);  // Wait 1 second
        if (digitalRead(buttonPlusPin) == LOW) {  // Still pressed?
            servingTime += servingDelta;
            Serial.print(">>> Serving time INCREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);  // Debounce delay
        }
    }

    // Check for minus button (decrease serving size)
    int minusVal = digitalRead(buttonMinusPin);
    if (minusVal == LOW) {
        delay(1000);  // Wait 1 second
        if (digitalRead(buttonMinusPin) == LOW) {  // Still pressed?
            servingTime -= servingDelta;
            servingTime = servingTime < minServing ? minServing : servingTime;
            Serial.print("<<< Serving time DECREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);  // Debounce delay
        }
    }

    // Auto-dispense every 12 hours
    if (millis() - lastFeeding > 12 * hour) {
        Serial.println("\n*** 12-hour auto-dispense triggered ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        autoFeedings++;
        digitalWrite(ledPin, LOW);
    }

    delay(10);  // Small delay to prevent excessive CPU usage
}

/**
 * Connect to WiFi with retry logic
 */
void connectToWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to WiFi: ");
    Serial.println(WIFI_SSID);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < maxWifiRetries) {
        delay(1000);
        Serial.print(".");
        attempts++;

        // Blink LED during connection
        digitalWrite(ledPin, !digitalRead(ledPin));
    }

    digitalWrite(ledPin, LOW);

    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.println("\n✓ WiFi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Signal strength (RSSI): ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    } else {
        wifiConnected = false;
        Serial.println("\n✗ WiFi connection failed");
        Serial.println("Check your credentials in config.h");
    }
}

/**
 * Check WiFi connection and reconnect if needed
 */
void checkWiFiConnection()
{
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiConnected) {
            Serial.println("\n⚠ WiFi disconnected! Attempting to reconnect...");
            wifiConnected = false;
        }

        wifiRetryCount++;
        if (wifiRetryCount >= 3) {
            Serial.println(">>> Multiple WiFi failures, attempting full reconnect...");
            WiFi.disconnect();
            delay(1000);
            connectToWiFi();
            wifiRetryCount = 0;
        }
    } else {
        if (!wifiConnected) {
            Serial.println("✓ WiFi reconnected!");
            wifiConnected = true;
        }
        wifiRetryCount = 0;
    }
}

/**
 * Setup web server endpoints
 */
void setupWebServer()
{
    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.on("/dispense", handleDispense);
    server.on("/config", handleConfig);
    server.onNotFound(handleNotFound);

    server.begin();
}

/**
 * Web server root handler - Status page
 */
void handleRoot()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>PetFeeder Control</title>";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f0f0f0; }";
    html += ".container { max-width: 600px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }";
    html += "h1 { color: #2ABFCF; }";
    html += ".status { background: #e8f5e9; padding: 15px; border-radius: 5px; margin: 10px 0; }";
    html += ".button { background: #2ABFCF; color: white; padding: 15px 30px; border: none; border-radius: 5px; cursor: pointer; font-size: 16px; margin: 5px; }";
    html += ".button:hover { background: #1fa0b0; }";
    html += ".stats { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 20px 0; }";
    html += ".stat-box { background: #f5f5f5; padding: 15px; border-radius: 5px; text-align: center; }";
    html += ".stat-value { font-size: 24px; font-weight: bold; color: #2ABFCF; }";
    html += "</style>";
    html += "<script>";
    html += "function dispense() {";
    html += "  fetch('/dispense').then(() => { alert('Dispensing food!'); location.reload(); });";
    html += "}";
    html += "setInterval(() => { location.reload(); }, 30000);";  // Auto-refresh every 30s
    html += "</script>";
    html += "</head><body>";
    html += "<div class='container'>";
    html += "<h1>🐾 PetFeeder Control Panel 🐾</h1>";

    html += "<div class='status'>";
    html += "<strong>Device ID:</strong> " + deviceID + "<br>";
    html += "<strong>Time:</strong> " + getTimeString() + "<br>";
    html += "<strong>WiFi Signal:</strong> " + String(WiFi.RSSI()) + " dBm<br>";
    html += "<strong>Uptime:</strong> " + String(millis() / 1000) + " seconds<br>";
    html += "<strong>Last Feeding:</strong> " + String((millis() - lastFeeding) / 1000) + " seconds ago";
    html += "</div>";

    html += "<div class='stats'>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(totalFeedings) + "</div>Total Feedings</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(manualFeedings) + "</div>Manual</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(autoFeedings) + "</div>Auto</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(servingTime) + "ms</div>Serving Time</div>";
    html += "</div>";

    html += "<button class='button' onclick='dispense()'>Dispense Food Now</button>";
    html += "<button class='button' onclick='location.reload()'>Refresh</button>";

    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

/**
 * API endpoint - Device status JSON
 */
void handleStatus()
{
    String json = "{";
    json += "\"deviceId\":\"" + deviceID + "\",";
    json += "\"uptime\":" + String(millis() / 1000) + ",";
    json += "\"wifiRSSI\":" + String(WiFi.RSSI()) + ",";
    json += "\"servingTime\":" + String(servingTime) + ",";
    json += "\"lastFeeding\":" + String((millis() - lastFeeding) / 1000) + ",";
    json += "\"totalFeedings\":" + String(totalFeedings) + ",";
    json += "\"manualFeedings\":" + String(manualFeedings) + ",";
    json += "\"autoFeedings\":" + String(autoFeedings) + ",";
    json += "\"time\":\"" + getTimeString() + "\"";
    json += "}";

    server.send(200, "application/json", json);
}

/**
 * API endpoint - Trigger dispense
 */
void handleDispense()
{
    Serial.println("\n*** Remote dispense triggered via web ***");
    digitalWrite(ledPin, HIGH);
    dispense(servingTime);
    manualFeedings++;
    digitalWrite(ledPin, LOW);

    server.send(200, "text/plain", "Dispensing food...");
}

/**
 * API endpoint - Update configuration
 */
void handleConfig()
{
    if (server.hasArg("servingTime")) {
        int newServingTime = server.arg("servingTime").toInt();
        if (newServingTime >= minServing && newServingTime <= 5000) {
            servingTime = newServingTime;
            Serial.print("Serving time updated to: ");
            Serial.println(servingTime);
            server.send(200, "text/plain", "Configuration updated");
            return;
        }
    }

    server.send(400, "text/plain", "Invalid parameters");
}

/**
 * 404 handler
 */
void handleNotFound()
{
    server.send(404, "text/plain", "404: Not Found");
}

/**
 * Main dispensing function
 */
void dispense(int dispenseTime)
{
    lastFeeding = millis();
    totalFeedings++;

    Serial.println("========================================");
    Serial.print("DISPENSING - Total time: ");
    Serial.print(dispenseTime);
    Serial.println(" ms");
    Serial.println("----------------------------------------");

    servo.attach(servoPin);
    int pulseCount = 0;

    for (; dispenseTime > 0; dispenseTime -= jerkPeriod) {
        pulseCount++;
        int stepTime = (dispenseTime >= jerkPeriod) ? jerkPeriod : dispenseTime;

        Serial.print("Pulse #");
        Serial.print(pulseCount);
        Serial.print(": Running servo for ");
        Serial.print(stepTime);
        Serial.println(" ms");

        servo.write(100);
        delay(stepTime);
        jerk();
    }

    stop();

    Serial.println("----------------------------------------");
    Serial.println("Dispense complete!");
    Serial.println("========================================\n");
}

/**
 * Jerk motion to prevent food from clogging
 */
void jerk()
{
    servo.write(0);
    delay(minMoveTime);
    servo.write(180);
    delay(minMoveTime);
}

/**
 * Stop servo and detach
 */
void stop()
{
    servo.write(90);
    delay(100);
    servo.detach();
}

/**
 * Buzz feedback
 */
void buzz()
{
    servo.attach(servoPin);
    servo.write(0);
    delay(50);
    jerk();
    jerk();
    stop();
}

/**
 * Blink LED pattern
 */
void blinkLED(int times, int delayMs)
{
    for (int i = 0; i < times; i++) {
        digitalWrite(ledPin, HIGH);
        delay(delayMs);
        digitalWrite(ledPin, LOW);
        delay(delayMs);
    }
}

/**
 * Get formatted time string
 */
String getTimeString()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return "Time not set";
    }

    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return String(buffer);
}
