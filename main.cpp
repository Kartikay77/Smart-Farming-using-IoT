#include <ESP8266WiFi.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

// ================== WiFi & MQTT CONFIG ==================
const char *ssid =  "YOUR_WIFI_SSID";       // <-- change this
const char *pass =  "YOUR_WIFI_PASSWORD";   // <-- change this

#define MQTT_SERV "io.adafruit.com"
#define MQTT_PORT 1883
#define MQTT_NAME "YOUR_ADAFRUIT_USERNAME"  // <-- change this
#define MQTT_PASS "YOUR_ADAFRUIT_AIO_KEY"   // <-- change this

// ================== PIN DEFINITIONS =====================
const int ledPin      = D6;   // LED (on/off indicator or grow light)
const int ldrPin      = D1;   // LDR as DIGITAL input
const int moisturePin = A0;   // Soil moisture sensor (analog)
const int motorPin    = D0;   // Pump / motor (through relay / transistor)

// ================== GLOBALS =============================
WiFiClient client;

// MQTT client
Adafruit_MQTT_Client mqtt(&client, MQTT_SERV, MQTT_PORT, MQTT_NAME, MQTT_PASS);

// Publish feed (soil moisture)
Adafruit_MQTT_Publish AgricultureData =
  Adafruit_MQTT_Publish(&mqtt, MQTT_NAME "/feeds/AgricultureData");

// Subscribe feeds (LED and Pump control)
Adafruit_MQTT_Subscribe LED =
  Adafruit_MQTT_Subscribe(&mqtt, MQTT_NAME "/feeds/LED");
Adafruit_MQTT_Subscribe Pump =
  Adafruit_MQTT_Subscribe(&mqtt, MQTT_NAME "/feeds/Pump");

float moisturePercentage = 0.0;

// Forward declaration
void MQTT_connect();

// ================== SETUP ===============================
void setup() {
  Serial.begin(115200);
  delay(10);

  pinMode(motorPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(ldrPin, INPUT);     // digital input for LDR

  digitalWrite(motorPin, LOW);  // pump OFF initially
  digitalWrite(ledPin, LOW);    // LED OFF initially

  // Connect to WiFi
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Setup MQTT subscriptions
  mqtt.subscribe(&LED);
  mqtt.subscribe(&Pump);
}

// ================== MAIN LOOP ===========================
void loop() {
  MQTT_connect();

  // -------- LDR (Light Sensor) as digital -----------
  int ldrStatus = digitalRead(ldrPin);
  // Depending on wiring, LDR circuit might be LOW in dark or bright.
  // Adjust condition if behavior is inverted.
  if (ldrStatus == LOW) {
    digitalWrite(ledPin, HIGH);
    Serial.println("Its DARK, Turn on the LED");
  } else {
    digitalWrite(ledPin, LOW);
    Serial.println("Its BRIGHT, Turn off the LED");
  }

  // -------- Soil Moisture ---------------------------
  int rawMoisture = analogRead(moisturePin);
  moisturePercentage = 100.0 - ((rawMoisture / 1023.0) * 100.0);

  Serial.print("Soil Moisture = ");
  Serial.print(moisturePercentage);
  Serial.println("%");

  // Simple hysteresis for pump control
  // BELOW 37% -> ON, ABOVE 38% -> OFF
  if (moisturePercentage < 37.0) {
    digitalWrite(motorPin, HIGH);  // pump ON
  } else if (moisturePercentage > 38.0) {
    digitalWrite(motorPin, LOW);   // pump OFF
  }

  // -------- Publish moisture to Adafruit IO --------
  if (!AgricultureData.publish(moisturePercentage)) {
    Serial.println("Failed to publish moisture data");
  } else {
    Serial.println("Moisture data published");
  }

  // -------- Handle MQTT Subscriptions --------------
  Adafruit_MQTT_Subscribe *subscription;
  while ((subscription = mqtt.readSubscription(5000))) {

    // LED control
    if (subscription == &LED) {
      Serial.print("LED feed: ");
      Serial.println((char *)LED.lastread);

      if (!strcmp((char *)LED.lastread, "ON")) {
        digitalWrite(ledPin, HIGH);
      } else if (!strcmp((char *)LED.lastread, "OFF")) {
        digitalWrite(ledPin, LOW);
      }
    }

    // Pump control
    if (subscription == &Pump) {
      Serial.print("Pump feed: ");
      Serial.println((char *)Pump.lastread);

      if (!strcmp((char *)Pump.lastread, "ON")) {
        digitalWrite(motorPin, HIGH);
      } else if (!strcmp((char *)Pump.lastread, "OFF")) {
        digitalWrite(motorPin, LOW);
      }
    }
  }

  // Optional small delay to avoid spamming Serial
  delay(500);
}

// ================== MQTT CONNECT ========================
void MQTT_connect() {
  int8_t ret;

  // Stop if already connected.
  if (mqtt.connected()) {
    return;
  }

  Serial.print("Connecting to MQTT... ");

  uint8_t retries = 3;
  while ((ret = mqtt.connect()) != 0) { // connect will return 0 for connected
    Serial.print("Error: ");
    Serial.println(mqtt.connectErrorString(ret));
    mqtt.disconnect();
    Serial.println("Retrying MQTT connection in 5 seconds...");
    delay(5000);
    retries--;
    if (retries == 0) {
      // Give up (watchdog will reset)
      Serial.println("Failed to connect to MQTT. Halting.");
      while (1) {
        delay(1);
      }
    }
  }

  Serial.println("MQTT connected!");
}
