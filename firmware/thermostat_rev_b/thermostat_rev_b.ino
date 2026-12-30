// Termostato ESP8266 - PCB Rev B / Rev C (84 x 84 mm, reles en placa, pantalla DWIN 4").
// Ver REV_B.md, REV_C.md y DWIN_DGUS_REV_B.md. El mismo firmware sirve para las dos placas:
// los GPIO tienen la misma funcion (en la Rev C, RL2 es el ventilador y RL3 la calefaccion).
//
// Hardware Rev B:
//  - Tres reles Hongfa HF115F/005-1ZS3 en la PCB: +5V -> bobina A1, A2 -> colector
//    BC817-40, emisor -> GND, 1N4148W en antiparalelo con cada bobina. Base: 1k
//    desde el GPIO y 10k a GND (mantiene D8/GPIO15 bajo durante el boot).
//  - 5 V de un cargador externo aislado (>= 2 A) por J1 y F1 (PTC 1,1 A).
//    -DEBERLE_7007=1 activa las tres bobinas para HEAT en la Rev C.
//  - Borne J20: L, COMP (Eberle 4), CALOR (Eberle 1), VENT (Eberle 3); fusible F2 T6,3 A.
//  - Pantalla DWIN T5L 480x480 por UART TTL 3,3 V en J2: TX pantalla -> 1k -> D3/GPIO0,
//    RX pantalla <- 1k <- D4/GPIO2 (pull-ups de 10k: ambos pines deben estar altos al
//    arrancar). Sin potenciometro: la consigna se cambia en la pantalla o por /temp.
//  - Sensor: Sensirion SHT40 por I2C (0x44) en J3 de la Rev C, en una capsula fuera de la caja;
//    comparte el bus D1/D2 con el RTC DS3231 opcional (J5). Con -DUSE_DHT22=1 se usa el DHT22
//    en D5 (J3 de la Rev B).
//  - Encendido/apagado: en la Rev C desde la pantalla (teclas 0x0020-0x0022) o por /power, y se
//    recuerda tras un corte. Con -DUSE_ONOFF_SWITCH=1 manda el interruptor de J4 en D0 (Rev B).
//  - Actualizacion por WiFi (ArduinoOTA, nombre "termostato"): en la Rev C el USB de la NodeMCU
//    queda dentro de la caja. Para habilitar OTA, definir OTA_PASSWORD en Secrets.h.
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <math.h>
#include <RTClib.h>
#include <SoftwareSerial.h>
#include <stdlib.h>
#include <time.h>
#include <TZ.h>
#include <WiFiClient.h>
#include "web_ui.h"

#ifndef USE_DHT22
#define USE_DHT22 0
#endif
#if USE_DHT22
#include <DHT.h>
#ifndef DHTTYPE
#define DHTTYPE DHT22
#endif
#else
#include <Adafruit_SHT4x.h>
#endif
#ifdef __has_include
#if __has_include("Secrets.h")
#include "Secrets.h"
#endif
#endif
#ifndef EVENT_LOG_ENABLED
#define EVENT_LOG_ENABLED 0
#endif
#if EVENT_LOG_ENABLED
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#if !defined(EVENT_LOG_URL) || !defined(EVENT_LOG_TOKEN) || !defined(EVENT_LOG_CA)
#error "Set EVENT_LOG_URL, EVENT_LOG_TOKEN and EVENT_LOG_CA in the local Secrets.h"
#endif
#endif
#ifndef STASSID
#define STASSID ""
#define STAPSK ""
#endif

const int DHTPin = 14;         // D5 (GPIO14) -> J3 DATA (solo Rev B con DHT22)
const int FAN_PIN = 12;        // D6 (GPIO12) -> RL3 -> J20 VENT (Eberle 3)
const int COMPRESSOR_PIN = 13; // D7 (GPIO13) -> RL1 -> J20 COMP (Eberle 4)
const int HEATING_PIN = 15;    // D8 (GPIO15) -> RL2 -> J20 CALOR (Eberle 1)
#ifndef DWIN_RX_GPIO
#define DWIN_RX_GPIO 0
#endif
#if USE_DHT22 && DWIN_RX_GPIO == 14
#error "DWIN RX and DHT22 cannot share D5/GPIO14"
#endif
const int DWIN_RX_PIN = DWIN_RX_GPIO; // D3 de serie, D5 con puente D3-D5 en la Rev C
const int DWIN_TX_PIN = 2;     // D4 (GPIO2) -> RX de la pantalla (J2.4)
const int CONTROL_PIN = 16;    // D0 (GPIO16) <- J4 interruptor a 3V3 (solo Rev B)
#ifndef USE_ONOFF_SWITCH
#define USE_ONOFF_SWITCH 0
#endif
const char* ssid = STASSID;
const char* password = STAPSK;

// Espera de 5 min tras energizar el control o cambiar una salida termica.
// Durante la espera no arrancan las salidas; las que ya estan activas pueden apagarse.
constexpr uint16_t MIN_PROTECTION_MINUTES = 5;
constexpr uint16_t MAX_PROTECTION_MINUTES = 30;
constexpr uint8_t DEFAULT_MARGIN_TENTHS = 5;
constexpr uint8_t MIN_MARGIN_TENTHS = 1;
constexpr uint8_t MAX_MARGIN_TENTHS = 30;
constexpr uint16_t MAX_TIMER_MINUTES = 1440;
constexpr unsigned long MINUTE_MS = 60000UL;
#ifndef EBERLE_7007
#define EBERLE_7007 0
#endif
constexpr unsigned long SENSOR_SAMPLE_MS = 2000UL;
constexpr unsigned long SENSOR_WINDOW_MS = 60000UL;
constexpr unsigned long SENSOR_BASELINE_MS = 3 * SENSOR_SAMPLE_MS;
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000UL;
constexpr unsigned long DISPLAY_REFRESH_MS = 500UL;
constexpr unsigned long SETPOINT_SAVE_DELAY_MS = 10000UL;  // limita escrituras en flash
constexpr unsigned long RTC_NTP_WRITE_MS = 3600000UL;
constexpr unsigned long RTC_NTP_RETRY_MS = 30000UL;
constexpr time_t MIN_VALID_UNIX_TIME = 1704067200;  // 2024-01-01 UTC
constexpr double SENSOR_OUTLIER_C = 2.0;
constexpr double SENSOR_OUTLIER_RH = 10.0;  // puntos porcentuales
constexpr size_t SENSOR_CONFIRM_COUNT = 3;
constexpr double DEFAULT_SETPOINT_C = 21.0;
constexpr double SETPOINT_MIN_C = 15.0;
constexpr double SETPOINT_MAX_C = 30.0;
constexpr double SETPOINT_STEP_C = 0.5;
constexpr size_t SENSOR_SAMPLE_COUNT = 30;

// Pantalla DWIN (DGUS II). Mapa de variables en DWIN_DGUS_REV_B.md.
#ifndef DWIN_BAUD
#define DWIN_BAUD 115200
#endif
#ifndef DWIN_RX_DIAGNOSTIC
#define DWIN_RX_DIAGNOSTIC 0
#endif
#ifndef DWIN_IDLE_PAGES
#define DWIN_IDLE_PAGES 1  // paginas 02-09 disponibles en DGUS Rev C
#endif
constexpr uint16_t VP_ROOM_TEMP = 0x1000;   // int16, decimas de grado
constexpr uint16_t VP_HUMIDITY = 0x1001;    // int16, decimas de %
constexpr uint16_t VP_SETPOINT = 0x1002;    // int16, decimas de grado
constexpr uint16_t VP_STATUS = 0x1003;      // bits, ver STATUS_*
constexpr uint16_t VP_MODE = 0x1004;        // 0 auto, 1 calor, 2 frio, 3 solo vent., 4 OFF
constexpr uint16_t VP_HOUR = 0x1005;
constexpr uint16_t VP_MINUTE = 0x1006;
constexpr uint16_t VP_WAIT_S = 0x1007;      // segundos de antiarranque pendientes
constexpr uint16_t VP_PROTECTION_MIN = 0x1008;
constexpr uint16_t VP_MARGIN_TENTHS = 0x1009;
constexpr uint16_t VP_TIMER_ACTION = 0x100A;
constexpr uint16_t VP_TIMER_MIN = 0x100B;
constexpr uint16_t VP_DAY = 0x100C;
constexpr uint16_t VP_MONTH = 0x100D;
constexpr uint16_t VP_YEAR = 0x100E;
constexpr uint16_t VP_KEY = 0x2000;         // codigo de tecla devuelto por la pantalla
constexpr uint16_t STATUS_COMP = 1 << 0;
constexpr uint16_t STATUS_HEAT = 1 << 1;
constexpr uint16_t STATUS_FAN = 1 << 2;
constexpr uint16_t STATUS_WAIT = 1 << 3;
constexpr uint16_t STATUS_SENSOR_FAULT = 1 << 4;
constexpr uint16_t STATUS_CONTROL_OFF = 1 << 5;
constexpr uint16_t STATUS_WIFI = 1 << 6;
enum DwinKey : uint16_t {
  KEY_SETPOINT_UP = 0x0001,
  KEY_SETPOINT_DOWN = 0x0002,
  KEY_MODE_AUTO = 0x0010,
  KEY_MODE_HEAT = 0x0011,
  KEY_MODE_COOL = 0x0012,
  KEY_MODE_FAN = 0x0013,
  KEY_FAN_AUTO = 0x0014,
  KEY_AUTO_HEAT = 0x0015,
  KEY_AUTO_COOL = 0x0016,
  KEY_POWER_TOGGLE = 0x0020,
  KEY_POWER_ON = 0x0021,
  KEY_POWER_OFF = 0x0022,
  KEY_DISPLAY_WAKE = 0x0030,
  KEY_DISPLAY_SLIDES = 0x0031,
  KEY_DISPLAY_ACTIVITY = 0x0032,
  KEY_DISPLAY_IDLE = 0x0033,
  KEY_FORCE_CONFIRM = 0x0034,
  KEY_FORCE_CANCEL = 0x0035,
};

