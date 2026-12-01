# 🎛️ Módulo de control

Es el "cerebro" del maletín y el **maestro** del bus I2C. Lleva el estado de la partida: el tiempo,
los fallos y qué módulos están resueltos. Los demás módulos solo hacen lo que él les dice.

## Qué hace

1. **Al arrancar** busca los módulos de juego conectados: llama a todas las direcciones I2C del
   `0x10` al `0x1F` y se apunta las que contestan.
   - Si **no encuentra ninguno**, muestra `ERROR: no hay modulos de juego` y vuelve a buscar cada
     pocos segundos (así puedes conectar uno sin reiniciar).
   - Si encuentra alguno, muestra cuántos y espera: `1 modulo(s) OK` / `Pulsa: empezar`.
2. **Al pulsar el botón** manda la orden `'R'` a todos los módulos para que preparen un puzzle nuevo
   y empieza la cuenta atrás (5 minutos).
3. **Durante la partida**, cada décima de segundo:
   - manda a cada módulo el tiempo restante (orden `'T'`),
   - les pregunta su estado (¿resuelto?, ¿cuántos fallos?),
   - actualiza la pantalla:

     ```
     ┌────────────────┐
     │Tiempo  04:59.3 │   ← minutos:segundos.décimas que quedan
     │Fallos:1/3 R:0/1│   ← fallos / máximo   R = resueltos / módulos
     └────────────────┘
     ```
4. **La partida termina** cuando:
   - todos los módulos están resueltos → `DESACTIVADA :)` 🎉
   - se llega a 3 fallos → `*** BOOM!! ***` 💥
   - se acaba el tiempo → `*** BOOM!! ***` 💥

   En los tres casos avisa a todos los módulos con la orden `'E'`.
5. **Pulsando otra vez** vuelve a buscar módulos y se puede jugar de nuevo.

El protocolo (órdenes `R`, `T`, `E` y la respuesta de 3 bytes) está en el
[README principal](../README.md#-protocolo-de-comunicación).

### Cosas que puedes cambiar fácilmente

Al principio del sketch, en la zona `CONFIGURACIÓN`:

| Constante | Valor | Para qué |
|---|---|---|
| `DURACION_MS` | `5UL * 60UL * 1000UL` | Duración de la partida (5 minutos). |
| `MAX_FALLOS` | `3` | Fallos con los que explota la bomba. |
| `DIR_LCD` | `0x27` | Dirección de la pantalla. Si no se ve nada, prueba `0x3F`. |
| `PIN_BOTON` | `2` | Pin del pulsador. |

## Material

| Cantidad | Componente |
|---|---|
| 1 | Arduino Nano |
| 1 | Pantalla LCD 1602 con placa I2C (chip PCF8574) ya soldada |
| 1 | Pulsador (normalmente abierto) |
| — | Cables dupont, protoboard |

No hace falta ninguna resistencia: el pulsador usa la resistencia *pull-up* interna del Arduino
(`INPUT_PULLUP`) y la placa I2C de la pantalla ya trae las resistencias *pull-up* del bus.

## Esquema eléctrico

```
                       ARDUINO NANO
                    ┌────────────────┐
   Fuente 5V ──────►│ 5V             │
   Fuente GND ─────►│ GND            │
                    │                │
                    │ A4 (SDA) ──────┼────┬──────► SDA de la pantalla LCD
                    │ A5 (SCL) ──────┼────┼──┬───► SCL de la pantalla LCD
                    │                │    │  │
                    │ D2 ────────────┼─┐  │  └───► SCL del bus (a los módulos de juego)
                    └────────────────┘ │  └──────► SDA del bus (a los módulos de juego)
                                       │
                                     ┌─┴─┐
                                     │ o │  Pulsador
                                     └─┬─┘
                                       │
                                      GND
```

### Conexiones

| Desde | Pin del Arduino Nano | Notas |
|---|---|---|
| Fuente / batería `+5V` | `5V` | ⚠️ Nunca más de 5,5 V en este pin. |
| Fuente / batería `GND` | `GND` | Tierra común con todo el maletín. |
| LCD `VCC` | `5V` | |
| LCD `GND` | `GND` | |
| LCD `SDA` | `A4` | |
| LCD `SCL` | `A5` | |
| Pulsador, pata 1 | `D2` | |
| Pulsador, pata 2 | `GND` | Pulsado = `LOW`, suelto = `HIGH`. |
| Bus `5V`, `GND`, `SDA`, `SCL` | `5V`, `GND`, `A4`, `A5` | Hacia los módulos de juego. |

### Alimentación

- **Prototipo**: fuente regulable a **5,0 V** (límite de corriente ~500 mA) a las líneas `+`/`−` de la
  protoboard, y desde ahí al pin `5V` y `GND` del Nano y al bus.
- **Maletín**: batería LiPo con convertidor ajustado a 5,0 V (ver el [README principal](../README.md#alimentación-y-bus)).
- Este módulo consume unos 50–60 mA (Nano + luz de la pantalla).

## Cómo probarlo

1. Instala la librería **LiquidCrystal I2C** (de *Frank de Brabander*) desde el Gestor de librerías.
2. Abre `modulo_control.ino` con Arduino IDE y súbelo al Nano.
3. **Sin ningún módulo de juego conectado** deberías ver el mensaje de error. ¡Es buena señal!
4. Conecta el módulo botón al bus y espera: debería aparecer `1 modulo(s) OK`.
5. Abre el **Monitor Serie** (9600 baudios) para ver qué módulos encuentra y en qué dirección.

### Si algo no va

| Problema | Prueba esto |
|---|---|
| La pantalla se enciende pero no se ven letras | Gira el potenciómetro azul de la parte de atrás (contraste). |
| La pantalla no muestra nada nunca | Cambia `DIR_LCD` a `0x3F`. Revisa `SDA`→`A4` y `SCL`→`A5`. |
| Siempre dice que no hay módulos | ¿Tienen todos el `GND` unido? ¿`SDA` con `SDA` y `SCL` con `SCL`? ¿El módulo tiene su sketch subido? |
| Se cuelga o va a saltos | Cables del bus demasiado largos o flojos. Acórtalos. |
