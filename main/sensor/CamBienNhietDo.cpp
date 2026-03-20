#include "CamBienNhietDo.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h" 
#include "esp_log.h"  
#include "esp_timer.h"

CamBienNhietDo::CamBienNhietDo(gpio_num_t pin) : _pin(pin), _nhietDo(0), _doAm(0) {}

void CamBienNhietDo::init() {
    gpio_set_direction(_pin, GPIO_MODE_INPUT_OUTPUT_OD); // Chế độ cực máng hở
    gpio_set_pull_mode(_pin, GPIO_PULLUP_ONLY);          // 💥 KÍCH HOẠT PULL-UP NỘI
    gpio_set_level(_pin, 1);
}

// Hàm bổ trợ để đợi mức logic thay đổi (có timeout)
static int wait_or_timeout(gpio_num_t pin, int level, int timeout_us) {
    int us = 0;
    while (gpio_get_level(pin) == level) {
        if (us > timeout_us) return -1;
        ets_delay_us(1);
        us++;
    }
    return us;
}

bool CamBienNhietDo::readData() {
    uint8_t data[5] = {0};

    // 1. Gửi tín hiệu START (Đoạn này chậm nên không cần khóa)
    gpio_set_direction(_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20)); 
    gpio_set_level(_pin, 1);
    ets_delay_us(30);
    gpio_set_direction(_pin, GPIO_MODE_INPUT);

    // 💥 BẮT ĐẦU THIẾT QUÂN LUẬT: KHÓA TOÀN BỘ NGẮT HỆ THỐNG
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&mux);

    // 2. Chờ phản hồi từ cảm biến
    if (wait_or_timeout(_pin, 1, 80) < 0) { portEXIT_CRITICAL(&mux); return false; } 
    if (wait_or_timeout(_pin, 0, 80) < 0) { portEXIT_CRITICAL(&mux); return false; } 
    if (wait_or_timeout(_pin, 1, 80) < 0) { portEXIT_CRITICAL(&mux); return false; } 

    // 3. Đọc 40 bit với sự tập trung 100% của CPU
    for (int i = 0; i < 40; i++) {
        if (wait_or_timeout(_pin, 0, 60) < 0) { portEXIT_CRITICAL(&mux); return false; }
        
        uint32_t start = esp_timer_get_time();
        while(gpio_get_level(_pin) == 1) {
            // Nếu đợi mức cao quá 100us thì lỗi
            if (esp_timer_get_time() - start > 100) { portEXIT_CRITICAL(&mux); return false; }
        }
        uint32_t high_time = esp_timer_get_time() - start;
        
        // Ngưỡng 40us là chuẩn nhất cho DHT11
        if (high_time > 40) { 
            data[i / 8] |= (1 << (7 - (i % 8)));
        }
    }

    // 💥 KẾT THÚC THIẾT QUÂN LUẬT: MỞ KHÓA CHO WIFI CHẠY LẠI
    portEXIT_CRITICAL(&mux);

    // 4. Kiểm tra Checksum
    if (data[4] == ((data[0] + data[1] + data[2] + data[3]) & 0xFF)) {
        _doAm = (float)data[0] + (float)data[1] * 0.1f;
        _nhietDo = (float)data[2] + (float)data[3] * 0.1f;
        if (_doAm == 0 && _nhietDo == 0) return false; 
        return true;
    }

    return false;
}