# 💣 Maletín Bomba

Juego tipo "desactiva la bomba", como los que se usan en algunos escape rooms. Hay un maletín con
varios **módulos**. Cada módulo es un pequeño puzzle. El jugador tiene que resolver todos los módulos
antes de que se acabe el tiempo y sin acumular demasiados fallos. Si lo consigue, la bomba queda
desactivada. Si no... **¡BOOM!**

## Cómo funciona

- Cada módulo es una pieza independiente con su propia placa **Arduino Nano**.
- Todos los módulos están unidos por un mismo **bus I2C** (4 cables: `5V`, `GND`, `SDA` y `SCL`).
- Hay un **módulo de control** (el "jefe" o **maestro** del bus) con una pantalla LCD y un pulsador.
  Lleva la cuenta del tiempo y de los fallos, y decide cuándo se gana o se pierde.
- Los demás son **módulos de juego** (los **esclavos** del bus). Cada uno tiene un puzzle. Solo
  responden cuando el módulo de control les pregunta.
- Da igual cuántos módulos de juego conectes (de 1 a 16): el módulo de control los busca al
  arrancar. Si no encuentra ninguno, muestra un error en la pantalla.

```
                    BUS I2C  (5V, GND, SDA, SCL)
  ══════╤══════════════════╤══════════════════╤══════════════ ...
        │                  │                  │
 ┌──────┴───────┐   ┌──────┴───────┐   ┌──────┴───────┐
 │   CONTROL    │   │ MÓDULO BOTÓN │   │ OTRO MÓDULO  │
 │  (maestro)   │   │  dir. 0x10   │   │  dir. 0x11   │
 │ LCD + botón  │   │ botón + LED  │   │     ...      │
 └──────────────┘   └──────────────┘   └──────────────┘
```

## Carpetas

| Carpeta | Qué es |
|---|---|
| [`modulo_control/`](modulo_control/README.md) | Módulo de control: pantalla, tiempo, fallos, inicio y fin de partida. |
| [`modulo_boton/`](modulo_boton/README.md) | Primer módulo de juego: pulsar o soltar un botón en el momento justo según el color de un LED RGB. |

Cada carpeta tiene un `README.md` (cómo funciona y cómo se conecta) y un sketch `.ino` con el mismo
nombre que la carpeta, para que Arduino IDE lo abra sin protestar.

## Primeros pasos

1. Instala **Arduino IDE** (versión 2.x).
2. Instala la librería **LiquidCrystal I2C** (de *Frank de Brabander*) desde el *Gestor de librerías*.
   Solo la necesita el módulo de control. La librería `Wire` (I2C) ya viene con Arduino.
3. Placa: **Arduino Nano**. Procesador: **ATmega328P**. Si al subir el sketch da error, prueba con
   **ATmega328P (Old Bootloader)** (pasa mucho con los Nano clónicos). Los clónicos con chip CH340
   pueden necesitar instalar su driver.
4. Sube `modulo_boton.ino` al Nano del módulo botón y `modulo_control.ino` al Nano del módulo de control.
5. Conecta el bus (ver abajo), da corriente y pulsa el botón del módulo de control para empezar.

## Alimentación y bus

Todos los módulos comparten los mismos 4 cables:

| Cable | Pin del Arduino Nano | Para qué sirve |
|---|---|---|
| `5V` | `5V` | Alimentación (5 voltios). |
| `GND` | `GND` | Tierra. **Tiene que ser común a todos los módulos**, si no, el I2C no funciona. |
| `SDA` | `A4` | Datos del I2C. |
| `SCL` | `A5` | Reloj del I2C. |

- **Resistencias pull-up**: el I2C necesita una resistencia de ~4,7 kΩ de `SDA` a `5V` y otra de `SCL`
  a `5V`. La placa I2C de la pantalla LCD normalmente ya las lleva, así que no hace falta añadir más.
  (Si algún día pruebas módulos sin el de control, tendrás que poner tú esas dos resistencias.)
- **Cables cortos**: el I2C está pensado para distancias cortas. Intenta que el bus completo mida
  menos de 1 metro.
- **Durante el prototipo**: fuente de alimentación regulable a **5,0 V** con límite de corriente
  de unos **500 mA**, conectada a las líneas `+` y `−` de la protoboard. Desde ahí van el `5V` y el
  `GND` a cada Nano. ⚠️ **Nunca más de 5,5 V en el pin `5V`**: ese pin no tiene protección y se
  quema el Nano. (Otra opción es meter 7–9 V por el pin `VIN`, que sí pasa por el regulador del Nano.)
- **En el maletín final**, lo más sencillo es **una sola batería para todo**:
  - LiPo de 2 celdas (2S, 7,4 V) → interruptor → convertidor reductor (*buck*, por ejemplo
    un MP1584 o LM2596) ajustado a **5,0 V** → cable `5V` del bus.
  - O una LiPo de 1 celda (1S, 3,7 V) → interruptor → convertidor elevador (*boost*, por ejemplo
    un MT3608) ajustado a **5,0 V** → cable `5V` del bus.
  - Ajusta el convertidor con el polímetro **antes** de conectarlo a los Arduinos.
  - Consumo aproximado: unos 20 mA por Nano, 20–40 mA la luz de la pantalla y 10–20 mA por LED.
    Con 4–5 módulos andaremos por debajo de 300 mA.
