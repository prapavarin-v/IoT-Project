#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22
#define LED_GREEN 2

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* topicPub = "ITKPS/hw3/baymam/env"; // ตั้งให้ตรงกับฝั่ง Subscriber

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastMeasure = 0;
const unsigned long interval = 5000;

void connectWiFi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "ESP32-PUB-" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("MQTT connected");
      break;
    }
    delay(5000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_GREEN, OUTPUT);
  digitalWrite(LED_GREEN, LOW);

  dht.begin();
  connectWiFi();
  mqttClient.setServer(mqttServer, mqttPort);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (millis() - lastMeasure >= interval) {
    lastMeasure = millis();

    digitalWrite(LED_GREEN, HIGH); // ติดขณะวัดค่า
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (!isnan(h) && !isnan(t)) {
      String payload = "{\"temp\":" + String(t, 1) + ",\"hum\":" + String(h, 1) + "}";
      mqttClient.publish(topicPub, payload.c_str());
      Serial.println("PUB: " + payload);
    } else {
      Serial.println("DHT read failed (NaN)");
    }

    delay(200);
    digitalWrite(LED_GREEN, LOW);  // ดับเมื่อไม่มีการวัด
  }
}