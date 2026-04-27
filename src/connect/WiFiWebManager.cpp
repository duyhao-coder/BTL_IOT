#include "WiFiWebManager.h"

// FreeRTOS includes for background task
#include <FS.h>
#include <LittleFS.h>

WiFiWebManager* WiFiWebManager::instance = nullptr;

void WiFiWebManager::setSystemData(DHTData_t* data) { sysData = data; }
void WiFiWebManager::setSystemDataStatic(DHTData_t* data) { 
    if(instance) instance->setSystemData(data); 
}

// HTML cho giao diện web
const char HTML_PAGE[] PROGMEM = R"rawliteral(

)rawliteral";

WiFiWebManager::WiFiWebManager() {
    instance = this;
    server = nullptr;
    serverTaskHandle = nullptr;
    isAPMode = false;
    connectTimeout = 10000;
    lastCheckTime = 0;

    // Khởi động LittleFS
    if (!LittleFS.begin(true)) {   
        Serial.println("❌ LittleFS mount failed!");
    } else {
        Serial.println("✅ LittleFS mounted.");
    }
}

WiFiWebManager::~WiFiWebManager() {
    if(server) {
        delete server;
    }
    preferences.end();
}

// Static convenience API
bool WiFiWebManager::start(const char* apName, const char* apPassword, unsigned long timeout) {
    if(instance == nullptr) {
        instance = new WiFiWebManager();
    }
    return instance->begin(apName, apPassword, timeout);
}

void WiFiWebManager::loopTask() {
    if(instance) instance->loop();
}

void WiFiWebManager::OpenWeb(const char* apName, const char* apPassword) {
    if(instance == nullptr) {
        instance = new WiFiWebManager();
    }

    if(apName) instance->apName = String(apName);
    if(apPassword) instance->apPassword = String(apPassword);

    instance->preferences.begin("wifi-manager", false);
    instance->startConfigPortal();
}

void WiFiWebManager::resetStatic() {
    if(instance) instance->reset();
}

bool WiFiWebManager::isConnectedStatic() {
    return instance ? instance->isConnected() : false;
}

String WiFiWebManager::getSSIDStatic() {
    return instance ? instance->getSSID() : String("");
}

String WiFiWebManager::getDeviceIDStatic() {
    return instance ? instance->getDeviceID() : String("");
}

String WiFiWebManager::getServerURLStatic() {
    return instance ? instance->getServerURL() : String("");
}

bool WiFiWebManager::begin(const char* apName, const char* apPassword, unsigned long timeout) {
    this->apName = String(apName);
    this->apPassword = String(apPassword);
    this->connectTimeout = timeout;
    
    preferences.begin("wifi-manager", false);
    
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║      ESP32 WiFi Manager v1.0          ║");
    Serial.println("╚════════════════════════════════════════╝");
    
    if(loadCredentials()) {
        Serial.println("📂 Đã tìm thấy thông tin WiFi đã lưu");
        Serial.print("   SSID: ");
        Serial.println(savedSSID);
        Serial.print("   Đang kết nối");
        
        WiFi.mode(WIFI_STA);
        if(connectToWiFi(savedSSID, savedPassword)) {
            Serial.println(" ✅ Thành công!");
            Serial.print("   IP: ");
            Serial.println(WiFi.localIP());
            Serial.println("╚════════════════════════════════════════╝\n");
            return true;
        }
        Serial.println(" ❌ Thất bại!");
        Serial.println("   Khởi động chế độ cấu hình...");
    } else {
        Serial.println("📂 Chưa có thông tin WiFi");
        Serial.println("   Khởi động chế độ cấu hình...");
    }
    
    startConfigPortal();
    Serial.println("╚════════════════════════════════════════╝\n");
    return false;
}

