// =============================================================================
// M5Stack — Capteur ENV4 (SHT40 + BMP280)
// Mesure : Température / Humidité / Pression
// Protocole : WiFi + MQTT (PubSubClient)
// Librairies requises :
//   - M5Stack       (Boards Manager ESP32)
//   - Adafruit SHT4x
//   - Adafruit BMP280
//   - PubSubClient
// =============================================================================

#include <M5Stack.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "Adafruit_SHT4x.h"
#include <Adafruit_BMP280.h>

// --- Config WiFi ---
const char* WIFI_SSID     = "NOM_WIFI";
const char* WIFI_PASSWORD = "MOT_DE_PASSE";

// --- Config MQTT ---
const char* MQTT_BROKER   = "192.168.1.100";   // IP du serveur Linux
const int   MQTT_PORT     = 1883;
const char* MQTT_USER     = "user";
const char* MQTT_PASSWORD = "password";
const char* MQTT_CLIENT   = "M5Stack_ENV4";

// --- Topics MQTT ---
const char* TOPIC_TEMP    = "salle/temperature";
const char* TOPIC_HUM     = "salle/humidite";
const char* TOPIC_PRESS   = "salle/pression";

// --- Intervalle d'envoi (ms) ---
const unsigned long INTERVAL = 5000;

// --- Objets ---
Adafruit_SHT4x  sht4;
Adafruit_BMP280 bmp;
WiFiClient      espClient;
PubSubClient    mqttClient(espClient);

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

// =============================================================================
void setup() {
    M5.begin();
    M5.Lcd.setTextSize(2);
    M5.Lcd.println("Init ENV4...");

    // Init SHT40
    if (!sht4.begin()) {
        M5.Lcd.println("SHT40 ERREUR");
        while (1) delay(10);
    }
    sht4.setPrecision(SHT4X_HIGH_PRECISION);

    // Init BMP280
    if (!bmp.begin(0x76)) {
        M5.Lcd.println("BMP280 ERREUR");
        while (1) delay(10);
    }

    connectWifi();
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    connectMQTT();

    M5.Lcd.println("Pret !");
}

void loop() {
    // Maintenir connexion MQTT
    if (!mqttClient.connected()) connectMQTT();
    mqttClient.loop();

    unsigned long now = millis();
    if (now - lastSend >= INTERVAL) {
        lastSend = now;

        // Lecture SHT40
        sensors_event_t humidity, temp;
        sht4.getEvent(&humidity, &temp);
        float temperature = temp.temperature;
        float humidite    = humidity.relative_humidity;

        // Lecture BMP280
        float pression = bmp.readPressure() / 100.0F; // hPa

        // Publish MQTT
        publishValue(TOPIC_TEMP,  temperature);
        publishValue(TOPIC_HUM,   humidite);
        publishValue(TOPIC_PRESS, pression);

        // Affichage écran
        M5.Lcd.clear();
        M5.Lcd.setCursor(0, 0);
        M5.Lcd.printf("Temp  : %.2f C\n",  temperature);
        M5.Lcd.printf("Hum   : %.2f %%\n", humidite);
        M5.Lcd.printf("Press : %.1f hPa\n", pression);
        M5.Lcd.println("-> MQTT OK");
    }
}