#if DWIN_IDLE_PAGES
#ifndef DWIN_FORCE_POPUP
#define DWIN_FORCE_POPUP 0
#endif
constexpr uint16_t PAGE_FORCE_CONFIRM = 10;
constexpr unsigned long DISPLAY_SLIDE_MS = 10000UL;
constexpr uint16_t PAGE_HOME = 0;
constexpr uint16_t PAGE_IDLE = 2;
constexpr uint16_t PAGE_SLIDE_FIRST = 3;
constexpr uint16_t PAGE_SLIDE_LAST = 9;
uint16_t idlePage = PAGE_HOME;
unsigned long lastTouchMs = 0;
unsigned long lastPageChangeMs = 0;
bool displayAsleep = false;
#endif
constexpr uint16_t DEFAULT_CLOCK_DELAY_MINUTES = 1;
constexpr uint16_t DEFAULT_SCREEN_OFF_MINUTES = 0;
constexpr uint16_t MAX_DISPLAY_DELAY_MINUTES = 1440;
uint16_t clockDelayMinutes = DEFAULT_CLOCK_DELAY_MINUTES;
uint16_t screenOffDelayMinutes = DEFAULT_SCREEN_OFF_MINUTES;

boolean compressorOn;
boolean heatingOn;
boolean fanOn;

boolean fanForcedOn;
boolean fanForcedOff;
boolean heatingForcedOn;
boolean heatingForcedOff;
boolean compressorForcedOn;
boolean compressorForcedOff;
enum AutoSeason : uint8_t { AUTO_BOTH, AUTO_HEAT_ONLY, AUTO_COOL_ONLY };
AutoSeason autoSeason = AUTO_BOTH;

double temp = 0.00;
double t;
double h;
boolean controlOff = true;
boolean powerOn = true;            // encendido por software (Rev C); se guarda en flash
boolean sensorAvailable = false;
boolean rtcAvailable = false;
boolean rtcClockValid = false;
boolean clockAvailable = false;
boolean rtcSyncedFromNtp = false;
boolean rtcNtpAttempted = false;
boolean mdnsAvailable = false;
unsigned long lastThermalChangeMs = 0;
unsigned long lastSensorReadMs = 0;
unsigned long lastWifiAttemptMs = 0;
unsigned long lastDisplayMs = 0;
unsigned long lastRtcNtpWriteMs = 0;
unsigned long setpointChangedMs = 0;
boolean setpointDirty = false;
uint16_t protectionMinutes = MIN_PROTECTION_MINUTES;
uint8_t marginTenths = DEFAULT_MARGIN_TENTHS;
enum TimerAction : uint8_t { TIMER_INACTIVE, TIMER_OFF, TIMER_ON };
TimerAction timerAction = TIMER_INACTIVE;
struct ScheduledTask {
  uint32_t id;
  unsigned long started;
  unsigned long duration;
  TimerAction action;
};
ScheduledTask tasks[8]{};
uint32_t nextTaskId = 1;
struct WeeklySchedule {
  uint32_t magic;
  uint8_t hours[7][24];
};
constexpr uint32_t WEEKLY_MAGIC = 0x57454531;
WeeklySchedule weekly{WEEKLY_MAGIC, {}};
uint32_t lastScheduledHour = 0;
constexpr uint16_t CALIBRATION_MAGIC = 0xCA41;
struct TemperatureCalibration {
  uint16_t magic;
  int16_t tenths;
};
int16_t temperatureOffsetTenths = 0;

struct SensorSample {
  double temperature;
  double humidity;
  unsigned long timestamp;
};

SensorSample sensorSamples[SENSOR_SAMPLE_COUNT];
size_t sensorSampleHead = 0;
size_t sensorSampleSize = 0;
SensorSample sensorCandidates[SENSOR_CONFIRM_COUNT];
size_t sensorCandidateCount = 0;

DateTime rightNow;
String date;

ESP8266WebServer server(80);
#if USE_DHT22
DHT dht(DHTPin, DHTTYPE);
#else
Adafruit_SHT4x sht4;
boolean sht4Available = false;
#endif
RTC_DS3231 rtc;
uint32_t dwinRxBytes = 0;
uint32_t dwinKeyFrames = 0;
uint16_t lastDwinKey = 0;
SoftwareSerial dwin(DWIN_RX_PIN, DWIN_TX_PIN);

// Consigna persistente (EEPROM emulada en flash).
struct StoredSetpoint {
  uint32_t magic;
  int16_t tenths;
  uint8_t powerOn;
};
constexpr uint32_t SETPOINT_MAGIC = 0x54524332;  // "TRC2"
struct StoredSettings {
  uint32_t magic;
  uint16_t protectionMinutes;
  uint8_t marginTenths;
};
constexpr uint32_t SETTINGS_MAGIC = 0x54525331;  // "TRS1"
constexpr int SETTINGS_OFFSET = sizeof(StoredSetpoint);

constexpr size_t CALIBRATION_OFFSET = SETTINGS_OFFSET + sizeof(StoredSettings) + sizeof(WeeklySchedule);
constexpr size_t AUTO_SEASON_OFFSET = CALIBRATION_OFFSET + sizeof(TemperatureCalibration);
struct StoredDisplaySettings {
  uint32_t magic;
  uint16_t clockDelayMinutes;
  uint16_t screenOffDelayMinutes;
};
constexpr uint32_t DISPLAY_SETTINGS_MAGIC = 0x44535031;  // "DSP1"
constexpr size_t DISPLAY_SETTINGS_OFFSET = AUTO_SEASON_OFFSET + 1;

