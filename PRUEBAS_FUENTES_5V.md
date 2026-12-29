# Comparar las fuentes de 5 V de la Rev C

[English](POWER_SUPPLY_TESTS_EN.md) · [Español](PRUEBAS_FUENTES_5V.md)

Para la Rev C instalada, el cargador USB Samsung de 5 V y 2 A fue el más
estable en las pruebas del usuario. Se conserva entero como fuente externa.

El termostato ya funciona con un cargador USB. Hay cinco fuentes candidatas de 230 V CA a 5 V CC, anunciadas como 2 A. El objetivo es elegir la más compacta que tenga aislamiento documentado, mantenga la tensión con el consumo real y se pueda montar con la ventilación y las separaciones requeridas. La caja v10 mide 89,6 × 89,6 × 29,15 mm por fuera. Cuenta también el espacio de los conectores, los cables y el aislamiento. Mantén la fuente alejada del SHT40 para evitar que su calor falsee la temperatura ambiente.

## Banco sencillo para 5 V CC

Hay unas 400 resistencias de 180 Ω, además de resistencias de 100 Ω, 270 Ω, 330 Ω, 1,5 kΩ y 10 kΩ, y un multímetro. Usa grupos de nueve resistencias de **180 Ω en paralelo**, con espacio entre cuerpos. Dos grupos suman 18 resistencias. Cuatro grupos suman 36. Empieza por dos grupos y añade los otros dos si la fuente se mantiene estable.

| Ramas de 180 Ω | Resistencia equivalente nominal | Corriente a 5 V | Calor total a 5 V |
|---:|---:|---:|---:|
| 9 | 20 Ω | 0,25 A | 1,25 W |
| 18 | 10 Ω | 0,50 A | 2,50 W |
| 36 | 5 Ω | 1,00 A | 5,00 W |
| 54 | 3,33 Ω | 1,50 A | 7,50 W |
| 72 | 2,5 Ω | 2,00 A | 10,00 W |

Confirma que las de 180 Ω son de al menos **¼ W** antes de montar el banco. Cada una disipa 0,139 W a 5 V y 0,153 W a 5,25 V. Las de ⅛ W quedan excedidas a 5 V. Las de 100 Ω y ¼ W trabajan al límite a 5 V. Las de 270 Ω y 330 Ω disipan 0,093 W y 0,076 W respectivamente a 5 V y requieren más piezas para la misma corriente. Monta las resistencias elevadas, separadas y ventiladas sobre soporte incombustible. Este banco es para **5 V CC**.

## Medición con el multímetro

1. Trabaja únicamente en la salida de 5 V CC, con el termostato separado del banco. Si la fuente tiene bornes o pistas de red expuestos, necesita un montaje de ensayo cerrado y adecuado antes de alimentarla.
2. Con la fuente apagada y el banco físicamente separado de ella, mide la resistencia equivalente entre los dos extremos del banco. Puedes juntar antes las puntas para comprobar cuánto añade el propio multímetro a la medida de baja resistencia.
3. Enciende la fuente sin carga y mide la tensión de salida en **V CC**. Apaga la fuente antes de añadir o quitar grupos. Mide de nuevo en paralelo con el banco, primero a 0,5 A nominales y luego a 1 A nominal.
4. Calcula la corriente real con **I = V medida / R equivalente medida**. Si mides 4,91 V sobre 5,0 Ω, la carga toma 0,98 A. Usa siempre el mismo cable y punto de medida para comparar.
5. Anota tensión en vacío, tensión con carga al empezar y cuando la lectura se estabilice, y dimensiones. Prioriza 0,5 A y 1 A. Prueba 1,5 A o 2 A únicamente si el modelo está documentado para esa carga y el montaje puede disipar el calor. El [comparador HTML](comparar_fuentes.html) acepta estas mismas cargas nominales.
6. Valida la fuente elegida con el termostato en banco, con J20 libre y el USB desconectado al alimentar por J1. Mide la tensión bajo carga con pantalla, WiFi y los tres relés en CALOR. La corriente de 1 A es un punto de comparación, el consumo real sigue pendiente de medir. El PTC de J1 es de 1,1 A nominal y su margen baja con la temperatura.

Compara la regulación con la ficha de cada fuente y comprueba la estabilidad del montaje final. El multímetro permite medir tensión continua y caída bajo carga, pero para medir rizado y transitorios hace falta instrumentación adicional. El aislamiento requiere documentación y verificación del montaje.

## Medidor reutilizable para más adelante

La idea es un medidor en línea de 3–12 V CC, con objetivo de hasta 3 A y OLED I²C. Hay RP2040, Arduino Nano, Uno, NodeMCU y pantallas OLED y de cuatro dígitos. El inventario actual no confirma INA2xx, ACS712, MOSFET ni LM358. Para una versión futura, Nano + OLED permite reutilizar un proyecto existente. Un INA226 con shunt de 0,01 Ω, pistas y bornes dimensionados y calibración es una opción de medida. La carga resistiva se puede montar aparte. Una carga electrónica ajustable de 2 A a 12 V requiere disipar hasta 24 W y dimensionar el transistor para operación lineal y el sistema térmico.

- [Tiny-VA-Meter](https://github.com/KarlTorp/Tiny-VA-Meter) · Nano, INA219 y OLED.
- [Amp Meter](https://github.com/kc4ums/amp_meter) · Nano, INA226, OLED y registro CSV.
- [TinyLoad](https://github.com/wagiminator/ATtiny85-TinyLoad) · Carga electrónica ajustable con monitor de temperatura.
- [INA226 de Texas Instruments](https://www.ti.com/product/INA226) · Hoja de datos y opciones de calibración.
