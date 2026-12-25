/*
 * ESP32 DevKit V1 + BTS7960 + Stick PS4 (Bluepad32) + Encoder Motor PG28
 * Kontrol sederhana: HIGH / LOW (ON-OFF, tanpa PWM)
 *
 * Wiring:
 *   BTS7960 (Motor M6):
 *     RPWM -> GPIO 14 (D14)
 *     LPWM -> GPIO 13 (D13)
 *     R_EN & L_EN (dijumper) -> GPIO 27 (D27)
 *     VCC -> 5V, GND -> GND (satu GND dengan baterai motor)
 *
 *   Encoder PG28 (hall sensor):
 *     Channel A -> GPIO 32
 *     Channel B -> GPIO 33
 *     VCC -> 3.3V, GND -> GND
 *
 * Library: Bluepad32
 *   - Boards Manager URL: https://bluepad32.github.io/board/package_esp32_bluepad32_index.json
 *   - Pilih board ESP32 Dev Module (versi Bluepad32)
 *
 * Pairing: tekan tombol PS + Share sampai bar lampu berkedip.
 */

#include <Bluepad32.h>

// ================= PIN =================
#define PIN_RPWM   27   // D14 -> RPWM (arah 1)
#define PIN_LPWM   26   // D13 -> LPWM (arah 2)
#define PIN_EN     25   // D27 -> R_EN & L_EN (enable driver)

#define ENC_A      32   // Channel A encoder PG28
#define ENC_B      35   // Channel B encoder PG28

// ================= ENCODER =================
// Ganti sesuai spesifikasi motor PG28 Anda:
#define PPR        11   // pulsa hall per putaran SHAFT (sebelum gearbox)
#define GEAR_RATIO 30.0 // rasio gearbox PG28 (mis. 30:1)
// PPR x 2 (2 channel, x2 decoding) -> sesuaikan kalau Anda tahu pasti
#define COUNTS_PER_REV  (PPR * 2.0 * GEAR_RATIO)   // pulsa per putaran output shaft

volatile long encoderCount = 0;   // total posisi (bisa minus/plus)
long lastEncoderPrint = 0;        // untuk hitung kecepatan

// Interrupt: risi pada Channel A, arah dibaca dari Channel B
void IRAM_ATTR encoderISR() {
  if (digitalRead(ENC_B) == HIGH) encoderCount++;   // arah maju
  else                            encoderCount--;   // arah mundur
}

// ================= BLUEPAD32 =================
// ---- Deadzone analog stick (axis -511 s/d +511) ----
#define DEADZONE  80

ControllerPtr myController = nullptr;

void onConnectedController(ControllerPtr ctl) {
  if (myController == nullptr) {
    myController = ctl;
    Serial.println("PS4 terhubung!");
  } else {
    Serial.println("Controller lain diabaikan.");
  }
}

void onDisconnectedController(ControllerPtr ctl) {
  if (myController == ctl) {
    myController = nullptr;
    Serial.println("PS4 terputus!");
  }
  motorStop();
}

void setup() {
  Serial.begin(115200);

  // ---- Motor ----
  pinMode(PIN_RPWM, OUTPUT);
  pinMode(PIN_LPWM, OUTPUT);
  pinMode(PIN_EN,   OUTPUT);
  digitalWrite(PIN_RPWM, LOW);
  digitalWrite(PIN_LPWM, LOW);
  digitalWrite(PIN_EN,   HIGH);   // HIGH = driver aktif

  // ---- Encoder PG28 ----
  pinMode(ENC_A, INPUT_PULLUP);   // hall sensor biasanya open-collector
  pinMode(ENC_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_A), encoderISR, RISING);

  // ---- Bluepad32 ----
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.forgetBluetoothKeys();     // opsional: reset pairing lama

  Serial.println("Menunggu PS4 (tekan PS + Share)...");
}

void loop() {
  bool dataUpdated = BP32.update();
  if (!dataUpdated) return;

  if (myController && myController->isConnected() &&
      myController->hasData()) {

    int dx = myController->axisX();   // kiri/kanan
    int dy = myController->axisY();   // atas/bawah -> maju/mundur

    // ---- Kontrol sederhana HIGH / LOW ----
    if (dy < -DEADZONE) {          // stick atas -> MAJU
      digitalWrite(PIN_RPWM, HIGH);
      digitalWrite(PIN_LPWM, LOW);
    }
    else if (dy > DEADZONE) {      // stick bawah -> MUNDUR
      digitalWrite(PIN_RPWM, LOW);
      digitalWrite(PIN_LPWM, HIGH);
    }
    else {
      motorStop();
    }

    // ---- Serial monitor: analog + encoder ----
    // hitung kecepatan sejak cetak terakhir (interval 100 ms)
    noInterrupts();
    long now = encoderCount;
    interrupts();
    long delta = now - lastEncoderPrint;
    lastEncoderPrint = now;

    // RPM output shaft = (delta pulsa / counts per putaran) / waktu
    float rpm = (delta / COUNTS_PER_REV) * 600.0;   // interval 100 ms -> x600

    Serial.printf("dx: %5d | dy: %5d | Motor: %-6s | Enc: %8ld | dPulsa: %5ld | RPM: %7.1f\n",
                  dx, dy,
                  (dy < -DEADZONE) ? "MAJU" :
                  (dy >  DEADZONE) ? "MUNDUR" : "STOP",
                  now, delta, rpm);
  }

  delay(100);   // interval 100 ms ( RPM dihitung per 100 ms )
}

void motorStop() {
  digitalWrite(PIN_RPWM, LOW);
  digitalWrite(PIN_LPWM, LOW);
}