void setup() {
  // Fijar el latch antes de habilitar las salidas reduce pulsos durante el boot.
  digitalWrite(COMPRESSOR_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);
  digitalWrite(HEATING_PIN, LOW);
  pinMode(COMPRESSOR_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(HEATING_PIN, OUTPUT);
#if USE_ONOFF_SWITCH
  // GPIO16/D0 has no normal pull-up. The switch closes D0 to 3V3 when ON;
  // the PCB's 10k pull-down (R15) makes a disconnected cable default to OFF.
  pinMode(CONTROL_PIN, INPUT_PULLDOWN_16);
#endif

  Serial.begin(115200);
  dwin.begin(DWIN_BAUD);

  loadSetpoint();
  startSensor();
  startRtc();

  WiFi.mode(WIFI_STA);
  // NTP mantiene UTC en el sistema y en el DS3231; TZ sólo afecta a la
  // presentación local (incluido el cambio CET/CEST).
  configTime(TZ_Europe_Madrid, "pool.ntp.org", "time.google.com");
  unsigned long wifiStarted = millis();
  if (strlen(ssid) > 0) {
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED && millis() - wifiStarted < WIFI_CONNECT_TIMEOUT_MS) {
      delay(250);
      Serial.print(".");
    }
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi unavailable; local thermostat remains active");
  }

  mdnsAvailable = WiFi.status() == WL_CONNECTED && MDNS.begin("termostato");
  if (mdnsAvailable) {
    Serial.println("MDNS responder started");
  }

  server.on("/", handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/mode", HTTP_POST, setMode);
  server.on("/api/force-start", HTTP_POST, forceStartHttp);
  server.on("/api/settings", HTTP_POST, setSettings);
  server.on("/api/display/settings", HTTP_POST, setDisplaySettings);
  server.on("/api/display", HTTP_POST, setDisplayControl);
  server.on("/api/calibration", HTTP_POST, setCalibration);
  server.on("/api/timer", HTTP_POST, setTimer);
  server.on("/api/schedule", HTTP_GET, getSchedule);
  server.on("/api/schedule", HTTP_POST, setWeeklySlot);
  server.onNotFound(handleNotFound);
  server.on("/temp", HTTP_GET, getTemp);
  server.on("/hot", HTTP_GET, forceHot);
  server.on("/cold", HTTP_GET, forceCold);
  server.on("/heating", HTTP_GET, forceHot);
  server.on("/compressor", HTTP_GET, forceCold);
  server.on("/fan", HTTP_GET, forceFan);
  server.on("/auto", HTTP_GET, setAuto);
  server.on("/power", HTTP_GET, setPower);

  server.begin();
  Serial.println("HTTP server started");
#ifdef OTA_PASSWORD
  startOta();
#else
  Serial.println("OTA disabled: define OTA_PASSWORD in Secrets.h to enable it");
#endif

  // Conserva la espera de 300 s tras cada arranque antes de energizar las salidas.
  lastThermalChangeMs = millis();
#if DWIN_IDLE_PAGES
  lastTouchMs = millis();
#endif
}

boolean readControlOff(void) {
#if USE_ONOFF_SWITCH
  return !digitalRead(CONTROL_PIN);
#else
  return !powerOn;
#endif
}

void updateControlState(void) {
  const boolean wasOff = controlOff;
  controlOff = readControlOff();
  if (wasOff && !controlOff) lastThermalChangeMs = millis();
}

void recordEvent(const char *event, int value) {
#if EVENT_LOG_ENABLED
  enqueueEvent(event, value);
#endif
}

void loop() {
  updateControlState();
  pollDisplay();
#if DWIN_IDLE_PAGES
  updateIdleDisplay();
#endif
  maintainClock();
  updateDate();
  runSchedule();
  // Seguir midiendo en OFF: la pantalla y la web muestran lecturas actuales.
  sensorAvailable = updateFilteredSensor();

  if (controlOff) {
    clearForcedModes();
    allOutputsOffImmediate();
  } else {
    if (!sensorAvailable) {
      // Sin una medida valida del ultimo minuto, el unico fallback seguro es apagar.
      allOutputsOffImmediate();
    } else {
      updateDemand();
    }
  }

  saveSetpointIfStable();
  if (millis() - lastDisplayMs >= DISPLAY_REFRESH_MS) {
    lastDisplayMs = millis();
    refreshDisplay();
  }

  server.handleClient();
#ifdef OTA_PASSWORD
  ArduinoOTA.handle();
#endif
  if (mdnsAvailable) {
    MDNS.update();
  }
  maintainWifi();
#if EVENT_LOG_ENABLED
  sampleLogState();
  sendQueuedEvent();
#endif
  delay(10);
}

// ---------------------------------------------------------------------------
// Pantalla DWIN: tramas 5A A5 LEN CMD ...  (0x82 escribe VP, 0x83 lectura/subida)
// ---------------------------------------------------------------------------

void dwinWriteWord(uint16_t vp, int16_t value) {
  const uint8_t frame[] = {0x5A, 0xA5, 0x05, 0x82,
                           (uint8_t)(vp >> 8), (uint8_t)(vp & 0xFF),
                           (uint8_t)((uint16_t)value >> 8), (uint8_t)((uint16_t)value & 0xFF)};
  dwin.write(frame, sizeof(frame));
}

#if DWIN_IDLE_PAGES
void showDwinPage(uint16_t page) {
  const uint8_t frame[] = {0x5A, 0xA5, 0x07, 0x82, 0x00, 0x84, 0x5A, 0x01,
                           uint8_t(page >> 8), uint8_t(page)};
  dwin.write(frame, sizeof(frame));
  idlePage = page;
  lastPageChangeMs = millis();
}

void dwinSetTouchBacklightWake(bool enabled) {
  // Mantiene auto-upload, sonido y giro 180° de CFG[0x05]=0x3A;
  // el bit 2 habilita el despertar de retroiluminación por el primer toque.
  const uint8_t frame[] = {0x5A, 0xA5, 0x07, 0x82, 0x00, 0x80,
                           0x5A, 0x00, 0x00, uint8_t(enabled ? 0x3E : 0x3A)};
  dwin.write(frame, sizeof(frame));
}

void dwinSetBacklightStandbyProfile(void) {
  // Luminosidad normal 100, standby 0; máximo intervalo como respaldo.
  const uint8_t frame[] = {0x5A, 0xA5, 0x07, 0x82, 0x00, 0x82,
                           0x64, 0x00, 0xFF, 0xFF};
  dwin.write(frame, sizeof(frame));
}

void turnDisplayOff(void) {
  if (displayAsleep) return;
  dwinSetBacklightStandbyProfile();
  dwinSetTouchBacklightWake(true);
  dwinWriteWord(0x0082, 0);
  displayAsleep = true;
}

void turnDisplayOn(bool showHome) {
  dwinSetTouchBacklightWake(false);
  // 0x0082 usa el byte alto para luminosidad activa y el bajo para standby.
  dwinWriteWord(0x0082, 0x6400);
  displayAsleep = false;
  lastTouchMs = millis();
  if (showHome) showDwinPage(PAGE_HOME);
}

void updateIdleDisplay(void) {
  const unsigned long now = millis();
  if (displayAsleep) return;
  if (idlePage == PAGE_FORCE_CONFIRM && now - lastPageChangeMs >= 15000UL) {
    lastTouchMs = now;
    showDwinPage(PAGE_HOME);
  } else if (screenOffDelayMinutes > 0 &&
             now - lastTouchMs >= (unsigned long)screenOffDelayMinutes * MINUTE_MS) {
    turnDisplayOff();
  } else if (idlePage == PAGE_HOME && clockDelayMinutes > 0 &&
             now - lastTouchMs >= (unsigned long)clockDelayMinutes * MINUTE_MS) {
    showDwinPage(PAGE_IDLE);
  } else if (idlePage >= PAGE_SLIDE_FIRST && idlePage <= PAGE_SLIDE_LAST && now - lastPageChangeMs >= DISPLAY_SLIDE_MS) {
    showDwinPage(idlePage == PAGE_SLIDE_LAST ? PAGE_SLIDE_FIRST : idlePage + 1);
  }
}
#endif

int16_t tenths(double value) {
  return (int16_t)lround(value * 10.0);
}

void refreshDisplay(void) {
  uint16_t status = 0;
  if (compressorOn) status |= STATUS_COMP;
  if (heatingOn) status |= STATUS_HEAT;
  if (fanOn) status |= STATUS_FAN;
  if (!thermalChangeAllowed()) status |= STATUS_WAIT;
  if (!sensorAvailable) status |= STATUS_SENSOR_FAULT;
  if (controlOff) status |= STATUS_CONTROL_OFF;
  if (WiFi.status() == WL_CONNECTED) status |= STATUS_WIFI;

  uint16_t mode = 0;
  if (controlOff) mode = 4;
  else if (heatingForcedOn) mode = 1;
  else if (compressorForcedOn) mode = 2;
  else if (fanForcedOn && heatingForcedOff && compressorForcedOff) mode = 3;

  dwinWriteWord(VP_ROOM_TEMP, sensorAvailable ? tenths(t) : (int16_t)-9999);
  dwinWriteWord(VP_HUMIDITY, sensorAvailable ? tenths(h) : (int16_t)-9999);
  dwinWriteWord(VP_SETPOINT, tenths(temp));
  dwinWriteWord(VP_STATUS, (int16_t)status);
  dwinWriteWord(VP_MODE, (int16_t)mode);
  dwinWriteWord(0x100F, controlOff || mode != 0 ? AUTO_BOTH : autoSeason);
  dwinWriteWord(VP_WAIT_S, (int16_t)protectionRemainingSeconds());
  dwinWriteWord(VP_PROTECTION_MIN, protectionMinutes);
  dwinWriteWord(VP_MARGIN_TENTHS, marginTenths);
  const unsigned long nextTimer = timerRemainingMs();
  dwinWriteWord(VP_TIMER_ACTION, timerAction);
  dwinWriteWord(VP_TIMER_MIN, (nextTimer + MINUTE_MS - 1) / MINUTE_MS);
  if (clockAvailable) {
    dwinWriteWord(VP_HOUR, rightNow.hour());
    dwinWriteWord(VP_MINUTE, rightNow.minute());
  }
  dwinWriteWord(VP_DAY, clockAvailable ? rightNow.day() : 0);
  dwinWriteWord(VP_MONTH, clockAvailable ? rightNow.month() : 0);
  dwinWriteWord(VP_YEAR, clockAvailable ? rightNow.year() : 0);
}

// Recoge una trama completa y procesa las teclas (VP_KEY, subida automatica 0x83).
void pollDisplay(void) {
  static uint8_t frame[32];
  static uint8_t length = 0;
  static uint8_t expected = 0;
#if DWIN_RX_DIAGNOSTIC

  static uint32_t rxFrames = 0;
  static uint32_t badLengths = 0;
  static unsigned long lastReportMs = 0;
#endif
  static unsigned long lastRxMs = 0;
  while (dwin.available()) {
    const unsigned long now = millis();
    if (now - lastRxMs > 100) length = 0;
    lastRxMs = now;
    uint8_t byteRead = (uint8_t)dwin.read();
    ++dwinRxBytes;
    if (length == 0 && byteRead != 0x5A) continue;
    if (length == 1 && byteRead != 0xA5) {
      length = byteRead == 0x5A ? 1 : 0;
      continue;
    }
    frame[length++] = byteRead;
    if (length == 3) {
      expected = byteRead;
      if (expected < 3 || expected > sizeof(frame) - 3) {
#if DWIN_RX_DIAGNOSTIC
        ++badLengths;
#endif
        length = 0;
        continue;
      }
    }
    if (length >= 3 && length == expected + 3) {
#if DWIN_RX_DIAGNOSTIC
      ++rxFrames;
#endif
      // frame: 5A A5 LEN 83 VPH VPL N D0H D0L ...
      if (frame[3] == 0x83 && expected >= 6) {
        uint16_t vp = ((uint16_t)frame[4] << 8) | frame[5];
        uint16_t value = ((uint16_t)frame[7] << 8) | frame[8];
#if DWIN_RX_DIAGNOSTIC
        Serial.print("DWIN RX VP=0x");
        Serial.print(vp, HEX);
        Serial.print(" valor=0x");
        Serial.println(value, HEX);
#endif
        if (vp == VP_KEY && expected == 6 && frame[6] == 1) {
          ++dwinKeyFrames;
          lastDwinKey = value;
          recordEvent("screen_key", value);
          handleDwinKey(value);
        }
      }
      length = 0;
    }
  }
#if DWIN_RX_DIAGNOSTIC
  if (millis() - lastReportMs >= 5000) {
    lastReportMs = millis();
    Serial.print("DWIN RX bytes=");
    Serial.print(dwinRxBytes);
    Serial.print(" tramas=");
    Serial.print(rxFrames);
    Serial.print(" longitudes_invalidas=");
    Serial.println(badLengths);
  }
#endif
}

void setPowerOn(boolean on) {
  recordEvent("power", on);
  powerOn = on;
  updateControlState();
  if (!on) {
    clearForcedModes();
    allOutputsOffImmediate();
  }
  setpointDirty = true;            // se guarda junto con la consigna
  setpointChangedMs = millis();
}

void handleDwinKey(uint16_t key) {
#if DWIN_IDLE_PAGES
  lastTouchMs = millis();
  if (displayAsleep) {
    // El primer toque tras apagar la luz lo consume DGUS para despertarla.
    // El siguiente evento táctil vuelve a la página principal sin accionar una carga.
    turnDisplayOn(true);
    return;
  }
#if DWIN_FORCE_POPUP
  if (idlePage == PAGE_FORCE_CONFIRM) {
    if (key == KEY_FORCE_CONFIRM) {
      if (millis() - lastPageChangeMs < 15000UL) tryEarlyStart();
      showDwinPage(PAGE_HOME);
    } else if (key == KEY_FORCE_CANCEL || key == KEY_DISPLAY_WAKE) {
      showDwinPage(PAGE_HOME);
    }
    return;
  }
  static uint16_t previous = 0;
  static unsigned long previousMs = 0;
  const bool duplicate = key == previous && millis() - previousMs < 500;
  previous = key;
  previousMs = millis();
  if (duplicate) return;
  const bool sameMode = (key == KEY_MODE_HEAT && heatingForcedOn) ||
      (key == KEY_MODE_COOL && compressorForcedOn) ||
      (key == KEY_MODE_AUTO && !heatingForcedOn && !compressorForcedOn &&
       !heatingForcedOff && !compressorForcedOff && autoSeason == AUTO_BOTH) ||
      (key == KEY_AUTO_HEAT && autoSeason == AUTO_HEAT_ONLY && !heatingForcedOn && !compressorForcedOn) ||
      (key == KEY_AUTO_COOL && autoSeason == AUTO_COOL_ONLY && !heatingForcedOn && !compressorForcedOn);
  if (sameMode && earlyStartAvailable()) {
    showDwinPage(PAGE_FORCE_CONFIRM);
    return;
  }
#endif
  if (idlePage != PAGE_HOME) {
    // Tras reiniciarse la DWIN puede estar en 00 mientras seguimos en reposo.
    // La primera tecla solo sincroniza las paginas, nunca activa una salida.
    showDwinPage(PAGE_HOME);
    return;
  }
  if (key == KEY_DISPLAY_WAKE) {
    showDwinPage(PAGE_HOME);
    return;
  }
  if (key == KEY_DISPLAY_SLIDES) {
    showDwinPage(PAGE_SLIDE_FIRST);
    return;
  }
  if (key == KEY_DISPLAY_IDLE) {
    showDwinPage(PAGE_IDLE);
    return;
  }
#endif
  if (key >= KEY_DISPLAY_WAKE && key <= KEY_DISPLAY_IDLE) return;
  handleKey(key);
}

void handleKey(uint16_t key) {
#if !USE_ONOFF_SWITCH
  if (key == KEY_POWER_TOGGLE || key == KEY_POWER_ON || key == KEY_POWER_OFF) {
    setPowerOn(key == KEY_POWER_ON || (key == KEY_POWER_TOGGLE && !powerOn));
    lastDisplayMs = 0;
    return;
  }
#endif
  // Apagado (interruptor de J4 en la Rev B o tecla OFF en la Rev C): la pantalla solo muestra.
  if (controlOff) return;
  switch (key) {
    case KEY_SETPOINT_UP:
      changeSetpoint(temp + SETPOINT_STEP_C);
      break;
    case KEY_SETPOINT_DOWN:
      changeSetpoint(temp - SETPOINT_STEP_C);
      break;
    case KEY_MODE_AUTO:
      if (saveAutoSeason(AUTO_BOTH)) clearForcedModes();
      break;
    case KEY_AUTO_HEAT:
    case KEY_AUTO_COOL:
      if (saveAutoSeason(key == KEY_AUTO_HEAT ? AUTO_HEAT_ONLY : AUTO_COOL_ONLY)) clearForcedModes();
      break;
    case KEY_MODE_HEAT:
      if (!sensorAvailable) break;
      compressorForcedOn = false;
      compressorForcedOff = true;
      heatingForcedOn = true;
      heatingForcedOff = false;
      break;
    case KEY_MODE_COOL:
      if (!sensorAvailable) break;
      heatingForcedOn = false;
      heatingForcedOff = true;
      compressorForcedOn = true;
      compressorForcedOff = false;
      break;
    case KEY_MODE_FAN:
      // Solo ventilacion: termico apagado y ventilador forzado.
      heatingForcedOn = false;
      compressorForcedOn = false;
      heatingForcedOff = true;
      compressorForcedOff = true;
      fanForcedOn = true;
      fanForcedOff = false;
      break;
    case KEY_FAN_AUTO:
      fanForcedOn = false;
      fanForcedOff = false;
      break;
    default:
      Serial.print("DWIN: tecla desconocida 0x");
      Serial.println(key, HEX);
      return;
  }
  lastDisplayMs = 0;  // refresco inmediato
}

void changeSetpoint(double requested) {
  temp = constrain(round(requested * 2.0) / 2.0, SETPOINT_MIN_C, SETPOINT_MAX_C);
  setpointDirty = true;
  setpointChangedMs = millis();
}

void loadSetpoint(void) {
  EEPROM.begin(DISPLAY_SETTINGS_OFFSET + sizeof(StoredDisplaySettings));
  const uint8_t storedSeason = EEPROM.read(AUTO_SEASON_OFFSET);
  if (storedSeason <= AUTO_COOL_ONLY) autoSeason = static_cast<AutoSeason>(storedSeason);
  TemperatureCalibration calibration;
  EEPROM.get(CALIBRATION_OFFSET, calibration);
  if (calibration.magic == CALIBRATION_MAGIC && calibration.tenths >= -50 && calibration.tenths <= 50)
    temperatureOffsetTenths = calibration.tenths;
  WeeklySchedule storedWeek;
  EEPROM.get(SETTINGS_OFFSET + sizeof(StoredSettings), storedWeek);
  if (storedWeek.magic == WEEKLY_MAGIC) {
    for (auto &day : storedWeek.hours)
      for (auto &hour : day)
        if (hour > TIMER_ON) hour = TIMER_INACTIVE;
    weekly = storedWeek;
  }
  StoredSetpoint stored;
  EEPROM.get(0, stored);
  double value = stored.tenths / 10.0;
  if (stored.magic == SETPOINT_MAGIC && value >= SETPOINT_MIN_C && value <= SETPOINT_MAX_C) {
    temp = value;
    powerOn = stored.powerOn != 0;
  } else {
    temp = DEFAULT_SETPOINT_C;
    powerOn = true;
  }
  StoredSettings settings;
  EEPROM.get(SETTINGS_OFFSET, settings);
  if (settings.magic == SETTINGS_MAGIC &&
      settings.protectionMinutes >= MIN_PROTECTION_MINUTES && settings.protectionMinutes <= MAX_PROTECTION_MINUTES &&
      settings.marginTenths >= MIN_MARGIN_TENTHS && settings.marginTenths <= MAX_MARGIN_TENTHS) {
    protectionMinutes = settings.protectionMinutes;
    marginTenths = settings.marginTenths;
  }
  StoredDisplaySettings displaySettings;
  EEPROM.get(DISPLAY_SETTINGS_OFFSET, displaySettings);
  if (displaySettings.magic == DISPLAY_SETTINGS_MAGIC &&
      displaySettings.clockDelayMinutes <= MAX_DISPLAY_DELAY_MINUTES &&
      displaySettings.screenOffDelayMinutes <= MAX_DISPLAY_DELAY_MINUTES &&
      !(displaySettings.clockDelayMinutes > 0 && displaySettings.screenOffDelayMinutes > 0 &&
        displaySettings.screenOffDelayMinutes <= displaySettings.clockDelayMinutes)) {
    clockDelayMinutes = displaySettings.clockDelayMinutes;
    screenOffDelayMinutes = displaySettings.screenOffDelayMinutes;
  }
}

void saveSetpointIfStable(void) {
  if (!setpointDirty || millis() - setpointChangedMs < SETPOINT_SAVE_DELAY_MS) return;
  StoredSetpoint stored = {SETPOINT_MAGIC, tenths(temp), (uint8_t)(powerOn ? 1 : 0)};
  EEPROM.put(0, stored);
  EEPROM.commit();
  setpointDirty = false;
}

// ---------------------------------------------------------------------------
// HTTP
// ---------------------------------------------------------------------------

void getTemp()
{
  if (!server.hasArg("temp")) {
    server.send(400, "text/plain", "Falta el parametro temp");
    return;
  }
  String requested = server.arg("temp");
  char *end = nullptr;
  double requestedTemperature = strtod(requested.c_str(), &end);
  if (end == requested.c_str() || *end != '\0' || !isfinite(requestedTemperature)) {
    server.send(400, "text/plain", "Temperatura no valida");
    return;
  }
  changeSetpoint(requestedTemperature);
  server.send(200, "text/plain", String("Temperatura cambiada a " + String(temp)));
}

void forceHot()
{
  if (!remoteControlAllowed()) return;
  boolean requestedOn = requestedTrue("hot", "heating");
  if (requestedOn && !activationConfirmed()) return;
  if (requestedOn && !activationSensorAvailable()) return;
  heatingForcedOn = requestedOn;
  heatingForcedOff = !heatingForcedOn;
  if (heatingForcedOn) {
    compressorForcedOn = false;
    compressorForcedOff = false;
  }
  server.send(200, "text/plain", String("Calefaccion solicitada: " + String(heatingForcedOn)));
}

void forceCold()
{
  if (!remoteControlAllowed()) return;
  boolean requestedOn = requestedTrue("cold", "compressor");
  if (requestedOn && !activationConfirmed()) return;
  if (requestedOn && !activationSensorAvailable()) return;
  compressorForcedOn = requestedOn;
  compressorForcedOff = !compressorForcedOn;
  if (compressorForcedOn) {
    heatingForcedOn = false;
    heatingForcedOff = false;
  }
  server.send(200, "text/plain", String("Compresor solicitado: " + String(compressorForcedOn)));
}

void forceFan()
{
  if (!remoteControlAllowed()) return;
  if (server.arg("fan") == "auto") {
    fanForcedOn = false;
    fanForcedOff = false;
    server.send(200, "text/plain", "Ventilador en automatico");
    return;
  }
  if (!server.hasArg("fan") || (server.arg("fan") != "true" && server.arg("fan") != "false")) {
    server.send(400, "text/plain", "Usa fan=true, fan=false o fan=auto");
    return;
  }
  boolean requestedOn = server.arg(String("fan")).equals("true");
  if (requestedOn && !activationConfirmed()) return;
  if (requestedOn && !activationSensorAvailable()) return;
  fanForcedOn = requestedOn;
  fanForcedOff = !fanForcedOn;
  server.send(200, "text/plain", String("Ventilador establecido a " + String(fanForcedOn)));
}

void setAuto()
{
  boolean autoMode = server.arg(String("auto")).equals("true");
  if (autoMode) {
    if (!saveAutoSeason(AUTO_BOTH)) {
      server.send(500, "text/plain", "No se pudo guardar AUTO");
      return;
    }
    clearForcedModes();
    server.send(200, "text/plain", String("Establecido modo auto"));
  } else {
    server.send(400, "text/plain", String("Usa auto=true"));
  }
}

void setPower()
{
#if USE_ONOFF_SWITCH
  server.send(409, "text/plain", "Esta placa usa el interruptor de J4");
#else
  if (!server.hasArg("on")) {
    server.send(400, "text/plain", "Usa on=true u on=false");
    return;
  }
  setPowerOn(server.arg("on").equals("true"));
  server.send(200, "text/plain", String("Termostato ") + (powerOn ? "encendido" : "apagado"));
#endif
}

bool readIntegerArg(const char* name, uint16_t minimum, uint16_t maximum, uint16_t &result) {
  const String value = server.arg(name);
  if (value.isEmpty() || value.length() > 4) return false;
  uint16_t parsed = 0;
  for (unsigned int i = 0; i < value.length(); ++i) {
    const char digit = value[i];
    if (digit < '0' || digit > '9') return false;
    parsed = parsed * 10 + (digit - '0');
  }
  if (parsed < minimum || parsed > maximum) return false;
  result = parsed;
  return true;
}

void setSettings(void) {
  uint16_t minutes, margin;
  if (!readIntegerArg("protection_minutes", MIN_PROTECTION_MINUTES, MAX_PROTECTION_MINUTES, minutes) ||
      !readIntegerArg("margin_tenths", MIN_MARGIN_TENTHS, MAX_MARGIN_TENTHS, margin)) {
    server.send(400, "text/plain", "Espera: 5–30 min. Margen: 0,1–3,0 °C.");
    return;
  }
  if (minutes != protectionMinutes || margin != marginTenths) {
    const StoredSettings settings = {SETTINGS_MAGIC, minutes, static_cast<uint8_t>(margin)};
    EEPROM.put(SETTINGS_OFFSET, settings);
    if (!EEPROM.commit()) {
      const StoredSettings previous = {SETTINGS_MAGIC, protectionMinutes, marginTenths};
      EEPROM.put(SETTINGS_OFFSET, previous);
      server.send(500, "text/plain", "No se pudieron guardar los ajustes");
      return;
    }
    protectionMinutes = minutes;
    marginTenths = margin;
  }
  server.send(200, "text/plain", "Ajustes guardados");
}

void setDisplaySettings(void) {
  uint16_t clockMinutes, offMinutes;
  if (!readIntegerArg("clock_delay_minutes", 0, MAX_DISPLAY_DELAY_MINUTES, clockMinutes) ||
      !readIntegerArg("screen_off_minutes", 0, MAX_DISPLAY_DELAY_MINUTES, offMinutes)) {
    server.send(400, "text/plain", "Los retrasos deben estar entre 0 y 1440 minutos");
    return;
  }
  if (clockMinutes > 0 && offMinutes > 0 && offMinutes <= clockMinutes) {
    server.send(400, "text/plain", "El apagado debe ser posterior al reloj");
    return;
  }
  const StoredDisplaySettings next = {DISPLAY_SETTINGS_MAGIC, clockMinutes, offMinutes};
  const StoredDisplaySettings previous = {DISPLAY_SETTINGS_MAGIC, clockDelayMinutes, screenOffDelayMinutes};
  EEPROM.put(DISPLAY_SETTINGS_OFFSET, next);
  if (!EEPROM.commit()) {
    EEPROM.put(DISPLAY_SETTINGS_OFFSET, previous);
    server.send(500, "text/plain", "No se pudieron guardar los tiempos de pantalla");
    return;
  }
  clockDelayMinutes = clockMinutes;
  screenOffDelayMinutes = offMinutes;
  server.send(200, "text/plain", "Tiempos de pantalla guardados");
}

void setDisplayControl(void) {
#if DWIN_IDLE_PAGES
  const String action = server.arg("action");
  if (action == "clock") {
    turnDisplayOn(false);
    showDwinPage(PAGE_IDLE);
  } else if (action == "home") {
    turnDisplayOn(true);
  } else if (action == "off") {
    turnDisplayOff();
  } else if (action == "on") {
    turnDisplayOn(true);
  } else {
    server.send(400, "text/plain", "Acción de pantalla no válida");
    return;
  }
  server.send(200, "text/plain", "Orden de pantalla enviada");
#else
  server.send(503, "text/plain", "Control de páginas DWIN desactivado en la compilación");
#endif
}

void setCalibration() {
  const String value = server.arg("offset_tenths");
  char *end = nullptr;
  const long parsed = strtol(value.c_str(), &end, 10);
  if (value.isEmpty() || value.length() > 3 || *end != '\0' || parsed < -50 || parsed > 50) {
    server.send(400, "text/plain", "Correccion permitida entre -5 y +5 grados");
    return;
  }
  if (parsed != temperatureOffsetTenths) {
    const TemperatureCalibration next{CALIBRATION_MAGIC, static_cast<int16_t>(parsed)};
    EEPROM.put(CALIBRATION_OFFSET, next);
    if (!EEPROM.commit()) {
      const TemperatureCalibration previous{CALIBRATION_MAGIC, temperatureOffsetTenths};
      EEPROM.put(CALIBRATION_OFFSET, previous);
      server.send(500, "text/plain", "No se pudo guardar la correccion");
      return;
    }
    temperatureOffsetTenths = parsed;
  }
  server.send(200, "text/plain", "Correccion guardada");
}

const char *actionName(TimerAction action) {
  return action == TIMER_ON ? "on" : action == TIMER_OFF ? "off" : "none";
}

unsigned long taskRemaining(const ScheduledTask &task) {
  const unsigned long elapsed = millis() - task.started;
  return elapsed >= task.duration ? 0 : task.duration - elapsed;
}

unsigned long timerRemainingMs() {
  unsigned long minimum = MAX_TIMER_MINUTES * MINUTE_MS;
  timerAction = TIMER_INACTIVE;
  for (const auto &task : tasks) {
    if (!task.id) continue;
    const unsigned long remaining = taskRemaining(task);
    if (timerAction == TIMER_INACTIVE || remaining < minimum) {
      timerAction = task.action;
      minimum = remaining;
    }
  }
  return timerAction == TIMER_INACTIVE ? 0 : minimum;
}

void runSchedule() {
#if !USE_ONOFF_SWITCH
  if (clockAvailable) {
    const uint32_t hour = rightNow.unixtime() / 3600;
    if (lastScheduledHour && hour > lastScheduledHour && rightNow.minute() == 0) {
      const auto action = weekly.hours[rightNow.dayOfTheWeek()][rightNow.hour()];
      if (action) {
        recordEvent("weekly_run", action);
        setPowerOn(action == TIMER_ON);
      }
    }
    if (hour > lastScheduledHour) lastScheduledHour = hour;
  }
  // Oldest due event first. At equal due times, insertion order wins.
  while (true) {
    ScheduledTask *due = nullptr;
    unsigned long latest = 0;
    for (auto &task : tasks) {
      if (!task.id) continue;
      const unsigned long elapsed = millis() - task.started;
      if (elapsed < task.duration) continue;
      const unsigned long overdue = elapsed - task.duration;
      if (!due || overdue > latest || (overdue == latest && task.id < due->id)) {
        due = &task;
        latest = overdue;
      }
    }
    if (!due) break;
    due->id = 0;
    recordEvent("timer_run", due->action);
    setPowerOn(due->action == TIMER_ON);
  }
#endif
}

void setTimer() {
  if (USE_ONOFF_SWITCH) {
    server.send(409, "text/plain", "El interruptor de J4 controla el encendido");
    return;
  }
  const String action = server.arg("action");
  if (action == "cancel") {
    const String id = server.arg("id");
    for (auto &task : tasks)
      if (!id.length() || (task.id && String(task.id) == id)) task.id = 0;
    server.send(200, "text/plain", "Tarea cancelada");
    return;
  }
  uint16_t minutes;
  if ((action != "off" && action != "on") || !readIntegerArg("minutes", 1, MAX_TIMER_MINUTES, minutes)) {
    server.send(400, "text/plain", "Elige encender o apagar en 1-1440 minutos");
    return;
  }
  for (auto &task : tasks) {
    if (task.id) continue;
    task = {nextTaskId++, millis(), minutes * MINUTE_MS, action == "on" ? TIMER_ON : TIMER_OFF};
    server.send(200, "text/plain", "Tarea programada");
    return;
  }
  server.send(409, "text/plain", "Ya hay ocho tareas programadas");
}

void getSchedule() {
  String json = F("{\"clock_valid\":");
  json += clockAvailable ? "true" : "false";
  json += F(",\"timers\":[");
  bool first = true;
  for (const auto &task : tasks) {
    if (!task.id) continue;
    if (!first) json += ',';
    first = false;
    json += F("{\"id\":");
    json += String(task.id);
    json += F(",\"action\":\"");
    json += actionName(task.action);
    json += F("\",\"seconds\":");
    json += String((taskRemaining(task) + 999UL) / 1000UL);
    json += '}';
  }
  json += F("],\"weekly\":[");
  for (uint8_t day = 0; day < 7; ++day) {
    if (day) json += ',';
    json += '[';
    for (uint8_t hour = 0; hour < 24; ++hour) {
      if (hour) json += ',';
      json += char('0' + weekly.hours[day][hour]);
    }
    json += ']';
  }
  json += F("]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setWeeklySlot() {
  uint16_t day, hour, action;
  if (USE_ONOFF_SWITCH) {
    server.send(409, "text/plain", "El interruptor de J4 controla el encendido");
    return;
  }
  if (!readIntegerArg("day", 0, 6, day) || !readIntegerArg("hour", 0, 23, hour) ||
      !readIntegerArg("action", 0, TIMER_ON, action)) {
    server.send(400, "text/plain", "Horario invalido");
    return;
  }
  const uint8_t previous = weekly.hours[day][hour];
  if (previous != action) {
    weekly.hours[day][hour] = action;
    const size_t address = SETTINGS_OFFSET + sizeof(StoredSettings);
    EEPROM.put(address, weekly);
    if (!EEPROM.commit()) {
      weekly.hours[day][hour] = previous;
      EEPROM.put(address, weekly);
      server.send(500, "text/plain", "No se pudo guardar el horario");
      return;
    }
  }
  server.send(200, "text/plain", "Horario guardado");
}

void setMode()
{
  String mode = server.arg("mode");
  if (mode == "auto" || mode == "auto_heat" || mode == "auto_cool") {
    const AutoSeason requested = mode == "auto_heat" ? AUTO_HEAT_ONLY :
        mode == "auto_cool" ? AUTO_COOL_ONLY : AUTO_BOTH;
    if (!saveAutoSeason(requested)) {
      server.send(500, "text/plain", "No se pudo guardar AUTO");
      return;
    }
    clearForcedModes();
    server.send(200, "text/plain", "Modo automatico");
    return;
  }
  if (mode != "heat" && mode != "cool" && mode != "fan") {
    server.send(400, "text/plain", "Usa mode=auto, auto_heat, auto_cool, heat, cool o fan");
    return;
  }
  if (!remoteControlAllowed() || !activationConfirmed() || !activationSensorAvailable()) return;
  handleKey(mode == "heat" ? KEY_MODE_HEAT : mode == "cool" ? KEY_MODE_COOL : KEY_MODE_FAN);
  server.send(200, "text/plain", "Modo solicitado");
}

bool saveAutoSeason(AutoSeason requested) {
  if (autoSeason == requested) return true;
  EEPROM.write(AUTO_SEASON_OFFSET, requested);
  if (!EEPROM.commit()) {
    EEPROM.write(AUTO_SEASON_OFFSET, autoSeason);
    return false;
  }
  autoSeason = requested;
  return true;
}

void clearForcedModes(void) {
  fanForcedOn = false;
  fanForcedOff = false;
  heatingForcedOn = false;
  heatingForcedOff = false;
  compressorForcedOn = false;
  compressorForcedOff = false;
}

void startSensor(void) {
#if USE_DHT22
  dht.begin();
#else
  // Wire usa SDA = D2 (GPIO4) y SCL = D1 (GPIO5), el mismo bus que el RTC.
  sht4Available = sht4.begin();
  if (sht4Available) {
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sht4.setHeater(SHT4X_NO_HEATER);
  } else {
    Serial.println(F("SHT40 not found on I2C (0x44)"));
  }
#endif
}

// Devuelve false si la lectura no es valida; deja NAN en ambos valores.
boolean readSensor(double &temperature, double &humidity) {
  temperature = NAN;
  humidity = NAN;
#if USE_DHT22
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
#else
  if (!sht4Available) {
    sht4Available = sht4.begin();   // reintento si el cable se conecto despues del arranque
    if (!sht4Available) return false;
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
  }
  sensors_event_t humidityEvent, temperatureEvent;
  if (!sht4.getEvent(&humidityEvent, &temperatureEvent)) {
    sht4Available = false;
    return false;
  }
  temperature = temperatureEvent.temperature;
  humidity = humidityEvent.relative_humidity;
#endif
  return isfinite(temperature) && temperature >= -40.0 && temperature <= 125.0 &&
         isfinite(humidity) && humidity >= 0.0 && humidity <= 100.0;
}

void startOta(void) {
  ArduinoOTA.setHostname("termostato");
#ifdef OTA_PASSWORD
  ArduinoOTA.setPassword(OTA_PASSWORD);
#endif
  // Durante una actualizacion, todas las cargas fuera.
  ArduinoOTA.onStart([]() {
    allOutputsOffImmediate();
    lastThermalChangeMs = millis();
  });
  ArduinoOTA.onError([](ota_error_t) { lastThermalChangeMs = millis(); });
  ArduinoOTA.begin();
}

boolean validRtcDate(const DateTime &value) {
  // Comprobar rangos antes de isValid(): un mes corrupto podría hacer que la
  // librería indexase fuera de la tabla de días por mes.
  return value.year() >= 2024 && value.year() <= 2099 &&
         value.month() >= 1 && value.month() <= 12 &&
         value.day() >= 1 && value.day() <= 31 &&
         value.hour() < 24 && value.minute() < 60 &&
         value.second() < 60 && value.isValid();
}

void startRtc(void) {
  if (!rtc.begin()) {
    Serial.println(F("RTC unavailable; using millis() for control timing"));
    rtcAvailable = false;
    return;
  }

  rtcAvailable = true;
  DateTime candidate = rtc.now();
  rtcClockValid = !rtc.lostPower() && validRtcDate(candidate);
  if (!rtcClockValid) {
    Serial.println(F("RTC time invalid; waiting for NTP instead of showing a false date"));
  }
}

void maintainClock(void) {
  if (!rtcAvailable || WiFi.status() != WL_CONNECTED) return;
  time_t utc = time(nullptr);
  if (utc < MIN_VALID_UNIX_TIME) return;
  if (rtcNtpAttempted && millis() - lastRtcNtpWriteMs <
      (rtcSyncedFromNtp ? RTC_NTP_WRITE_MS : RTC_NTP_RETRY_MS)) return;
  rtcNtpAttempted = true;
  lastRtcNtpWriteMs = millis();
  rtc.adjust(DateTime(static_cast<uint32_t>(utc)));
  DateTime written = rtc.now();
  boolean writtenValid = validRtcDate(written);
  int64_t drift = writtenValid ? static_cast<int64_t>(written.unixtime()) - static_cast<int64_t>(utc) : 9999;
  rtcClockValid = writtenValid && drift >= -2 && drift <= 2;
  rtcSyncedFromNtp = rtcClockValid;
  Serial.println(rtcClockValid ? F("RTC synchronized from NTP (UTC)") :
                                  F("RTC write verification failed; retrying later"));
}

void maintainWifi(void) {
  if (strlen(ssid) == 0) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsAvailable) {
      mdnsAvailable = MDNS.begin("termostato");
    }
    return;
  }

  mdnsAvailable = false;
  if (millis() - lastWifiAttemptMs >= 30000UL) {
    lastWifiAttemptMs = millis();
    WiFi.disconnect();
    WiFi.begin(ssid, password);
  }
}

