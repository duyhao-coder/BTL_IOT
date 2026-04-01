
#ifndef TASKNEOPIXEL_H_
#define TASKNEOPIXEL_H_

#include "globals.h"
#include "device/TaskDHT20.h" // Để lấy định nghĩa DHTData_t

#define NEO_PIN 45
#define LED_COUNT 1 

void neo_blinky(void *pvParameters);

#endif
