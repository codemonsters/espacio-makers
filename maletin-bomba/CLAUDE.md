# CLAUDE.md

Proyecto maker hecho por chicos jóvenes, como voluntarios y para divertirse: un maletín bomba
(estilo escape room) con módulos Arduino Nano comunicados por I2C. Lee `README.md` para la visión
general y el protocolo.

## Estructura

- `README.md`: el proyecto, la alimentación y el **protocolo I2C** (es la referencia oficial).
- `modulo_control/`: maestro del bus (LCD1602 I2C + pulsador). Lleva el tiempo, los fallos y la partida.
- `modulo_boton/`: primer módulo de juego (pulsador + LED RGB).
- Cada módulo: `README.md` (funcionamiento + esquema eléctrico) y `<carpeta>.ino` (mismo nombre que
  la carpeta, como exige Arduino IDE).

## Reglas

- Todo en **español**: documentación, comentarios y nombres de variables.
- **Sencillez ante todo**: código corto, fácil de leer y bien comentado. Nada de clases, punteros
  raros ni trucos. Si hay que elegir, mejor claro que óptimo.
- Si cambias el protocolo, los pines o el cableado, **actualiza también los README**.
- Los módulos de juego usan direcciones del `0x10` al `0x1F` (una distinta por módulo) y responden
  siempre 3 bytes: `tipo`, `resuelto`, `fallos`.
- `A4` (SDA) y `A5` (SCL) están reservados para el bus I2C.
- Textos de la pantalla LCD: sin tildes ni ñ, máximo 16 caracteres por línea.
- No hay `arduino-cli` instalado: los sketches se prueban en Arduino IDE y en las placas reales.

## Carpeta ignorada: `_notas/`

La carpeta `_notas/` es para nosotros (prompts antiguos, ideas, apuntes). **Claude no debe leer,
usar ni modificar nada de `_notas/`**, ni tenerlo en cuenta para decidir nada del proyecto,
salvo que se le pida expresamente en el mensaje.
