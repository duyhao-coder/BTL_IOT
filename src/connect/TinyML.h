#ifndef INC_TINYML_H_
#define INC_TINYML_H_

#include "globals.h"
#include "dht_anomaly_model.h"
#include "LittleFS.h"
// Khai báo Task chạy TinyML
void tiny_ml_task(void *pvParameters);

// Mảng chứa trọng số model (Copy phần nội dung file .h sinh ra từ Python vào file chứa mảng này)
// Dùng 'extern' để file cpp có thể gọi được mà không bị lỗi cấp phát nhiều lần
extern const unsigned char dht_anomaly_model_tflite[];

#endif /* INC_TINYML_H_ */