#include "TaskBlinky.h"

void led_blinky(void *pvParameters) {
    DHTData_t* sharedData = (DHTData_t*)pvParameters;
    pinMode(LED_GPIO, OUTPUT);
    
    float currentTemp = 0;
    LedMode currentMode = LED_MODE_AUTO; // Thêm biến lưu mode hiện tại

    while (1) {
        // Lấy Mutex 1 LẦN DUY NHẤT để đọc cả Nhiệt độ lẫn Chế độ LED
        if (xSemaphoreTake(sharedData->xMutex, portMAX_DELAY) == pdTRUE) {
            currentTemp = sharedData->temperature;
            currentMode = sharedData->ledMode;
            xSemaphoreGive(sharedData->xMutex); 
        }

        // --- 1. XỬ LÝ LỆNH FORCE ON TỪ WEB/APP ---
        if (currentMode == LED_MODE_ON) {
            digitalWrite(LED_GPIO, HIGH);
            vTaskDelay(pdMS_TO_TICKS(500));
            continue; 
        }
        
        // --- 2. XỬ LÝ LỆNH FORCE OFF TỪ WEB/APP (Đoạn code bạn bị thiếu) ---
        if (currentMode == LED_MODE_OFF) {
            digitalWrite(LED_GPIO, LOW);
            vTaskDelay(pdMS_TO_TICKS(500));
            continue; // Bỏ qua đoạn nhiệt độ bên dưới
        }

        // --- 3. CHẾ ĐỘ AUTO: SÁNG THEO NHIỆT ĐỘ ---
        if (currentTemp < 20.0) {
            // Mức 1: Tắt hẳn
            digitalWrite(LED_GPIO, LOW);
            vTaskDelay(pdMS_TO_TICKS(500)); 
        } 
        else if (currentTemp >= 20.0 && currentTemp < 27.0) {
            // Mức 2: Bật liên tục
            digitalWrite(LED_GPIO, HIGH);
            vTaskDelay(pdMS_TO_TICKS(500));
        } 
        else if (currentTemp >= 27.0 && currentTemp < 32.0) {
            // Mức 3: Nháy chậm (1s)
            digitalWrite(LED_GPIO, HIGH);
            vTaskDelay(pdMS_TO_TICKS(1000));
            digitalWrite(LED_GPIO, LOW);
            vTaskDelay(pdMS_TO_TICKS(1000));
        } 
        else if (currentTemp >= 32.0 && currentTemp < 37.0) {
            // Mức 4: Nháy nhanh (0.5s)
            digitalWrite(LED_GPIO, HIGH);
            vTaskDelay(pdMS_TO_TICKS(500));
            digitalWrite(LED_GPIO, LOW);
            vTaskDelay(pdMS_TO_TICKS(500));
        } 
        else {
            // Mức 5: Nháy rất nhanh (> 37°C - Nguy hiểm)
            digitalWrite(LED_GPIO, HIGH);
            vTaskDelay(pdMS_TO_TICKS(150));
            digitalWrite(LED_GPIO, LOW);
            vTaskDelay(pdMS_TO_TICKS(150));
        }
    }
}