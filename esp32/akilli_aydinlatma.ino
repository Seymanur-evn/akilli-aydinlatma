#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "secrets.h"   // WiFi/MQTT bilgileri icin bkz. secrets_example.h

WiFiClient espClient;
PubSubClient client(espClient);

// ====== PIN TANIMLARI ======
#define TRIG1 19
#define ECHO1 21
#define TRIG2 22
#define ECHO2 23
#define RELAY_PIN 27
#define LDR_PIN 34

const float deviationThreshold = 5.0;

float bg_d1 = 0, bg_d2 = 0;

bool manualMode = false;
bool manualRelay = false;

unsigned long lastPublish = 0;
const unsigned long publishInterval = 1000;

// ====== ISIK ESIGI OGRENME (basit online ortalama / kural tabanli adaptasyon) ======
float learnedLightSum = 0;
int learnedLightCount = 0;
int learnedLightThreshold = 2000;

// ====== KESINTISIZ MESAFE OLCUM FONKSIYONU ======
float measureDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Wi-Fi cakismalarini engellemek icin kararli oda timeout suresi (15000 us = ~2.5 metre)
  long duration = pulseIn(echoPin, HIGH, 15000);

  if (duration == 0) return -1;
  return duration * 0.0343 / 2;
}

// ====== ISIK ESIGI GUNCELLEME (LAMBA_AC ve LAMBA_KAPAT icin ortak fonksiyon) ======
// Kullanicinin manuel mudahalesini (lambayi ac/kapat) "ornek" olarak alip
// esigi bu ornegin ortalamasina dogru guncelliyor.
void updateLearnedThreshold(const char* reason) {
  int currentLight = analogRead(LDR_PIN);
  learnedLightSum += currentLight;
  learnedLightCount++;
  learnedLightThreshold = learnedLightSum / learnedLightCount;

  Serial.print("[OGRENME - ");
  Serial.print(reason);
  Serial.print("]: Anlik isik: ");
  Serial.print(currentLight);
  Serial.print(" | Yeni esik: ");
  Serial.println(learnedLightThreshold);
}

// ====== KOMUT ISLEME ======
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  Serial.print("Komut geldi: ");
  Serial.println(msg);

  if (msg == "LAMBA_AC") {
    manualMode = true;
    manualRelay = true;
    digitalWrite(RELAY_PIN, LOW);
    Serial.println("Manuel: Lamba acildi");
    updateLearnedThreshold("UST SINIR");

  } else if (msg == "LAMBA_KAPAT") {
    manualMode = true;
    manualRelay = false;
    digitalWrite(RELAY_PIN, HIGH);
    Serial.println("Manuel: Lamba kapatildi");
    updateLearnedThreshold("ALT SINIR");

  } else if (msg == "AUTO") {
    manualMode = false;
    Serial.println("Otomatik moda gecildi");

  } else if (msg == "RESET") {
    Serial.println("Sistem sifirlaniyor...");
    ESP.restart();

  } else if (msg == "RESET_LEARNING") {
    learnedLightSum = 0;
    learnedLightCount = 0;
    learnedLightThreshold = 2000;
    Serial.println("Ogrenme sifirlandi");
  }
}

void setup_wifi() {
  Serial.println("\n--- WiFi taramasi yapiliyor ---");
  int n = WiFi.scanNetworks();
  if (n == 0) {
    Serial.println("HIC AG BULUNAMADI!");
  } else {
    Serial.print(n); Serial.println(" ag bulundu:");
    for (int i = 0; i < n; i++) {
      Serial.print(i + 1); Serial.print(": ");
      Serial.print(WiFi.SSID(i));
      Serial.print(" (sinyal: "); Serial.print(WiFi.RSSI(i)); Serial.println(")");
    }
  }
  Serial.print("WiFi baglaniyor: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int deneme = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    deneme++;
    if (deneme > 30) {
      Serial.print(" [WiFi durum kodu: ");
      Serial.print(WiFi.status());
      Serial.println("]");
      deneme = 0;
    }
  }
  Serial.println("\nWiFi BAGLANDI. IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("MQTT baglaniyor...");
    String clientId = "ESP32-AkilliEv-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("BAGLANDI");
      client.subscribe(TOPIC_CMD);
    } else {
      Serial.print("HATA, rc=");
      Serial.print(client.state());
      Serial.println(" 5 sn sonra tekrar...");
      delay(5000);
    }
  }
}

String getTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "1970-01-01T00:00:00Z"; // NTP henuz senkron olmadiysa dusen fallback
  }
  char buf[25];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  return String(buf);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG1, OUTPUT); pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT); pinMode(ECHO2, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);

  setup_wifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
  configTime(3 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  Serial.println("SISTEM ACILDI. 3 SANIYE ICINDE SENSORLERIN ONDEN CEKILIN...");
  delay(3000);

  // Ilk kalibrasyon olcumleri kararli gecikmelerle yapiliyor
  bg_d1 = measureDistance(TRIG1, ECHO1); delay(100);
  bg_d2 = measureDistance(TRIG2, ECHO2); delay(100);

  Serial.println("--- BOS ODA REFERANS HARITASI CIKARILDI ---");
  Serial.print("Ref S1 (Duvar): "); Serial.print(bg_d1);
  Serial.print(" cm | Ref S2 (Duvar): "); Serial.print(bg_d2); Serial.println(" cm");
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // Akustik dalgalarin sonumlenmesi icin araları 100ms acildi (kritik donanim filtresi)
  float current_d1 = measureDistance(TRIG1, ECHO1); delay(100);
  float current_d2 = measureDistance(TRIG2, ECHO2); delay(100);

  int lightValue = analogRead(LDR_PIN);

  bool motionDetected = false;

  // Gelen verinin gecerli (>0) ve referans haritadan belirgin farkli (>5cm) oldugunu denetle
  if (current_d1 > 0 && bg_d1 > 0 && abs(current_d1 - bg_d1) > deviationThreshold) motionDetected = true;
  if (current_d2 > 0 && bg_d2 > 0 && abs(current_d2 - bg_d2) > deviationThreshold) motionDetected = true;

  bool darkEnvironment = (lightValue > learnedLightThreshold);
  bool relayOn = false;

  if (manualMode) {
    relayOn = manualRelay;
    digitalWrite(RELAY_PIN, relayOn ? LOW : HIGH);
  } else {
    if (motionDetected && darkEnvironment) {
      digitalWrite(RELAY_PIN, LOW);
      relayOn = true;
    } else {
      digitalWrite(RELAY_PIN, HIGH);
      relayOn = false;
    }
  }

  // MQTT ve Serial cikti
  if (millis() - lastPublish > publishInterval) {
    lastPublish = millis();

    StaticJsonDocument<384> doc;
    doc["sensor_id"] = "oda1_esp32";

    JsonObject values = doc.createNestedObject("values");
    values["isik"]            = lightValue;
    values["hareket"]         = motionDetected ? 1 : 0;
    values["karanlik"]        = darkEnvironment ? 1 : 0;
    values["role"]            = relayOn ? 1 : 0;
    values["mod"]             = manualMode ? "manuel" : "otomatik";
    values["d1"]              = current_d1;
    values["d2"]              = current_d2;
    values["ogrenilen_esik"]  = learnedLightThreshold;
    values["ogrenme_sayisi"]  = learnedLightCount;

    doc["unit"]      = "metric";
    doc["timestamp"] = getTimestamp();

    char buffer[384];
    serializeJson(doc, buffer);
    client.publish(TOPIC_STATUS, buffer);

    Serial.print("VERI PAKETI GONDERILDI: ");
    Serial.println(buffer);
  }

  delay(100);
}