boolean remoteControlAllowed(void) {
  // Leer el interruptor también dentro del handler: una petición HTTP no debe
  // basarse únicamente en el estado cacheado al comienzo de loop().
  updateControlState();
  if (!controlOff) return true;
  server.send(409, "text/plain", "Termostato apagado: orden rechazada");
  return false;
}

boolean activationSensorAvailable(void) {
  double averageTemperature = 0.0;
  double averageHumidity = 0.0;
  if (recentSensorAverage(averageTemperature, averageHumidity, SENSOR_WINDOW_MS)) return true;
  server.send(409, "text/plain", "Sin temperatura valida reciente: activacion rechazada");
  return false;
}

boolean requestedTrue(const char* legacyArg, const char* descriptiveArg) {
  if (server.hasArg(descriptiveArg)) {
    return server.arg(descriptiveArg).equals("true");
  }
  return server.arg(legacyArg).equals("true");
}

boolean activationConfirmed(void) {
  if (server.hasArg("confirm") && server.arg("confirm").equals("true")) return true;
  server.send(409, "text/plain", "Confirma la activacion repitiendo con &confirm=true");
  return false;
}

// ---------------------------------------------------------------------------
// Sensor
// ---------------------------------------------------------------------------

boolean recentSensorAverage(double &averageTemperature, double &averageHumidity,
                            unsigned long windowMs) {
  double temperatureSum = 0.0;
  double humiditySum = 0.0;
  size_t valid = 0;
  unsigned long now = millis();

  for (size_t i = 0; i < sensorSampleSize; ++i) {
    size_t index = (sensorSampleHead + SENSOR_SAMPLE_COUNT - sensorSampleSize + i) % SENSOR_SAMPLE_COUNT;
    if (now - sensorSamples[index].timestamp <= windowMs) {
      temperatureSum += sensorSamples[index].temperature;
      humiditySum += sensorSamples[index].humidity;
      ++valid;
    }
  }

  if (valid == 0) return false;
  averageTemperature = temperatureSum / valid;
  averageHumidity = humiditySum / valid;
  return true;
}

