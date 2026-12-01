/*
  MALETÍN BOMBA - Módulo de control (maestro del bus I2C)

  - Busca los módulos de juego conectados (direcciones 0x10 a 0x1F).
  - Espera a que se pulse el botón para empezar.
  - Ordena a todos los módulos que preparen un puzzle nuevo ('R').
  - Cada décima de segundo envía el tiempo restante ('T') y pregunta el estado.
  - Termina la partida si: todos resueltos (ganada), demasiados fallos o
    se acaba el tiempo (BOOM). Avisa a todos con 'E'.

  El protocolo está explicado en el README.md principal del proyecto.

  Librería necesaria: "LiquidCrystal I2C" de Frank de Brabander.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ------------------------- CONFIGURACIÓN -------------------------
const int  PIN_BOTON   = 2;      // Pulsador entre D2 y GND
const byte DIR_LCD     = 0x27;   // Dirección I2C de la pantalla (si no va, prueba 0x3F)
const byte DIR_PRIMERA = 0x10;   // Primera dirección posible de un módulo de juego
const byte DIR_ULTIMA  = 0x1F;   // Última dirección posible de un módulo de juego

const unsigned long DURACION_MS = 5UL * 60UL * 1000UL;  // Duración de la partida: 5 minutos
const byte MAX_FALLOS = 3;                              // Con 3 fallos... ¡BOOM!

// Órdenes del protocolo
const char ORDEN_REINICIAR = 'R';
const char ORDEN_TIEMPO    = 'T';
const char ORDEN_FIN       = 'E';
// -----------------------------------------------------------------

LiquidCrystal_I2C lcd(DIR_LCD, 16, 2);

byte modulos[16];     // Direcciones de los módulos de juego encontrados
byte numModulos = 0;  // Cuántos módulos hemos encontrado

void setup() {
  pinMode(PIN_BOTON, INPUT_PULLUP);  // Sin pulsar = HIGH, pulsado = LOW
  Serial.begin(9600);                // Para ver mensajes en el Monitor Serie
  Wire.begin();                      // Sin dirección = somos el maestro del bus

  lcd.init();
  lcd.backlight();
  mostrar("MALETIN BOMBA", "Arrancando...");
  delay(1500);  // Damos tiempo a que arranquen los módulos de juego
}

void loop() {
  // 1) Buscar módulos de juego
  buscarModulos();
  if (numModulos == 0) {
    mostrar("ERROR: no hay", "modulos de juego");
    delay(2000);
    mostrar("Revisa GND y bus", "SDA=A4  SCL=A5");
    delay(2000);
    return;  // loop() vuelve a empezar y busca otra vez
  }

  // 2) Esperar a que el jugador pulse el botón
  char texto[17];
  snprintf(texto, sizeof(texto), "%d modulo(s) OK", numModulos);
  mostrar(texto, "Pulsa: empezar");
  esperarPulsacion();

  // 3) Pedir a todos los módulos que preparen un puzzle nuevo
  for (byte i = 0; i < numModulos; i++) {
    Wire.beginTransmission(modulos[i]);
    Wire.write(ORDEN_REINICIAR);
    Wire.endTransmission();
  }

  // 4) Jugar la partida
  bool ganada = jugarPartida();

  // 5) Avisar a todos de que la partida ha terminado
  for (byte i = 0; i < numModulos; i++) {
    Wire.beginTransmission(modulos[i]);
    Wire.write(ORDEN_FIN);
    Wire.write(ganada ? 1 : 0);
    Wire.endTransmission();
  }

  // 6) Mostrar el resultado y esperar para volver a empezar
  if (ganada) {
    mostrar("DESACTIVADA :)", "Pulsa: repetir");
  } else {
    mostrar("*** BOOM!! ***", "Pulsa: repetir");
  }
  esperarPulsacion();
}

// Juega una partida. Devuelve true si se gana y false si explota.
bool jugarPartida() {
  unsigned long inicio = millis();
  unsigned int decimasAnteriores = 0xFFFF;  // Valor imposible para forzar el primer dibujo
  int fallosAnteriores = -1;
  int resueltosAnteriores = -1;

  mostrar("Tiempo", "");

  while (true) {
    unsigned long pasado = millis() - inicio;
    if (pasado >= DURACION_MS) {
      lcd.setCursor(8, 0);
      lcd.print("00:00.0");
      return false;  // Se acabó el tiempo
    }

    // Tiempo restante en décimas de segundo
    unsigned int decimas = (DURACION_MS - pasado) / 100;
    if (decimas == decimasAnteriores) {
      continue;  // Todavía no ha pasado una décima: no hacemos nada
    }
    decimasAnteriores = decimas;

    // Enviar el tiempo a cada módulo y preguntarle cómo va
    int fallos = 0;
    int resueltos = 0;
    for (byte i = 0; i < numModulos; i++) {
      enviarTiempo(modulos[i], decimas);

      char tipo;
      byte resuelto, fallosModulo;
      if (leerEstado(modulos[i], tipo, resuelto, fallosModulo)) {
        fallos = fallos + fallosModulo;
        resueltos = resueltos + resuelto;
      }
    }

    // Línea 1: el tiempo (solo reescribimos los números, es más rápido)
    char texto[17];
    snprintf(texto, sizeof(texto), "%02u:%02u.%u",
             decimas / 600, (decimas / 10) % 60, decimas % 10);
    lcd.setCursor(8, 0);
    lcd.print(texto);

    // Línea 2: fallos y módulos resueltos (solo si han cambiado)
    if (fallos != fallosAnteriores || resueltos != resueltosAnteriores) {
      fallosAnteriores = fallos;
      resueltosAnteriores = resueltos;
      snprintf(texto, sizeof(texto), "Fallos:%d/%d R:%d/%d",
               fallos, MAX_FALLOS, resueltos, numModulos);
      escribirLinea(1, texto);
    }

    // ¿Se ha acabado la partida?
    if (fallos >= MAX_FALLOS) return false;    // Demasiados fallos
    if (resueltos == numModulos) return true;  // ¡Todos resueltos!
  }
}

// Llama a todas las direcciones posibles y apunta las que contestan
void buscarModulos() {
  numModulos = 0;
  Serial.println("Buscando modulos...");
  for (byte dir = DIR_PRIMERA; dir <= DIR_ULTIMA; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {  // 0 = alguien ha contestado
      modulos[numModulos] = dir;
      numModulos++;

      char tipo = '?';
      byte resuelto, fallos;
      leerEstado(dir, tipo, resuelto, fallos);
      Serial.print("  Modulo en 0x");
      Serial.print(dir, HEX);
      Serial.print(" de tipo ");
      Serial.println(tipo);
    }
  }
  Serial.print("Total: ");
  Serial.println(numModulos);
}

// Envía la orden 'T' con el tiempo restante (en décimas) a un módulo
void enviarTiempo(byte dir, unsigned int decimas) {
  Wire.beginTransmission(dir);
  Wire.write(ORDEN_TIEMPO);
  Wire.write(highByte(decimas));  // byte alto
  Wire.write(lowByte(decimas));   // byte bajo
  Wire.endTransmission();
}

// Pide 3 bytes a un módulo: tipo, resuelto y fallos.
// Devuelve false si el módulo no contesta bien.
bool leerEstado(byte dir, char &tipo, byte &resuelto, byte &fallos) {
  if (Wire.requestFrom(dir, (byte)3) != 3) {
    return false;
  }
  tipo       = Wire.read();
  resuelto   = Wire.read();
  fallos     = Wire.read();
  return true;
}

// Espera a que se pulse y se suelte el botón
void esperarPulsacion() {
  while (digitalRead(PIN_BOTON) == HIGH) {}  // Esperar a que se pulse
  delay(50);                                 // Antirrebote
  while (digitalRead(PIN_BOTON) == LOW) {}   // Esperar a que se suelte
  delay(50);
}

// Escribe dos líneas en la pantalla
void mostrar(const char *linea1, const char *linea2) {
  escribirLinea(0, linea1);
  escribirLinea(1, linea2);
}

// Escribe una línea completa, rellenando con espacios hasta 16 caracteres
// (así se borra lo que hubiera antes sin usar lcd.clear(), que hace parpadear)
void escribirLinea(byte fila, const char *texto) {
  char linea[17];
  snprintf(linea, sizeof(linea), "%-16s", texto);
  lcd.setCursor(0, fila);
  lcd.print(linea);
}
