// ===== SLAVE 1 - ESP32S =====
// Board: esp32 -> ESP32 Dev Module
// Library: ESP32Servo (install lewat Library Manager)

#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>

// ====== Pin sesuai tabel ======
// Encoder (CH.A, CH.B)
#define E3_A 17
#define E3_B 16
#define E4_A 25
#define E4_B 33
#define E5_A 18   // di tabel tertulis "E6 CH.A", saya anggap E5 CH.A
#define E5_B 19
#define E6_A 27
#define E6_B 26

// Limit switch (NO)
#define LS_F 13   // depan
#define LS_R 14   // belakang
#define LS_L 23   // kiri

// Servo
#define PIN_SERVO 32

// Pin I2C (belum dipakai di program ini)
#define SDA_PIN 21
#define SCL_PIN 22

Servo servo;

// Hitungan encoder
volatile long e3 = 0;
volatile long e4 = 0;
volatile long e5 = 0;
volatile long e6 = 0;

// Interrupt encoder: kalau CH.A naik, lihat CH.B untuk arah
void IRAM_ATTR isrE3() { if (digitalRead(E3_B)) e3++; else e3--; }
void IRAM_ATTR isrE4() { if (digitalRead(E4_B)) e4++; else e4--; }
void IRAM_ATTR isrE5() { if (digitalRead(E5_B)) e5++; else e5--; }
void IRAM_ATTR isrE6() { if (digitalRead(E6_B)) e6++; else e6--; }

// Terima data dari master: 1 byte = sudut servo
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void terimaData(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
#else
void terimaData(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len >= 1) {
    servo.write(data[0]);
    Serial.print("Servo: ");
    Serial.println(data[0]);
  }
}

void setup() {
  Serial.begin(115200);

  // Inisiasi pin encoder
  pinMode(E3_A, INPUT_PULLUP); pinMode(E3_B, INPUT_PULLUP);
  pinMode(E4_A, INPUT_PULLUP); pinMode(E4_B, INPUT_PULLUP);
  pinMode(E5_A, INPUT_PULLUP); pinMode(E5_B, INPUT_PULLUP);
  pinMode(E6_A, INPUT_PULLUP); pinMode(E6_B, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(E3_A), isrE3, RISING);
  attachInterrupt(digitalPinToInterrupt(E4_A), isrE4, RISING);
  attachInterrupt(digitalPinToInterrupt(E5_A), isrE5, RISING);
  attachInterrupt(digitalPinToInterrupt(E6_A), isrE6, RISING);

  // Inisiasi limit switch (NO: ditekan = LOW)
  pinMode(LS_F, INPUT_PULLUP);
  pinMode(LS_R, INPUT_PULLUP);
  pinMode(LS_L, INPUT_PULLUP);

  // Inisiasi servo
  servo.attach(PIN_SERVO);
  servo.write(0);

  // ESP-NOW
  WiFi.mode(WIFI_STA);
  Serial.print("MAC Slave: ");
  Serial.println(WiFi.macAddress());   // salin ke slaveMAC di kode master

  esp_now_init();
  esp_now_register_recv_cb(terimaData);
}

void loop() {
  // Limit switch: LOW = ditekan
  bool depan   = (digitalRead(LS_F) == LOW);
  bool belakang = (digitalRead(LS_R) == LOW);
  bool kiri    = (digitalRead(LS_L) == LOW);

  Serial.print("E3:"); Serial.print(e3);
  Serial.print(" E4:"); Serial.print(e4);
  Serial.print(" E5:"); Serial.print(e5);
  Serial.print(" E6:"); Serial.print(e6);
  Serial.print(" | LSF:"); Serial.print(depan);
  Serial.print(" LSR:"); Serial.print(belakang);
  Serial.print(" LSL:"); Serial.println(kiri);

  delay(500);
}
