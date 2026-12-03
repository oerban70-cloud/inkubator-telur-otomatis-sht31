// Inkubator Telur Otomatis — ESP32 + SHT31 + Relay + LCD I2C + Buzzer
//
// Menjaga suhu kotak inkubator di sekitar 37,5 C (suhu tetas ayam yang
// umum dipakai) dengan histerezis: lampu pijar menyala saat suhu turun
// di bawah 37,0 C dan mati saat suhu naik ke 38,0 C, supaya relay tidak
// cetak-cetuk di sekitar satu titik. Suhu dan kelembapan tampil di LCD
// 16x2, dan buzzer berbunyi bila suhu keluar dari batas aman.
//
// Wiring:
//   SHT31  : SDA -> GPIO21, SCL -> GPIO22, VCC 3V3, GND (alamat I2C 0x44)
//   LCD I2C: SDA -> GPIO21, SCL -> GPIO22, VCC 5V, GND (alamat I2C 0x27)
//   Relay  : IN  -> GPIO26 (aktif LOW), VCC 5V, GND
//            COM -> 220 V (fasa), NO -> lampu pijar 40 W -> 220 V (netral)
//   Buzzer : +   -> GPIO25 (aktif HIGH), - -> GND
//
// PERINGATAN: bagian 220 V hanya untuk yang paham listrik tegangan tinggi.
// Pastikan sambungan 220 V terisolasi rapat sebelum colok ke stopkontak.
//
// Library yang dibutuhkan:
//   - Adafruit SHT31 Library 2.2.2 (oleh Adafruit)
//   - Adafruit Unified Sensor 1.1.15 (dependensi SHT31)
//   - LiquidCrystal_I2C 1.1.2
//   - Adafruit BusIO 1.17.4 (dependensi SHT31)

#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <LiquidCrystal_I2C.h>

// ---------------- Konfigurasi pin ----------------
const uint8_t PIN_SDA = 21;      // SDA I2C (SHT31 + LCD berbagi bus)
const uint8_t PIN_SCL = 22;      // SCL I2C (SHT31 + LCD berbagi bus)
const uint8_t PIN_RELAY = 26;    // IN relay, aktif LOW
const uint8_t PIN_BUZZER = 25;   // Buzzer, aktif HIGH

// ---------------- Konfigurasi suhu ----------------
// Suhu tetas ayam yang umum: 37,5 C. Histerezis 1,0 C supaya relay awet.
const float SUHU_NYALA_LAMPU = 37.0;   // di bawah ini lampu menyala
const float SUHU_MATI_LAMPU = 38.0;    // di atas ini lampu mati
const float SUHU_BATAS_BAWAH = 36.0;   // di bawah ini alarm bunyi
const float SUHU_BATAS_ATAS = 39.0;    // di atas ini alarm bunyi

// ---------------- Konfigurasi waktu ----------------
const unsigned long INTERVAL_BACA_MS = 2000;   // baca sensor tiap 2 detik
const unsigned long INTERVAL_LCD_MS = 2000;    // perbarui LCD tiap 2 detik
const unsigned long DURASI_BIP_MS = 150;       // lama satu bip buzzer
const unsigned long JEDA_BIP_MS = 350;         // jeda antar bip

// Alamat I2C
const uint8_t ALAMAT_SHT31 = 0x44;   // SHT31 (ADDR terhubung ke GND)
const uint8_t ALAMAT_LCD = 0x27;     // LCD I2C 16x2

// ---------------- Objek ----------------
Adafruit_SHT31 sensorSHT31 = Adafruit_SHT31();
LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);

// ---------------- State ----------------
float suhuTerakhir = 0.0;        // suhu terakhir yang berhasil dibaca (C)
float kelembapanTerakhir = 0.0;  // kelembapan terakhir yang berhasil dibaca (%)
bool lampuMenyala = false;       // state lampu pijar saat ini
bool alarmAktif = false;         // suhu sedang di luar batas aman
bool sensorOk = false;           // SHT31 berhasil diinisialisasi
unsigned long waktuBacaTerakhir = 0;
unsigned long waktuLcdTerakhir = 0;
unsigned long waktuBipTerakhir = 0;
bool buzzerMenyala = false;

// ---------------- Fungsi bantu ----------------

