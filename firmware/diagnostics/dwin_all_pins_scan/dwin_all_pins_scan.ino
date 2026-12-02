// Captura temporal de todos los pines de usuario del NodeMCU ESP8266.
// D0..D8, TX, RX y A0. No toca los pines de flash, alimentacion o reset.
// J20 debe estar sin red electrica y el sensor/RTC desconectados.

#include <Arduino.h>

struct PinCounter {
  const char* name;
  uint8_t gpio;
  volatile uint32_t falling;
  uint32_t baseline;
};

PinCounter pins[] = {
    {"D1", 5, 0, 0}, {"D2", 4, 0, 0}, {"D3", 0, 0, 0},
    {"D4", 2, 0, 0}, {"D5", 14, 0, 0}, {"D6", 12, 0, 0},
    {"D7", 13, 0, 0}, {"D8", 15, 0, 0}, {"TX", 1, 0, 0},
    {"RX", 3, 0, 0},
};

#define PIN_ISR(NAME, INDEX) void ICACHE_RAM_ATTR NAME() { ++pins[INDEX].falling; }
PIN_ISR(isrD1, 0)
PIN_ISR(isrD2, 1)
PIN_ISR(isrD3, 2)
PIN_ISR(isrD4, 3)
PIN_ISR(isrD5, 4)
PIN_ISR(isrD6, 5)
PIN_ISR(isrD7, 6)
PIN_ISR(isrD8, 7)
PIN_ISR(isrTX, 8)
PIN_ISR(isrRX, 9)

void (*const isrs[])() = {isrD1, isrD2, isrD3, isrD4, isrD5,
                         isrD6, isrD7, isrD8, isrTX, isrRX};

constexpr uint32_t BASELINE_MS = 10000;
constexpr uint32_t ACTIVE_MS = 90000;
uint32_t d0Baseline = 0;
uint32_t d0Active = 0;
uint16_t a0BaselineMin = 1023;
uint16_t a0BaselineMax = 0;
uint16_t a0ActiveMin = 1023;
uint16_t a0ActiveMax = 0;

void capture(uint32_t durationMs, bool active) {
  uint32_t d0Changes = 0;
  int lastD0 = digitalRead(16);
  uint16_t minimum = 1023;
  uint16_t maximum = 0;
  uint32_t lastAnalog = 0;
  const uint32_t started = millis();

  while (millis() - started < durationMs) {
    const int d0 = digitalRead(16);
    if (d0 != lastD0) {
      ++d0Changes;
      lastD0 = d0;
    }
    if (micros() - lastAnalog >= 1000) {
      lastAnalog = micros();
      const uint16_t value = analogRead(A0);
      if (value < minimum) minimum = value;
      if (value > maximum) maximum = value;
      yield();
    }
  }

  if (active) {
    d0Active = d0Changes;
    a0ActiveMin = minimum;
    a0ActiveMax = maximum;
  } else {
    d0Baseline = d0Changes;
    a0BaselineMin = minimum;
    a0BaselineMax = maximum;
    noInterrupts();
    for (auto& pin : pins) pin.baseline = pin.falling;
    interrupts();
  }
}

void setup() {
  // INPUT sin pull-up: los pulldowns externos de las bases mantienen apagados
  // los tres reles mientras se inspeccionan tambien D6, D7 y D8.
  for (uint8_t gpio : {uint8_t(12), uint8_t(13), uint8_t(15)}) {
    digitalWrite(gpio, LOW);
    pinMode(gpio, INPUT);
  }
  Serial.begin(115200);
  Serial.println("ALL_PINS_SCAN_READY send g to start; baseline 10s, touch 90s");
}

void loop() {
  if (!Serial.available() || Serial.read() != 'g') {
    delay(10);
    return;
  }

  Serial.println("SCAN_START baseline 10s, then touch 90s; USB serial paused");
  Serial.flush();
  Serial.end();
  delay(100);

  for (auto& pin : pins) {
    pinMode(pin.gpio, INPUT);
  }
  pinMode(16, INPUT);
  for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
    attachInterrupt(digitalPinToInterrupt(pins[i].gpio), isrs[i], FALLING);
  }

  capture(BASELINE_MS, false);
  capture(ACTIVE_MS, true);

  for (const auto& pin : pins) detachInterrupt(digitalPinToInterrupt(pin.gpio));
  Serial.begin(115200);
  delay(100);
  Serial.println("SCAN_RESULT baseline_10s active_90s");
  for (const auto& pin : pins) {
    Serial.printf("%s gpio=%u baseline=%lu active=%lu level=%d\n", pin.name,
                  pin.gpio, (unsigned long)pin.baseline,
                  (unsigned long)(pin.falling - pin.baseline), digitalRead(pin.gpio));
  }
  Serial.printf("D0 gpio=16 baseline=%lu active=%lu level=%d (polled)\n",
                (unsigned long)d0Baseline, (unsigned long)d0Active, digitalRead(16));
  Serial.printf("A0 baseline=%u..%u active=%u..%u (ADC)\n",
                a0BaselineMin, a0BaselineMax, a0ActiveMin, a0ActiveMax);
  Serial.println("SCAN_DONE");
  while (true) delay(1000);
}