void addSensorSample(const SensorSample &sample) {
  sensorSamples[sensorSampleHead] = sample;
  sensorSampleHead = (sensorSampleHead + 1) % SENSOR_SAMPLE_COUNT;
  if (sensorSampleSize < SENSOR_SAMPLE_COUNT) ++sensorSampleSize;
}

bool fitsSensorBaseline(const SensorSample &sample, double temperature, double humidity) {
  return fabs(sample.temperature - temperature) <= SENSOR_OUTLIER_C &&
         fabs(sample.humidity - humidity) <= SENSOR_OUTLIER_RH;
}

bool acceptSensorSample(const SensorSample &sample) {
  double temperature, humidity;
  if (recentSensorAverage(temperature, humidity, SENSOR_BASELINE_MS) &&
      fitsSensorBaseline(sample, temperature, humidity)) {
    sensorCandidateCount = 0;
    addSensorSample(sample);
    return true;
  }

  // Tres lecturas coherentes permiten adoptar un cambio real y arrancar sin
  // tomar una primera lectura aislada como referencia.
  for (size_t i = 0; i < sensorCandidateCount; ++i) {
    const SensorSample &candidate = sensorCandidates[i];
    if (sample.timestamp - candidate.timestamp > SENSOR_BASELINE_MS ||
        !fitsSensorBaseline(sample, candidate.temperature, candidate.humidity)) {
      sensorCandidateCount = 0;
      break;
    }
  }
  sensorCandidates[sensorCandidateCount++] = sample;
  if (sensorCandidateCount < SENSOR_CONFIRM_COUNT) return false;

  sensorSampleSize = 0;
  for (size_t i = 0; i < sensorCandidateCount; ++i) {
    addSensorSample(sensorCandidates[i]);
  }
  sensorCandidateCount = 0;
  return true;
}

