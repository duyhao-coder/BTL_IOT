#include "TaskNeoPixel.h"

void neo_blinky(void *pvParameters) {
    // 1. Dời đối tượng strip vào đây để biến nó thành biến cục bộ (an toàn tuyệt đối)
    Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);

    // Ép kiểu pvParameters về con trỏ DHTData_t
    DHTData_t* sharedData = (DHTData_t*)pvParameters;

    strip.begin();
    strip.setBrightness(50);
    strip.clear();
    strip.show();

    float h = 0;
    NeoMode currentMode = NEO_MODE_AUTO; // Biến lưu chế độ hiện tại
    uint32_t color = strip.Color(0, 0, 0);

    while (1) {
        // --- 2. ĐỌC DATA VÀ CHẾ ĐỘ AN TOÀN TỪ STRUCT CHUNG ---
        if (xSemaphoreTake(sharedData->xMutex, portMAX_DELAY) == pdTRUE) {
            h = sharedData->humidity;            // Đọc độ ẩm
            currentMode = sharedData->neoMode;   // Đọc chế độ điều khiển từ Web
            xSemaphoreGive(sharedData->xMutex);
        }

        // --- 3. KIỂM TRA CHẾ ĐỘ TỪ WEB ---
        if (currentMode == NEO_MODE_OFF) {
           strip.setPixelColor(0, strip.Color(0, 0, 0));
           strip.show();
           vTaskDelay(pdMS_TO_TICKS(1000));
           continue; // Bỏ qua phần set màu theo độ ẩm bên dưới
        }

        // --- 4. LOGIC MÀU SẮC THEO ĐỘ ẨM ---
        if (h < 20.0) {
            color = strip.Color(255, 0, 0);      // 🔴 Đỏ: Rất khô
        } 
        else if (h >= 20.0 && h < 40.0) {
            color = strip.Color(255, 0, 255);    // 🟣 Tím: Khô
        } 
        else if (h >= 40.0 && h < 60.0) {
            color = strip.Color(255, 255, 255);  // ⚪ Trắng: Bình thường
        } 
        else if (h >= 60.0 && h < 80.0) {
            color = strip.Color(0, 255, 0);      // 🟢 Xanh lá: Ẩm tốt
        } 
        else { // h >= 80
            color = strip.Color(0, 0, 255);      // 🔵 Xanh dương: Rất ẩm
        }

        // Cập nhật LED
        strip.setPixelColor(0, color);
        strip.show();
        vTaskDelay(pdMS_TO_TICKS(1000)); // Cập nhật màu LED mỗi giây
    }
}