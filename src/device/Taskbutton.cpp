#include "Taskbutton.h"

void TaskButtonConfig(void *pvParameters) {
  bool lastState = HIGH;
  bool triggered = false;
  unsigned long pressedAt = 0;
  const uint32_t LONG_PRESS_MS = 3000;

  for (;;) {
    int state = digitalRead(BTN_CONFIG_PIN);

    if (state == LOW && lastState == HIGH) {
      pressedAt = millis();
      triggered = false;
    }

    if (state == LOW && !triggered && millis() - pressedAt > LONG_PRESS_MS) {
      Serial.println("🔘 BOOT long-press -> Gửi tín hiệu Reset hệ thống!");
      
      // Phát tín hiệu qua Semaphore thay vì gọi hàm xóa trực tiếp
      if (xResetSignal != NULL) {
          xSemaphoreGive(xResetSignal);
      }
      
      triggered = true; 
    }

    lastState = state;
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}