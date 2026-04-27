/**
 * @file main.cpp
 * @brief Main entry point for ESP32 Smart Home / IoT Project
 */
// Thư viện include 
#include "globals.h"


// ============================================================================
// TASK: QUẢN LÝ IOT (IoT MANAGER)
// ============================================================================
void IoT_Manager_Task(void *pvParameters) {
    // Biến cục bộ lưu trữ Task Handle (Tuyệt đối an toàn)
    DHTData_t* sharedData = (DHTData_t*)pvParameters;
    TaskHandle_t hCoreIoT    = NULL;
    TaskHandle_t hTelemetry  = NULL;
    TaskHandle_t hAttributes = NULL;
    TaskHandle_t hTbLoop     = NULL;
    for (;;) {
        // Đợi tín hiệu Reset từ nút nhấn (chờ vô tận)
        if (xSemaphoreTake(sharedData->xResetSignal, portMAX_DELAY) == pdTRUE) {
            Serial.println("[IoT_MGR] Nhận tín hiệu Reset. Đang dừng các Task IoT...");
            
            // Dọn dẹp an toàn các Task con
            if (hCoreIoT)    { vTaskDelete(hCoreIoT);    hCoreIoT = NULL; }
            if (hTelemetry)  { vTaskDelete(hTelemetry);  hTelemetry = NULL; }
            if (hAttributes) { vTaskDelete(hAttributes); hAttributes = NULL; }
            if (hTbLoop)     { vTaskDelete(hTbLoop);     hTbLoop = NULL; }

            Serial.println("[IoT_MGR] Đã dọn dẹp xong. Tiến hành Reset WiFi...");
            WiFiWebManager::resetStatic();

            // Tự kết liễu Task quản lý này sau khi hoàn thành nhiệm vụ
            vTaskDelete(NULL); 
        }
    }
}
void System_Monitor_Task(void *pvParameters) {
    for(;;) {
        Serial.println("\n--- THỐNG KÊ TÀI NGUYÊN ESP32-S3 ---");
        
        // 1. RAM tổng còn trống (để load model TinyML sau này)
        Serial.printf("Free Heap     : %d bytes\n", ESP.getFreeHeap());
        
        // 2. RAM trống thấp nhất từng ghi nhận (Nếu về gần 0 là hệ thống sắp Crash/Reset)
        Serial.printf("Min Free Heap : %d bytes\n", ESP.getMinFreeHeap());
        
        // 3. Đo dung lượng Stack CÒN TRỐNG của chính Task này
        Serial.printf("Monitor Stack : %d words\n", uxTaskGetStackHighWaterMark(NULL));
        
        Serial.println("------------------------------------");
        
        // In báo cáo mỗi 10 giây (không làm rác Serial)
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
// ============================================================================
// HÀM KHỞI TẠO (SETUP)
// ============================================================================
void setup() {
    // --- 1. Khởi tạo Cơ bản & Phần cứng ---
    Serial.begin(115200);
    delay(2000); // Chờ Serial ổn định
    Serial.println("\n=======================================");
    Serial.println("[SYSTEM] Bắt đầu khởi động hệ thống...");

    // Khởi tạo tín hiệu RTOS trước khi phân bổ Task
    pinMode(BTN_CONFIG_PIN, INPUT_PULLUP);

    // --- 2. Khởi tạo Mạng (WiFi/Radio) ---
    Serial.println("[WIFI] Đang dọn dẹp cấu hình mạng cũ...");
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(500);

    Serial.println("[WIFI] Bắt đầu khởi chạy WiFi Manager...");
    if (WiFiWebManager::start("Duy_ESP32", "12345678")) {
        Serial.println("[WIFI] Đã kết nối thành công vào WiFi cục bộ.");
    } else {
        Serial.println("[WIFI] Đang phát Access Point (Duy_ESP32) để cấu hình.");
    }

    delay(3000); // Chờ sóng Radio ổn định

    // --- 3. Khởi tạo Cảm biến (Sensors) ---
    Serial.println("[SENSOR] Đang khởi tạo cảm biến DHT20...");
    DHTData_t* sharedData = InitDHT20(); 
    WiFiWebManager::setSystemDataStatic(sharedData);
    // =======================================================
    // THÊM: KHỞI TẠO VÀ ĐĂNG KÝ TASK LCD BẰNG RTOS TẠI ĐÂY
    Serial.println("[LCD] Đang khởi tạo màn hình LCD...");
    InitLCD(sharedData); 
    // --- 4. Khởi tạo FreeRTOS Tasks ---
    Serial.println("[SYSTEM] Đang phân bổ các Task FreeRTOS...");

    // Task luồng điều khiển (Core 1 - Chạy chung với Arduino/WiFi)
    // xTaskCreatePinnedToCore(WiFi_Monitor_Task, "WiFiMonitor", 2048, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(IoT_Manager_Task, "IoT_Manager",  4096, (void*)sharedData, 1, NULL, 1);
    xTaskCreatePinnedToCore(TaskButtonConfig, "ButtonConfig", 2048, (void*)sharedData, 1, NULL, 1);
    // xTaskCreatePinnedToCore(System_Monitor_Task, "SysMonitor", 2048, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(TaskCoreIoT, "Task_CoreIoT", 8192, (void*)sharedData, 1, NULL, 1);

    // Task ngoại vi chạy liên tục (Core 0 - Tránh xung đột với sóng WiFi)
    xTaskCreatePinnedToCore(tiny_ml_task,"Task_TinyML",10240,(void*)sharedData,1,NULL,0);
    if (sharedData != NULL) {
        xTaskCreatePinnedToCore(led_blinky, "Task_LED", 2048, (void*)sharedData, 1, NULL, 0);
        xTaskCreatePinnedToCore(neo_blinky, "Task_Neo", 4096, (void*)sharedData, 1, NULL, 0);
        Serial.println("[SYSTEM] Khởi tạo các Task phần cứng thành công.");
    } else {
        Serial.println("[ERROR] Lỗi cấp phát dữ liệu cảm biến, hủy chạy Task điều khiển!");
    }

    Serial.println("[SYSTEM] Khởi động hoàn tất!");
    Serial.println("=======================================\n");
}


// ============================================================================
// VÒNG LẶP CHÍNH (LOOP)
// ============================================================================
void loop() {
    vTaskDelay(pdMS_TO_TICKS(100));
}

