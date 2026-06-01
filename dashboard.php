<?php
// =============================================================================
// Dashboard PHP — Affichage données capteurs IoT
// Lit les dernières mesures depuis MySQL et les affiche
// Auto-refresh toutes les 5 secondes
// =============================================================================

// --- Config BDD ---
$DB_HOST = "localhost";
$DB_NAME = "iot_db";
$DB_USER = "appuser";
$DB_PASS = "apppassword";

// --- Connexion PDO ---
try {
    $pdo = new PDO(
        "mysql:host=$DB_HOST;dbname=$DB_NAME;charset=utf8mb4",
        $DB_USER,
        $DB_PASS,
        [PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION]
    );
} catch (PDOException $e) {
    die("<p>Erreur BDD : " . htmlspecialchars($e->getMessage()) . "</p>");
}

// --- Récupérer la dernière valeur par capteur + grandeur ---
function getLastValue(PDO $pdo, string $capteur, string $grandeur): ?array {
    $stmt = $pdo->prepare(
        "SELECT valeur, timestamp FROM mesures
         WHERE capteur = :capteur AND grandeur = :grandeur
         ORDER BY timestamp DESC LIMIT 1"
    );
    $stmt->execute([':capteur' => $capteur, ':grandeur' => $grandeur]);
    return $stmt->fetch(PDO::FETCH_ASSOC) ?: null;
}

// --- Récupérer les N dernières valeurs pour le graphique ---
function getHistory(PDO $pdo, string $capteur, string $grandeur, int $limit = 20): array {
    $stmt = $pdo->prepare(
        "SELECT valeur, timestamp FROM mesures
         WHERE capteur = :capteur AND grandeur = :grandeur
         ORDER BY timestamp DESC LIMIT :limit"
    );
    $stmt->bindValue(':capteur',  $capteur);
    $stmt->bindValue(':grandeur', $grandeur);
    $stmt->bindValue(':limit',    $limit, PDO::PARAM_INT);
    $stmt->execute();
    return array_reverse($stmt->fetchAll(PDO::FETCH_ASSOC));
}

// --- Récupérer les données ---
$temp     = getLastValue($pdo, 'ENV4',   'temperature');
$hum      = getLastValue($pdo, 'ENV4',   'humidite');
$press    = getLastValue($pdo, 'ENV4',   'pression');
$co2      = getLastValue($pdo, 'SCD040', 'co2');
$presence = getLastValue($pdo, 'LD2410', 'presence');

$tempHistory = getHistory($pdo, 'ENV4', 'temperature', 20);
$co2History  = getHistory($pdo, 'SCD040', 'co2', 20);

// Préparer données JSON pour graphique
$tempLabels = json_encode(array_column($tempHistory, 'timestamp'));
$tempValues = json_encode(array_column($tempHistory, 'valeur'));
$co2Labels  = json_encode(array_column($co2History,  'timestamp'));
$co2Values  = json_encode(array_column($co2History,  'valeur'));
?>
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta http-equiv="refresh" content="5">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Dashboard IoT</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body { font-family: monospace; background: #0f1117; color: #e2e8f0; padding: 1.5rem; }
        h1 { font-size: 1.2rem; margin-bottom: 1rem; color: #94a3b8; }
        .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(160px, 1fr)); gap: 1rem; margin-bottom: 2rem; }
        .card { background: #1a1d27; border: 1px solid #2d3148; border-radius: 8px; padding: 1rem; }
        .card .label { font-size: 0.75rem; color: #64748b; margin-bottom: 0.4rem; }
        .card .value { font-size: 1.6rem; font-weight: bold; }
        .card .ts    { font-size: 0.7rem; color: #475569; margin-top: 0.4rem; }
        .blue   { color: #3b82f6; }
        .green  { color: #22c55e; }
        .violet { color: #a855f7; }
        .orange { color: #f97316; }
        .red    { color: #ef4444; }
        .charts { display: grid; grid-template-columns: 1fr 1fr; gap: 1rem; }
        .chart-box { background: #1a1d27; border: 1px solid #2d3148; border-radius: 8px; padding: 1rem; }
        .chart-box h2 { font-size: 0.8rem; color: #64748b; margin-bottom: 0.8rem; }
        @media (max-width: 600px) { .charts { grid-template-columns: 1fr; } }
    </style>
</head>
<body>

<h1>dashboard — <?= date('d/m/Y H:i:s') ?> — auto-refresh 5s</h1>

<div class="grid">

    <div class="card">
        <div class="label">Température (ENV4)</div>
        <div class="value blue"><?= $temp ? number_format($temp['valeur'], 1) . ' °C' : 'N/A' ?></div>
        <div class="ts"><?= $temp ? $temp['timestamp'] : '' ?></div>
    </div>

    <div class="card">
        <div class="label">Humidité (ENV4)</div>
        <div class="value green"><?= $hum ? number_format($hum['valeur'], 1) . ' %' : 'N/A' ?></div>
        <div class="ts"><?= $hum ? $hum['timestamp'] : '' ?></div>
    </div>

    <div class="card">
        <div class="label">Pression (ENV4)</div>
        <div class="value violet"><?= $press ? number_format($press['valeur'], 1) . ' hPa' : 'N/A' ?></div>
        <div class="ts"><?= $press ? $press['timestamp'] : '' ?></div>
    </div>

    <div class="card">
        <div class="label">CO₂ (SCD040)</div>
        <div class="value orange"><?= $co2 ? number_format($co2['valeur'], 0) . ' ppm' : 'N/A' ?></div>
        <div class="ts"><?= $co2 ? $co2['timestamp'] : '' ?></div>
    </div>

    <div class="card">
        <div class="label">Présence (LD2410)</div>
        <?php if ($presence): ?>
            <div class="value <?= $presence['valeur'] == 1 ? 'red' : 'green' ?>">
                <?= $presence['valeur'] == 1 ? 'DETECTEE' : 'LIBRE' ?>
            </div>
            <div class="ts"><?= $presence['timestamp'] ?></div>
        <?php else: ?>
            <div class="value">N/A</div>
        <?php endif; ?>
    </div>

</div>

<div class="charts">

    <div class="chart-box">
        <h2>Température — 20 dernières mesures</h2>
        <canvas id="chartTemp" height="120"></canvas>
    </div>

    <div class="chart-box">
        <h2>CO₂ — 20 dernières mesures</h2>
        <canvas id="chartCO2" height="120"></canvas>
    </div>

</div>

<script>
const tempLabels = <?= $tempLabels ?>;
const tempValues = <?= $tempValues ?>;
const co2Labels  = <?= $co2Labels ?>;
const co2Values  = <?= $co2Values ?>;

function makeChart(id, labels, data, color, unit) {
    new Chart(document.getElementById(id), {
        type: 'line',
        data: {
            labels: labels.map(l => l.slice(11, 16)), // afficher HH:MM
            datasets: [{
                data: data,
                borderColor: color,
                backgroundColor: color + '22',
                borderWidth: 2,
                pointRadius: 3,
                fill: true,
                tension: 0.3
            }]
        },
        options: {
            responsive: true,
            plugins: { legend: { display: false } },
            scales: {
                x: { ticks: { color: '#64748b', font: { size: 10 } }, grid: { color: '#2d3148' } },
                y: { ticks: { color: '#64748b', font: { size: 10 } }, grid: { color: '#2d3148' } }
            }
        }
    });
}

makeChart('chartTemp', tempLabels, tempValues, '#3b82f6', '°C');
makeChart('chartCO2',  co2Labels,  co2Values,  '#f97316', 'ppm');
</script>

</body>
</html>
