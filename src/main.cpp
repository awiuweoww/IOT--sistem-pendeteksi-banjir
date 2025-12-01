// Project: Sistem Monitoring Banjir Aktif dengan ThingSpeak + Blynk

#include <WiFi.h>
#include <HTTPClient.h>
#include <Servo.h>

#define TRIG_PIN 5
#define ECHO_PIN 4
#define SERVO_PIN 14
#define BUZZER_PIN 12

#define LED_MERAH 13
#define LED_KUNING 26
#define LED_HIJAU 25

#define RAIN_PIN 34

// ===== WIFI =====
const char* ssid = "Xiaomi 14T";
const char* password = "Chandradra21";

// ===== THINGSPEAK =====
String apiKey = "JF2EBVRNA2B8GD49";
const char* server = "http://api.thingspeak.com/update";

Servo myServo;
void sendSensor();

unsigned long lastSend = 0;

const int BATAS_AMAN = 100;
const int BATAS_WASPADA = 50;

// FUNGSI BARU: Untuk menghubungkan ke Wi-Fi
void connectWiFi() {
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi terhubung!");
  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());
}
// END FUNGSI BARU

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== SISTEM MONITORING BANJIR AKTIF ===");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_PIN, ADC_11db);

  // PERBAIKAN 1: Panggil fungsi koneksi Wi-Fi
  connectWiFi();

  Serial.println("Setup selesai!\n");
}

void loop() {
  // PERBAIKAN 2: Panggil fungsi utama di loop
  sendSensor();
  
  // Tambahkan delay agar loop tidak berjalan terlalu cepat
  delay(100); 

  // Opsi: Coba sambung ulang jika terputus
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
}

// FUNGSI sendSensor() TETAP SAMA (Tidak diubah)

void sendSensor() {
  // --- HITUNG JARAK ---
  digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH);
  int jarak = durasi * 0.034 / 2;

  // --- SENSOR HUJAN ---
  int rainValue = analogRead(RAIN_PIN);
  bool hujan = rainValue < 2500;

  // Reset output
  digitalWrite(LED_MERAH, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_HIJAU, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  String statusText = "";
  int level = 0;

  Serial.println("=================================");
  Serial.print("Jarak Air: ");
  Serial.print(jarak);
  Serial.println(" cm");

  Serial.print("Sensor Hujan: ");
  Serial.println(hujan ? "HUJAN" : "TIDAK HUJAN");

  // ======================
  // LOGIKA STATUS BANJIR
  // ======================
  if (jarak > BATAS_AMAN) {
    // AMAN
    digitalWrite(LED_HIJAU, HIGH);
    myServo.write(0);
    level = 1;
    statusText = "AMAN";
    Serial.println("Status: AMAN");

  } else if (jarak > BATAS_WASPADA && jarak <= BATAS_AMAN) {
    // WASPADA
    digitalWrite(LED_KUNING, HIGH);

    static unsigned long lastBeep = 0;
    if (millis() - lastBeep > 200) {
      digitalWrite(BUZZER_PIN, !digitalRead(BUZZER_PIN));
      lastBeep = millis();
    }

    myServo.write(0);
    level = 2;
    statusText = "WASPADA";
    Serial.println("Status: WASPADA");

  } else {
    // AWAS
    digitalWrite(LED_MERAH, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);

    myServo.write(90);
    level = 3;
    statusText = "AWAS";
    Serial.println("Status: AWAS !!!");
  }

  Serial.println("=================================\n");

  // ===========================
  // KIRIM DATA KE THINGSPEAK
  // ===========================
  if (millis() - lastSend > 15000) {
    lastSend = millis();

    if (WiFi.status() == WL_CONNECTED) {

      HTTPClient http;
      String url = String(server) +
                    "?api_key=" + apiKey +
                    "&field1=" + jarak +
                    "&field2=" + (hujan ? 1 : 0) +
                    "&field3=" + level;

      http.begin(url);
      int responseCode = http.GET();
      http.end();

      Serial.print("Data dikirim ke ThingSpeak (code: ");
      Serial.print(responseCode);
      Serial.println(")\n");
    }
  }
}
