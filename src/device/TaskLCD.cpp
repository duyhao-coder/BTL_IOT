// #include "TaskLCD.h"

// #define MY_SDA 11
// #define MY_SCL 12

// void InitLCD(DHTData_t* sharedData) {
//     // Cấp phát động LCD để tránh biến toàn cục
//     LiquidCrystal_I2C* lcd = new LiquidCrystal_I2C(0x21, 16, 2);
//     lcd->init(MY_SDA, MY_SCL);
//     lcd->backlight();
//     lcd->setCursor(0, 0);
//     lcd->print("System Booting..");

//     // Lưu vào sharedData để truyền cho các Task
//     sharedData->lcd = lcd;

//     // Tạo Binary Semaphore kích hoạt màn hình
//     if (sharedData->xLCDUpdateSem == NULL) {
//         sharedData->xLCDUpdateSem = xSemaphoreCreateBinary();
//     }

//     Serial.println("[SYSTEM] LCD RTOS initialized.");
//     Serial.println("[LCD_MOCK] System Booting..");
    
//     // Tạo Task xử lý độc lập cho LCD
//     xTaskCreate(UpdateLCD, "TaskLCD", 4096, (void*)sharedData, 1, NULL);
// }

// void UpdateLCD(void *pvParameters) {
//     DHTData_t* data = (DHTData_t*)pvParameters;
//     LiquidCrystal_I2C* lcd = data->lcd;

//     for (;;) {
//         // Task sẽ ngủ ở đây, chỉ thức dậy khi có Semaphore gửi tới
//         if (xSemaphoreTake(data->xLCDUpdateSem, portMAX_DELAY) == pdTRUE) {
            
//             // 1. Khóa Mutex lấy data an toàn
//             float t = 0.0, h = 0.0;
//             LCDAlertState alert = LCD_NORMAL;
//             LCDOTAState ota = OTA_IDLE;
//             int progress = 0;

//             if (xSemaphoreTake(data->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
//                 t = data->temperature;
//                 h = data->humidity;
//                 alert = data->alertState;
//                 ota = data->otaState;
//                 progress = data->otaProgress;
//                 xSemaphoreGive(data->xMutex);
//             }

//             lcd->clear();

//             // 2. ƯU TIÊN MÀN HÌNH OTA LÊN ĐẦU
//             if (ota != OTA_IDLE) {
//                 if (ota == OTA_UPDATING) {
//                     lcd->setCursor(0, 0); lcd->print("Updating FW...  ");
//                     lcd->setCursor(0, 1);
//                     if (progress > 0) {
//                         char progStr[17];
//                         snprintf(progStr, sizeof(progStr), "Progress: %d%%   ", progress);
//                         lcd->print(progStr);
//                         // Giả lập in ra Serial
//                         Serial.printf("[LCD_MOCK] Updating FW... Progress: %d%%\n", progress);
//                     } else {
//                         lcd->print("Please wait...  ");
//                         // Giả lập in ra Serial
//                         Serial.println("[LCD_MOCK] Updating FW... Please wait...");
//                     }
//                 } 
//                 else if (ota == OTA_SUCCESS) {
//                     lcd->setCursor(0, 0); lcd->print("Update Done!    ");
//                     lcd->setCursor(0, 1); lcd->print("Rebooting...    ");
//                     Serial.println("[LCD_MOCK] Update Done! Rebooting...");
//                 } 
//                 else if (ota == OTA_FAILED) {
//                     lcd->setCursor(0, 0); lcd->print("Update Failed!  ");
//                     lcd->setCursor(0, 1); lcd->print("Retry later     ");
//                     Serial.println("[LCD_MOCK] Update Failed! Retry later");
//                 }
//             } 
//             // 3. NẾU KHÔNG CÓ OTA -> HIỂN THỊ CẢM BIẾN
//             else {
//                 char row0[17];
//                 // T:25C H:60%
//                 snprintf(row0, sizeof(row0), "T:%.0fC H:%.0f%%   ", t, h);
//                 lcd->setCursor(0, 0);
//                 lcd->print(row0);

