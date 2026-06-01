-- =============================================================================
-- Script SQL — Création base de données IoT
-- Usage : mysql -u root -p < create_db.sql
-- =============================================================================

CREATE DATABASE IF NOT EXISTS iot_db
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE iot_db;

-- Table principale des mesures
CREATE TABLE IF NOT EXISTS mesures (
    id        INT AUTO_INCREMENT PRIMARY KEY,
    capteur   VARCHAR(50)    NOT NULL,        -- ex: ENV4, SCD040, LD2410
    grandeur  VARCHAR(50)    NOT NULL,        -- ex: temperature, humidite, co2
    valeur    DECIMAL(10,2)  NOT NULL,
    timestamp DATETIME       NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_capteur   (capteur),
    INDEX idx_grandeur  (grandeur),
    INDEX idx_timestamp (timestamp)
) ENGINE=InnoDB;

-- Utilisateur applicatif (pour le backend C++ et PHP)
CREATE USER IF NOT EXISTS 'appuser'@'localhost' IDENTIFIED BY 'apppassword';
GRANT SELECT, INSERT, UPDATE ON iot_db.mesures TO 'appuser'@'localhost';
FLUSH PRIVILEGES;

-- Données de test
INSERT INTO mesures (capteur, grandeur, valeur) VALUES
    ('ENV4',   'temperature', 21.50),
    ('ENV4',   'humidite',    45.30),
    ('ENV4',   'pression',    1013.25),
    ('SCD040', 'co2',         412.00),
    ('LD2410', 'presence',    1.00);

SELECT * FROM mesures;
