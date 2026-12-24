#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

#define RELAY_PIN 26
#define SERVO_PIN 27
#define LED_RED 14
#define LED_GREEN 12

// ตั้งค่าให้เป็น true ถ้าโมดูล Relay ติดเมื่อส่ง LOW
const bool RELAY_ACTIVE_LOW = false;

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* topicSub = "ITKPS/hw3/baymam/env"; // ต้องตรงกับฝั่ง Publisher

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo fanServo;

bool fanOn = false;
int servoAngle = 0;
int servoDir = 6;
unsigned long lastServoStep = 0;

void setRelay(bool turnOn) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, turnOn ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, turnOn ? HIGH : LOW);
  }
}

void applyControl(float temp, float hum) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(temp, 1);
  lcd.print("C H:");
  lcd.print(hum, 0);
  lcd.print("%");

  lcd.setCursor(0, 1);
  if (temp >= 33.0) {
    fanOn = true;
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
    setRelay(true);
    lcd.print("FAN: ON  (RED)");
  } else {
    fanOn = false;
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
    setRelay(false);
    lcd.print("FAN: OFF (GREEN)");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  Serial.println("RX [" + String(topic) + "]: " + msg);

  int tIdx = msg.indexOf("\"temp\":");
  int hIdx = msg.indexOf("\"hum\":");
  if (tIdx != -1 && hIdx != -1) {
    float temp = msg.substring(tIdx + 7).toFloat();
    float hum = msg.substring(hIdx + 6).toFloat();
    applyControl(temp, hum);
  }
}

void connectWiFi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "ESP32-SUB-" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      mqttClient.subscribe(topicSub);
      Serial.println("Subscribed: " + String(topicSub));
      break;
    }
    delay(5000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  setRelay(false);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);

  fanServo.attach(SERVO_PIN);
  fanServo.write(0);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Starting...");

  connectWiFi();
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (fanOn && millis() - lastServoStep >= 60) {
    lastServoStep = millis();
    servoAngle += servoDir;
    if (servoAngle >= 180 || servoAngle <= 0) {
      servoDir = -servoDir;
    }
    fanServo.write(servoAngle);
  }
}