#include "QuanLyKetNoi.h"
#include "nvs_flash.h"
#include "esp_netif.h"      // 💥 Bắt buộc cho esp_netif_init
#include "esp_wifi.h"       // 💥 Bắt buộc cho esp_wifi_start
#include "esp_event.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include <string.h>

// Cờ hiệu WiFi
static EventGroupHandle_t s_wifi_event_group;
const int WIFI_CONNECTED_BIT = BIT0;

// 1. CONSTRUCTOR: "Phần thịt" đầu tiên ní đang thiếu
QuanLyKetNoi::QuanLyKetNoi(const char* ssid, const char* pass, const char* url, const char* user, const char* m_pass) 
    : _ssid(ssid), _pass(pass), _mqtt_url(url), _mqtt_user(user), _mqtt_pass(m_pass) {
    _mqtt_client = NULL;
}

// 2. WiFi Event Handler (Giữ nguyên logic của ní)
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        esp_wifi_connect();
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}



// 3. MQTT Event Handler: "Phần thịt" thứ hai ní đang thiếu khiến Linker báo lỗi
void QuanLyKetNoi::mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data) {
    auto event = (esp_mqtt_event_handle_t)event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            printf("🚀 MQTT đã kết nối thành công!\n");
            esp_mqtt_client_subscribe(event->client, "home/devices/control", 0);
            break;
        case MQTT_EVENT_DATA:
            printf("📩 Nhận lệnh từ AI Backend: %.*s\n", event->data_len, event->data);
            char payload_str[256];
            snprintf(payload_str, sizeof(payload_str), "%.*s", event->data_len, event->data);
            if (client_obj->_onMessageReceived != nullptr) {
                client_obj->_onMessageReceived(topic_str, payload_str);
            }
            break;
        case MQTT_EVENT_ERROR:
            printf("❌ Lỗi MQTT xảy ra!\n");
            break;
        default:
            break;
    }
}

void QuanLyKetNoi::init() {
    s_wifi_event_group = xEventGroupCreate();
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL);

    wifi_config_t wifi_config = {};
    strncpy((char*)wifi_config.sta.ssid, _ssid, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, _pass, sizeof(wifi_config.sta.password));

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();

    printf("🌐 Đang đợi IP...\n");
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    printf("✅ Đã có IP!\n");

    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = _mqtt_url;
    mqtt_cfg.credentials.username = _mqtt_user;
    mqtt_cfg.credentials.authentication.password = _mqtt_pass;

    _mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    // 💥 Đăng ký hàm handler ní vừa viết ở trên
    esp_mqtt_client_register_event(_mqtt_client, (esp_mqtt_event_id_t)ESP_EVENT_ANY_ID, mqtt_event_handler, this);
    esp_mqtt_client_start(_mqtt_client);
}

// 4. Hàm gửi dữ liệu (Cần có để main.cpp gọi được)
void QuanLyKetNoi::sendData(const char* topic, const char* json) {
    if (_mqtt_client) {
        esp_mqtt_client_publish(_mqtt_client, topic, json, 0, 1, 0);
    }
}