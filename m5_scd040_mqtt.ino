// =============================================================================
// M5Stack — Capteur SCD040 (CO2 + Température + Humidité)
// Mesure : CO2 (ppm) / Température / Humidité
// Protocole : WiFi + MQTT (PubSubClient)
// Librairies requises :
//   - M5Stack
//   - SparkFun SCD4x Arduino Library
//   - PubSubClient
// =============================================================================

#include <M5Stack.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <SensirionI2CScd4x.h>
#include <Wire.h>

// --- Config WiFi ---
const char* WIFI_SSID     = "NOM_WIFI";
const char* WIFI_PASSWORD = "MOT_DE_PASSE";

// --- Config MQTT ---
const char* MQTT_BROKER   = "192.168.1.100";
const int   MQTT_PORT     = 1883;
const char* MQTT_USER     = "user";
const char* MQTT_PASSWORD = "password";
const char* MQTT_CLIENT   = "M5Stack_SCD040";

// --- Topics MQTT ---
const char* TOPIC_CO2     = "salle/co2";
const char* TOPIC_TEMP    = "salle/temperature";
const char* TOPIC_HUM     = "salle/humidite";

// --- Intervalle d'envoi (ms) ---
const unsigned long INTERVAL = 5000;

// --- Objets ---
SensirionI2CScd4x scd4x;
WiFiClient        espClient;
PubSubClient      mqttClient(espClient);

unsigned long lastSend = 0;

// =============================================================================
void connectWifi() {
    M5.Lcd.println("Connexion WiFi...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        M5.Lcd.print(".");
    }
    M5.Lcd.println("\nWiFi OK : " + WiFi.localIP().toString());
}

void connectMQTT() {
    while (!mqttClient.connected()) {
        M5.Lcd.println("Connexion MQTT...");
        if (mqttClient.connect(MQTT_CLIENT, MQTT_USER, MQTT_PASSWORD)) {
            M5.Lcd.println("MQTT OK");
        } else {
            M5.Lcd.print("Erreur MQTT : ");
            M5.Lcd.println(mqttClient.state());
            delay(2000);
        }
    }
}

void publishValue(const char* topic, float value) {
    char payload[16];
    dtostrf(value, 6, 2, payload);
    mqttClient.publish(topic, payload);
}

void publishInt(const char* topic, uint16_t value) {
    char payload[16];
    snprintf(payload, sizeof(payload), "%u", value);
    mqttClient.publish(topic, payload);
}

// =============================================================================
void setup() {
    M5.begin();
    Wire.begin();
    M5.Lcd.setTextSize(2);
    M5.Lcd.println("Init SCD040...");

    scd4x.begin(Wire);

    // Stopper toute mesure en cours avant reconfiguration
    uint16_t err = scd4x.stopPeriodicMeasurement();
    if (err) {
        M5.Lcd.println("Stop err");
    }

    // Démarrer mesure périodique
    err = scd4x.startPeriodicMeasurement();
    if (err) {
        M5.Lcd.println("SCD040 ERREUR start");
        while (1) delay(10);
    }

    connectWifi();
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    connectMQTT();

    M5.Lcd.println("Pret !");
    delay(2000); // laisser le capteur stabiliser
}

void loop() {
    if (!mqttClient.connected()) connectMQTT();
    mqttClient.loop();

    unsigned long now = millis();
    if (now - lastSend >= INTERVAL) {
        lastSend = now;

        uint16_t co2       = 0;
        float    temp      = 0.0f;
        float    humidity  = 0.0f;
        bool     dataReady = false;

        // Vérifier si donnée disponible
        uint16_t err = scd4x.getDataReadyFlag(dataReady);
        if (err || !dataReady) {
            M5.Lcd.println("Donnee pas prete");
            return;
        }

        err = scd4x.readMeasurement(co2, temp, humidity);
        if (err || co2 == 0) {
            M5.Lcd.println("Lecture erreur");
            return;
        }

        // Publish MQTT
        publishInt(TOPIC_CO2,  co2);
        publishValue(TOPIC_TEMP, temp);
        publishValue(TOPIC_HUM,  humidity);

        // Affichage écran
        M5.Lcd.clear();
        M5.Lcd.setCursor(0, 0);
        M5.Lcd.printf("CO2   : %u ppm\n",   co2);
        M5.Lcd.printf("Temp  : %.2f C\n",    temp);
        M5.Lcd.printf("Hum   : %.2f %%\n",   humidity);
        M5.Lcd.println("-> MQTT OK");
    }
}
