// ===== MASTER - ESP32 DEVKIT V1 =====
// Board: esp32_bluepad32 -> ESP32 Dev Module

#include <Bluepad32.h>
#include <WiFi.h>
#include <esp_now.h>

ControllerPtr stick = nullptr;

// ====== MAC WiFi slave (tampil di Serial Monitor kode slave) ======
// Contoh MAC 24:6F:28:AA:BB:10 ditulis {0x24, 0x6F, 0x28, 0xAA, 0xBB, 0x10}
uint8_t slaveMAC[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};

// ====== Pin motor (RPWM, LPWM, EN) sesuai tabel ======
// M3 = Depan Kiri
#define M3_R  16
#define M3_L  17
#define M3_EN 18
// M4 = Depan Kanan
#define M4_R  32
#define M4_L  23
#define M4_EN 19
// M5 = Belakang Kiri
#define M5_R  25
#define M5_L  33
#define M5_EN 26
// M6 = Belakang Kanan
#define M6_R  14
#define M6_L  13
#define M6_EN 27

// Pin IMU (belum dipakai di program ini)
#define IMU_SDA 21
#define IMU_SCL 22

// arah: 1 = maju, -1 = mundur, 0 = berhenti
void motor(int pinR, int pinL, int arah) {
  if (arah == 1) {
    digitalWrite(pinR, HIGH);
    digitalWrite(pinL, LOW);
  } else if (arah == -1) {
    digitalWrite(pinR, LOW);
    digitalWrite(pinL, HIGH);
  } else {
    digitalWrite(pinR, LOW);
    digitalWrite(pinL, LOW);
  }
}

// Urutan: depan kiri, depan kanan, belakang kiri, belakang kanan
void roda(int fl, int fr, int rl, int rr) {
  motor(M3_R, M3_L, fl);
  motor(M4_R, M4_L, fr);
  motor(M5_R, M5_L, rl);
  motor(M6_R, M6_L, rr);
}

void berhenti()   { roda( 0,  0,  0,  0); }
void maju()       { roda( 1,  1,  1,  1); }
void mundur()     { roda(-1, -1, -1, -1); }
void geserKanan() { roda( 1, -1, -1,  1); }
void geserKiri()  { roda(-1,  1,  1, -1); }
void putarKanan() { roda( 1, -1,  1, -1); }
void putarKiri()  { roda(-1,  1, -1,  1); }

// Kirim sudut servo ke slave (1 byte)
void kirimServo(uint8_t sudut) {
  esp_now_send(slaveMAC, &sudut, 1);
}

// ====== Koneksi stick ======
void onConnected(ControllerPtr ctl) {
  if (stick == nullptr) {
    stick = ctl;
    Serial.println("PS4 TERHUBUNG");
  }
}

void onDisconnected(ControllerPtr ctl) {
  if (stick == ctl) {
    stick = nullptr;
    berhenti();
    Serial.println("PS4 TERPUTUS");
  }
}

void setup() {
  Serial.begin(115200);

  // Inisiasi pin motor
  pinMode(M3_R, OUTPUT); pinMode(M3_L, OUTPUT); pinMode(M3_EN, OUTPUT);
  pinMode(M4_R, OUTPUT); pinMode(M4_L, OUTPUT); pinMode(M4_EN, OUTPUT);
  pinMode(M5_R, OUTPUT); pinMode(M5_L, OUTPUT); pinMode(M5_EN, OUTPUT);
  pinMode(M6_R, OUTPUT); pinMode(M6_L, OUTPUT); pinMode(M6_EN, OUTPUT);

  // Aktifkan driver
  digitalWrite(M3_EN, HIGH);
  digitalWrite(M4_EN, HIGH);
  digitalWrite(M5_EN, HIGH);
  digitalWrite(M6_EN, HIGH);

  berhenti();

  // Bluetooth stick
  BP32.setup(&onConnected, &onDisconnected);

  // ESP-NOW ke slave
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, slaveMAC, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println("Menunggu stick PS4 (tahan Share + PS)...");
}

void loop() {
  BP32.update();

  if (stick == nullptr || !stick->isConnected()) {
    berhenti();
    delay(20);
    return;
  }

  // ---- Gerak roda ----
  int lx = stick->axisX();     // kiri (-) / kanan (+)
  int ly = -stick->axisY();    // mundur (-) / maju (+)
  int rx = stick->axisRX();    // putar kiri (-) / putar kanan (+)

  const int batas = 200;       // makin kecil makin sensitif (maks 512)

  if (rx > batas) {
    putarKanan();
    Serial.println("PUTAR KANAN");
  } else if (rx < -batas) {
    putarKiri();
    Serial.println("PUTAR KIRI");
  } else if (ly > batas && abs(ly) >= abs(lx)) {
    maju();
    Serial.println("MAJU");
  } else if (ly < -batas && abs(ly) >= abs(lx)) {
    mundur();
    Serial.println("MUNDUR");
  } else if (lx > batas) {
    geserKanan();
    Serial.println("GESER KANAN");
  } else if (lx < -batas) {
    geserKiri();
    Serial.println("GESER KIRI");
  } else {
    berhenti();
  }

  // ---- Servo di slave (dikirim sekali per tekan) ----
  static int sudutTerakhir = -1;
  if (stick->y() && sudutTerakhir != 90) {   // Triangle
    kirimServo(90);
    sudutTerakhir = 90;
    Serial.println("SERVO 90");
  }
  if (stick->a() && sudutTerakhir != 0) {    // Cross
    kirimServo(0);
    sudutTerakhir = 0;
    Serial.println("SERVO 0");
  }
  if (stick->b() && sudutTerakhir != 45) {   // Circle
    kirimServo(45);
    sudutTerakhir = 45;
    Serial.println("SERVO 45");
  }

  delay(50);
}
