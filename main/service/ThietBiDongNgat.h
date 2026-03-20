#ifndef THIET_BI_DONG_NGAT_H
#define THIET_BI_DONG_NGAT_H

#include "driver/gpio.h"

class ThietBiDongNgat {
private:
    gpio_num_t _pin;
    bool _state;

public:
    ThietBiDongNgat(gpio_num_t pin);
    void init();
    void on();
    void off();
    bool getState();
};

#endif