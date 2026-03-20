#include "CamBienKhongKhi.h"
#include "freertos/FreeRTOS.h" // 💥 Bắt buộc để dùng vTaskDelay
#include "freertos/task.h"     // 💥 Bắt buộc để dùng vTaskDelay

CamBienKhongKhi::CamBienKhongKhi(adc_channel_t mq2, adc_channel_t mq135) 
    : _chanMQ2(mq2), _chanMQ135(mq135) {}

void CamBienKhongKhi::init() {
    adc_oneshot_unit_init_cfg_t init_config = { 
        .unit_id = ADC_UNIT_1,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT, 
        .ulp_mode = ADC_ULP_MODE_DISABLE,    
    };
    adc_oneshot_new_unit(&init_config, &_adc_handle);

    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_oneshot_config_channel(_adc_handle, _chanMQ2, &config);
    adc_oneshot_config_channel(_adc_handle, _chanMQ135, &config);
}

int CamBienKhongKhi::readMQ2() {
    int sum = 0, valid_samples = 0;
    for(int i = 0; i < 10; i++) {
        int val;
        adc_oneshot_read(_adc_handle, _chanMQ2, &val);
        if (val > 100 && val < 4000) { // Loại bỏ cú nhảy ảo do nhiễu nguồn
            sum += val;
            valid_samples++;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return (valid_samples > 0) ? (sum / valid_samples) : 0;
}

int CamBienKhongKhi::readMQ135() {
    int sum = 0, valid_samples = 0;
    for(int i = 0; i < 10; i++) {
        int val;
        adc_oneshot_read(_adc_handle, _chanMQ135, &val);
        if (val > 100 && val < 4000) { // 💥 CHỐNG NHIỄU CHO MQ135
            sum += val;
            valid_samples++;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return (valid_samples > 0) ? (sum / valid_samples) : 0;
}