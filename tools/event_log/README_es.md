# Receptor privado de eventos del termostato

[English](README.md) · [Español](README_es.md)

Instala `receive.php` en un sitio HTTPS con PHP bajo un nombre aleatorio.
Crea `/etc/thermostat-event-log/config.php` legible por el proceso PHP con
`token_hash` (SHA-256 hexadecimal del token privado) y `log_path` (fichero
escribible fuera de la raíz pública). El sitio debe pasar Authorization a
PHP. Guarda URL y token en Secrets.h, que Git ignora. Una petición aceptada
devuelve 204. Consulta el registro por SSH. Rótalo según el uso. El receptor
limita el archivo a 5 MiB y devuelve 503 cuando está lleno.
Los registros de acceso del servidor web pueden conservar la IP de origen.

Los eventos incluyen cambios de relé (`outputs` bits 0 compresor, 1 calor,
2 ventilador), modo solicitado (0 auto, 1 calor, 2 frío, 3 vent., 4 apagado,
5 auto calor, 6 auto frío), consigna en décimas de grado, teclas y órdenes de
encendido, programación y adelanto. El envío incluye el instante UTC del
dispositivo (0 si se desconoce) y el número de entradas descartadas.


En Apache sin PHP-FPM usa `receive.py` como CGI para el nombre aleatorio
elegido. Activa `CGIPassAuth On` y limita el cuerpo a 256 bytes en esa ruta.
Usa las mismas claves en JSON en `/etc/thermostat-event-log/config.json`.
Habilita la ejecución CGI para ese archivo y comprueba HTTP 405 por GET,
401 sin token, 400 con evento inválido y 204 con un evento válido autorizado.