boolean updateFilteredSensor(void) {
  double averageTemperature = 0.0;
  double averageHumidity = 0.0;
  boolean haveRecentAverage = recentSensorAverage(averageTemperature, averageHumidity,
                                                 SENSOR_WINDOW_MS);

  if (lastSensorReadMs != 0 && millis() - lastSensorReadMs < SENSOR_SAMPLE_MS) {
    if (haveRecentAverage) {
      t = averageTemperature + temperatureOffsetTenths / 10.0;
      h = averageHumidity;
    }
    return haveRecentAverage;
  }

  lastSensorReadMs = millis();
  double measuredTemperature, measuredHumidity;

  if (!readSensor(measuredTemperature, measuredHumidity)) {
    sensorCandidateCount = 0;
    Serial.println("Sensor read failed; using the last-minute average");
  } else if (acceptSensorSample({measuredTemperature, measuredHumidity, lastSensorReadMs})) {
    haveRecentAverage = recentSensorAverage(averageTemperature, averageHumidity, SENSOR_WINDOW_MS);
    Serial.printf("Setpoint %.1f C  Temperature %.1f C  Humidity %.1f %%\r\n", temp, measuredTemperature,
                  measuredHumidity);
  } else {
    Serial.println("Sensor sample pending confirmation");
  }

  if (!haveRecentAverage) return false;
  t = averageTemperature;
  h = averageHumidity;
  return true;
}

