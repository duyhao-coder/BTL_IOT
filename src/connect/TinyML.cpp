#include "TinyMl.h"
#include "LittleFS.h" // Thư viện ghi file

// --- THƯ VIỆN THEO CHUẨN CỦA THẦY ---
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"

void tiny_ml_task(void *pvParameters)
{
    DHTData_t* sharedData = (DHTData_t*)pvParameters;
    if (sharedData == NULL) { vTaskDelete(NULL); }

    // Khởi tạo hệ thống (Chỉ khởi tạo, không in log)
    tflite::InitializeTarget();
    tflite::MicroErrorReporter micro_error_reporter;
    tflite::ErrorReporter* error_reporter = &micro_error_reporter;

    const tflite::Model* model = tflite::GetModel(dht_anomaly_model_tflite);
    tflite::AllOpsResolver resolver;

    constexpr int kTensorArenaSize = 8 * 1024; 
    uint8_t* tensor_arena = (uint8_t*)malloc(kTensorArenaSize);
    if (tensor_arena == NULL) { vTaskDelete(NULL); }

    tflite::MicroInterpreter interpreter(model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    if (interpreter.AllocateTensors() != kTfLiteOk) {
        free(tensor_arena); 
        vTaskDelete(NULL);
    }

    TfLiteTensor* input = interpreter.input(0);
    TfLiteTensor* output = interpreter.output(0);

    while (1)
    {
        float current_temp = 0.0;
        float current_humid = 0.0;

        // Đọc dữ liệu từ Mutex
        if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) 
        {
            current_temp = sharedData->temperature;
            current_humid = sharedData->humidity;
            xSemaphoreGive(sharedData->xMutex); 
        } 
        else {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        // Chuẩn hóa và dự đoán
        input->data.f[0] = current_temp / 100.0;
        input->data.f[1] = current_humid / 100.0;

        if (interpreter.Invoke() == kTfLiteOk) 
        {
            float result = output->data.f[0];
            const char* label = (result > 0.5) ? "ANOMALY" : "NORMAL";
            if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                strncpy(sharedData->AI_log, label, sizeof(sharedData->AI_log));
                xSemaphoreGive(sharedData->xMutex);
            }
            // --- GHI FILE .TXT LIÊN TỤC (KHÔNG IN SERIAL) ---
            File logFile = LittleFS.open("/tinyml_log.txt", FILE_APPEND);
            if (logFile) {
                // Ghi theo định dạng CSV để bạn dễ đưa vào Excel: Temp, Humid, Score, Label
                logFile.printf("%.2f,%.2f,%.4f,%s\n", 
                               current_temp, current_humid, result, label);
                logFile.close();
            }
        }

        // Tần suất ghi log (Ví dụ: 5 giây ghi 1 dòng)
        vTaskDelay(pdMS_TO_TICKS(5000)); 
    }
}