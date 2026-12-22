# 🔴 Módulo botón

Primer módulo de juego. Tiene un **botón** y un **LED RGB**. El jugador tiene que **pulsar** o
**soltar** el botón justo cuando el tiempo de la pantalla del módulo de control cumple una condición.
Qué hay que hacer depende del **color** del LED.

- Dirección I2C: **`0x10`** (constante `DIRECCION` del sketch).
- Tipo: **`'B'`**.

## Cómo se juega

1. Al empezar la partida el LED se enciende de un color elegido al azar.
2. El jugador mira el color, busca la regla en la tabla (el "manual del desactivador") y mira el
   tiempo en la pantalla del módulo de control.
3. Hace el movimiento en el momento justo:
   - **Acierto** → el LED se pone **blanco**: módulo resuelto ✅.
   - **Fallo** → el LED **parpadea** 3 veces y se suma un fallo. Puede volver a intentarlo.

### 📖 Manual del desactivador

El tiempo se lee en la pantalla así: `MM:SS.d` (minutos : segundos . décimas). Ejemplo: `03:25.7`.

| Color del LED | Qué hacer | Cuándo | Ejemplos válidos |
|---|---|---|---|
| 🔴 **Rojo** | **PULSAR** | Cuando los **segundos** sean un número **par**. | `02:14.x`, `00:58.x` |
| 🟢 **Verde** | Mantener pulsado y **SOLTAR** | Cuando los **segundos acaben en 5**. | `03:25.x`, `01:05.x` |
| 🔵 **Azul** | **PULSAR** | Cuando los **minutos o los segundos tengan un 3**. | `03:xx.x`, `01:30.x`, `04:13.x` |
| 🟡 **Amarillo** | Mantener pulsado y **SOLTAR** | Cuando las **décimas sean 5**. (¡El más difícil!) | `02:41.5` |

- Cuando la regla dice **PULSAR**, soltar el botón no cuenta (ni para bien ni para mal).
- Cuando la regla dice **SOLTAR**, pulsar el botón no cuenta: puedes pulsar cuando quieras, mantener
  y soltar en el momento justo.

### Estados del LED

| LED | Significado |
|---|---|
| Apagado | Todavía no ha empezado la partida. |
| Rojo / verde / azul / amarillo fijo | Partida en marcha: es el color del puzzle. |
| Parpadeando | ¡Fallo! |
| Blanco | Módulo resuelto. |
| Verde o rojo al terminar | La partida ha acabado: ganada (verde) o BOOM (rojo). |

### Para inventar variantes

Las reglas están en la función `cumpleCondicion()` del sketch. Es muy fácil cambiarlas o añadir
colores nuevos (cian = verde + azul, magenta = rojo + azul). Algunas ideas:
- Pulsar cuando los segundos sean múltiplo de 10.
- Soltar cuando el último dígito de los segundos sea igual al número de fallos.
- Pulsar cuando las décimas sean 0 (difícil).

## Material

| Cantidad | Componente |
|---|---|
| 1 | Arduino Nano |
| 1 | Pulsador (mejor uno grande, tipo arcade 😎) |
| 1 | LED RGB de **ánodo común** (4 patas; la más larga es el ánodo `+`) |
| 3 | Resistencias de 220 Ω (una por cada color del LED) |
| — | Cables dupont, protoboard |

> Usamos LED de **ánodo común**: la pata larga va a `5V` y el sketch trabaja con `ANODO_COMUN = true`
> (el color se enciende con `LOW`). Si tuvieras uno de cátodo común, conecta la pata larga a `GND` y
> pon `ANODO_COMUN = false`.

## Esquema eléctrico

```
                       ARDUINO NANO
                    ┌────────────────┐
   Bus 5V  ────────►│ 5V             │
   Bus GND ────────►│ GND            │
   Bus SDA ◄───────►│ A4 (SDA)       │
   Bus SCL ────────►│ A5 (SCL)       │
                    │                │          LED RGB (ánodo común)
                    │ D9  ───────────┼──[220Ω]──► R ┐
                    │ D10 ───────────┼──[220Ω]──► G ├─ pata larga (+) ──► 5V
                    │ D11 ───────────┼──[220Ω]──► B ┘
                    │                │
                    │ D2  ───────────┼──┐
                    └────────────────┘  │
                                      ┌─┴─┐
                                      │ o │  Pulsador
                                      └─┬─┘
                                        │
                                       GND
```

### Conexiones

| Desde | Pin del Arduino Nano | Notas |
|---|---|---|
| Bus `5V` | `5V` | ⚠️ Nunca más de 5,5 V en este pin. |
| Bus `GND` | `GND` | Tierra común con todo el maletín. |
| Bus `SDA` | `A4` | |
| Bus `SCL` | `A5` | |
| LED rojo (R) | `D9` | A través de una resistencia de 220 Ω. |
| LED verde (G) | `D10` | A través de una resistencia de 220 Ω. |
| LED azul (B) | `D11` | A través de una resistencia de 220 Ω. |
| LED pata común (larga) | `5V` | Es de ánodo común. (`GND` si fuera de cátodo común). |
| Pulsador, pata 1 | `D2` | Usa la *pull-up* interna: no hace falta resistencia. |
| Pulsador, pata 2 | `GND` | Pulsado = `LOW`, suelto = `HIGH`. |
| *(nada)* | `A0` | Se deja **sin conectar**: se lee para que el color salga más al azar. |

### Alimentación

- Se alimenta desde el bus: `5V` y `GND` (ver el [README principal](../README.md#alimentación-y-bus)).
- Consumo: unos 20 mA del Nano + hasta ~45 mA con el LED en blanco (los 3 colores encendidos).

## Cómo probarlo

1. Abre `modulo_boton.ino` con Arduino IDE y súbelo al Nano. No hace falta ninguna librería extra.
2. Conecta el módulo al bus junto con el módulo de control.
3. Al encender, el LED está apagado y la pantalla del control dice `1 modulo(s) OK`.
4. Pulsa el botón del **control**: el LED del módulo se enciende de un color. ¡A jugar!

### Si algo no va

| Problema | Prueba esto |
|---|---|
| Un color no se enciende | Revisa ese cable y su resistencia. Revisa que la pata larga vaya a `5V`. |
| Los colores salen "al revés" (encendido cuando debería estar apagado) | Comprueba que `ANODO_COMUN` coincida con tu LED (`true` = ánodo común). |
| El control no lo encuentra | `GND` común, `SDA`→`A4`, `SCL`→`A5`, y que no haya otro módulo con la misma dirección. |
| Cuenta dos fallos de golpe | Rebotes del botón: sube el `delay(30)` del antirrebote a `50`. |
