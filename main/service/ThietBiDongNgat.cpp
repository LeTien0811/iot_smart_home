#include "ThietBiDongNgat.h"

ThietBiDongNgat::ThietBiDongNgat(gpio_num_t pin) : _pin(pin), _state(false) {}

void ThietBiDongNgat::init() {
    gpio_reset_pin(_pin);
    gpio_set_direction(_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(_pin, 0);
}

void ThietBiDongNgat::on() {
    _state = true;
    gpio_set_level(_pin, 1);
}

void ThietBiDongNgat::off() {
    _state = false;
    gpio_set_level(_pin, 0);
}

bool ThietBiDongNgat::getState() { return _state; }