// ---------------------------------------------------------------------------
// Salidas
// ---------------------------------------------------------------------------

uint16_t protectionRemainingSeconds(void) {
  const unsigned long elapsed = millis() - lastThermalChangeMs;
  const unsigned long duration = protectionMinutes * MINUTE_MS;
  return elapsed >= duration ? 0 : (duration - elapsed + 999UL) / 1000UL;
}

boolean thermalChangeAllowed(void) {
  return protectionRemainingSeconds() == 0;
}

void allOutputsOffImmediate(void) {
  boolean thermalWasOn = compressorOn || heatingOn;
  digitalWrite(COMPRESSOR_PIN, LOW);
  digitalWrite(HEATING_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);
  compressorOn = false;
  heatingOn = false;
  fanOn = false;
  if (thermalWasOn) lastThermalChangeMs = millis();
}

// Peticiones de web, pantalla y AUTO. HEAT en 7007 requiere tambien el borne 4.
bool earlyStartRequested = false;

bool earlyStartAvailable() {
  return !readControlOff() && sensorAvailable && !compressorOn && !heatingOn &&
      !thermalChangeAllowed() && millis() - lastThermalChangeMs >= MIN_PROTECTION_MINUTES * MINUTE_MS;
}

bool tryEarlyStart() {
  if (!earlyStartAvailable()) return false;
  earlyStartRequested = true;
  updateDemand();
  earlyStartRequested = false;
  if (compressorOn || heatingOn) recordEvent("early_start", 1);
  return compressorOn || heatingOn;
}

void forceStartHttp() {
  if (!activationConfirmed()) return;
  if (!tryEarlyStart()) {
    server.send(409, "text/plain", "Sin demanda o dentro de la espera minima de cinco minutos");
    return;
  }
  server.send(200, "text/plain", "Arranque confirmado");
}

void updateDemand(void) {
  const double margin = marginTenths / 10.0;
  const bool heat = heatingForcedOn ||
      (!compressorForcedOn && !heatingForcedOff && autoSeason != AUTO_COOL_ONLY && t < temp - margin);
  const bool cool = compressorForcedOn ||
      (!heatingForcedOn && !compressorForcedOff && autoSeason != AUTO_HEAT_ONLY && t > temp + margin);
  if (heat && cool) {
    allOutputsOffImmediate();
    return;
  }
  const bool wantComp = cool || (EBERLE_7007 && heat);
  if (compressorOn || heatingOn) {
    // Cortar antes de invertir. La espera comienza en la parada real.
    if (heatingOn != heat || compressorOn != wantComp || !fanOn)
      allOutputsOffImmediate();
    return;
  }
  const bool extraFan = !EBERLE_7007 && !fanForcedOff &&
      (t - temp >= 3 || t - temp <= -3 || (t - temp <= -1 && h > 65));
  if (!heat && !cool && !fanForcedOn && !extraFan) {
    digitalWrite(FAN_PIN, LOW);
    fanOn = false;
    return;
  }
  if (!thermalChangeAllowed() && !(earlyStartRequested && (heat || cool))) return;
  digitalWrite(FAN_PIN, HIGH);
  fanOn = true;
  if (!heat && !cool) return;
  digitalWrite(HEATING_PIN, heat ? HIGH : LOW);
  digitalWrite(COMPRESSOR_PIN, wantComp ? HIGH : LOW);
  heatingOn = heat;
  compressorOn = wantComp;
  lastThermalChangeMs = millis();
}

