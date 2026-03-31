#ifndef TASKBLINKY_H_
#define TASKBLINKY_H_

#include "device/TaskDHT20.h" // Để lấy định nghĩa DHTData_t

#define LED_GPIO 48

// Hàm chạy Task
void led_blinky(void *pvParameters);

#endif