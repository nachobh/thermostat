// Rev C: DWIN TX2 -> D5/GPIO14. USB Serial shows incoming bytes in hex.
#include <Arduino.h>
#include <SoftwareSerial.h>

constexpr uint8_t DWIN_RX_PIN = 14;
constexpr unsigned long BAUD = 115200;
SoftwareSerial dwin;

void setup() {
  for (const uint8_t pin : {13, 12, 15}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }

  Serial.begin(BAUD);
  dwin.begin(BAUD, SWSERIAL_8N1, DWIN_RX_PIN, -1, false, 128);
  Serial.println("\nDWIN RX: D5/GPIO14 at 115200");
}

void loop() {
  static uint32_t lastReport = 0;
  static unsigned long received = 0;
  static bool lineOpen = false;
  static uint32_t lastByte = 0;

  // Bound the work per loop so a noisy input cannot starve the ESP8266.
  for (uint8_t i = 0; i < 32 && dwin.available(); ++i) {
    const int byteRead = dwin.read();
    if (byteRead < 0) break;
    if (!lineOpen) Serial.print("RX: ");
    if (byteRead < 16) Serial.print('0');
    Serial.print(byteRead, HEX);
    Serial.print(' ');
    lineOpen = true;
    lastByte = millis();
    ++received;
  }

  const uint32_t now = millis();
  if (lineOpen && now - lastByte >= 10) {
    Serial.println();
    lineOpen = false;
  }
  if (now - lastReport >= 2000) {
    lastReport = now;
    if (lineOpen) Serial.println();
    lineOpen = false;
    Serial.printf("D5=%d bytes=%lu\n", digitalRead(DWIN_RX_PIN), received);
  }
}
