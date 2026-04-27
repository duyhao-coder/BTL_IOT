// #include "TaskDHT20.h"
// #include <Wire.h>

// #define I2C_SDA 11
// #define I2C_SCL 12
// #define TEMP_DELAY 2000
// #define HUMI_DELAY 2000

// void InitDHT20() {
//     Serial.println("Initializing DHT20...");
//     Wire.begin(I2C_SDA, I2C_SCL);
//     // 1. Cấp phát động cho cảm biến và struct để tránh dùng biến toàn cục 
//     DFRobot_DHT20* myDht = new DFRobot_DHT20();
//     DHTData_t* sharedData = (DHTData_t*)malloc(sizeof(DHTData_t));

//     if (myDht->begin() != 0) {
//         Serial.println("DHT20 initialization failed!");
//         return;
//     }

//     // 2. Khởi tạo Mutex 
//     sharedData->dht = myDht;
//     sharedData->xMutex = xSemaphoreCreateMutex();
//     sharedData->temperature = 0.0;
//     sharedData->humidity = 0.0;

//     if (sharedData->xMutex != NULL) {
//         // 3. Truyền con trỏ struct vào tham số pvParameters của Task 
//         xTaskCreate(TaskTemperature, "TaskTemperature", 4096, (void *)sharedData, 1, NULL);
//         xTaskCreate(TaskHumidity,    "TaskHumidity",    4096, (void *)sharedData, 1, NULL);
        
//         
//     }
// }
// void TaskTemperature(void *pvParameters) {
//     DHTData_t* data = (DHTData_t*)pvParameters;

//     for (;;) {
//         if (xSemaphoreTake(data->xMutex, portMAX_DELAY) == pdTRUE) {

//             float t = random(0, 400) / 10.0; // 0.0 → 40.0

//             data->temperature = t;

//             Serial.print("Temp: ");
//             Serial.println(t);

//             xSemaphoreGive(data->xMutex);
//         }

//         vTaskDelay(pdMS_TO_TICKS(TEMP_DELAY));
//     }
// }
// void TaskHumidity(void *pvParameters) {
//     DHTData_t* data = (DHTData_t*)pvParameters;

//     for (;;) {
//         if (xSemaphoreTake(data->xMutex, portMAX_DELAY) == pdTRUE) {

//             float h = random(0, 400) / 10.0; // 0.0 → 40.0

//             data->humidity = h;

//             Serial.print("Humi: ");
//             Serial.println(h);

//             xSemaphoreGive(data->xMutex);
//         }

//         vTaskDelay(pdMS_TO_TICKS(HUMI_DELAY));
//     }
// }
#include "TaskDHT20.h"
#include <Wire.h>

#define I2C_SDA 11
#define I2C_SCL 12
#define TEMP_DELAY 5000
#define HUMI_DELAY 5000

// Thay đổi kiểu trả về từ void sang DHTData_t*
// Thay đổi kiểu trả về từ void sang DHTData_t*
// Thay đổi kiểu trả về từ void sang DHTData_t*
DHTData_t* InitDHT20() {
    Serial.println("--- Mode: Simulation (No Hardware) ---");
    
    DHTData_t* sharedData = (DHTData_t*)malloc(sizeof(DHTData_t));  
    sharedData->xLCDUpdateSem = NULL;
    sharedData->lcd = NULL;
    sharedData->alertState = LCD_NORMAL;
    sharedData->otaState = OTA_IDLE;
    sharedData->otaProgress = 0;
    sharedData->xMutex = xSemaphoreCreateMutex();
    sharedData->temperature = 0.0;
    sharedData->humidity = 0.0;
    sharedData->ledMode = LED_MODE_AUTO;
    sharedData->neoMode = NEO_MODE_AUTO;

    // KHỞI TẠO ĐÚNG 1 BIẾN CHỮ
    strncpy(sharedData->AI_log, "UNKNOWN", sizeof(sharedData->AI_log));

    xTaskCreate(TaskTemperature, "TaskTemp", 4096, (void *)sharedData, 1, NULL);
    xTaskCreate(TaskHumidity,    "TaskHumi", 4096, (void *)sharedData, 1, NULL);
    sharedData->xResetSignal = xSemaphoreCreateBinary();
    
    return sharedData; 
}
void TaskTemperature(void *pvParameters) {
    DHTData_t* data = (DHTData_t*)pvParameters;

    for (;;) {
        // Cố gắng lấy Mutex để ghi dữ liệu
        if (xSemaphoreTake(data->xMutex, portMAX_DELAY) == pdTRUE) {
            
            // Random từ 0 đến 400 rồi chia 10 để lấy 1 chữ số thập phân
            float t = (float)random(20, 301) / 10.0; 
            // float t = 5.0;

            data->temperature = t;
            if (t < 20) data->alertState = LCD_NORMAL;
            else if (t >= 20 && t < 27) data->alertState = LCD_WARN;
            else if (t >= 27 && t < 32) data->alertState = LCD_CRITICAL;
            else data->alertState = LCD_DANGER;

            // Serial.print("[Sensor] Temperature updated: ");
            // Serial.print(data->temperature);
            // Serial.println(" *C");

            // Nhả Mutex sau khi ghi xong
            xSemaphoreGive(data->xMutex);
            if (data->xLCDUpdateSem != NULL) {
                xSemaphoreGive(data->xLCDUpdateSem);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(TEMP_DELAY));
    }
}

void TaskHumidity(void *pvParameters) {
    DHTData_t* data = (DHTData_t*)pvParameters;

    for (;;) {
        if (xSemaphoreTake(data->xMutex, portMAX_DELAY) == pdTRUE) {

            // Giả lập độ ẩm từ 0% đến 40% (theo yêu cầu của ông)
            float h = (float)random(30, 701) / 10.0;
            // float h = 5.0;

            data->humidity = h;

            // Serial.print("[Sensor] Humidity updated: ");
            // Serial.print(data->humidity);
            // Serial.println(" %");

            xSemaphoreGive(data->xMutex);
        }

        vTaskDelay(pdMS_TO_TICKS(HUMI_DELAY));
    }
}