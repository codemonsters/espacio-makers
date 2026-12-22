/*
  MALETÍN BOMBA - Módulo botón (esclavo del bus I2C)

  El LED RGB muestra un color. Según el color, el jugador tiene que PULSAR o
  SOLTAR el botón cuando el tiempo restante cumpla una condición:

    ROJO      -> PULSAR cuando los segundos sean pares
    VERDE     -> SOLTAR cuando los segundos acaben en 5
    AZUL      -> PULSAR cuando los minutos o los segundos tengan un 3
    AMARILLO  -> SOLTAR cuando las décimas sean 5

  Acierto -> LED blanco (módulo resuelto).
  Fallo   -> el LED parpadea y se suma un fallo.

  El protocolo está explicado en el README.md principal del proyecto.
*/

#include <Wire.h>

// ------------------------- CONFIGURACIÓN -------------------------
const byte DIRECCION = 0x10;  // Dirección I2C. ¡Distinta en cada módulo! (0x10 a 0x1F)
const char TIPO = 'B';        // 'B' = módulo botón

const int PIN_BOTON = 2;      // Pulsador entre D2 y GND
const int PIN_ROJO  = 9;      // Patas del LED RGB (cada una con su resistencia de 220 ohm)
const int PIN_VERDE = 10;
const int PIN_AZUL  = 11;
const bool ANODO_COMUN = true;   // Nuestros LED RGB son de ánodo común (pata larga a 5V)
// -----------------------------------------------------------------

// Colores posibles del puzzle
const byte ROJO = 0;
const byte VERDE = 1;
const byte AZUL = 2;
const byte AMARILLO = 3;

// Variables que se cambian desde las funciones del I2C (por eso son "volatile")
volatile unsigned int tiempoDecimas = 0;  // Tiempo restante que nos manda el control
volatile byte resuelto = 0;               // 1 cuando el puzzle está resuelto
volatile byte fallos = 0;                 // Fallos desde el último 'R'
volatile bool ordenReiniciar = false;     // Ha llegado una 'R'
volatile bool ordenFin = false;           // Ha llegado una 'E'
volatile byte resultadoFin = 0;           // 1 = ganada, 0 = BOOM

bool jugando = false;       // ¿Hay una partida en marcha?
byte color = ROJO;          // Color del puzzle actual
bool estabaPulsado = false; // Cómo estaba el botón la última vez

void setup() {
  pinMode(PIN_BOTON, INPUT_PULLUP);  // Sin pulsar = HIGH, pulsado = LOW
  pinMode(PIN_ROJO, OUTPUT);
  pinMode(PIN_VERDE, OUTPUT);
  pinMode(PIN_AZUL, OUTPUT);
  ponerColor(0, 0, 0);               // LED apagado hasta que empiece la partida

  Wire.begin(DIRECCION);             // Entramos en el bus como esclavo
  Wire.onReceive(alRecibir);         // El control nos manda una orden
  Wire.onRequest(alPedir);           // El control nos pregunta el estado
}

void loop() {
  // ¿Nueva partida?
  if (ordenReiniciar) {
    ordenReiniciar = false;
    randomSeed(analogRead(A0) + micros());  // Para que el azar cambie cada vez
    color = random(4);                      // Color al azar: 0, 1, 2 o 3
    jugando = true;
    mostrarColorPuzzle();
  }

  // ¿Fin de la partida?
  if (ordenFin) {
    ordenFin = false;
    jugando = false;
    if (resultadoFin == 1) ponerColor(0, 1, 0);  // Verde: ganada
    else                   ponerColor(1, 0, 0);  // Rojo: BOOM
  }

  // Leer el botón y ver si ha cambiado
  bool pulsado = (digitalRead(PIN_BOTON) == LOW);
  if (pulsado != estabaPulsado) {
    estabaPulsado = pulsado;
    delay(30);  // Antirrebote
    if (jugando && resuelto == 0) {
      comprobarJugada(pulsado);
    }
  }
}

