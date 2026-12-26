#pragma once

// Default configuration and settings of the AMIwrist, as JSON. The values saved from the web
// pages or the serial port take precedence over them until a factory reset (see the README).
static constexpr const char* puara_default_config = R"json({
    "device": "AMIWrist",
    "id": 2,
    "author": "Edu Meneses",
    "institution": "SAT/IDMIL (2022-2025)",
    "APpasswd": "mappings",
    "wifiSSID": "SSID",
    "wifiPSK": "SSIDpassword",
    "persistentAP": 1
})json";

static constexpr const char* puara_default_settings = R"json({
    "settings": [
        {"name": "oscIP1", "value": "192.168.4.2"},
        {"name": "oscPORT1", "value": 8000},
        {"name": "oscIP2", "value": "192.168.0.100"},
        {"name": "oscPORT2", "value": 8000},
        {"name": "localPORT", "value": 8000},
        {"name": "lcdDelay", "value": 3000},
        {"name": "jabThreshold", "value": 8},
        {"name": "shakeThreshold", "value": 1.2}
    ]
})json";
