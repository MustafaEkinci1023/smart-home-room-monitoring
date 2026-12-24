#include "DHT.h"
#include <WiFi.h>
#include <PubSubClient.h>

#define DHTPIN 15  // DHT22 data pin (temperature & humidity)
#define LDRPIN 34  // LDR analog output (light level)
#define PIRPIN 27  // PIR digital output (motion)
#define LEDPIN 2   // LED actuator

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "broker.hivemq.com";
const int   MQTT_PORT = 1883;
const char* TOPIC_DATA = "iot2026/mustafa/smarthome/room1/data";
const char* TOPIC_CMD  = "iot2026/mustafa/smarthome/room1/cmd";

// Above this ADC value the room is considered dark
const int LDR_DARK_THRESHOLD = 500;

enum Mode { AUTO, MANUAL_ON, MANUAL_OFF };
Mode mode = AUTO;

DHT dht(DHTPIN, DHT22);
WiFiClient espClient;
PubSubClient mqtt(espClient);
unsigned long lastPublish = 0;

const char* modeName(Mode m) {
  switch (m) {
    case MANUAL_ON:  return "MANUAL_ON";
    case MANUAL_OFF: return "MANUAL_OFF";
    default:         return "AUTO";
  }
}

// Handle incoming commands on TOPIC_CMD: ON, OFF, AUTO
void onMessage(char* topic, byte* payload, unsigned int length) {
  String cmd;
  for (unsigned int i = 0; i < length; i++) cmd += (char)payload[i];
  cmd.trim();
  cmd.toUpperCase();
  Serial.println("CMD received: " + cmd);

  if (cmd == "ON") mode = MANUAL_ON;
  else if (cmd == "OFF") mode = MANUAL_OFF;
  else if (cmd == "AUTO") mode = AUTO;
  else { Serial.println("Unknown command ignored"); return; }

  Serial.printf("Mode set to: %s\n", modeName(mode));
}

// Connect to WiFi and wait until the connection is established
void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(300); Serial.print("."); }
  Serial.println(" OK");
}

// Connect to the MQTT broker, subscribe to command topic on success
void connectMQTT() {
  while (!mqtt.connected()) {
    String id = "esp32-room1-" + String(random(0xffff), HEX);
    Serial.print("Connecting to MQTT... ");
    if (mqtt.connect(id.c_str())) {
      Serial.println("OK");
      mqtt.subscribe(TOPIC_CMD);
      Serial.printf("Subscribed to %s\n", TOPIC_CMD);
    } else {
      Serial.printf("MQTT error rc=%d\n", mqtt.state());
      delay(2000);
    }
  }
}

// Read all sensors and publish one JSON message
void publishData() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int ldr = analogRead(LDRPIN);
  int pir = digitalRead(PIRPIN);

  if (isnan(t) || isnan(h)) { Serial.println("DHT read error"); return; }

  char msg[128];
  snprintf(msg, sizeof(msg),
    "{\"temp\":%.1f,\"hum\":%.1f,\"light\":%d,\"motion\":%d}", t, h, ldr, pir);
  bool sent = mqtt.publish(TOPIC_DATA, msg);
  Serial.printf("Publish %s: %s\n", sent ? "OK" : "FAILED", msg);
}

// Decide the LED state from the current mode and sensors
void updateLed() {
  bool ledOn = false;
  if (mode == MANUAL_ON) ledOn = true;
  else if (mode == MANUAL_OFF) ledOn = false;
  else {
    bool dark = analogRead(LDRPIN) > LDR_DARK_THRESHOLD;
    bool motion = digitalRead(PIRPIN) == HIGH;
    ledOn = dark && motion;
  }
  digitalWrite(LEDPIN, ledOn ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIRPIN, INPUT);
  pinMode(LEDPIN, OUTPUT);
  dht.begin();
  connectWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  updateLed();

  static int lastMotion = -1;

  // Periodic publish every 5 seconds
  if (millis() - lastPublish >= 5000) {
    lastPublish = millis();
    publishData();
  }

  // Publish immediately when the motion state changes
  int pir = digitalRead(PIRPIN);
  if (pir != lastMotion) {
    lastMotion = pir;
    publishData();
  }
}