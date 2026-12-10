#include <WiFi.h>
#include <PubSubClient.h>

// 1. Wokwi Virtual Wi-Fi Credentials (Do not change)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// 2. Adafruit IO Credentials (REPLACE THESE TWO LINES ONLY)
const char* aio_username = "parikshit_07";
const char* aio_key      = "YOUR_AIO_KEY";

// Broker & Topic Configuration (Do not change)
const char* mqtt_server = "io." "adafruit.com";
const int mqtt_port = 1883;
char mqtt_topic[64];

// 3. HC-SR04 Ultrasonic Pins (Matches your Wokwi wiring)
const int trigPin = 5;
const int echoPin = 18;

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastTelemetryTime = 0;
const unsigned long telemetryInterval = 2000; // Publish every 2 seconds

void setup_wifi() {
  Serial.print("Connecting to Wi-Fi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password, 6);
  int notConnectedCounter = 0;

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    notConnectedCounter++;
    if (notConnectedCounter > 150) {
      Serial.println("\nWi-Fi failed. Restarting ESP32...");
      ESP.restart();
    }
  }
  Serial.println("\nWi-Fi Connected!");
}

void reconnect_mqtt() {
  if (!client.connected()) {
    Serial.print("Connecting to Adafruit IO... ");
    if (client.connect("ESP32_Security_Node", aio_username, aio_key)) {
      Serial.println("Connected!");
    } else {
      Serial.print("Failed, rc=");
      Serial.println(client.state());
    }
  }
}

float readDistanceCM() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 38000); // 38ms timeout
  if (duration == 0) {
    return 400.0; // Max range when no obstacle is detected
  }
  return (duration / 2.0) * 0.0343;
}

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Automatically format topic as: username/feeds/distance
  snprintf(mqtt_topic, sizeof(mqtt_topic), "%s/feeds/distance", aio_username);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  unsigned long currentMillis = millis();

  // Non-blocking telemetry loop every 2 seconds
  if (currentMillis - lastTelemetryTime >= telemetryInterval) {
    lastTelemetryTime = currentMillis;

    if (WiFi.status() == WL_CONNECTED) {
      if (!client.connected()) {
        reconnect_mqtt();
      }
      client.loop();

      float distance = readDistanceCM();

      // Static memory buffer to prevent heap fragmentation
      char payload[10];
      dtostrf(distance, 4, 2, payload);

      Serial.print("Publishing to ");
      Serial.print(mqtt_topic);
      Serial.print(" -> Distance: ");
      Serial.print(payload);
      Serial.println(" cm");

      client.publish(mqtt_topic, payload);
    }
  }
}