// ---------------------------------------------------------------------------
// Fecha y web
// ---------------------------------------------------------------------------

void updateDate(void) {
  time_t utc = time(nullptr);
  if (utc < MIN_VALID_UNIX_TIME && rtcAvailable && rtcClockValid) {
    DateTime candidate = rtc.now();
    if (validRtcDate(candidate)) {
      utc = static_cast<time_t>(candidate.unixtime());
    } else {
      rtcClockValid = false;
      Serial.println(F("RTC became invalid; hiding its date"));
    }
  }
  clockAvailable = utc >= MIN_VALID_UNIX_TIME;
  if (!clockAvailable) {
    if (rtcAvailable) {
      date = "HORA SIN SINCRONIZAR";
    } else {
      date = "UP ";
      date += String(millis() / 1000UL);
      date += "s";
    }
    return;
  }
  struct tm local;
  localtime_r(&utc, &local);
  rightNow = DateTime(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                      local.tm_hour, local.tm_min, local.tm_sec);
  char buffer[32];
  snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d", rightNow.year(), rightNow.month(),
           rightNow.day(), rightNow.hour(), rightNow.minute(), rightNow.second());
  date = buffer;
}

#if EVENT_LOG_ENABLED
struct LogEvent {
  uint32_t timestamp;
  const char *event;
  int value;
};
LogEvent logQueue[48]{};
uint8_t logHead = 0;
uint8_t logCount = 0;
uint32_t logDropped = 0;
unsigned long lastLogAttempt = 0;

void enqueueEvent(const char *event, int value) {
  if (logCount == sizeof(logQueue) / sizeof(logQueue[0])) {
    logHead = (logHead + 1) % (sizeof(logQueue) / sizeof(logQueue[0]));
    --logCount;
    ++logDropped;
  }
  const time_t utc = time(nullptr);
  const uint8_t index = (logHead + logCount) % (sizeof(logQueue) / sizeof(logQueue[0]));
  logQueue[index] = {utc >= MIN_VALID_UNIX_TIME ? static_cast<uint32_t>(utc) : 0U, event, value};
  ++logCount;
}

void sampleLogState() {
  const int outputs = (compressorOn ? 1 : 0) | (heatingOn ? 2 : 0) | (fanOn ? 4 : 0);
  const int mode = controlOff ? 4 : heatingForcedOn ? 1 : compressorForcedOn ? 2 :
      (fanForcedOn && heatingForcedOff && compressorForcedOff) ? 3 :
      autoSeason == AUTO_HEAT_ONLY ? 5 : autoSeason == AUTO_COOL_ONLY ? 6 : 0;
  static int previousOutputs = -1, previousMode = -1, previousSetpoint = -1, previousFan = -1;
  if (outputs != previousOutputs) recordEvent("outputs", outputs);
  if (mode != previousMode) recordEvent("mode", mode);
  if (tenths(temp) != previousSetpoint) recordEvent("setpoint_tenths", tenths(temp));
  const int manualFan = fanForcedOn ? 1 : fanForcedOff ? -1 : 0;
  if (manualFan != previousFan) recordEvent("fan_request", manualFan);
  previousOutputs = outputs;
  previousMode = mode;
  previousSetpoint = tenths(temp);
  previousFan = manualFan;
}

void sendQueuedEvent() {
  // Avoid a synchronous TLS handshake while the control needs to stop a load.
  if (!logCount || compressorOn || heatingOn || fanOn || WiFi.status() != WL_CONNECTED ||
      time(nullptr) < MIN_VALID_UNIX_TIME || millis() - lastLogAttempt < 5000UL) return;
  lastLogAttempt = millis();
  if (!String(EVENT_LOG_URL).startsWith("https://")) return;
  const auto &entry = logQueue[logHead];
  BearSSL::X509List trust(EVENT_LOG_CA);
  BearSSL::WiFiClientSecure transport;
  transport.setTrustAnchors(&trust);
  transport.setTimeout(1500);
  HTTPClient http;
  http.setTimeout(1500);
  if (!http.begin(transport, EVENT_LOG_URL)) return;
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + EVENT_LOG_TOKEN);
  char body[160];
  snprintf(body, sizeof(body), "{\"ts\":%lu,\"event\":\"%s\",\"value\":%d,\"dropped\":%lu}",
      static_cast<unsigned long>(entry.timestamp), entry.event, entry.value, static_cast<unsigned long>(logDropped));
  const int result = http.POST(reinterpret_cast<uint8_t *>(body), strlen(body));
  http.end();
  if (result >= 200 && result < 300) {
    logHead = (logHead + 1) % (sizeof(logQueue) / sizeof(logQueue[0]));
    --logCount;
    logDropped = 0;
  }
}
#endif

void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, PSTR("text/html; charset=utf-8"), THERMOSTAT_WEB_UI);
}

void handleStatus() {
  double roomTemperature = 0.0;
  double roomHumidity = 0.0;
  const boolean sensorOk = recentSensorAverage(roomTemperature, roomHumidity, SENSOR_WINDOW_MS);
  const boolean powerIsOn = !readControlOff();
  const char *mode = autoSeason == AUTO_HEAT_ONLY ? "auto_heat" : autoSeason == AUTO_COOL_ONLY ? "auto_cool" : "auto";
  if (heatingForcedOn) mode = "heat";
  else if (compressorForcedOn) mode = "cool";
  else if (fanForcedOn && heatingForcedOff && compressorForcedOff) mode = "fan";
  String json;
  json.reserve(704);
  json += F("{\"power_on\":");
  json += powerIsOn ? "true" : "false";
  json += F(",\"event_log_enabled\":");
  json += EVENT_LOG_ENABLED ? "true" : "false";
  json += F(",\"ota_enabled\":");
#ifdef OTA_PASSWORD
  json += "true";
#else
  json += "false";
#endif
  json += F(",\"sensor_ok\":");
  json += sensorOk ? "true" : "false";
  json += F(",\"room_temp\":");
  json += sensorOk ? String(roomTemperature + temperatureOffsetTenths / 10.0, 1) : String("null");
  json += F(",\"raw_room_temp\":");
  json += sensorOk ? String(roomTemperature, 1) : String("null");
  json += F(",\"temperature_offset_tenths\":");
  json += String(temperatureOffsetTenths);
  json += F(",\"humidity\":");
  json += sensorOk ? String(roomHumidity, 1) : String("null");
  json += F(",\"setpoint\":");
  json += String(temp, 1);
  json += F(",\"mode\":\"");
  json += mode;
  json += F("\",\"fan_forced\":");
  json += fanForcedOn ? "true" : "false";
  json += F(",\"wait_seconds\":");
  json += String(protectionRemainingSeconds());
  json += F(",\"can_force_start\":");
  json += earlyStartAvailable() ? "true" : "false";
  json += F(",\"protection_minutes\":");
  json += String(protectionMinutes);
  json += F(",\"margin_tenths\":");
  json += String(marginTenths);
  json += F(",\"clock_delay_minutes\":");
  json += String(clockDelayMinutes);
  json += F(",\"screen_off_minutes\":");
  json += String(screenOffDelayMinutes);
  json += F(",\"display_asleep\":");
#if DWIN_IDLE_PAGES
  json += displayAsleep ? "true" : "false";
#else
  json += "false";
#endif
  json += F(",\"eberle_7007\":");
  json += EBERLE_7007 ? "true" : "false";
  json += F(",\"dwin_rx_bytes\":");
  json += String(dwinRxBytes);
  json += F(",\"dwin_key_frames\":");
  json += String(dwinKeyFrames);
  json += F(",\"dwin_last_key\":");
  json += String(lastDwinKey);
#if DWIN_IDLE_PAGES
  json += F(",\"dwin_page_requested\":");
  json += String(idlePage);
#endif
  json += F(",\"timer_supported\":");
  json += USE_ONOFF_SWITCH ? "false" : "true";
  const unsigned long nextTimer = timerRemainingMs();
  json += F(",\"timer_action\":\"");
  json += timerAction == TIMER_ON ? "on" : (timerAction == TIMER_OFF ? "off" : "none");
  json += F("\",\"timer_seconds\":");
  json += String((nextTimer + 999UL) / 1000UL);
  json += F(",\"clock\":\"");
  json += date;
  json += F("\",\"outputs\":{\"compressor\":");
  json += compressorOn ? "true" : "false";
  json += F(",\"heating\":");
  json += heatingOn ? "true" : "false";
  json += F(",\"fan\":");
  json += fanOn ? "true" : "false";
  json += F("}}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleNotFound() {
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  for (uint8_t i = 0; i < server.args(); i++) {
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
  }
  server.send(404, "text/plain", message);
}
