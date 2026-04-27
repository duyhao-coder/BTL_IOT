#ifndef TASK_OTA_H
#define TASK_OTA_H

#include <ThingsBoard.h>
#include <Arduino_ESP32_Updater.h> // Updater chuyên dụng cho ESP32 của bản 0.11.4
#include "globals.h"
class OTAManager {
private:
    Arduino_ESP32_Updater updater; 
    bool fwInfoSent = false;
    bool otaRequested = false;

    static void progressCb(const size_t& currentChunk, const size_t& totalChunks);
    static void updatedCb(const bool& success);

public:
    OTAManager() = default;
    void processOTA(ThingsBoard& tb, const char* fwTitle, const char* fwVersion);
    static DHTData_t* otaSharedData; // Con trỏ tĩnh tạm thời để callback với tới
    void setSharedData(DHTData_t* data) { otaSharedData = data; }
};

extern OTAManager otaManager;

#endif