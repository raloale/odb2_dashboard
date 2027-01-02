# ESP32-S3 OBD2

## LED RGB direccionable

El proyecto utiliza el componente `espressif/led_strip` para un LED SK6812
RGB conectado a GPIO38. Se utiliza el orden de colores GRB y un canal RMT;
el LED se apaga al iniciar.

Para cambiar su color desde el firmware, incluir `rgb_led.h` y llamar a
`rgb_led_set_color(rojo, verde, azul)`, con valores de 0 a 255. La funcion
devuelve `ESP_OK` si se ha enviado el color o un codigo de error de ESP-IDF.
Usar la API desde una sola tarea o sincronizar las llamadas externamente.

Desde la shell serie, usar `led <rojo> <verde> <azul>` con valores decimales
de 0 a 255, por ejemplo `led 255 0 0` para rojo. `led off` apaga el LED.

## Matriz circular WS2812B

La matriz de 48 LED utiliza GPIO14 para DIN y otro canal RMT, independiente
del LED integrado y de los buses de las pantallas y del MCP2515. Se presupone
una cadena de cuatro circulos consecutivos de 12 LED, con el mismo origen y
sentido. Al iniciar se apaga; desde la consola:

- `matriz color <r> <g> <b>`: todos los LED del color indicado.
- `matriz off`: apaga la matriz y detiene el efecto.
- `matriz rotativo <rpm> <r> <g> <b>`: gira una linea radial formada por un
  LED de cada circulo; RPM son vueltas completas por minuto, entre 1 y 300.
- `matriz encoder`: posiciona la linea radial con el encoder. Cada evento de
  giro avanza una posicion y cada pulsacion cambia a otro color aleatorio de
  una paleta de siete colores. Se inicia en rojo y en la primera posicion.

Los componentes RGB son enteros de 0 a 255, sin limitacion automatica de
brillo; el modo encoder utiliza una intensidad fija de 64. Los comandos de
color, apagado y rotativo desactivan el modo encoder. El sentido
depende del orden fisico de la cadena. El control es una prueba inicial y
requiere verificar el orden y funcionamiento con la matriz real.

Alimentar la matriz con una fuente de 5 V dimensionada para los 48 LED y
conectar GND de la fuente, la matriz y el ESP32 en comun. Como estimacion
conservadora, blanco maximo puede requerir hasta 2,9 A; comprobar los datos
del modulo. No alimentar la matriz desde un GPIO ni asumir que el regulador
de la placa soporta esa corriente. Conectar GPIO14 a DIN mediante un
adaptador logico de 3,3 V a 5 V apropiado (p. ej. 74AHCT); no conectar una
salida de 5 V al ESP32. Son recomendables una resistencia de 330-470 ohmios
cerca de DIN y un condensador de desacoplo cerca de la alimentacion. Comprobar
el pinout y que GPIO14 este disponible en la placa concreta.

## Dos pantallas GC9A01 con LVGL

Al arrancar se inicializan dos pantallas SPI GC9A01 de 240 x 240. Cada una
muestra su numero y `LVGL OK` en cian sobre fondo negro, con el espejo
horizontal corregido. Es una prueba estatica: todavia no muestra datos OBD.
La comunicacion SPI no comprueba que las pantallas esten conectadas; hay que
verificar ambas imagenes.

Conexion propuesta, usando SPI3 a 10 MHz:

| Pantalla | ESP32-S3 | Wire |
|---|---|---|
| SCL / SCK, ambas | GPIO12 | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Brown |
| SDA / MOSI, ambas | GPIO11 | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Red |
| CS, pantalla 1 | GPIO10 | <span style="display:inline-block; width:12px; height:12px; background:yellow; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Yellow |
| CS, pantalla 2 | GPIO13 | <span style="display:inline-block; width:12px; height:12px; background:green; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Green |
| DC, ambas | GPIO9 | <span style="display:inline-block; width:12px; height:12px; background:orange; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Orange |
| RST, ambas | GPIO8 | <span style="display:inline-block; width:12px; height:12px; background:blue; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Blue |
| GND | GND |  |
| VCC | Alimentacion segun el modulo | |
| BL / LED | Alimentacion o control segun el modulo | |

Comprobar el esquema del modulo antes de conectar VCC y la retroiluminacion;
las senales del ESP32-S3 son de 3,3 V. No alimentar directamente desde un
GPIO una retroiluminacion que requiera mas corriente de la admisible. No se
controla BL por software en esta etapa. Verificar tambien que los GPIO
propuestos esten disponibles en la placa concreta.

Conectar los dos pines RST juntos a GPIO8. Al arrancar, un pulso fisico
reinicia ambas pantallas antes de inicializarlas; despues la segunda recibe
un reset por SPI mediante su CS individual. Un pulso posterior en GPIO8
reiniciaria ambas, no solo una. Esto presupone entradas RST compatibles a
3,3 V; comprobar el esquema de los modulos antes de unirlas.

