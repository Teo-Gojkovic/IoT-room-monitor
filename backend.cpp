// =============================================================================
// Backend C++ — Subscriber MQTT → Insertion MySQL
// Reçoit les messages MQTT publiés par le M5Stack
// et les insère dans la base de données MySQL
//
// Dépendances :
//   apt install libmosquitto-dev libmysqlcppconn-dev
//
// Compilation :
//   g++ -o backend backend.cpp -lmosquitto -lmysqlcppconn
// Ou via Makefile (voir Makefile fourni)
// =============================================================================

#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <mosquitto.h>
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/exception.h>

// --- Config MQTT ---
#define MQTT_BROKER   "localhost"
#define MQTT_PORT     1883
#define MQTT_USER     "user"
#define MQTT_PASSWORD "password"
#define MQTT_CLIENT   "backend_cpp"

// --- Config MySQL ---
#define DB_HOST       "tcp://127.0.0.1:3306"
#define DB_USER       "appuser"
#define DB_PASSWORD   "apppassword"
#define DB_NAME       "iot_db"

// --- Topics souscrits ---
#define TOPIC_ALL     "salle/#"

// =============================================================================
// Connexion MySQL globale
sql::Connection* dbConn = nullptr;

bool connectDB() {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        dbConn = driver->connect(DB_HOST, DB_USER, DB_PASSWORD);
        dbConn->setSchema(DB_NAME);
        std::cout << "[DB] Connexion MySQL OK" << std::endl;
        return true;
    } catch (sql::SQLException& e) {
        std::cerr << "[DB] Erreur connexion : " << e.what() << std::endl;
        return false;
    }
}

void insertMesure(const std::string& capteur, const std::string& grandeur, double valeur) {
    if (!dbConn || dbConn->isClosed()) {
        std::cerr << "[DB] Connexion perdue, tentative reconnexion..." << std::endl;
        connectDB();
        return;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            dbConn->prepareStatement(
                "INSERT INTO mesures (capteur, grandeur, valeur, timestamp) "
                "VALUES (?, ?, ?, NOW())"
            )
        );
        stmt->setString(1, capteur);
        stmt->setString(2, grandeur);
        stmt->setDouble(3, valeur);
        stmt->execute();
        std::cout << "[DB] INSERT OK : " << capteur << " / " << grandeur
                  << " = " << valeur << std::endl;
    } catch (sql::SQLException& e) {
        std::cerr << "[DB] Erreur INSERT : " << e.what() << std::endl;
    }
}

// =============================================================================
// Callback MQTT — appelé à chaque message reçu
void onMessage(struct mosquitto* mosq, void* userdata,
               const struct mosquitto_message* msg)
{
    if (!msg->payload) return;

    std::string topic((char*)msg->topic);
    std::string payload((char*)msg->payload, msg->payloadlen);
    double valeur = std::stod(payload);

    std::cout << "[MQTT] " << topic << " = " << payload << std::endl;

    // Routage par topic → grandeur + nom capteur
    if (topic == "salle/temperature")        insertMesure("ENV4",   "temperature", valeur);
    else if (topic == "salle/humidite")      insertMesure("ENV4",   "humidite",    valeur);
    else if (topic == "salle/pression")      insertMesure("ENV4",   "pression",    valeur);
    else if (topic == "salle/co2")           insertMesure("SCD040", "co2",         valeur);
    else if (topic == "salle/presence")      insertMesure("LD2410", "presence",    valeur);
    else if (topic == "salle/distance_mouvement")  insertMesure("LD2410", "dist_mouvement", valeur);
    else if (topic == "salle/distance_statique")   insertMesure("LD2410", "dist_statique",  valeur);
    else {
        std::cout << "[MQTT] Topic inconnu : " << topic << std::endl;
    }
}

void onConnect(struct mosquitto* mosq, void* userdata, int rc) {
    if (rc == 0) {
        std::cout << "[MQTT] Connecté au broker" << std::endl;
        mosquitto_subscribe(mosq, nullptr, TOPIC_ALL, 0);
    } else {
        std::cerr << "[MQTT] Erreur connexion broker : " << rc << std::endl;
    }
}

void onDisconnect(struct mosquitto* mosq, void* userdata, int rc) {
    std::cerr << "[MQTT] Déconnecté (code=" << rc << "), reconnexion..." << std::endl;
}

// =============================================================================
int main() {
    std::cout << "=== Backend MQTT -> MySQL ===" << std::endl;

    // Connexion MySQL
    if (!connectDB()) {
        std::cerr << "Impossible de se connecter a MySQL. Abandon." << std::endl;
        return 1;
    }

    // Init Mosquitto
    mosquitto_lib_init();
    struct mosquitto* mosq = mosquitto_new(MQTT_CLIENT, true, nullptr);
    if (!mosq) {
        std::cerr << "Erreur creation client MQTT" << std::endl;
        return 1;
    }

    // Auth MQTT
    mosquitto_username_pw_set(mosq, MQTT_USER, MQTT_PASSWORD);

    // Callbacks
    mosquitto_connect_callback_set(mosq, onConnect);
    mosquitto_disconnect_callback_set(mosq, onDisconnect);
    mosquitto_message_callback_set(mosq, onMessage);

    // Connexion broker
    int rc = mosquitto_connect(mosq, MQTT_BROKER, MQTT_PORT, 60);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Connexion broker impossible : " << mosquitto_strerror(rc) << std::endl;
        mosquitto_destroy(mosq);
        mosquitto_lib_cleanup();
        return 1;
    }

    std::cout << "[MQTT] En attente de messages... (Ctrl+C pour quitter)" << std::endl;

    // Boucle principale (bloquante)
    mosquitto_loop_forever(mosq, -1, 1);

    // Nettoyage
    mosquitto_destroy(mosq);
    mosquitto_lib_cleanup();
    if (dbConn) delete dbConn;

    return 0;
}
