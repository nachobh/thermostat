# Thermostat

[English](README.md) · [Español](README_es.md)

Termostato ESP8266 para sustituir un Eberle 17225 7007. La Rev C usa un
NodeMCU Amica, una pantalla táctil DWIN de 4 pulgadas, un sensor SHT4x
por I²C y una caja v10. El propio NodeMCU sirve la interfaz web.

## Rev C

| Tema | Guía |
|---|---|
| Placa, conectores, caja y fabricación | [Hardware Rev C](REV_C.md) |
| Configuración y compilación del NodeMCU | [Firmware y protocolo DWIN](firmware/thermostat_rev_b/DWIN_DGUS_REV_B.md) |
| Controles y API local | [Interfaz web](firmware/thermostat_rev_b/WEB_UI.md) |
| DGUS y generación de la microSD | [Actualizar la pantalla](pantalla_rev_c/GUIA_FINAL_REV_C.md) |
| Relés y perfil Eberle | [Mediciones de banco](MEDIDAS_EBERLE_7007.md) |
| Elegir una fuente de 5 V | [Banco de resistencias](PRUEBAS_FUENTES_5V.md) |

## Carcasa y archivos de fabricación

La carcasa vigente de la Rev C es la **v10**. Puedes revisar el [render 3D interactivo](carcasa/render_v10.html), la [vista isométrica](carcasa/render_v10_iso.png), el [despiece](carcasa/render_v10_despiece.png), la [vista de la cara de pantalla](carcasa/render_v10_cara_pantalla.png) y la [vista trasera sin carcasa](carcasa/render_v10_trasera_sin_caja.png). También se conservan los renders interactivos de versiones anteriores: [v2](carcasa/render_v2.html), [v3](carcasa/render_v3.html), [v4](carcasa/render_v4.html), [v5](carcasa/render_v5.html), [v6](carcasa/render_v6.html), [v7](carcasa/render_v7.html), [v8](carcasa/render_v8.html) y [v9](carcasa/render_v9.html). El generador y el esquema de cotas están en [`carcasa/`](carcasa/). Los STL están organizados en carpetas `carcasa/stl*` por versión; consulta el `LEEME.md` de cada carpeta antes de imprimir. Actualmente los archivos v10 incluyen el diseño y los renders, pero no un paquete STL v10.

Los diseños y archivos de fabricación de PCB están agrupados por revisión en [`pcbway/`](pcbway/):

| Placa | Guía y archivos de fabricación |
|---|---|
| Rev C | [Guía de archivos para subir a PCBWay](pcbway/thermostat_rev_c/PARA_SUBIR_PCBWAY/LEEME.md) · [notas de diseño y pedido](pcbway/thermostat_rev_c/LEEME_PEDIDO.md) · ZIP Gerber, BOM, centroides, plano de montaje y vistas de la placa en la misma carpeta |
| Rev B | [Instrucciones de pedido](pcbway/thermostat_rev_b/LEEME_PEDIDO.md) · ZIP Gerber, BOM, centroides y vistas de la placa en la misma carpeta |
| Rev A universal | [Guía antes de pedir](pcbway/thermostat_universal_rev_a/LEEME_ANTES_DE_PEDIR.md) · Gerbers, BOM e instrucciones de montaje en la misma carpeta |

Para preparar un pedido, usa la guía de la revisión correspondiente. El diseño editable de Fritzing y el paquete Gerber que se envía al fabricante son archivos distintos.

La Rev C tiene tres relés en placa y un conector FPC para la DWIN. Haz las
pruebas en banco con J20 desconectado de la red. Consulta la guía de hardware
para el montaje de la barrera aislante y la revisión de la instalación.

## Revisiones anteriores

La [Rev B](REV_B.md) es la variante con pantalla conectada por cable a J2.
La Rev A universal usa relés externos y conserva la documentación histórica
que sigue.

La Rev A es exclusivamente de control a 5/3,3 V. Maneja tres relés externos
Hongfa HF115F (bobina 5 V, diodo en cada bobina) mediante BC547B: D7 compresor, D8 calefacción y D6 ventilador. Los relés y todas las
protecciones/cables de 240 V permanecen fuera del PCB.

Estado: placa universal Rev A de 100 × 100 mm ruteada y Gerbers exportados;
validador geométrico: 0 infracciones sobre 25 redes y 103 pads. **No pagar aún**:
faltan impresión 1:1 con piezas reales, comprobar la fijación en la caja,
segunda revisión y
comprobación del ZIP en el visor/DFM de PCBWay. El banco a 5 V bloquea la
instalación, no el pedido de la placa desnuda. Seguir
[PASOS_HASTA_PEDIDO.md](PASOS_HASTA_PEDIDO.md) y
[PINOUT_Y_MONTAJE.md](PINOUT_Y_MONTAJE.md).

La placa tiene cuatro taladros **no metalizados Ø3,0 mm**, centros a 5 mm de
cada borde (patrón 90 × 90 mm). Comprobar caja y tornillos reales: Ø3,0 mm
nominal es ajustado para M3.

La Rev A usa una huella específica BC547B **C-B-E en línea a 2,54 mm**; pedir
la versión Diotec en cinta indicada en la BOM, no la variante BK de 1,27 mm.
Hay dos opciones de pedido para el **mismo Gerber**: PCB desnuda con componentes
propios o PCBWay turn-key THT con BOM e instrucciones de ensamblaje en
`pcbway/thermostat_universal_rev_a/`. NodeMCU, OLED, RTC, DHT y mandos
permanecen externos en ambas.
El firmware compila para `esp8266:esp8266:nodemcuv2` con core 3.1.2 y las
librerías DHT 1.4.7, RTClib 2.1.4 y U8g2 2.36.19; no se ha flasheado ni
probado con el NodeMCU real.

### Firmware de la Rev A

Copiar `Secrets.h.example` a `Secrets.h` y completar WiFi si se desea. Sin
credenciales o sin red, el control local sigue funcionando.

Endpoints:

- `/temp?temp=22.5` — rango 15–30 °C;
- `/hot?hot=true&confirm=true` o `/heating?heating=true&confirm=true`;
- `/cold?cold=true&confirm=true` o
  `/compressor?compressor=true&confirm=true`;
- `/fan?fan=true&confirm=true`;
- `/auto?auto=true`.

Para apagar una salida forzada no se requiere `confirm=true`. El interruptor
físico OFF apaga inmediatamente todas las salidas y rechaza órdenes de actuación.

### Archivos de la Rev A

- `thermostat.ino`: firmware.
- `thermostat_universal.fzz`: diseño Fritzing vigente, SELV, ruteado.
- `build_universal_fzz.py`: generación reproducible del `.fzz` vigente.
- `validate_universal_pcb.py`: comprobación geométrica y de continuidad.
- `VERIFICACION_HUELLAS.md`: contraste documental con fichas de fabricante;
  identifica variantes JST con tetón incompatibles con la Rev A.
- `pcbway/thermostat_universal_rev_a/`: Gerbers, taladros, BOM y vista de control.
- `sketch_pcb.fzz` y `repair_thermostat_fzz.py`: diseño y reparación históricos;
  no son los ficheros que se deben enviar a fabricar.
- `PASOS_HASTA_PEDIDO.md`: documento canónico de cableado, cálculos y proceso.
- `PLAN_PLACA_UNIVERSAL_EXTERNA.md`: placa con módulos externos y variantes de montaje.
- `checklist.md`: distingue fabricación de puesta en servicio.
