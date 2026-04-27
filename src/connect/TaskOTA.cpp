#include "TaskOTA.h"

OTAManager otaManager;

DHTData_t* OTAManager::otaSharedData = nullptr; // Khởi tạo con trỏ

void OTAManager::progressCb(const size_t& currentChunk, const size_t& totalChunks) {
    int percent = (currentChunk * 100) / totalChunks;
    Serial.printf("[CoreIoT OTA] ⏳ Đang tải: %d%%\n", percent);

    // Kích hoạt LCD hiển thị phần trăm
    if (otaSharedData) {
        if (xSemaphoreTake(otaSharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            otaSharedData->otaState = OTA_UPDATING;
            otaSharedData->otaProgress = percent;
            xSemaphoreGive(otaSharedData->xMutex);
            xSemaphoreGive(otaSharedData->xLCDUpdateSem); // Đánh thức LCD
        }
    }
}

void OTAManager::updatedCb(const bool& success) {
    if (otaSharedData) {
        if (xSemaphoreTake(otaSharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            otaSharedData->otaState = success ? OTA_SUCCESS : OTA_FAILED;
            xSemaphoreGive(otaSharedData->xMutex);
            xSemaphoreGive(otaSharedData->xLCDUpdateSem);
        }
    }
    delay(2000); // Cho người dùng đọc dòng chữ 2 giây
    if (success) esp_restart();
}
void OTAManager::processOTA(ThingsBoard& tb, const char* fwTitle, const char* fwVersion) {
    if (!tb.connected()) return;

    if (!fwInfoSent) {
        fwInfoSent = tb.Firmware_Send_Info(fwTitle, fwVersion);
    }

    if (!otaRequested && fwInfoSent) {
        Serial.println("[CoreIoT OTA] 📡 Đang chờ lệnh cập nhật từ Server...");
        
        // THÊM CHỮ "static" VÀO ĐẦU DÒNG NÀY:
        static const OTA_Update_Callback callback(
            &progressCb, 
            &updatedCb, 
            fwTitle, 
            fwVersion, 
            &updater, 
            10,      
            4096     
        );
        
        otaRequested = tb.Start_Firmware_Update(callback);
    }
}