// Prueba temporal de la linea DWIN TX2 -> R18 -> D3/GPIO0 en la Rev C.
// Cuenta flancos sin SoftwareSerial ni ninguna otra funcion del termostato.

#include <Arduino.h>

constexpr uint8_t DWIN_RX_GPIO = 0;  // NodeMCU D3
constexpr uint8_t RELAY_COMP_GPIO = 13; // D7
constexpr uint8_t RELAY_FAN_GPIO = 12;  // D6
constexpr uint8_t RELAY_HEAT_GPIO = 15; // D8

volatile uint32_t fallingEdges = 0;

void ICACHE_RAM_ATTR countFallingEdge() {
  ++fallingEdges;
}

void setup() {
  digitalWrite(RELAY_COMP_GPIO, LOW);
  digitalWrite(RELAY_FAN_GPIO, LOW);
  digitalWrite(RELAY_HEAT_GPIO, LOW);
  pinMode(RELAY_COMP_GPIO, OUTPUT);
  pinMode(RELAY_FAN_GPIO, OUTPUT);
  pinMode(RELAY_HEAT_GPIO, OUTPUT);

  Serial.begin(115200);
  pinMode(DWIN_RX_GPIO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(DWIN_RX_GPIO), countFallingEdge, FALLING);
  Serial.println("DWIN TX2 -> D3 edge probe ready");
}

void loop() {
  static uint32_t lastReport = 0;
  if (millis() - lastReport < 2000) return;
  lastReport = millis();

  noInterrupts();
  const uint32_t count = fallingEdges;
  interrupts();
  Serial.print("GPIO0 level=");
  Serial.print(digitalRead(DWIN_RX_GPIO));
  Serial.print(" falling_edges=");
  Serial.println(count);
}