void WiFiWebManager::loop() {
    if(isAPMode && server) {
        server->handleClient();
        return;
    }
    
    if(millis() - lastCheckTime > 30000) {
        lastCheckTime = millis();
        
        if(WiFi.status() != WL_CONNECTED) {
            Serial.println("⚠️  Mất kết nối WiFi!");
            Serial.println("   Khởi động chế độ cấu hình...");
            startConfigPortal();
        }
    }
    // Đã xóa sạch cục if (startCloudOTAFlag) ở đây!
}

void WiFiWebManager::startConfigPortal() {
    if(isAPMode) return; 
    
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    
    bool hasPassword = (apPassword.length() >= 8);
    
    if(hasPassword) {
        WiFi.softAP(apName.c_str(), apPassword.c_str());
    } else {
        WiFi.softAP(apName.c_str());
    }
    
    IPAddress IP = WiFi.softAPIP();
    isAPMode = true;
    
    Serial.println("╔════════════════════════════════════════╗");
    Serial.println("║   📡 Chế độ cấu hình WiFi đã khởi động ║");
    Serial.println("╠════════════════════════════════════════╣");
    Serial.print("║ WiFi: ");
    int spaces = 33 - apName.length();
    Serial.print(apName);
    for(int i=0; i<spaces; i++) Serial.print(" ");
    Serial.println("║");
    
    if(hasPassword) {
        Serial.print("║ Pass: ");
        spaces = 33 - apPassword.length();
        Serial.print(apPassword);
        for(int i=0; i<spaces; i++) Serial.print(" ");
        Serial.println("║");
    } else {
        Serial.println("║ Pass: (không có mật khẩu)             ║");
    }
    
    Serial.print("║ URL:  http://");
    String ipStr = IP.toString();
    spaces = 26 - ipStr.length();
    Serial.print(ipStr);
    for(int i=0; i<spaces; i++) Serial.print(" ");
    Serial.println("║");
    Serial.println("╠════════════════════════════════════════╣");
    Serial.println("║ 1. Kết nối điện thoại vào WiFi trên    ║");
    Serial.println("║ 2. Truy cập địa chỉ web                ║");
    Serial.println("║ 3. Chọn WiFi và nhập mật khẩu          ║");
    
    setupWebServer();
    
    if(serverTaskHandle == nullptr) {
        xTaskCreatePinnedToCore(serverTask, "webServerTask", 8192, this, 1, (TaskHandle_t*)&serverTaskHandle, 1);
    }

    WiFi.onEvent([](arduino_event_id_t event, arduino_event_info_t info){
        if(event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
            if(WiFiWebManager::instance && !WiFiWebManager::instance->isAPMode) {
                Serial.println("⚠️ [WiFiEvent] STA disconnected -> starting config portal");
                WiFiWebManager::instance->startConfigPortal();
            }
        }
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
}

void WiFiWebManager::stopConfigPortal() {
    if(!isAPMode) return;
    
    if(server) {
        delete server;
        server = nullptr;
    }
    
    if(serverTaskHandle != nullptr) {
        vTaskDelete((TaskHandle_t)serverTaskHandle);
        serverTaskHandle = nullptr;
    }

    WiFi.softAPdisconnect(true);
    isAPMode = false;
    
    Serial.println("✅ Tắt chế độ cấu hình");
}

void WiFiWebManager::setupWebServer() {
    if(server) delete server;
    
    server = new WebServer(80);
    
    server->on("/", staticHandleRoot);              
    server->on("/config", staticHandleConfig);      
    server->on("/scan", staticHandleScan);
    server->on("/connect", HTTP_POST, staticHandleConnect);
    server->on("/save_settings", HTTP_POST, staticHandleSaveSettings);
    server->on("/status", staticHandleStatus);
    server->on("/info", staticHandleInfo);

    // API Dashboard
    server->on("/sensor", HTTP_GET, staticHandleSensor);
    server->on("/led_control", HTTP_POST, staticHandleLedControl);
    server->on("/neopixel_control", HTTP_POST, staticHandleNeoControl);
    server->on("/control_state", HTTP_GET, staticHandleControlState);
    
    // API Quản lý file log và Terminal
    server->on("/download", HTTP_GET, staticHandleDownload);
    server->on("/clear-log", HTTP_GET, staticHandleClearLog);
    server->on("/ai_log", HTTP_GET, staticHandleAILog); 

    // =======================================================
    // 🚀 TÍNH NĂNG OTA: LẮNG NGHE FILE FIRMWARE TỪ TRÌNH DUYỆT
    // =======================================================
    server->on("/update", HTTP_POST, [this]() {
        // 1. Hàm này chạy khi trình duyệt báo đã upload xong 100%
        server->sendHeader("Connection", "close");
        server->send(200, "application/json", (Update.hasError()) ? "{\"success\":false}" : "{\"success\":true}");
        delay(1000);
        ESP.restart(); // Nạp xong tự động Reset mạch cực ngầu
    }, [this]() {
        // 2. Hàm này chạy liên tục để hứng từng gói dữ liệu (chunk) bay qua WiFi
        HTTPUpload& upload = server->upload();
        
        if (upload.status == UPLOAD_FILE_START) {
            Serial.printf("\n[OTA] 🚀 Bắt đầu nạp Firmware mới: %s\n", upload.filename.c_str());
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { // Kích hoạt bộ nhớ Flash
                Update.printError(Serial);
            }
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            // Ghi dữ liệu vào Flash
            if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                Update.printError(Serial);
            }
        } else if (upload.status == UPLOAD_FILE_END) {
            // Đóng gói bộ nhớ
            if (Update.end(true)) {
                Serial.printf("[OTA] ✅ Nạp thành công %u bytes! Đang khởi động lại...\n", upload.totalSize);
            } else {
                Update.printError(Serial);
            }
        }
    });
    // =======================================================

    server->begin();
}

bool WiFiWebManager::connectToWiFi(String ssid, String pass) {
    const int maxAttempts = 3;
    for(int attempt = 1; attempt <= maxAttempts; ++attempt) {
        Serial.print("\n[connectToWiFi] Attempt "); Serial.print(attempt); Serial.print(" to connect to '"); Serial.print(ssid); Serial.println("'");
        WiFi.begin(ssid.c_str(), pass.c_str());

        unsigned long startTime = millis();
        while(WiFi.status() != WL_CONNECTED && millis() - startTime < connectTimeout) {
            delay(200);
            Serial.print('.');
        }

        int status = WiFi.status();
        Serial.println();
        Serial.print("[connectToWiFi] WiFi.status() = "); Serial.println(status);

        if(status == WL_CONNECTED) {
            return true;
        }

        Serial.println("[connectToWiFi] Failed to connect on attempt " + String(attempt));
        delay(500);
    }

    return false;
}

void WiFiWebManager::saveCredentials(String ssid, String pass) {
    preferences.putString("ssid", ssid);
    preferences.putString("password", pass);
    savedSSID = ssid;
    savedPassword = pass;
}

bool WiFiWebManager::loadCredentials() {
    savedSSID = preferences.getString("ssid", "");
    savedPassword = preferences.getString("password", "");
    savedDeviceID = preferences.getString("device_id", "");
    savedServerURL = preferences.getString("server_url", "");
    return savedSSID.length() > 0;
}

void WiFiWebManager::saveSettings(String deviceId, String serverUrl) {
    preferences.putString("device_id", deviceId);
    preferences.putString("server_url", serverUrl);
    savedDeviceID = deviceId;
    savedServerURL = serverUrl;
}

bool WiFiWebManager::loadSettings() {
    savedDeviceID = preferences.getString("device_id", "");
    savedServerURL = preferences.getString("server_url", "");
    return (savedDeviceID.length() > 0 || savedServerURL.length() > 0);
}

String WiFiWebManager::getDeviceID() { return savedDeviceID; }
String WiFiWebManager::getServerURL() { return savedServerURL; }

void WiFiWebManager::reset() {
    Serial.println("🔄 Reset thông tin WiFi...");
    preferences.clear();
    savedSSID = "";
    savedPassword = "";
    WiFi.disconnect();
    stopConfigPortal();
    startConfigPortal();
}

bool WiFiWebManager::isConnected() {
    return !isAPMode && WiFi.status() == WL_CONNECTED;
}

String WiFiWebManager::getSSID() {
    return savedSSID;
}

void WiFiWebManager::handleRoot() {
    File file = LittleFS.open("/home.html", "r");
    if (!file) {
        Serial.println("❌ Không mở được /home.html");
        server->send(500, "text/plain", "Loi: Khong mo duoc /home.html");
        return;
    }

    server->streamFile(file, "text/html");
    file.close();
}

void WiFiWebManager::handleConfig() {
    File file = LittleFS.open("/config.html", "r");
    if (!file) {
        Serial.println("❌ Không mở được /config.html");
        server->send(500, "text/plain", "Loi: Khong mo duoc /config.html");
        return;
    }

    server->streamFile(file, "text/html");
    file.close();
}

void WiFiWebManager::handleScan() {
    int n = WiFi.scanNetworks();
    String json = "{\"networks\":[";
    
    for(int i = 0; i < n; i++) {
        if(i > 0) json += ",";
        json += "{";
        json += "\"ssid\":\"" + WiFi.SSID(i) + "\",";
        json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
        json += "\"encryption\":\"" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "open" : "secured") + "\"";
        json += "}";
    }
    
    json += "]}";
    server->send(200, "application/json", json);
}

