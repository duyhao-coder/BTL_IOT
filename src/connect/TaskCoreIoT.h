#ifndef TASK_COREIOT_H
#define TASK_COREIOT_H

#include "globals.h"
#include <WiFiClient.h>
#include <Arduino_MQTT_Client.h> 
#include <ThingsBoard.h>
class OTAManager;

class CoreIoTManager {
private:
    static CoreIoTManager* instance;
    WiFiClient espClient;
    Arduino_MQTT_Client mqttClient;
    ThingsBoard tb;
    DHTData_t* sharedData;
    OTAManager* otaManager;

    // --- CÁC HÀM STATIC CẦU NỐI ---
    static RPC_Response staticSetLedSwitchState(const RPC_Data &data);
    static RPC_Response staticGetLedSwitchState(const RPC_Data &data); // THÊM MỚI: Hàm trả lời
    static void staticProcessSharedAttributes(const Shared_Attribute_Data &data);

    // --- CÁC HÀM XỬ LÝ THỰC TẾ ---
    RPC_Response setLedSwitchState(const RPC_Data &data);
    RPC_Response getLedSwitchState(const RPC_Data &data); // THÊM MỚI: Hàm trả lời
    void processSharedAttributes(const Shared_Attribute_Data &data);

public:
    CoreIoTManager(DHTData_t* data);
    bool connect();
    void sendTelemetryData();
    void sendAttributesData();
    void loop();
    void sendTerminalLog(String message);
};

void TaskCoreIoT(void *pvParameters);

#endif