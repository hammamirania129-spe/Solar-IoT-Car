#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_INA219.h>

// ---------- Driver moteur TB6612 ----------
#define AIN1 14
#define AIN2 12
#define PWMA 13

#define BIN1 27
#define BIN2 26
#define PWMB 25

#define STBY 33

// ---------- HC-SR04 ----------
#define TRIG_PIN 18
#define ECHO_PIN 19  // ECHO doit passer par le diviseur 1 kΩ / 2 kΩ

// ---------- I2C ----------
#define SDA_PIN 21
#define SCL_PIN 22

// ---------- Wi-Fi et MQTT ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

const char* MQTT_HOST = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC = "voituresolaire";

// ---------- Seuil obstacle ----------
const float OBSTACLE_CM = 20.0;

// ---------- Objets ----------
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

BH1750 lightMeter;
Adafruit_INA219 ina219;

// ---------- Disponibilité des capteurs ----------
bool hasBH1750 = false;
bool hasINA219 = false;

// ---------- Mesures ----------
float distanceCm = -1.0;
float luxValue = 0.0;
float voltageValue = 0.0;
float currentValue = 0.0;
float powerValue = 0.0;

// ---------- Horloges ----------
unsigned long lastDistanceRead = 0;
unsigned long lastSensorRead = 0;
unsigned long lastPublish = 0;
unsigned long lastWifiAttempt = 0;
unsigned long lastMqttAttempt = 0;

// ---------- Cycle de déplacement ----------
enum MotionPhase {
  PHASE_FORWARD,
  PHASE_STOP_1,
  PHASE_BACKWARD,
  PHASE_STOP_2
};

MotionPhase phase = PHASE_FORWARD;
unsigned long phaseStarted = 0;

// =====================================================
// MOTEURS
// =====================================================

void motorForward(int speedValue) {
  speedValue = constrain(speedValue, 0, 255);

  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, speedValue);

  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMB, speedValue);
}

void motorBackward(int speedValue) {
  speedValue = constrain(speedValue, 0, 255);

  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  analogWrite(PWMA, speedValue);

  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  analogWrite(PWMB, speedValue);
}

void motorStop() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);

  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMB, 0);
}

// =====================================================
// HC-SR04
// =====================================================

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Timeout de 25 ms : environ 4 m maximum
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000);

  if (duration == 0) {
    return -1.0; // pas d’écho reçu
  }

  return (duration * 0.0343) / 2.0;
}

// =====================================================
// WI-FI / MQTT
// =====================================================

void maintainWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long now = millis();

  if (now - lastWifiAttempt >= 10000 || lastWifiAttempt == 0) {
    lastWifiAttempt = now;
    Serial.println("Connexion Wi-Fi...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }
}

void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) {
    return;
  }

  unsigned long now = millis();

  if (now - lastMqttAttempt < 5000 && lastMqttAttempt != 0) {
    return;
  }

  lastMqttAttempt = now;

  String clientId = "ESP32-Car-";
  clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Connexion MQTT... ");

  if (mqtt.connect(clientId.c_str())) {
    Serial.println("OK");
  } else {
    Serial.print("échec, code ");
    Serial.println(mqtt.state());
  }
}

// =====================================================
// MOUVEMENT AVEC ARRÊT SI OBSTACLE DEVANT
// =====================================================

void updateMotors() {
  unsigned long now = millis();

  // Arrêt uniquement pendant la phase avant si un obstacle est proche.
  if (phase == PHASE_FORWARD &&
      distanceCm >= 0 &&
      distanceCm < OBSTACLE_CM) {
    motorStop();
    phaseStarted = now;
    return;
  }

  unsigned long phaseDuration = 0;

  switch (phase) {
    case PHASE_FORWARD:
      phaseDuration = 2000;
      break;

    case PHASE_STOP_1:
      phaseDuration = 1000;
      break;

    case PHASE_BACKWARD:
      phaseDuration = 2000;
      break;

    case PHASE_STOP_2:
      phaseDuration = 1000;
      break;
  }

  if (now - phaseStarted >= phaseDuration) {
    phaseStarted = now;

    switch (phase) {
      case PHASE_FORWARD:
        phase = PHASE_STOP_1;
        break;

      case PHASE_STOP_1:
        phase = PHASE_BACKWARD;
        break;

      case PHASE_BACKWARD:
        phase = PHASE_STOP_2;
        break;

      case PHASE_STOP_2:
        phase = PHASE_FORWARD;
        break;
    }
  }

  switch (phase) {
    case PHASE_FORWARD:
      motorForward(255);
      break;

    case PHASE_STOP_1:
    case PHASE_STOP_2:
      motorStop();
      break;

    case PHASE_BACKWARD:
      motorBackward(255);
      break;
  }
}

// =====================================================
// ENVOI DES MESURES MQTT
// =====================================================

void publishTelemetry() {
  if (!mqtt.connected()) {
    return;
  }

  String payload = "{";

  payload += "\"distance_cm\":";
  payload += String(distanceCm, 1);

  payload += ",\"lux\":";
  payload += hasBH1750 ? String(luxValue, 1) : "null";

  payload += ",\"voltage\":";
  payload += hasINA219 ? String(voltageValue, 2) : "null";

  payload += ",\"current\":";
  payload += hasINA219 ? String(currentValue, 1) : "null";

  payload += ",\"power\":";
  payload += hasINA219 ? String(powerValue, 1) : "null";

  payload += "}";

  bool sent = mqtt.publish(MQTT_TOPIC, payload.c_str());

  Serial.print(sent ? "MQTT envoyé : " : "Échec MQTT : ");
  Serial.println(payload);
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);

  // Broches moteur
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(PWMA, OUTPUT);

  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);

  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);

  // HC-SR04
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // Capteurs I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  hasBH1750 = lightMeter.begin();
  hasINA219 = ina219.begin();

  Serial.println(hasBH1750 ? "BH1750 détecté" : "BH1750 absent");
  Serial.println(hasINA219 ? "INA219 détecté" : "INA219 absent");

  // Réseau
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiAttempt = millis();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);

  phaseStarted = millis();

  Serial.println("Voiture prête");
}

// =====================================================
// LOOP
// =====================================================

void loop() {
  unsigned long now = millis();

  maintainWiFi();
  maintainMqtt();

  if (mqtt.connected()) {
    mqtt.loop();
  }

  // Mesure ultrason environ toutes les 100 ms
  if (now - lastDistanceRead >= 100) {
    lastDistanceRead = now;
    distanceCm = readDistanceCm();
  }

  // BH1750 et INA219 environ chaque seconde
  if (now - lastSensorRead >= 1000) {
    lastSensorRead = now;

    if (hasBH1750) {
      luxValue = lightMeter.readLightLevel();
    }

    if (hasINA219) {
      voltageValue = ina219.getBusVoltage_V();
      currentValue = ina219.getCurrent_mA();
      powerValue = ina219.getPower_mW();
    }

    Serial.print("Distance: ");
    Serial.print(distanceCm);
    Serial.print(" cm | Lux: ");
    Serial.print(luxValue);
    Serial.print(" | Tension: ");
    Serial.print(voltageValue);
    Serial.print(" V | Courant: ");
    Serial.print(currentValue);
    Serial.print(" mA | Puissance: ");
    Serial.print(powerValue);
    Serial.println(" mW");
  }

  // Envoi MQTT toutes les 2 secondes
  if (now - lastPublish >= 2000) {
    lastPublish = now;
    publishTelemetry();
  }

  updateMotors();
} ahwa