// Se llama cada vez que el botón cambia (pulsado = true al pulsar, false al soltar)
void comprobarJugada(bool pulsado) {
  // Con ROJO y AZUL lo que cuenta es PULSAR; con VERDE y AMARILLO, SOLTAR
  bool cuentaAlPulsar = (color == ROJO || color == AZUL);
  if (pulsado != cuentaAlPulsar) {
    return;  // Este movimiento no cuenta (ej: pulsar cuando hay que soltar)
  }

  if (cumpleCondicion(leerTiempo())) {
    resuelto = 1;
    ponerColor(1, 1, 1);  // Blanco: ¡resuelto!
  } else {
    fallos++;
    parpadear();
  }
}

// Comprueba la regla del color actual con el tiempo restante (en décimas)
bool cumpleCondicion(unsigned int t) {
  unsigned int minutos  = t / 600;
  unsigned int segundos = (t / 10) % 60;
  unsigned int decimas  = t % 10;

  if (color == ROJO)     return segundos % 2 == 0;
  if (color == VERDE)    return segundos % 10 == 5;
  if (color == AZUL)     return tieneDigito(minutos, 3) || tieneDigito(segundos, 3);
  if (color == AMARILLO) return decimas == 5;
  return false;
}

// ¿El número (de 0 a 99, como se ve en la pantalla: 05, 23...) tiene ese dígito?
bool tieneDigito(unsigned int numero, unsigned int digito) {
  return (numero / 10 == digito) || (numero % 10 == digito);
}

// Copia segura del tiempo (puede cambiar en mitad de la lectura por el I2C)
unsigned int leerTiempo() {
  noInterrupts();
  unsigned int t = tiempoDecimas;
  interrupts();
  return t;
}

void mostrarColorPuzzle() {
  if (color == ROJO)     ponerColor(1, 0, 0);
  if (color == VERDE)    ponerColor(0, 1, 0);
  if (color == AZUL)     ponerColor(0, 0, 1);
  if (color == AMARILLO) ponerColor(1, 1, 0);
}

// Parpadea 3 veces para avisar de un fallo
void parpadear() {
  for (int i = 0; i < 3; i++) {
    ponerColor(0, 0, 0);
    delay(150);
    mostrarColorPuzzle();
    delay(150);
  }
}

// Enciende cada color del LED RGB (1 = encendido, 0 = apagado)
void ponerColor(bool r, bool g, bool b) {
  if (ANODO_COMUN) {  // En ánodo común se enciende con LOW
    r = !r;
    g = !g;
    b = !b;
  }
  digitalWrite(PIN_ROJO, r);
  digitalWrite(PIN_VERDE, g);
  digitalWrite(PIN_AZUL, b);
}

// ---------------------- FUNCIONES DEL I2C ----------------------
// Se ejecutan solas cuando el módulo de control nos habla. Tienen que ser rápidas.

// El control nos envía una orden
void alRecibir(int cuantos) {
  if (cuantos < 1) return;  // Mensaje vacío (el control buscando módulos)

  char orden = Wire.read();
  if (orden == 'R') {
    fallos = 0;
    resuelto = 0;
    ordenReiniciar = true;
  } else if (orden == 'T' && Wire.available() >= 2) {
    byte alto = Wire.read();
    byte bajo = Wire.read();
    tiempoDecimas = alto * 256 + bajo;
  } else if (orden == 'E' && Wire.available() >= 1) {
    resultadoFin = Wire.read();
    ordenFin = true;
  }

  while (Wire.available()) Wire.read();  // Tirar lo que sobre
}

// El control nos pregunta: contestamos tipo, resuelto y fallos (los 3 de una vez)
void alPedir() {
  byte respuesta[3] = { TIPO, resuelto, fallos };
  Wire.write(respuesta, 3);
}
