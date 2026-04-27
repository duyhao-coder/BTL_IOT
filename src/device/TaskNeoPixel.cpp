#include "TaskNeoPixel.h"
#include <WiFi.h>

void neo_blinky(void *pvParameters) {
    Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
    DHTData_t* sharedData = (DHTData_t*)pvParameters;

    strip.begin();
    strip.setBrightness(50);
    strip.clear();
    strip.show();

    float h = 0;
    NeoMode currentMode = NEO_MODE_AUTO; 
    uint32_t color = strip.Color(0, 0, 0);

    // Mảng màu báo hiệu AP Mode
    uint32_t apColors[] = {
        strip.Color(255, 0, 0),     // Đỏ
        strip.Color(0, 255, 0),     // Xanh lá
        strip.Color(0, 0, 255),     // Xanh dương
        strip.Color(255, 0, 255),   // Tím
        strip.Color(255, 255, 255)  // Trắng
    };
    int apColorIndex = 0;

    while (1) {
        // =========================================================
        // 1. ĐỌC DATA VÀ LỆNH TỪ WEBSERVER / CORE IOT TRƯỚC
        // =========================================================
        if (xSemaphoreTake(sharedData->xMutex, portMAX_DELAY) == pdTRUE) {
            h = sharedData->humidity;            
            currentMode = sharedData->neoMode;   
            xSemaphoreGive(sharedData->xMutex);
        }

        // =========================================================
        // 2. ƯU TIÊN SỐ 1: KIỂM TRA LỆNH ÉP TẮT (TỪ MỌI NƠI)
        // =========================================================
        if (currentMode == NEO_MODE_OFF) {
           strip.setPixelColor(0, strip.Color(0, 0, 0)); // Tắt đèn
           strip.show();
           vTaskDelay(pdMS_TO_TICKS(1000));
           continue; // Lệnh chặn: Đã tắt thì không xét AP hay Độ ẩm nữa
        }

        // =========================================================
        // 3. NẾU LÀ CHẾ ĐỘ AUTO -> XÉT TRẠNG THÁI MẠNG
        // =========================================================
        
        // --- 3.1. Chưa kết nối WiFi (AP Mode) -> Nháy 5 màu báo hiệu ---
        if (WiFi.status() != WL_CONNECTED) {
            strip.setPixelColor(0, apColors[apColorIndex]);
            strip.show();
            
            apColorIndex++;
            if (apColorIndex > 4) apColorIndex = 0;
            
            vTaskDelay(pdMS_TO_TICKS(500)); 
            continue; 
        }

        // --- 3.2. Đã kết nối WiFi -> Sáng theo độ ẩm bình thường ---
        if (h < 20.0) {
            color = strip.Color(255, 0, 0);      
        } 
        else if (h >= 20.0 && h < 40.0) {
            color = strip.Color(255, 0, 255);    
        } 
        else if (h >= 40.0 && h < 60.0) {
            color = strip.Color(255, 255, 255);  
        } 
        else if (h >= 60.0 && h < 80.0) {
            color = strip.Color(0, 255, 0);      
        } 
        else { 
            color = strip.Color(0, 0, 255);      
        }

        strip.setPixelColor(0, color);
        strip.show();
        vTaskDelay(pdMS_TO_TICKS(1000)); 
    }
}