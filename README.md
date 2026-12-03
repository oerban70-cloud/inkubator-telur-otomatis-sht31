# Inkubator Telur Otomatis — ESP32 + SHT31 + Relay + LCD I2C

Telur gagal menetas cuma karena suhu kotaknya naik dua derajat. Alat ini
menjaga suhu kotak inkubator tetap di sekitar **37,5 °C** — suhu tetas
ayam yang umum dipakai — siang dan malam, tanpa perlu ditunggu. Sensor
SHT31 membaca suhu dan kelembapan, ESP32 menyalakan lampu pijar lewat
relay saat suhu turun dan mematikannya saat suhu naik, semua angka tampil
di LCD, dan buzzer berbunyi bila suhu keluar dari batas aman.

> 🎥 **Video demo (YouTube Shorts):** https://youtube.com/shorts/NPcAcAKU96c

## Angka yang dipakai alat ini

- SHT31 (Sensirion): suhu akurat **±0,3 °C**, kelembapan **±2% RH**,
  dibaca lewat I2C tiap **2 detik** (alamat 0x44).
- Suhu tetas target **37,5 °C** dengan histerezis **1,0 °C**: lampu
  menyala di bawah **37,0 °C**, mati di atas **38,0 °C** — supaya relay
  tidak cetak-cetuk di sekitar satu titik.
- Alarm buzzer: suhu di bawah **36,0 °C** atau di atas **39,0 °C**.
- Lampu pijar **40 W, 220 V** sebagai pemanas, dikendalikan relay 1
  channel **aktif LOW** (10 A, 250 V).
- LCD 16x2 I2C alamat **0x27**: baris 1 suhu + status lampu (ON/OFF),
  baris 2 kelembapan + status (Aman/ALARM!).

## Cara kerja

**Baca sensor:** tiap 2 detik ESP32 membaca suhu dan kelembapan dari
SHT31 lewat bus I2C (SDA GPIO21, SCL GPIO22 — bus yang sama juga dipakai
LCD). Pembacaan yang gagal (NaN) diabaikan, alat memakai data terakhir.

**Kendali lampu (histerezis):** kalau lampu mati dan suhu turun di bawah
37,0 °C, relay aktif (LOW) dan lampu pijar menyala menghangatkan kotak.
Kalau lampu menyala dan suhu naik di atas 38,0 °C, relay mati dan lampu
padam. Di antara 37,0 °C dan 38,0 °C, state lampu tidak berubah — inilah
histerezis yang membuat relay awet dan suhu stabil di sekitar 37,5 °C.

**Tampilan:** LCD diperbarui tiap 2 detik: suhu satu desimal, kelembapan
tanpa desimal, plus status lampu dan alarm.

**Alarm:** bila suhu di bawah 36,0 °C atau di atas 39,0 °C, buzzer
berbunyi bip-bip (non-blocking, pakai `millis()`) sampai suhu kembali
aman, dan LCD menampilkan "ALARM!".

## Wiring

| Komponen | Pin modul | ESP32 / catu |
|---|---|---|
| SHT31 | SDA | GPIO21 |
| SHT31 | SCL | GPIO22 |
| SHT31 | VCC | 3V3 |
| SHT31 | GND | GND |
| LCD 16x2 I2C | SDA | GPIO21 (bus sama) |
| LCD 16x2 I2C | SCL | GPIO22 (bus sama) |
| LCD 16x2 I2C | VCC | 5V |
| LCD 16x2 I2C | GND | GND |
| Relay 1ch | IN | GPIO26 (aktif LOW) |
| Relay 1ch | VCC | 5V |
| Relay 1ch | GND | GND |
| Relay COM | — | 220 V (fasa) |
| Relay NO | — | Lampu pijar 40 W |
| Lampu pijar | — | 220 V (netral) |
| Buzzer + | — | GPIO25 (aktif HIGH) |
| Buzzer − | — | GND |
| ESP32 | VIN | Adaptor 5V 2A |
| ESP32 | GND | GND |

> ⚠️ **PERINGATAN:** bagian 220 V hanya untuk yang paham listrik
> tegangan tinggi. Pastikan sambungan 220 V terisolasi rapat sebelum
> colok ke stopkontak.

## Konfigurasi (di atas sketch)

```cpp
const float SUHU_NYALA_LAMPU = 37.0;   // di bawah ini lampu menyala
const float SUHU_MATI_LAMPU  = 38.0;   // di atas ini lampu mati
const float SUHU_BATAS_BAWAH = 36.0;   // di bawah ini alarm bunyi
const float SUHU_BATAS_ATAS  = 39.0;   // di atas ini alarm bunyi
```

Ubah keempat angka itu bila menetaskan telur lain (mis. bebek 37,5 °C
juga umum, puyuh sekitar 37,5–38 °C — cek literatur penetasan untuk
jenis telurmu). Pin bisa diubah di bagian "Konfigurasi pin".

## Hasil compile (terverifikasi)

- Board: ESP32 DevKit (`esp32:esp32:esp32`), Arduino-CLI 1.6.0,
  ESP32 core 4.0.0.
- Sketch memakai **320.469 byte (24%)** dari program storage
  (maksimum 1.310.720 byte).
- Variabel global memakai **24.752 byte (7%)** dari dynamic memory
  (maksimum 327.680 byte).
- Library: Adafruit SHT31 Library 2.2.2, Adafruit Unified Sensor
  1.1.15, Adafruit BusIO 1.17.4, LiquidCrystal_I2C 1.1.2
  (semua ada di folder `libraries/` sebagai ZIP).

## File

- `InkubatorTelurSHT31/InkubatorTelurSHT31.ino` — sketch lengkap
- `schematic.png` — skema rangkaian (gaya Fritzing)
- `libraries/` — ZIP library yang dipakai sketch
- `LICENSE` — MIT
