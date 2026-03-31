#include "globals.h"

void setup() {
  Serial.begin(115200U);
  delay(2000);
  DHTData_t* myData = InitDHT20();
  if (myData != NULL) {
    xTaskCreate(neo_blinky,"NeoPixelTask",4096,(void*)myData,1, NULL);
  }
  

}

void loop() {
  vTaskDelay(portMAX_DELAY);
}