void WiFiWebManager::handleConnect() {
    String ssid = server->arg("ssid");
    String pass = server->arg("password");
    String deviceId = server->arg("device_id");
    String serverUrl = server->arg("server_url");

    deviceId.trim();
    serverUrl.trim();
    if(deviceId.length() > 128) {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"Device ID quá dài (tối đa 128 ký tự)\"}");
        return;
    }
    if(deviceId.length() > 0) {
        bool ok = true;
        for(size_t i=0;i<deviceId.length();i++){
            char c = deviceId.charAt(i);
            if( !( (c>='0'&&c<='9') || (c>='A'&&c<='Z') || (c>='a'&&c<='z') || c=='-' || c=='_' || c=='.' || c==':' ) ) { ok = false; break; }
        }
        if(!ok) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Device ID chứa ký tự không hợp lệ\"}");
            return;
        }
    }
    if(serverUrl.length() > 0) {
        if(serverUrl.length() > 256) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Server URL quá dài (tối đa 256 ký tự)\"}");
            return;
        }
        if(!(serverUrl.startsWith("http://") || serverUrl.startsWith("https://"))) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Server URL phải bắt đầu bằng http:// hoặc https://\"}");
            return;
        }
    }

    Serial.println("\n📡 Đang kết nối WiFi...");
    Serial.print("   SSID: ");
    Serial.println(ssid);
    Serial.print("   ");

    WiFi.mode(WIFI_AP_STA);

    if(connectToWiFi(ssid, pass)) {
        saveCredentials(ssid, pass);
        saveSettings(deviceId, serverUrl);

        Serial.println(" ✅ Thành công!");
        Serial.print("   IP: ");
        Serial.println(WiFi.localIP());

        server->send(200, "application/json", "{\"success\":true,\"message\":\"Kết nối thành công\"}");

        delay(1000);
        Serial.println("🔁 Khởi động lại thiết bị để áp dụng cấu hình...");
        ESP.restart();
    } else {
        Serial.println(" ❌ Thất bại!");
        WiFi.mode(WIFI_AP);

        server->send(200, "application/json", "{\"success\":false,\"message\":\"Không thể kết nối. Kiểm tra lại mật khẩu\"}");
    }
}

