#ifndef TASK_LCD_H
#define TASK_LCD_H

#include "globals.h"
#include <LiquidCrystal_I2C.h>
struct DHTData_t;
void InitLCD(DHTData_t* sharedData);
void UpdateLCD(void *pvParameters);

#endif