#ifndef QUAN_LY_KET_NOI_H
#define QUAN_LY_KET_NOI_H

#include <stdint.h>       
#include "esp_event.h"    
#include "esp_wifi.h"     
#include "mqtt_client.h"
typedef void (*MqttDataCallback)(const char* topic, const char* payload);

class QuanLyKetNoi {
private:
    const char* _ssid;
    const char* _pass;
    const char* _mqtt_url;
    const char* _mqtt_user;
    const char* _mqtt_pass;
    esp_mqtt_client_handle_t _mqtt_client;
    MqttDataCallback _onMessageReceived;

public:
    // Phải có đúng 5 tham số const char*
    QuanLyKetNoi(const char* ssid, const char* pass, const char* url, const char* user, const char* m_pass);
    void init();
    void sendData(const char* topic, const char* json);
    
    // Chữ ký hàm handler phải chuẩn đét của ESP-IDF
    static void mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data);
    
    void setCallback(MqttDataCallback callback) {
        _onMessageReceived = callback;
    }
};

#endif