// Diagnostico temporal de actividad en GPIO libres de la Rev C.
// Las salidas de reles permanecen apagadas; I2C y UART USB no se alteran.

#include <Arduino.h>

constexpr uint8_t D3_GPIO = 0;
constexpr uint8_t D4_GPIO = 2;
constexpr uint8_t D5_GPIO = 14;
constexpr uint8_t D0_GPIO = 16;
constexpr uint8_t RELAY_COMP_GPIO = 13;
constexpr uint8_t RELAY_FAN_GPIO = 12;
constexpr uint8_t RELAY_HEAT_GPIO = 15;

volatile uint32_t d3Falling = 0;
volatile uint32_t d4Falling = 0;
volatile uint32_t d5Falling = 0;
uint32_t d0Transitions = 0;

void ICACHE_RAM_ATTR onD3() { ++d3Falling; }
void ICACHE_RAM_ATTR onD4() { ++d4Falling; }
void ICACHE_RAM_ATTR onD5() { ++d5Falling; }

void setup() {
  digitalWrite(RELAY_COMP_GPIO, LOW);
  digitalWrite(RELAY_FAN_GPIO, LOW);
  digitalWrite(RELAY_HEAT_GPIO, LOW);
  pinMode(RELAY_COMP_GPIO, OUTPUT);
  pinMode(RELAY_FAN_GPIO, OUTPUT);
  pinMode(RELAY_HEAT_GPIO, OUTPUT);

  Serial.begin(115200);
  pinMode(D3_GPIO, INPUT_PULLUP);
  pinMode(D4_GPIO, INPUT_PULLUP);
  pinMode(D5_GPIO, INPUT_PULLUP);
  pinMode(D0_GPIO, INPUT);
  attachInterrupt(digitalPinToInterrupt(D3_GPIO), onD3, FALLING);
  attachInterrupt(digitalPinToInterrupt(D4_GPIO), onD4, FALLING);
  attachInterrupt(digitalPinToInterrupt(D5_GPIO), onD5, FALLING);
  Serial.println("DWIN pin scan: D3/GPIO0 D4/GPIO2 D5/GPIO14 D0/GPIO16");
}

void loop() {
  static uint32_t lastReport = 0;
  static int lastD0 = digitalRead(D0_GPIO);
  const int d0 = digitalRead(D0_GPIO);
  if (d0 != lastD0) {
    ++d0Transitions;
    lastD0 = d0;
  }
  if (millis() - lastReport < 2000) return;
  lastReport = millis();

  noInterrupts();
  const uint32_t d3 = d3Falling;
  const uint32_t d4 = d4Falling;
  const uint32_t d5 = d5Falling;
  interrupts();
  Serial.printf("D3=%lu(level %d) D4=%lu(level %d) D5=%lu(level %d) D0=%lu(level %d)\n",
                (unsigned long)d3, digitalRead(D3_GPIO),
                (unsigned long)d4, digitalRead(D4_GPIO),
                (unsigned long)d5, digitalRead(D5_GPIO),
                (unsigned long)d0Transitions, d0);
}
