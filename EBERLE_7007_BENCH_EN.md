# Eberle 17225 7007 bench measurements

[English](EBERLE_7007_BENCH_EN.md) · [Español](MEDIDAS_EBERLE_7007.md)

These are the reported continuity readings at the original Eberle terminals
with the fan selector in AUTO. “Closed” denotes a meter beep.

| Power switch | Mode | Setpoint °C | 5–1 | 5–3 | 5–4 |
|---|---|---:|---|---|---|
| OFF | HEAT | 30 | Closed | Closed | Closed |
| ON | HEAT | 30 | Closed | Closed | Closed |
| ON | HEAT | 10 | Open | Open | Open |
| ON | FAN | 20 | Open | Open | Open |
| ON | COOL | 30 | Open | Open | Open |
| ON | COOL | 10 | Open | Closed | Closed |

With the fan selector in CONT, terminal pair 5–3 was closed in the tested
positions. In a second HEAT test at 30 °C, 5–0 measured 0.5 Ω and 5–4
measured 1.7 Ω in OFF, with nearly identical readings in ON. The original
switch behaviour remains unexplained. Terminal 1 may drive a reversing
valve. Check the Carrier wiring and permitted switching sequence before
using this as a commissioning reference. [Eberle catalogue, p. 21](https://docs.rs-online.com/ae5d/0900766b81583b25.pdf#page=21)

The [Eberle firmware profile](firmware/thermostat_rev_b/DWIN_DGUS_REV_B_EN.md)
commands these states after the protection delay. The physical contact tests
on the Rev C were reported successful with USB power and J20 free.

| Request | COMP (4) | VENT (3) | CALOR (1) |
|---|---|---|---|
| OFF or protection wait | Open | Open | Open |
| FAN | Open | Closed | Open |
| COOL | Closed | Closed | Open |
| HEAT | Closed | Closed | Closed |

AUTO follows temperature demand. Changing between heat and cool stops the
outputs and restarts the delay. The profile does not add a separate mechanical
valve delay. API status reports GPIO commands rather than contact feedback.
