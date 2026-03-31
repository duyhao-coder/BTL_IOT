
#ifndef INC_TASKDHT20_H_
#define INC_TASKDHT20_H_

#include "globals.h"

// Struct này đóng vai trò là "vùng nhớ an toàn" 
typedef struct {
    DFRobot_DHT20* dht;           // Đối tượng cảm biến
    SemaphoreHandle_t xMutex;      // Chốt bảo vệ (Mutex)
    float temperature;             // Dữ liệu nhiệt độ
    float humidity;                // Dữ liệu độ ẩm
} DHTData_t;

DHTData_t* InitDHT20();
void TaskTemperature(void *pvParameters);
void TaskHumidity(void *pvParameters);

#endif
