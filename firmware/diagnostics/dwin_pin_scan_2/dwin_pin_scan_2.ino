#include <SoftwareSerial.h>

// RX del Arduino al Pin 49 (TX2) de DWIN
// TX del Arduino al Pin 50 (RX2) de DWIN (usar divisor de voltaje 5V -> 3.3V)
SoftwareSerial dwinSerial(0, 2); 

// Trama para escribir un entero de 16 bits en la dirección VP 0x1000
// Cabecera (5A A5) + Longitud (05) + Comando escribir (82) + Dirección (10 00) + Dato (00 00)
byte enviarDato[8] = {0x5A, 0xA5, 0x05, 0x82, 0x10, 0x00, 0x00, 0x00};

void setup() {
  Serial.begin(115200);
  dwinSerial.begin(115200); // Velocidad por defecto de DWIN DGUS II
}

void loop() {
  // 1. Ejemplo: Enviar un contador o lectura de sensor a la pantalla
  static int valor = 0;
  enviarDato[6] = highByte(valor);
  enviarDato[7] = lowByte(valor);
  dwinSerial.write(enviarDato, 8);
  valor++;

  // 2. Leer eventos táctiles enviados desde la pantalla
  if (dwinSerial.available() >= 9) {
    if (dwinSerial.read() == 0x5A && dwinSerial.read() == 0xA5) {
      byte longitud = dwinSerial.read();
      byte comando  = dwinSerial.read(); // 0x83 indica respuesta de lectura/toque
      byte vpHigh   = dwinSerial.read();
      byte vpLow    = dwinSerial.read();
      byte lenDatos = dwinSerial.read();
      byte valHigh  = dwinSerial.read();
      byte valLow   = dwinSerial.read();

      uint16_t direccionVP = (vpHigh << 8) | vpLow;
      uint16_t valorRecibido = (valHigh << 8) | valLow;

      Serial.print("VP: 0x");
      Serial.print(direccionVP, HEX);
      Serial.print(" | Valor: ");
      Serial.println(valorRecibido);
    }
  }
  delay(500);
}

