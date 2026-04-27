#ifndef WIFI_WEB_MANAGER_H
#define WIFI_WEB_MANAGER_H

#include "globals.h"


struct DHTData_t;
class WiFiWebManager {
// public:
    // thay cho string tránh lỗi fragmentation
    // enum LedMode {
    //     LED_MODE_AUTO = 0,
    //     LED_MODE_ON   = 1,
    //     LED_MODE_OFF  = 2
    // };

    // enum NeoMode {
    //     NEO_MODE_AUTO = 0,
    //     NEO_MODE_OFF  = 1
    // };
private:
    WebServer* server;
    Preferences preferences;
    String savedSSID;
    String savedPassword;
    String savedDeviceID;
    String savedServerURL;
    String apName;
    String apPassword;
    bool isAPMode;
    unsigned long connectTimeout;
    unsigned long lastCheckTime;
    
    static WiFiWebManager* instance;
    
    // --- CÁC BIẾN STATIC THÊM VÀO CHO HOME DASHBOARD ---
    DHTData_t* sysData;
    // ----------------------------------------------------

    void startConfigPortal();
    void stopConfigPortal();
    void setupWebServer();
    bool connectToWiFi(String ssid, String pass);
    void saveCredentials(String ssid, String pass);
    void saveSettings(String deviceId, String serverUrl);
    bool loadCredentials();
    bool loadSettings();
    
    // Các Handler cũ
    void handleRoot();
    void handleScan();
    void handleConnect();
    void handleSaveSettings();
    void handleStatus();
    void handleInfo();
    
    // --- CÁC HANDLER MỚI THÊM VÀO ---
    void handleConfig();
    void handleSensor();
    void handleLedControl();
    void handleNeoControl();
    void handleControlState();
    void handleDownload();
    void handleClearLog();
    void handleAILog();

    // --------------------------------

    static void staticHandleRoot();
    static void staticHandleScan();
    static void staticHandleConnect();
    static void staticHandleSaveSettings();
    static void staticHandleStatus();
    static void staticHandleInfo();
    static void serverTask(void* param);

    // --- CÁC STATIC HANDLER MỚI ---
    static void staticHandleConfig();
    static void staticHandleSensor();
    static void staticHandleLedControl();
    static void staticHandleNeoControl();
    static void staticHandleControlState();
    static void staticHandleDownload();
    static void staticHandleClearLog();
    static void staticHandleAILog();
  
    // ------------------------------

    // Task handle for background web server
    void* serverTaskHandle;
    // (Event-driven) WiFi disconnect handler will be registered instead of a monitor task.

    // Getters for saved settings
    String getDeviceID();
    String getServerURL();

public:
    WiFiWebManager();
    ~WiFiWebManager();
    
    // Hàm chính - gọi trong setup()
    // apName: Tên WiFi khi ESP32 ở chế độ cấu hình
    // apPassword: Mật khẩu (tối thiểu 8 ký tự, để trống = không mật khẩu)
    // timeout: Thời gian chờ kết nối WiFi (ms)
    bool begin(const char* apName = "ESP32-WiFi-Setup", const char* apPassword = "12345678", unsigned long timeout = 10000);

    // Xử lý các request từ web và kiểm tra kết nối
    void loop();
    
    // Reset thông tin WiFi đã lưu và khởi động lại chế độ cấu hình
    void reset();
    
    // Kiểm tra trạng thái kết nối WiFi
    bool isConnected();
    
    // Lấy SSID đang kết nối
    String getSSID();

    // Static/simple API so user doesn't need to instantiate object manually.
    // Call `WiFiWebManager::start(...)` in setup() and optionally
    // `WiFiWebManager::loopTask()` in loop().
    static bool start(const char* apName = "ESP32-Setup", const char* apPassword = "12345678", unsigned long timeout = 10000);
    static void loopTask();
    static void resetStatic();
    static bool isConnectedStatic();
    static String getSSIDStatic();
    // Static accessors for saved settings
    static String getDeviceIDStatic();
    static String getServerURLStatic();
    // Force-open the web configuration portal (start AP + webserver) immediately,
    // bypassing any checks about stored WiFi credentials. Optional apName/apPassword
    // override the previously configured AP name/password.
    static void OpenWeb(const char* apName = nullptr, const char* apPassword = nullptr);

    // --- CÁC HÀM GIAO TIẾP VỚI TASK KHÁC THÊM VÀO ---
    static void setSystemDataStatic(DHTData_t* data);
    void setSystemData(DHTData_t* data);
    // ------------------------------------------------
};

#endif