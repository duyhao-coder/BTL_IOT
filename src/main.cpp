#include "globals.h"

void setup() {
  Serial.begin(115200U);
  delay(2000);
  DHTData_t* sharedData = InitDHT20();
  if (sharedData != NULL) {
    // Truyền sharedData vào thay vì NULL
    xTaskCreatePinnedToCore(led_blinky, "led_blinky", 2048, (void*)sharedData, 1, NULL, 1);
    xTaskCreatePinnedToCore(neo_blinky, "NeoPixelTask", 4096, (void*)sharedData, 1, NULL, 1);

  }
  

}

void loop() {
  vTaskDelay(portMAX_DELAY);
}
