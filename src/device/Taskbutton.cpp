#include "Taskbutton.h"

void TaskButtonConfig(void *pvParameters) {
  // LẤY DỮ LIỆU TỪ THAM SỐ
  DHTData_t* sharedData = (DHTData_t*)pvParameters;

  bool lastState = HIGH;
  bool triggered = false;
  unsigned long pressedAt = 0;
  const uint32_t LONG_PRESS_MS = 3000;

  
  for (;;) {
    int state = digitalRead(BTN_CONFIG_PIN);
    // ...
    if (state == LOW && !triggered && millis() - pressedAt > LONG_PRESS_MS) {
      Serial.println("🔘 BOOT long-press -> Gửi tín hiệu Reset hệ thống!");
      
      // GỌI SEMAPHORE TỪ SHARED_DATA
      if (sharedData != NULL && sharedData->xResetSignal != NULL) {
          xSemaphoreGive(sharedData->xResetSignal);
      }
      
      triggered = true; 
    }

    lastState = state;
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}