- **Seguridad con las LiPo**: cárgalas solo con un cargador para LiPo, no las pinches ni las dobles,
  no las dejes cargando sin vigilar y no las descargues por debajo de 3,0 V por celda (usa baterías
  con protección o una alarma de voltaje).
- Si se usa USB para programar mientras el bus está alimentado, no pasa nada con el Nano, pero
  es más seguro desconectar la fuente mientras se sube el sketch.

---

## 📡 Protocolo de comunicación

Es un protocolo muy sencillo: **el módulo de control pregunta y ordena, los módulos de juego
obedecen y contestan**. Los módulos de juego nunca hablan si no les preguntan (así funciona I2C).

### Direcciones

| Quién | Dirección I2C |
|---|---|
| Módulo de control | No tiene (es el maestro). |
| Pantalla LCD | `0x27` (algunas son `0x3F`). |
| Módulos de juego | Del `0x10` al `0x1F` (hasta 16 módulos). |

- Cada módulo de juego tiene su dirección escrita al principio de su sketch (`DIRECCION`).
- **Dos módulos no pueden tener la misma dirección.** Si montas dos módulos botón, a uno le pones
  `0x10` y al otro `0x11`, por ejemplo.
- El módulo de control encuentra los módulos solo: al arrancar llama a todas las direcciones del
  `0x10` al `0x1F` y apunta las que contestan. Así sabe cuántos hay y dónde están.

### Órdenes (el control **escribe** al módulo)

Cada orden empieza con una letra. Algunas llevan datos detrás.

| Orden | Bytes que se envían | Qué significa | Qué hace el módulo de juego |
|---|---|---|---|
| **Reiniciar** | `'R'` | Empieza una partida nueva. | Pone sus fallos a 0, se marca como no resuelto y prepara un puzzle nuevo (al azar). |
| **Tiempo** | `'T'`, `alto`, `bajo` | Tiempo restante en **décimas de segundo** (número de 16 bits: `alto * 256 + bajo`). | Guarda el tiempo por si lo necesita para su puzzle. |
| **Fin** | `'E'`, `resultado` | La partida ha terminado. `resultado` = `1` si se ha ganado, `0` si ha explotado. | Deja de jugar (y puede mostrar algo, por ejemplo un LED verde o rojo). |

Ejemplo: quedan 4 minutos y 59,3 segundos → 2993 décimas → `2993 = 11 * 256 + 177` →
se envía `'T'`, `11`, `177`.

### Pregunta de estado (el control **lee** 3 bytes del módulo)

Cuando el módulo de control pide 3 bytes (`Wire.requestFrom(direccion, 3)`), el módulo de juego
contesta siempre esto:

| Byte | Nombre | Valores |
|---|---|---|
| 1 | `tipo` | Una letra que dice qué módulo es. Ej: `'B'` = módulo botón. |
| 2 | `resuelto` | `0` = todavía no, `1` = ¡puzzle resuelto! |
| 3 | `fallos` | Fallos cometidos en este módulo **desde el último `'R'`** (en total, no solo los nuevos). |

Como cada módulo cuenta sus propios fallos, el módulo de control solo tiene que **sumarlos** para
saber los fallos totales.

### Una partida, paso a paso

```
 CONTROL                                        MÓDULOS DE JUEGO
    │  1. Busca módulos (0x10 ... 0x1F)  ───────────►  (los que existen contestan)
    │     Si no hay ninguno → ERROR en la pantalla y vuelve a buscar.
    │
    │  2. Espera a que el jugador pulse el botón
    │
    │  3. 'R' a cada módulo  ───────────────────────►  preparan un puzzle nuevo
    │
    │  4. Cada décima de segundo, a cada módulo:
    │       'T' + tiempo  ──────────────────────────►  guardan el tiempo
    │       pide 3 bytes  ◄──────────────────────────  tipo, resuelto, fallos
    │     y luego:
    │       · suma los fallos y cuenta los resueltos
    │       · actualiza la pantalla
    │       · ¿todos resueltos?          → GANADA
    │       · ¿fallos >= máximo?         → BOOM
    │       · ¿tiempo agotado?           → BOOM
    │
    │  5. 'E' + resultado a cada módulo ───────────►  dejan de jugar
    │
    │  6. Muestra el resultado y espera al botón para volver al paso 1
```

### Cómo crear un módulo de juego nuevo

Copia el sketch del módulo botón y cambia solo lo necesario:

1. Elige una **dirección libre** entre `0x10` y `0x1F`.
2. Elige una **letra de tipo** nueva (ej: `'C'` para un módulo de cables).
3. En `Wire.onReceive`: atiende las órdenes `'R'`, `'T'` y `'E'`.
4. En `Wire.onRequest`: contesta siempre con los 3 bytes `tipo`, `resuelto`, `fallos`
   (todos de una vez, con `Wire.write(respuesta, 3)`).
5. No uses los pines `A4` y `A5` para otra cosa: son el bus I2C.
6. Escribe su `README.md` con las reglas del puzzle (¡es el "manual" que leerá el jugador!).

## Ideas para más adelante

- Un zumbador en el módulo de control que haga "bip" cada segundo y más rápido al final.
- Mostrar en la pantalla qué módulo ha provocado el fallo.
- Más módulos: cortar cables, teclado con código, simón dice, laberinto, código morse...
- Elegir la dificultad (tiempo y fallos máximos) antes de empezar.