void WiFiWebManager::handleSaveSettings() {
    String deviceId = server->arg("device_id");
    String serverUrl = server->arg("server_url");

    deviceId.trim();
    serverUrl.trim();

    if(deviceId.length() > 128) {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"Device ID quá dài\"}");
        return;
    }
    if(deviceId.length() > 0) {
        bool ok = true;
        for(size_t i=0;i<deviceId.length();i++){
            char c = deviceId.charAt(i);
            if( !( (c>='0'&&c<='9') || (c>='A'&&c<='Z') || (c>='a'&&c<='z') || c=='-' || c=='_' || c=='.' || c==':' ) ) { ok = false; break; }
        }
        if(!ok) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Device ID không hợp lệ\"}");
            return;
        }
    }
    if(serverUrl.length() > 0) {
        if(serverUrl.length() > 256) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Server URL quá dài\"}");
            return;
        }
        if(!(serverUrl.startsWith("http://") || serverUrl.startsWith("https://"))) {
            server->send(400, "application/json", "{\"success\":false,\"message\":\"Server URL không hợp lệ\"}");
            return;
        }
    }

    saveSettings(deviceId, serverUrl);
    server->send(200, "application/json", "{\"success\":true,\"message\":\"Lưu cấu hình thành công\"}");
}

void WiFiWebManager::handleStatus() {
    String json = "{\"connected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + "}";
    server->send(200, "application/json", json);
}

