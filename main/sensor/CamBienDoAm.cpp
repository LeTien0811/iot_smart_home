#include "CamBienNhietDo.h"

// Dùng danh sách khởi tạo (Initializer List) để truyền tham số vào đối tượng DHT
CamBienNhietDo::CamBienNhietDo(int chan, uint8_t loaiDHT) : dht(chan, loaiDHT) {
  nhietDo = 0.0;
  doAm = 0.0;
}

void CamBienNhietDo::khoiTao() {
  dht.begin();
}

void CamBienNhietDo::docDuLieu() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  
  // Chỉ cập nhật nếu dữ liệu hợp lệ (không phải NaN)
  if (!isnan(t) && !isnan(h)) {
    nhietDo = t;
    doAm = h;
  } else {
    Serial.println("⚠️ Lỗi đọc cảm biến DHT!");
  }
}

float CamBienNhietDo::layNhietDo() {
  return nhietDo;
}

float CamBienNhietDo::layDoAm() {
  return doAm;
}