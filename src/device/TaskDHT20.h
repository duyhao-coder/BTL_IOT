#ifndef INC_TASKDHT20_H_
#define INC_TASKDHT20_H_

#include "globals.h"

// --- THÊM: Các trạng thái của LCD ---
enum LCDAlertState { LCD_NORMAL, LCD_WARN, LCD_CRITICAL, LCD_DANGER };
enum LCDOTAState   { OTA_IDLE, OTA_NEW_FW, OTA_UPDATING, OTA_SUCCESS, OTA_FAILED };

// Khai báo trước class LCD để dùng con trỏ
class LiquidCrystal_I2C; 

struct DHTData_t {
    DFRobot_DHT20* dht;            
    SemaphoreHandle_t xMutex;      
    float temperature;             
    float humidity;                
    
    LedMode ledMode;
    NeoMode neoMode;
    SemaphoreHandle_t xResetSignal;
    char AI_log[10];   

    // --- THÊM: Quản lý LCD bằng RTOS ---
    LiquidCrystal_I2C* lcd;           // Con trỏ đối tượng LCD (Không dùng toàn cục)
    SemaphoreHandle_t xLCDUpdateSem;  // Semaphore kích hoạt Update LCD
    LCDAlertState alertState;
    LCDOTAState otaState;
    int otaProgress;
};

DHTData_t* InitDHT20();
void TaskTemperature(void *pvParameters);
void TaskHumidity(void *pvParameters);

#endif