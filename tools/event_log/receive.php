<?php
declare(strict_types=1);

header('Cache-Control: no-store');
if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {
    http_response_code(405);
    header('Allow: POST');
    exit;
}
$config = require '/etc/thermostat-event-log/config.php';
$authorization = $_SERVER['HTTP_AUTHORIZATION'] ?? '';
if (!str_starts_with($authorization, 'Bearer ') ||
    !hash_equals($config['token_hash'], hash('sha256', substr($authorization, 7)))) {
    http_response_code(401);
    exit;
}
$body = file_get_contents('php://input', false, null, 0, 257);
if ($body === false || strlen($body) > 256) {
    http_response_code(413);
    exit;
}
$data = json_decode($body, true, 4);
$events = ['power', 'screen_key', 'weekly_run', 'timer_run', 'early_start',
           'outputs', 'mode', 'setpoint_tenths', 'fan_request'];
if (!is_array($data) || !in_array($data['event'] ?? '', $events, true) ||
    !is_int($data['ts'] ?? null) || $data['ts'] < 0 ||
    !is_int($data['value'] ?? null) || !is_int($data['dropped'] ?? null) || $data['dropped'] < 0) {
    http_response_code(400);
    exit;
}
$row = [
    'received_utc' => gmdate('c'),
    'device_epoch' => $data['ts'],
    'event' => $data['event'],
    'value' => $data['value'],
    'dropped' => $data['dropped'],
];
$file = fopen($config['log_path'], 'ab');
if ($file === false || !flock($file, LOCK_EX)) {
    http_response_code(503);
    exit;
}
$line = json_encode($row, JSON_THROW_ON_ERROR) . "\n";
// Keep a bounded log file even without a separate rotation service.
$ok = (fstat($file)['size'] + strlen($line) <= 5 * 1024 * 1024)
    && fwrite($file, $line) === strlen($line);
fclose($file);
http_response_code($ok ? 204 : 503);