Ambos CS permanecen inactivos durante la configuracion del bus. Si es
necesario mantenerlos inactivos tambien durante el arranque del ESP32, usar
una resistencia pull-up externa de 10 kOhm a 3,3 V en cada CS. El MCP2515
conserva SPI2 y sus pines actuales.

## Encoder HW-040

Conexion propuesta para un HW-040 con encoder mecanico y pulsador:

| HW-040 | ESP32-S3 | Wire |
|---|---|---|
| CLK | GPIO16 | <span style="display:inline-block; width:12px; height:12px; background:white; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Blanco |
| DT | GPIO17 | <span style="display:inline-block; width:12px; height:12px; background:grey; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Gris |
| SW | GPIO18 | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Marron |
| + | 3,3 V |
| GND | GND |

Comprobar el pinout del modulo y la disponibilidad de los GPIO en la placa.
No alimentar el modulo a 5 V: sus resistencias pull-up pueden llevar las
entradas del ESP32 a 5 V. El pulsador debe cerrar a GND. Se habilitan pull-up
internas para CLK, DT y SW.

Al arrancar se inicializa el encoder y el log serie muestra giro a izquierda
o derecha y pulsacion o liberacion. Todavia no controla LVGL. La API
`encoder_init` de `encoder.h` entrega esos eventos mediante un callback;
este se ejecuta en la tarea de temporizadores de ESP y debe ser breve y no
bloqueante. La aplicacion envia los eventos a una cola para registrarlos
desde otra tarea; si la cola se llena se registra un aviso. El decodificador
software esta pensado para giro manual lento y puede perder pulsos al girar
rapido; el numero de eventos por muesca depende del encoder. Si el sentido
es inverso, intercambiar CLK y DT.

## MCP2515 y OBD-II

Controlador MCP2515 con cristal de 8 MHz, CAN clasico de 11 bits a 500 kbit/s.
Se reserva SPI2 para el MCP2515 y SPI3 queda libre para las pantallas.
Asignacion provisional:

| MCP2515 | ESP32-S3 | Wire |
|---|---|---|
| SCK | GPIO4 | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Brown |
| MOSI | GPIO5 | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Red |
| MISO | GPIO6 | <span style="display:inline-block; width:12px; height:12px; background:orange; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Orange |
| CS | GPIO7 | <span style="display:inline-block; width:12px; height:12px; background:yellow; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Yellow |
| INT | GPIO15, reservado; el controlador usa sondeo | <span style="display:inline-block; width:12px; height:12px; background:purple; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Morado |

El modulo debe incluir transceptor CAN. Asegurar niveles logicos compatibles
con 3,3 V en todas las senales, especialmente MISO e INT. Algunos modulos
requieren 5 V o adaptacion de nivel. No conectar una salida de 5 V al ESP32.
Verificar alimentacion, masa, proteccion y terminaciones antes de conectar.

**Prototipo sin validar en hardware.** Probar primero exclusivamente en un
banco CAN aislado, con terminacion de 120 ohmios en cada extremo y otro nodo
activo. No conectar al vehiculo hasta verificar comunicaciones y seguridad
electrica. El MCP2515 no soporta CAN FD. El bus del vehiculo ya esta
terminado: no anadir una resistencia de terminacion adicional.

La shell no inicia CAN automaticamente. `obd init` habilita el controlador
en modo normal e inicia una tarea que consulta RPM (PID 0C) y velocidad
(PID 0D) una vez por segundo y muestra los resultados o errores en el log
serie. Cada respuesta periodica tiene un plazo de 200 ms. Las consultas de
la shell y de la tarea se serializan; si hay esperas o consultas largas, un
ciclo puede superar un segundo y se registra un aviso. No se acumulan ciclos
pendientes. Tras inicializar, `obd rpm`, `obd speed` y `obd dtc` tambien
envian consultas de lectura. `obd dtc` solicita codigos almacenados, sin
borrarlos. No se implementan servicios de escritura ni borrado.

Las consultas usan direccion funcional 0x7DF y devuelven la primera respuesta
positiva de 0x7E8 a 0x7EF; no recopilan respuestas de todas las ECU. Se
admiten respuestas ISO-TP de hasta 64 bytes y 31 DTC. Los errores y tiempos
de espera se notifican en la shell. Las consultas mediante `obd2.h` se
sincronizan entre tareas; la inicializacion debe realizarse desde una sola
tarea.

Para una primera prueba en banco se puede usar el simulador ECU del repositorio:
ejecutar `obd init`, `obd rpm` y `obd speed`. El simulador no implementa el
servicio 03, por lo que `obd dtc` requiere otro simulador compatible para
probar respuestas de diagnostico y respuestas ISO-TP multitrama.