// Baca suhu + kelembapan dari SHT31. Mengembalikan true bila berhasil.
bool bacaSensor() {
  float suhu = sensorSHT31.readTemperature();
  float kelembapan = sensorSHT31.readHumidity();
  // SHT31 mengembalikan NAN bila pembacaan gagal — jangan pakai nilainya.
  if (isnan(suhu) || isnan(kelembapan)) {
    return false;
  }
  suhuTerakhir = suhu;
  kelembapanTerakhir = kelembapan;
  return true;
}

// Kendali lampu dengan histerezis: nyala di bawah SUHU_NYALA_LAMPU,
// mati di atas SUHU_MATI_LAMPU, di antara keduanya state tidak berubah.
void kendaliLampu() {
  if (!lampuMenyala && suhuTerakhir < SUHU_NYALA_LAMPU) {
    lampuMenyala = true;
    digitalWrite(PIN_RELAY, LOW);   // relay aktif LOW
  } else if (lampuMenyala && suhuTerakhir > SUHU_MATI_LAMPU) {
    lampuMenyala = false;
    digitalWrite(PIN_RELAY, HIGH);  // relay mati
  }
}

// Tampilkan suhu + kelembapan + status lampu di LCD 16x2.
void tampilkanLcd() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Suhu ");
  lcd.print(suhuTerakhir, 1);
  lcd.print("C ");
  lcd.print(lampuMenyala ? "ON " : "OFF");
  lcd.setCursor(0, 1);
  lcd.print("Lembap ");
  lcd.print(kelembapanTerakhir, 0);
  lcd.print("% ");
  lcd.print(alarmAktif ? "ALARM!" : "Aman");
}

// Cek apakah suhu di luar batas aman, lalu perbarui flag alarm.
void cekAlarm() {
  alarmAktif = (suhuTerakhir < SUHU_BATAS_BAWAH) ||
               (suhuTerakhir > SUHU_BATAS_ATAS);
}

// Buzzer berbunyi bip-bip selama alarm aktif (non-blocking, pakai millis).
void jalankanBuzzer(unsigned long sekarang) {
  if (!alarmAktif) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerMenyala = false;
    return;
  }
  unsigned long jeda = buzzerMenyala ? DURASI_BIP_MS : JEDA_BIP_MS;
  if (sekarang - waktuBipTerakhir >= jeda) {
    waktuBipTerakhir = sekarang;
    buzzerMenyala = !buzzerMenyala;
    digitalWrite(PIN_BUZZER, buzzerMenyala ? HIGH : LOW);
  }
}

// ---------------- Setup & loop ----------------

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_RELAY, HIGH);   // relay mati saat start (aktif LOW)
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Inkubator Telur");
  lcd.setCursor(0, 1);
  lcd.print("Memulai...");

  sensorOk = sensorSHT31.begin(ALAMAT_SHT31);
  if (!sensorOk) {
    Serial.println("SHT31 tidak ditemukan! Cek wiring I2C.");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SHT31 GAGAL!");
    lcd.setCursor(0, 1);
    lcd.print("Cek wiring I2C");
    return;  // sensor mati = alat tidak jalan, jangan nyalakan lampu
  }
  Serial.println("SHT31 OK. Inkubator siap.");
  delay(1000);
}

void loop() {
  if (!sensorOk) {
    return;  // sensor tidak ada: diam saja, jangan kendalikan lampu
  }

  unsigned long sekarang = millis();

  // 1. Baca sensor tiap 2 detik, lalu kendalikan lampu + cek alarm.
  if (sekarang - waktuBacaTerakhir >= INTERVAL_BACA_MS) {
    waktuBacaTerakhir = sekarang;
    if (bacaSensor()) {
      kendaliLampu();
      cekAlarm();
      Serial.print("Suhu: ");
      Serial.print(suhuTerakhir, 1);
      Serial.print(" C, Lembap: ");
      Serial.print(kelembapanTerakhir, 0);
      Serial.print(" %, Lampu: ");
      Serial.println(lampuMenyala ? "ON" : "OFF");
    } else {
      Serial.println("Gagal baca SHT31, pakai data terakhir.");
    }
  }

  // 2. Perbarui LCD tiap 2 detik.
  if (sekarang - waktuLcdTerakhir >= INTERVAL_LCD_MS) {
    waktuLcdTerakhir = sekarang;
    tampilkanLcd();
  }

  // 3. Buzzer alarm (non-blocking).
  jalankanBuzzer(sekarang);
}
