# Eberle 17225 7007 · Continuidad comunicada en banco

[English](EBERLE_7007_BENCH_EN.md) · [Español](MEDIDAS_EBERLE_7007.md)

Referencia en el borne 5. Sí indica pitido, sin resistencia anotada.
Confirmar que durante la prueba quedaron los cinco cables externos separados.

| Ventilador | Interruptor | Modo | Consigna °C | 5–1 | 5–3 | 5–4 |
|---|---|---|---:|---|---|---|
| AUTO | OFF | HEAT | 30 | Sí | Sí | Sí |
| AUTO | ON | HEAT | 30 | Sí | Sí | Sí |
| AUTO | ON | HEAT | 10 | No | No | No |
| AUTO | ON | FAN | 20 | No | No | No |
| AUTO | ON | COOL | 30 | No | No | No |
| AUTO | ON | COOL | 10 | No | Sí | Sí |

En CONT se comunicó el mismo patrón salvo 5–3, siempre cerrado en las posiciones probadas.

## Antes de conectar J20

- Segunda medida HEAT a 30 °C en OFF. 5–0 dio 0,5 Ω y 5–4 dio 1,7 Ω. En ON fueron prácticamente iguales. No se ha aclarado el funcionamiento del interruptor.
- Confirmar la función del borne 1 en la máquina Carrier y las cargas y secuencia admisible. La válvula inversora es una hipótesis.
- El perfil de banco conserva el apagado de todas las salidas en OFF. Falta medir los contactos reales y verificar la alimentación con tres bobinas.
- [Catálogo Eberle, página 21](https://docs.rs-online.com/ae5d/0900766b81583b25.pdf#page=21)

## Perfil de banco con J20 libre y alimentación USB

Compilar para esp8266:esp8266:nodemcuv2 con
`--build-property 'compiler.cpp.extra_flags=-DDWIN_IDLE_PAGES=1 -DEBERLE_7007=1'`.
Sin EBERLE_7007 se conserva la calefacción independiente.
Comprobar `eberle_7007` en /api/status. Los indicadores reflejan órdenes de GPIO, sin realimentación de los contactos.

| Orden estable | COMP (4) | VENT (3) | CALOR (1) |
|---|---|---|---|
| OFF | abierto | abierto | abierto |
| VENT | abierto | cerrado | abierto |
| FRÍO | cerrado | cerrado | abierto |
| CALOR | cerrado | cerrado | cerrado |

AUTO sigue la demanda térmica con el margen configurado. El cambio entre calor y frío para las salidas y reinicia la espera. El perfil no añade un retardo mecánico específico de válvula. No asumir que las cargas de la máquina admiten esta secuencia sin comprobar el esquema del equipo.
