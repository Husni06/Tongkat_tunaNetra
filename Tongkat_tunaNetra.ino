#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>

#define TRIG_PIN 27     // ubah sesuai wiring Anda
#define ECHO_PIN 26    // ubah sesuai wiring Anda
#define MAX_DISTANCE_CM 40.0 

// DFPlayer pins (ESP32 hardware serial)
#define DFPLAYER_RX_PIN 16  // ke TX DFPlayer
#define DFPLAYER_TX_PIN 17  // ke RX DFPlayer
#define DFPLAYER_BAUD 9600

DFRobotDFPlayerMini dfplayer;
HardwareSerial SerialDF(2); // Serial2

unsigned long lastTriggerMillis = 0;
const unsigned long triggerCooldown = 3000; // ms, jeda sebelum bisa trigger lagi

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Setup mulai...");

  // HC-SR04 pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // Inisialisasi DFPlayer
  SerialDF.begin(DFPLAYER_BAUD, SERIAL_8N1, DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);
  delay(200);
  if (!dfplayer.begin(SerialDF)) {
    Serial.println("Gagal inisialisasi DFPlayer Mini!");
    Serial.println("Periksa wiring dan kartu SD.");
  } else {
    Serial.println("DFPlayer siap.");
    dfplayer.volume(20); // 0..30
  }

  delay(500);
  Serial.println("Siap.");
}

float measureDistanceCm() {
  // Kirim pulsa trigger 10 us
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Baca echo (timeout 30000 us)
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL); // mikrodetik
  if (duration == 0) {
    return -1.0; // tidak ada echo / di luar jangkauan
  }
  // Convert to cm: duration(us) / 58 => cm (suara ~343 m/s)
  float distanceCm = (float)duration / 58.0;
  return distanceCm;
}

void loop() {
  float dist = measureDistanceCm();
  if (dist < 0) {
    Serial.println("Tidak ada echo.");
  } else {
    Serial.print("Jarak: ");
    Serial.print(dist);
    Serial.println(" cm");
  }

  unsigned long now = millis();
  // trigger jika jarak valid dan <= batas dan cooldown terpenuhi
  if (dist > 0 && dist <= MAX_DISTANCE_CM && (now - lastTriggerMillis) > triggerCooldown) {
    Serial.println("Objek terdeteksi! Memutar suara...");
    lastTriggerMillis = now;

    // Contoh: mainkan track #1 (file 0001.mp3)
    dfplayer.play(1); // play track nomor 1

    // tunggu beberapa detik agar suara selesai / mencegah retrigger cepat
    // (tidak mem-block terlalu lama — di sini 2 detik)
    delay(2000);
  }

  // interval pengukuran
  delay(300);
}
