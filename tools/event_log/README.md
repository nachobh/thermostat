# Private thermostat event receiver

[English](README.md) · [Español](README_es.md)

Install `receive.php` in an HTTPS PHP virtual host at a random filename.
Create `/etc/thermostat-event-log/config.php` readable by the PHP worker
with `token_hash` (hex SHA-256 of a private bearer token) and `log_path`
(an appendable file outside the public web root). Ensure the host passes
Authorization to PHP. Keep the token and URL in the ignored Secrets.h.
A successful request returns 204. Read the log on the server via SSH.
Rotate it or provision logrotate as needed. The receiver caps the file at
5 MiB and responds with 503 when full. Normal web server access logging
may still record the network address of a request.

Events include relay transitions (`outputs` bits 0 compressor, 1 heat,
2 fan), requested mode (0 auto, 1 heat, 2 cool, 3 fan, 4 off, 5 auto heat,
6 auto cool), setpoint in tenths of °C, key codes, explicit power commands,
scheduled power actions and confirmed early starts. The payload includes
device UTC epoch (zero when unknown) and the number of dropped entries.


On Apache hosts without PHP-FPM, deploy `receive.py` instead. Set the CGI
handler only for the chosen random filename, enable `CGIPassAuth On` and
limit request bodies to 256 bytes. Use the same keys in JSON at
`/etc/thermostat-event-log/config.json`. Enable CGI execution for that
file and verify HTTP 405 for GET, 401 without a bearer token, 400 for an
invalid event and 204 for an authorized valid event.
