/*
 * WiFi and MQTT Configuration File Template
 *
 * SETUP INSTRUCTIONS:
 * 1. Copy this file and rename it to "config.h" in the same directory
 * 2. Edit config.h and replace the placeholder values below
 * 3. Upload the sketch to your ESP32
 * 4. Never commit config.h to version control (it's in .gitignore)
 */

#ifndef CONFIG_H
#define CONFIG_H

// WiFi credentials
#define WIFI_SSID      "SFR_30EF"                  // "Cindy Iphone 13"
#define WIFI_PASSWORD  "j9lq2aw5cy4kk37s17jp"      // "cindymendes"  

// HiveMQ Cloud Configuration
// Get your HiveMQ Cloud credentials from: https://console.hivemq.cloud/
#define MQTT_BROKER   "9f2398f072e04f559e2b3336994f61ae.s1.eu.hivemq.cloud" 
#define MQTT_PORT      8883                  // HiveMQ Cloud uses port 8883 for TLS/SSL
#define MQTT_USER     "petfeeder-cindy"
#define MQTT_PASSWORD "Petfeeder1"
#define MQTT_SECURE    true                  // HiveMQ Cloud requires TLS/SSL (true)

// Optional: Device settings
#define DEVICE_NAME   "PetFeeder"            // Friendly name for your device

// Optional: Timezone settings (in seconds from UTC)
// Examples:
// UTC: 0
// EST (UTC-5): -18000
// PST (UTC-8): -28800
// CET (UTC+1): 3600
// JST (UTC+9): 32400
// France winter time (CET) = 3600
// France summer time (CEST) = 7200
#define TIMEZONE_OFFSET 3600

// Optional: NTP Server
// You can use:
// - pool.ntp.org (default, worldwide)
// - time.nist.gov (USA)
// - time.google.com
#define NTP_SERVER "pool.ntp.org"

#endif  // CONFIG_H
