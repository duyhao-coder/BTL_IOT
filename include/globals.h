#ifndef GLOBALS_H
#define GLOBALS_H
#pragma once

// 1. INCLUDE CÁC THƯ VIỆN HỆ THỐNG 
#include <Arduino.h>
#include <DFRobot_DHT20.h>
#include <Adafruit_NeoPixel.h>
#include <nvs_flash.h>
#include <WiFi.h>
#include <Preferences.h>
#include <WiFiClient.h>
#include <Update.h>
#include <ElegantOTA.h>
// --- ĐỊNH NGHĨA TRẠNG THÁI ---
enum LedMode {
    LED_MODE_AUTO = 0,
    LED_MODE_ON   = 1,
    LED_MODE_OFF  = 2
};

enum NeoMode {
    NEO_MODE_AUTO = 0,
    NEO_MODE_OFF  = 1
};



// 3. INCLUDE CÁC FILE HEADER 

#include "../src/device/TaskDHT20.h"
#include "../src/device/TaskBlinky.h"
#include "../src/device/TaskNeoPixel.h"
#include "../src/device/Taskbutton.h"
#include "../src/device/TaskLCD.h"
#include "../src/connect/WiFiWebManager.h"
#include "../src/connect/TinyML.h"
#include "../src/connect/TaskCoreIoT.h"
#include "../src/connect/TaskOTA.h"

#endif