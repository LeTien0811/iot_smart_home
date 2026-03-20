#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "service/ThietBiDongNgat.h"
#include "sensor/CamBienKhongKhi.h"
#include "connect/QuanLyKetNoi.h"
#include "sensor/CamBienNhietDo.h"
#include "rom/ets_sys.h"
#include "esp_timer.h"
#include "esp_log.h"  
#include "cJSON.h"

ThietBiDongNgat quatHut(GPIO_NUM_4);
CamBienKhongKhi sensor(ADC_CHANNEL_4, ADC_CHANNEL_5); 
CamBienNhietDo dht11(GPIO_NUM_18);
ThietBiDongNgat denLed(GPIO_NUM_2);

QuanLyKetNoi network(
    "Tam", 
    "66666666", 
    "mqtt://192.168.1.9:1883", 
    "viettien",    // Username ní đặt trên Mosquitto
    "081124"     // Password ní đặt trên Mosquitto
);
const int NGUONG_BAT_QUAT = 2500; // Gas cao thì bật
const int NGUONG_TAT_QUAT = 1800; // Phải xuống hẳn mức này mới tắt (Hysteresis)

static uint32_t start_time = 0;
static int alert_count = 0;
static bool is_warmed_up = false;
extern bool is_gas_safe = true; 

void kiemTraAnToan(int mq2_val, int mq135_val) {
    // Ưu tiên MQ2 vì nó nhạy với Gas/Khói hơn
    if (mq2_val >= NGUONG_BAT_QUAT) {
        alert_count++;
        is_gas_safe = false;
        if(alert_count >= 3) {
            if (!quatHut.getState()) { // Nếu quạt đang tắt thì mới bật
                quatHut.on();
                printf("🚨 [LOCAL SAFETY] Nồng độ GAS cao (%d)! ĐÃ BẬT QUẠT.\n", mq2_val);
                network.sendData("home/devices/status", "{\"device_id\":1, \"fan\":1, \"reason\":\"emergency\"}");
            }
        }
    } 
    else if (mq2_val <= NGUONG_TAT_QUAT) {
        if (quatHut.getState()) { // Nếu quạt đang chạy thì mới tắt
            quatHut.off();
            printf("✅ [LOCAL SAFETY] Nồng độ GAS an toàn (%d). Đã tắt quạt.\n", mq2_val);
            network.sendData("home/devices/status", "{\"device_id\":1, \"fan\":0, \"reason\":\"safe\"}");
        }
        is_gas_safe = true;
        alert_count = 0;
    }
}

void sensor_task(void* pvParameters) {
    char payload[256];
    TickType_t start_tick = xTaskGetTickCount();
    while (1) {
        int mq2 = sensor.readMQ2();
        int mq135 = sensor.readMQ135();
        if (dht11.readData()) {
            printf("🌡️ Temp: %.1f | Hum: %.1f\n", dht11.getTemp(), dht11.getHum());
        } else {
            // 💥 Ép in ra giá trị để xem cảm biến có phản hồi gì không
             printf("⚠️ DHT11 Error! Check dây P18 hoặc nguồn 3.3V.\n");
        }
        
        
        uint32_t elapsed_ms = pdTICKS_TO_MS(xTaskGetTickCount() - start_tick);
        
        if (elapsed_ms > 60000) {
            if (!is_warmed_up) {
                printf("✅ [SYSTEM] Khởi động xong! Đang giám sát...\n");
                is_warmed_up = true;
            }
            kiemTraAnToan(mq2, mq135);
        } else {
            printf("⏳ Warming up: %lu/60000 ms\n", elapsed_ms);
        }

        printf("\n--- 🔍 MONITORING ---\n");
        printf("💨 MQ2 Avg: %d | MQ135: %d\n", mq2, mq135);

        snprintf(payload, sizeof(payload), 
                 "{\"device_id\":1, \"mq2_raw\":%d, \"mq135_raw\":%d, \"temp\":%.1f, \"hum\":%.1f}", 
                 mq2, mq135, dht11.getTemp(), dht11.getHum());
        network.sendData("home/sensors/gas", payload);

        vTaskDelay(pdMS_TO_TICKS(4000)); 
    }
}

void xuLyLenhTuBackend(const char* payload) {
    // 1. Phân tích chuỗi JSON
    cJSON *json = cJSON_Parse(payload);
    if (json == NULL) {
        printf("⚠️ Lỗi: Backend gửi JSON rác!\n");
        return;
    }

    // 2. Trích xuất thông tin
    cJSON *device = cJSON_GetObjectItemCaseSensitive(json, "device");
    cJSON *state = cJSON_GetObjectItemCaseSensitive(json, "state");

    if (cJSON_IsString(device) && cJSON_IsNumber(state)) {
        int trang_thai_moi = state->valueint;

        if (strcmp(device->valstring, "led") == 0) {
            if (trang_thai_moi == 1) {
                denLed.on();
                printf("💡 [REMOTE] Backend đã BẬT Đèn.\n");
            } else {
                denLed.off();
                printf("💡 [REMOTE] Backend đã TẮT Đèn.\n");
            }
        }

        else if (strcmp(device->valstring, "fan") == 0) {
            if (trang_thai_moi == 1) {
                quatHut.on();
                printf("🌀 [REMOTE] Backend đã BẬT Quạt.\n");
            } else {
                // 💥 BẪY LOGIC CHẾT NGƯỜI Ở ĐÂY:
                // Chỉ cho phép Backend tắt quạt nếu không có Gas!
                if (is_gas_safe == true) {
                    quatHut.off();
                    printf("🌀 [REMOTE] Backend đã TẮT Quạt.\n");
                } else {
                    printf("⛔ [TỪ CHỐI] Lệnh tắt Quạt bị bãi bỏ vì GAS ĐANG CAO!\n");
                }
            }
        }
    }
    
    // Xóa JSON khỏi bộ nhớ (QUAN TRỌNG: Không xóa là tràn RAM ESP32)
    cJSON_Delete(json);
}

extern "C" void app_main(void) {
    // Khởi tạo các thành phần
    quatHut.init();
    sensor.init();
    network.init();
    network.setCallback(xuLyLenhTuBackend);
    dht11.init();

    printf("🚀 Hệ thống Smart Home đã sẵn sàng!\n");

    // Tạo luồng riêng cho cảm biến
    // Stack 4096 là đủ dùng cho các tác vụ JSON và MQTT
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);

    // 💥 Vòng lặp giữ cho App Main không bị tiêu diệt
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000)); // Nghỉ 10 giây mỗi lần lặp
    }
}