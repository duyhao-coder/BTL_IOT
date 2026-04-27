#include "TaskCoreIoT.h"
#include "WiFiWebManager.h" 
#include "TaskOTA.h"

CoreIoTManager* CoreIoTManager::instance = nullptr;
CoreIoTManager::CoreIoTManager(DHTData_t* data) 
    : espClient(), mqttClient(espClient), tb(mqttClient, 1024U), sharedData(data) {
    instance = this;
    otaManager = new OTAManager(); 
    otaManager->setSharedData(data); // Cấp dữ liệu cho OTA tại đây
}
RPC_Response CoreIoTManager::staticSetLedSwitchState(const RPC_Data &data) {
    if (instance) return instance->setLedSwitchState(data);
    return RPC_Response("setLedSwitchValue", false);
}

RPC_Response CoreIoTManager::staticGetLedSwitchState(const RPC_Data &data) {
    if (instance) return instance->getLedSwitchState(data);
    return RPC_Response("getLedSwitchValue", false);
}

void CoreIoTManager::staticProcessSharedAttributes(const Shared_Attribute_Data &data) {
    if (instance) instance->processSharedAttributes(data);
}

// =================================================================
// 1. LỆNH GET: WEB HỎI XEM ĐÈN ĐANG BẬT HAY TẮT
// =================================================================
RPC_Response CoreIoTManager::getLedSwitchState(const RPC_Data &data) {
    bool currentState = false;
    if (sharedData != nullptr) {
        if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            currentState = (sharedData->ledMode != LED_MODE_OFF); 
            xSemaphoreGive(sharedData->xMutex);
        }
    }
    // Lệnh GET gọi liên tục nên sẽ ẩn in Serial để tránh rác màn hình
    return RPC_Response("getLedSwitchValue", currentState);
}

// =================================================================
// 2. LỆNH SET: WEB RA LỆNH TẮT/MỞ ĐÈN
// =================================================================
RPC_Response CoreIoTManager::setLedSwitchState(const RPC_Data &data) {
    bool newState = data.as<bool>(); 
    if (sharedData != nullptr) {
        if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            if (newState == true) {
                sharedData->ledMode = LED_MODE_AUTO;
                sharedData->neoMode = NEO_MODE_AUTO;
            } else {
                sharedData->ledMode = LED_MODE_OFF;
                sharedData->neoMode = NEO_MODE_OFF;
            }
            xSemaphoreGive(sharedData->xMutex);
        }
    }
    return RPC_Response("setLedSwitchValue", newState);
}

// =================================================================
// 3. LỆNH DỰ PHÒNG: TỪ SHARED ATTRIBUTES
// =================================================================
void CoreIoTManager::processSharedAttributes(const Shared_Attribute_Data &data) {
    for (auto it = data.begin(); it != data.end(); ++it) {
        if (strcmp(it->key().c_str(), "ledState") == 0) {
            bool newState = it->value().as<bool>();            
            if (sharedData != nullptr) {
                if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                    if (newState == true) {
                        sharedData->ledMode = LED_MODE_AUTO;
                        sharedData->neoMode = NEO_MODE_AUTO;
                    } else {
                        sharedData->ledMode = LED_MODE_OFF;
                        sharedData->neoMode = NEO_MODE_OFF;
                    }
                    xSemaphoreGive(sharedData->xMutex);
                }
            }
        }
    }
}

