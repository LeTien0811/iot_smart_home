#ifndef CAM_BIEN_KHONG_KHI_H
#define CAM_BIEN_KHONG_KHI_H

#include "esp_adc/adc_oneshot.h"

class CamBienKhongKhi {
private:
    adc_oneshot_unit_handle_t _adc_handle;
    adc_channel_t _chanMQ2;
    adc_channel_t _chanMQ135;

public:
    CamBienKhongKhi(adc_channel_t mq2, adc_channel_t mq135);
    void init();
    int readMQ2();
    int readMQ135();
};

#endif