void WiFiWebManager::handleInfo() {
    String json = "{";
    json += "\"apName\":\"" + apName + "\",";
    json += "\"apIP\":\"" + WiFi.softAPIP().toString() + "\",";
    json += "\"device_id\":\"" + savedDeviceID + "\",";
    json += "\"server_url\":\"" + savedServerURL + "\"";
    json += "}";
    server->send(200, "application/json", json);
}

void WiFiWebManager::handleSensor() {
    float t = 0.0, h = 0.0;
    if (sysData != nullptr) {
        if (xSemaphoreTake(sysData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            t = sysData->temperature;
            h = sysData->humidity;
            xSemaphoreGive(sysData->xMutex);
        }
    }
    String json = "{\"temperature\": " + String(t) + ", \"humidity\": " + String(h) + "}";
    server->send(200, "application/json", json);
}

void WiFiWebManager::handleLedControl() {
    if (server->hasArg("mode")) {
        String modeStr = server->arg("mode");
        LedMode newMode = LED_MODE_AUTO;
        if (modeStr == "on")       newMode = LED_MODE_ON;
        else if (modeStr == "off") newMode = LED_MODE_OFF;

        if (sysData != nullptr) {
            if (xSemaphoreTake(sysData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                sysData->ledMode = newMode;
                xSemaphoreGive(sysData->xMutex);
            }
        }
        server->send(200, "application/json", "{\"success\":true}");
    } else {
        server->send(400, "application/json", "{\"success\":false}");
    }
}

void WiFiWebManager::handleNeoControl() {
    if (server->hasArg("mode")) {
        String modeStr = server->arg("mode");
        NeoMode newMode = NEO_MODE_AUTO;
        if (modeStr == "off") newMode = NEO_MODE_OFF;

        if (sysData != nullptr) {
            if (xSemaphoreTake(sysData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                sysData->neoMode = newMode;
                xSemaphoreGive(sysData->xMutex);
            }
        }
        server->send(200, "application/json", "{\"success\":true}");
    } else {
        server->send(400, "application/json", "{\"success\":false}");
    }
}

void WiFiWebManager::handleControlState() {
    LedMode lMode = LED_MODE_AUTO;
    NeoMode nMode = NEO_MODE_AUTO;

    if (sysData != nullptr) {
        if (xSemaphoreTake(sysData->xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            lMode = sysData->ledMode;
            nMode = sysData->neoMode;
            xSemaphoreGive(sysData->xMutex);
        }
    }

    String lModeStr = (lMode == LED_MODE_ON) ? "on" : "auto";
    String nModeStr = (nMode == NEO_MODE_OFF) ? "off" : "auto";
    String json = "{\"led_mode\":\"" + lModeStr + "\", \"neo_mode\":\"" + nModeStr + "\"}";
    server->send(200, "application/json", json);
}

// --- API TẢI FILE LOG ---
void WiFiWebManager::handleDownload() {
    if (LittleFS.exists("/tinyml_log.txt")) {
        File file = LittleFS.open("/tinyml_log.txt", "r");
        server->sendHeader("Content-Disposition", "attachment; filename=\"tinyml_log.csv\"");
        server->streamFile(file, "text/csv");
        file.close();
    } else {
        server->send(404, "text/plain", "File log chua ton tai! Hay doi TinyML chay vai giay nhe.");
    }
}

// --- API XÓA FILE LOG ---
void WiFiWebManager::handleClearLog() {
    if (LittleFS.exists("/tinyml_log.txt")) {
        LittleFS.remove("/tinyml_log.txt");
        server->send(200, "text/html", "<h2>Da xoa sach file log TinyML thanh cong!</h2><br><a href='/'>Quay lai Dashboard</a>");
    } else {
        server->send(404, "text/plain", "Khong tim thay file log de xoa.");
    }
}

// --- API LẤY LOG MỚI NHẤT CHO TERMINAL ---
void WiFiWebManager::handleAILog() {
    if (!LittleFS.exists("/tinyml_log.txt")) {
        server->send(200, "application/json", "{\"has_data\":false}");
        return;
    }

    File f = LittleFS.open("/tinyml_log.txt", "r");
    if (!f) {
        server->send(200, "application/json", "{\"has_data\":false}");
        return;
    }

    // Chỉ đọc khoảng 80 ký tự cuối cùng để tiết kiệm RAM
    size_t size = f.size();
    size_t readLen = (size > 80) ? 80 : size; 
    f.seek(size - readLen, SeekSet);
    String lastPart = f.readString();
    f.close();

    // Tách dòng cuối cùng
    lastPart.trim();
    int lastNewline = lastPart.lastIndexOf('\n');
    if (lastNewline >= 0) {
        lastPart = lastPart.substring(lastNewline + 1);
    }

    String json = "{\"has_data\":true,\"log\":\"" + lastPart + "\"}";
    server->send(200, "application/json", json);
}

// Static handlers
void WiFiWebManager::staticHandleRoot() { instance->handleRoot(); }
void WiFiWebManager::staticHandleConfig() { instance->handleConfig(); } 
void WiFiWebManager::staticHandleScan() { instance->handleScan(); }
void WiFiWebManager::staticHandleConnect() { instance->handleConnect(); }
void WiFiWebManager::staticHandleSaveSettings() { instance->handleSaveSettings(); }
void WiFiWebManager::staticHandleStatus() { instance->handleStatus(); }
void WiFiWebManager::staticHandleInfo() { instance->handleInfo(); }
void WiFiWebManager::staticHandleSensor() { instance->handleSensor(); }
void WiFiWebManager::staticHandleLedControl() { instance->handleLedControl(); }
void WiFiWebManager::staticHandleNeoControl() { instance->handleNeoControl(); }
void WiFiWebManager::staticHandleControlState() { instance->handleControlState(); }

void WiFiWebManager::staticHandleDownload() { instance->handleDownload(); }
void WiFiWebManager::staticHandleClearLog() { instance->handleClearLog(); }
void WiFiWebManager::staticHandleAILog() { instance->handleAILog(); }

void WiFiWebManager::serverTask(void* param) {
    WiFiWebManager* self = reinterpret_cast<WiFiWebManager*>(param);
    if(!self) {
        vTaskDelete(NULL);
        return;
    }

    while(self->isAPMode) {
        if(self->server) self->server->handleClient();
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    vTaskDelete(NULL);
}