Estamos haciendo un proyecto maker en el que tendremos que programar y construir un juego tipo maletín bomba similar a lo que a veces se usa en un escape room. Queremos que esté formado por una serie de módulos independientes comunicados por un bus I2C. Como microcontrolador principal queremos utilizar placas Arduino Nano (una por módulo). Como alimentación usaremos baterías LiPo, aunque durante la fase de prototipado usaremos una fuente de alimentación regulable, protoboards, cables dupont, etc.

Necesitamos un módulo de control que tenga como mínimo un pulsador y una pantalla LCD1602 conectada con una placa I2C (lo cual reduce el número de pines necesarios para comunicarla con la placa Arduino). Este módulo será el responsable de llevar el estado general del juego. Se encargará entre otras cosas de iniciar la partida, detectar el número de fallos acumulados por el jugador tras interactuar con el resto de módulos, mostrar el tiempo restantes (e informar sobre esto al resto de los módulos), determinar si la partida ha acabado, solicitar a los otros módulos que se inicialicen, recibir la dirección I2C en la que están en resto de los módulos conectados, etc. Este módulo deberá funcionar correctamente independientmente del número de módulos de juego que estén conectados (mínimo uno, en caso contrario mostrará un error descriptivo en la pantalla).

Además del módulo de control, queremos crear distintos módulos de juego, cada uno de los cuales representa un juego o puzzle que el jugador deberá resolver. El primer módulo que queremos crear es un que llamaremos "módulo botón". La mecánica de este juego se basará en que el jugador tendrá que pulsar (o a veces soltar) el botón cuando el tiempo restante de partida cumpla cierta condición (ej: quede un número par de segundos restante; que los minutos, segundos o décimas de segundo acaben en un dígito en particular; que los minutos, segundos o décimas contengan un dígito en particular; etc). Este módulo tendrá también un LED RGB, de manera que habrá variaciones para este juego en función del color que emite este LED.

Crear un archivo README.md en la raiz de esta carpeta describiendo lo siguiente:
- el proyecto en general
- definiendo un protocolo sencillo para comunicar los módulos

Crea también una carpeta por cada módulo y dentro de cada una añade:
- Un archivo README.md describiendo este módulo (ya sea este el módulo de control o un módulo particular de juego). Descríbelo tanto a nivel funcional como su diagrama eléctrico (es decir detalles sobre la la alimentación, los pines conectados de la placa arduino nano a los distintos componentes, etc)
- Un sketch  mínimo y muy sencillo pero funcional que pueda abrir con Arduino IDE.

Ten en cuenta que este proyecto lo estamos realizando varios chicos jóvenes de manera voluntar y para divertinos. Queremos que funcione bien pero que sea sencillo y que podamos entenderlo.
