#ifndef CAM_BIEN_NHIET_DO_H
#define CAM_BIEN_NHIET_DO_H

#include "driver/gpio.h"

class CamBienNhietDo {
private:
    gpio_num_t _pin;
    float _nhietDo;
    float _doAm;
    int checkResponse();

public:
    CamBienNhietDo(gpio_num_t pin);
    void init();
    bool readData(); // Trả về true nếu đọc thành công
    float getTemp() { return _nhietDo; }
    float getHum() { return _doAm; }
};

#endif