//                 lcd->setCursor(0, 1);
//                 String stateStr = "";
//                 switch (alert) {
//                     case LCD_NORMAL:   lcd->print("State: NORMAL   "); stateStr = "NORMAL"; break;
//                     case LCD_WARN:     lcd->print("State: WARN!    "); stateStr = "WARN!"; break;
//                     case LCD_CRITICAL: lcd->print("State: CRITICAL "); stateStr = "CRITICAL"; break;
//                     case LCD_DANGER:   lcd->print("State: DANGER!  "); stateStr = "DANGER!"; break;
//                 }
//                 // Giả lập in màn hình Cảm biến ra Serial
//                 Serial.printf("[LCD_MOCK] %s | State: %s\n", row0, stateStr.c_str());
//             }
//         }
//     }
// }





#include "TaskLCD.h"

#define MY_SDA 11
#define MY_SCL 12

void InitLCD(DHTData_t* sharedData) {
    // Cấp phát động LCD
    LiquidCrystal_I2C* lcd = new LiquidCrystal_I2C(0x21, 16, 2);
    
    // TẠM TẮT KHI CHƯA CÓ HARDWARE ĐỂ TRÁNH TREO MẠCH
    // lcd->init(MY_SDA, MY_SCL);
    // lcd->backlight();
    // lcd->setCursor(0, 0);
    // lcd->print("System Booting..");

    sharedData->lcd = lcd;

    if (sharedData->xLCDUpdateSem == NULL) {
        sharedData->xLCDUpdateSem = xSemaphoreCreateBinary();
    }

    Serial.println("[SYSTEM] LCD RTOS initialized.");
    Serial.println("[LCD_MOCK] System Booting..");
    
    xTaskCreate(UpdateLCD, "TaskLCD", 4096, (void*)sharedData, 1, NULL);
}

void UpdateLCD(void *pvParameters) {
    DHTData_t* data = (DHTData_t*)pvParameters;
    LiquidCrystal_I2C* lcd = data->lcd;

    for (;;) {
        if (xSemaphoreTake(data->xLCDUpdateSem, portMAX_DELAY) == pdTRUE) {
            
            float t = 0.0, h = 0.0;
            LCDAlertState alert = LCD_NORMAL;
            LCDOTAState ota = OTA_IDLE;
            int progress = 0;

            if (xSemaphoreTake(data->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                t = data->temperature;
                h = data->humidity;
                alert = data->alertState;
                ota = data->otaState;
                progress = data->otaProgress;
                xSemaphoreGive(data->xMutex);
            }

            // TẠM TẮT LỆNH HARDWARE
            // lcd->clear();

            if (ota != OTA_IDLE) {
                if (ota == OTA_UPDATING) {
                    // lcd->setCursor(0, 0); lcd->print("Updating FW...  ");
                    // lcd->setCursor(0, 1);
                    if (progress > 0) {
                        char progStr[17];
                        snprintf(progStr, sizeof(progStr), "Progress: %d%%   ", progress);
                        // lcd->print(progStr);
                        Serial.printf("[LCD_MOCK] Updating FW... Progress: %d%%\n", progress);
                    } else {
                        // lcd->print("Please wait...  ");
                        Serial.println("[LCD_MOCK] Updating FW... Please wait...");
                    }
                } 
                else if (ota == OTA_SUCCESS) {
                    // lcd->setCursor(0, 0); lcd->print("Update Done!    ");
                    // lcd->setCursor(0, 1); lcd->print("Rebooting...    ");
                    Serial.println("[LCD_MOCK] Update Done! Rebooting...");
                } 
                else if (ota == OTA_FAILED) {
                    // lcd->setCursor(0, 0); lcd->print("Update Failed!  ");
                    // lcd->setCursor(0, 1); lcd->print("Retry later     ");
                    Serial.println("[LCD_MOCK] Update Failed! Retry later");
                }
            } 
            else {
                char row0[17];
                snprintf(row0, sizeof(row0), "T:%.0fC H:%.0f%%   ", t, h);
                // lcd->setCursor(0, 0);
                // lcd->print(row0);
                // lcd->setCursor(0, 1);

                String stateStr = "";
                switch (alert) {
                    case LCD_NORMAL:   /* lcd->print("State: NORMAL   "); */ stateStr = "NORMAL"; break;
                    case LCD_WARN:     /* lcd->print("State: WARN!    "); */ stateStr = "WARN!"; break;
                    case LCD_CRITICAL: /* lcd->print("State: CRITICAL "); */ stateStr = "CRITICAL"; break;
                    case LCD_DANGER:   /* lcd->print("State: DANGER!  "); */ stateStr = "DANGER!"; break;
                }
                Serial.printf("[LCD_MOCK] %s | State: %s\n", row0, stateStr.c_str());
            }
        }
    }
}