// --- KẾT NỐI SERVER ---
bool CoreIoTManager::connect() {
    if (tb.connected()) return true;
    
    String server = WiFiWebManager::getServerURLStatic();
    String token = WiFiWebManager::getDeviceIDStatic();
    server.replace("http://", "");
    server.replace("https://", "");
    
    if (server.length() == 0 || token.length() == 0) return false;

    Serial.print("[CoreIoT] Đang kết nối tới: ");
    Serial.println(server);

    if (!tb.connect(server.c_str(), token.c_str(), 1883)) {
        Serial.println("[CoreIoT] ❌ Kết nối WiFi/MQTT thất bại!");
        return false;
    }
    tb.sendAttributeData("macAddress", WiFi.macAddress().c_str());
    
    static const std::array<RPC_Callback, 2U> callbacks = {
        RPC_Callback{"setLedSwitchValue", staticSetLedSwitchState},
        RPC_Callback{"getLedSwitchValue", staticGetLedSwitchState}
    };
    
    if (!tb.RPC_Subscribe(callbacks.cbegin(), callbacks.cend())) {
        Serial.println("[CoreIoT] ❌ LỖI: Đăng ký RPC thất bại!");
    } else {
        Serial.println("[CoreIoT] ✅ Đăng ký RPC thành công!");
    }

    static const std::array<const char *, 1U> SHARED_ATTRIBUTES_LIST = { "ledState" };
    static const Shared_Attribute_Callback attributes_callback(&staticProcessSharedAttributes, SHARED_ATTRIBUTES_LIST.cbegin(), SHARED_ATTRIBUTES_LIST.cend());
    
    if (!tb.Shared_Attributes_Subscribe(attributes_callback)) {
        Serial.println("[CoreIoT] ❌ LỖI: Đăng ký Attributes thất bại!");
    } else {
        Serial.println("[CoreIoT] ✅ Đăng ký Attributes thành công!");
    }

    return true;
}

// --- ĐẨY DỮ LIỆU CẢM BIẾN ---
void CoreIoTManager::sendTelemetryData() {
    if (!tb.connected() || sharedData == nullptr) return;
    
    float temp = 0.0, hum = 0.0;
    char AI_log[10] = "UNKNOWN";
    
    // Đọc Nhiệt độ, Độ ẩm và Nhãn AI
    if (xSemaphoreTake(sharedData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        temp = sharedData->temperature;
        hum = sharedData->humidity;
        strncpy(AI_log, sharedData->AI_log, sizeof(AI_log));
        xSemaphoreGive(sharedData->xMutex);
    }
    
    tb.sendTelemetryData("temperature", temp);
    tb.sendTelemetryData("humidity", hum);
    
    // ĐẨY DUY NHẤT 1 CHỮ LÊN TIMESERIES TABLE (Key: AI_log)
    sendTerminalLog(String(AI_log));
}
void CoreIoTManager::sendTerminalLog(String message) {
    if (!tb.connected()) return;
    tb.sendTelemetryData("AI_log", message.c_str());
}
void CoreIoTManager::sendAttributesData() {
    if (!tb.connected()) return;
    tb.sendAttributeData("rssi", WiFi.RSSI());
    tb.sendAttributeData("ssid", WiFi.SSID().c_str());
    tb.sendAttributeData("localIp", WiFi.localIP().toString().c_str());
}

void CoreIoTManager::loop() {
    if (tb.connected()) {
        otaManager->processOTA(tb, "CORE", "1.0.0");
        tb.loop();
    }
}

// =========================================================
// HÀM TASK CHÍNH
// =========================================================
void TaskCoreIoT(void *pvParameters) {
    DHTData_t* sharedData = (DHTData_t*)pvParameters;
    if (sharedData == NULL) { vTaskDelete(NULL); }

    CoreIoTManager iotManager(sharedData);
    unsigned long lastTelemetryTime = 0;
    unsigned long lastAttributeTime = 0;

    for (;;) {
        if (WiFi.status() == WL_CONNECTED) {
            iotManager.connect();
            
            if (millis() - lastTelemetryTime > 10000) { 
                iotManager.sendTelemetryData();
                lastTelemetryTime = millis();
            }
            if (millis() - lastAttributeTime > 30000) { 
                iotManager.sendAttributesData();
                lastAttributeTime = millis();
            }
            iotManager.loop(); 
        }
        vTaskDelay(pdMS_TO_TICKS(100)); 
    }
}