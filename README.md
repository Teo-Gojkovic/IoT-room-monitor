# IoT Room Monitor

Système de supervision environnementale en temps réel pour salle technique.  
Collecte des données capteurs via ESP32, transmission MQTT, stockage MySQL, visualisation web PHP.

## Sommaire

- [Architecture](#architecture)
- [Matériel requis](#matériel-requis)
- [Stack serveur](#stack-serveur)
- [Installation](#installation)
- [Utilisation](#utilisation)
- [Fichiers](#fichiers)

---

## Architecture

```
Capteurs (Grove)
     |
  M5Stack ESP32
     | WiFi
     ▼
Broker MQTT (Mosquitto) ──► Backend C++ ──► MySQL
                                              |
                                         Dashboard PHP
                                              |
                                         Navigateur
```

---

## Matériel requis

| Composant | Rôle |
|---|---|
| M5Stack Core2 (ESP32) | Collecte et transmission des données |
| ENV4 — SHT40 + BMP280 | Température / Humidité / Pression atmosphérique |
| SCD040 | CO₂ / Température / Humidité |
| Radar LD2410 | Détection de présence (UART + GPIO) |
| Câbles Grove | Connexion capteurs sur ports A/B/C |

---

## Stack serveur

| Service | Rôle |
|---|---|
| Ubuntu 22.04 | OS serveur |
| Mosquitto | Broker MQTT — port 1883 |
| MySQL 8.0 | Base de données |
| Apache2 + PHP | Dashboard web |
| UFW | Firewall |

---

## Installation

### 1. Prérequis serveur

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y apache2 php libapache2-mod-php \
    mysql-server mosquitto mosquitto-clients \
    libmosquitto-dev libmysqlcppconn-dev \
    g++ make ufw
```

### 2. Base de données

```bash
sudo mysql -u root < create_db.sql
```

Crée la base `iot_db`, la table `mesures`, et l'utilisateur applicatif `appuser`.

### 3. Broker MQTT

```bash
sudo nano /etc/mosquitto/mosquitto.conf
```

```
listener 1883
allow_anonymous false
password_file /etc/mosquitto/passwd
```

```bash
sudo mosquitto_passwd -c /etc/mosquitto/passwd user
sudo systemctl restart mosquitto
sudo systemctl enable mosquitto
```

### 4. Backend C++

```bash
make
./backend
```

Le backend souscrit à `salle/#` et insère chaque message reçu dans MySQL.

### 5. Dashboard PHP

```bash
sudo cp dashboard.php /var/www/html/index.php
sudo systemctl restart apache2
```

Accessible sur `http://<IP_SERVEUR>`

### 6. Firewall

```bash
sudo ufw allow 22
sudo ufw allow 80
sudo ufw allow 1883
sudo ufw enable
```

### 7. M5Stack

Ouvrir le `.ino` correspondant au capteur dans Arduino IDE :

| Capteur | Fichier |
|---|---|
| ENV4 (SHT40 + BMP280) | `m5_env4_mqtt.ino` |
| SCD040 (CO₂) | `m5_scd040_mqtt.ino` |
| Radar LD2410 | `m5_ld2410_mqtt.ino` |

Modifier les variables en tête de fichier :

```cpp
const char* WIFI_SSID     = "NOM_WIFI";
const char* WIFI_PASSWORD = "MOT_DE_PASSE";
const char* MQTT_BROKER   = "192.168.1.100";  // IP du serveur
const char* MQTT_USER     = "user";
const char* MQTT_PASSWORD = "password";
```

Librairies à installer via le Library Manager Arduino IDE :

- `M5Stack`
- `PubSubClient`
- `Adafruit SHT4x` *(ENV4)*
- `Adafruit BMP280` *(ENV4)*
- `SparkFun SCD4x` *(SCD040)*
- `ld2410` *(radar)*

---

## Utilisation

### Tester le broker MQTT

```bash
# Publier une valeur
mosquitto_pub -h localhost -t "salle/temperature" -m "22.5" -u user -P password

# Souscrire à tous les topics
mosquitto_sub -h localhost -t "salle/#" -v -u user -P password

# Script de test complet (pub + écoute 5s)
bash test_mqtt.sh all
```

### Vérifier les données en base

```bash
sudo mysql -u root
```

```sql
USE iot_db;
SELECT * FROM mesures ORDER BY timestamp DESC LIMIT 10;
SELECT capteur, grandeur, MAX(valeur) FROM mesures GROUP BY capteur, grandeur;
```

### Topics MQTT

| Topic | Unité | Source |
|---|---|---|
| `salle/temperature` | °C | ENV4 / SCD040 |
| `salle/humidite` | % | ENV4 / SCD040 |
| `salle/pression` | hPa | ENV4 |
| `salle/co2` | ppm | SCD040 |
| `salle/presence` | 0 / 1 | LD2410 |
| `salle/distance_mouvement` | cm | LD2410 |
| `salle/distance_statique` | cm | LD2410 |

---

## Fichiers

```
.
├── m5_env4_mqtt.ino       Arduino — capteur ENV4 (SHT40 + BMP280)
├── m5_scd040_mqtt.ino     Arduino — capteur SCD040 (CO₂)
├── m5_ld2410_mqtt.ino     Arduino — radar de présence LD2410
├── backend.cpp            Backend C++ — MQTT subscriber → MySQL
├── Makefile               Compilation du backend
├── create_db.sql          Script SQL — création BDD + table + utilisateur
├── dashboard.php          Dashboard PHP — affichage temps réel + graphiques
└── test_mqtt.sh           Script bash — tests broker MQTT
```

---

## Licence : MIT

---

## Auteur
[![Teo GOJKOVIC](https://img.shields.io/badge/Teo_GOJKOVIC-222e45?style=for-the-badge&logo=github&logoColor=white)](https://github.com/Teo-Gojkovic)
