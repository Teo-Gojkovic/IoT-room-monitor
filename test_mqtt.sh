#!/bin/bash
# =============================================================================
# test_mqtt.sh — Scripts de test MQTT
# Usage : bash test_mqtt.sh [pub|sub|all]
# =============================================================================

BROKER="localhost"
PORT=1883
USER="user"
PASS="password"

GREEN='\033[0;32m' RED='\033[0;31m' RESET='\033[0m'

print_ok()   { echo -e "  ${GREEN}[  OK  ]${RESET} $1"; }
print_fail() { echo -e "  ${RED}[ FAIL ]${RESET} $1"; }
print_info() { echo "  [ INFO ] $1"; }

# --- Test ping broker ---
test_broker() {
    print_info "Test connexion broker $BROKER:$PORT"
    timeout 3 mosquitto_pub \
        -h "$BROKER" -p "$PORT" \
        -u "$USER" -P "$PASS" \
        -t "test/ping" -m "1" 2>/dev/null

    if [ $? -eq 0 ]; then
        print_ok "Broker accessible"
    else
        print_fail "Broker inaccessible"
        exit 1
    fi
}

# --- Publier une mesure simulée (tous les capteurs) ---
publish_all() {
    print_info "Publication des topics capteurs..."

    declare -A TOPICS=(
        ["salle/temperature"]="22.50"
        ["salle/humidite"]="48.30"
        ["salle/pression"]="1013.50"
        ["salle/co2"]="415"
        ["salle/presence"]="1"
        ["salle/distance_mouvement"]="120"
        ["salle/distance_statique"]="0"
    )

    for topic in "${!TOPICS[@]}"; do
        val="${TOPICS[$topic]}"
        mosquitto_pub \
            -h "$BROKER" -p "$PORT" \
            -u "$USER" -P "$PASS" \
            -t "$topic" -m "$val" 2>/dev/null

        if [ $? -eq 0 ]; then
            print_ok "PUB $topic = $val"
        else
            print_fail "PUB $topic ECHEC"
        fi
    done
}

# --- Souscrire à tous les topics salle/# ---
subscribe_all() {
    print_info "Souscription salle/# (Ctrl+C pour arrêter)"
    mosquitto_sub \
        -h "$BROKER" -p "$PORT" \
        -u "$USER" -P "$PASS" \
        -t "salle/#" -v
}

# --- Souscrire 5 secondes et afficher les messages reçus ---
subscribe_5s() {
    print_info "Ecoute salle/# pendant 5 secondes..."
    timeout 5 mosquitto_sub \
        -h "$BROKER" -p "$PORT" \
        -u "$USER" -P "$PASS" \
        -t "salle/#" -v 2>/dev/null

    print_ok "Ecoute terminée"
}

# =============================================================================
echo ""
echo "  -- test mqtt --"
echo "  broker: $BROKER:$PORT | user: $USER"
echo ""

MODE=${1:-all}

case "$MODE" in
    pub)
        test_broker
        publish_all
        ;;
    sub)
        test_broker
        subscribe_all
        ;;
    sub5)
        test_broker
        subscribe_5s
        ;;
    all)
        test_broker
        publish_all
        echo ""
        subscribe_5s
        ;;
    *)
        echo "Usage: bash test_mqtt.sh [pub|sub|sub5|all]"
        echo "  pub   -> publier toutes les valeurs une fois"
        echo "  sub   -> souscrire en continu (Ctrl+C)"
        echo "  sub5  -> souscrire 5 secondes"
        echo "  all   -> pub + sub5"
        exit 1
        ;;
esac

echo ""
echo "  -- done --"
echo ""
