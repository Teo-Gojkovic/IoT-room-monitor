// =============================================================================
// M5Stack — Radar de présence LD2410
// Mesure : Présence détectée / Distance cible en mouvement / Distance cible statique
// Connexion : UART (Serial2) sur M5Stack
//             TX M5Stack -> RX LD2410
//             RX M5Stack -> TX LD2410
// Protocole : WiFi + MQTT (PubSubClient)
// Librairies requises :
//   - M5Stack
//   - PubSubClient
//   - ld2410 (nicoverduin/ld2410 ou HLKRadar)
// =============================================================================

#include <M5Stack.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ld2410.h>

// --- Broches UART pour LD2410 ---
#define RADAR_RX  16    // GPIO16 = RX2 sur M5Stack
#define RADAR_TX  17    // GPIO17 = TX2 sur M5Stack
#define RADAR_BAUD 256000

// --- Config WiFi ---
const char* WIFI_SSID     = "NOM_WIFI";
const char* WIFI_PASSWORD = "MOT_DE_PASSE";

// --- Config MQTT ---
const char* MQTT_BROKER   = "192.168.1.100";
const int   MQTT_PORT     = 1883;
const char* MQTT_USER     = "user";
const char* MQTT_PASSWORD = "password";
const char* MQTT_CLIENT   = "M5Stack_Radar";

// --- Topics MQTT ---
const char* TOPIC_PRESENCE     = "salle/presence";
const char* TOPIC_DIST_MOUV    = "salle/distance_mouvement";
const char* TOPIC_DIST_STATIC  = "salle/distance_statique";

// --- Intervalle d'envoi (ms) ---
const unsigned long INTERVAL = 2000;

// --- Objets ---
ld2410       radar;
WiFiClient   espClient;
PubSubClient mqttClient(espClient);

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

// =============================================================================
void setup() {
    M5.begin();
    M5.Lcd.setTextSize(2);
    M5.Lcd.println("Init Radar LD2410...");

    // Init UART2 pour le radar
    Serial2.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX, RADAR_TX);

    if (!radar.begin(Serial2)) {
        M5.Lcd.println("Radar ERREUR");
        while (1) delay(10);
    }
    M5.Lcd.println("Radar OK");

    connectWifi();
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    connectMQTT();

    M5.Lcd.println("Pret !");
}

void loop() {
    // Lecture continue du radar (nécessaire pour parser les trames)
    radar.read();

    if (!mqttClient.connected()) connectMQTT();
    mqttClient.loop();

    unsigned long now = millis();
    if (now - lastSend >= INTERVAL) {
        lastSend = now;

        if (radar.isConnected()) {
            bool presence         = radar.presenceDetected();
            uint16_t distMouv     = radar.movingTargetDistance();
            uint16_t distStatic   = radar.stationaryTargetDistance();

            // Publish MQTT
            mqttClient.publish(TOPIC_PRESENCE,    presence ? "1" : "0");

            char buf[16];
            snprintf(buf, sizeof(buf), "%u", distMouv);
            mqttClient.publish(TOPIC_DIST_MOUV, buf);

            snprintf(buf, sizeof(buf), "%u", distStatic);
            mqttClient.publish(TOPIC_DIST_STATIC, buf);

            // Affichage écran
            M5.Lcd.clear();
            M5.Lcd.setCursor(0, 0);
            M5.Lcd.printf("Presence : %s\n",   presence ? "OUI" : "NON");
            M5.Lcd.printf("Mouv     : %u cm\n", distMouv);
            M5.Lcd.printf("Static   : %u cm\n", distStatic);
            M5.Lcd.println("-> MQTT OK");
        } else {
            M5.Lcd.println("Radar deconnecte");
        }
    }
}
