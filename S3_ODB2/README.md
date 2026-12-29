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

## Primera pantalla GC9A01 con LVGL

Al arrancar se inicializa una pantalla SPI GC9A01 de 240 x 240 y se muestra
`GC9A01 / LVGL OK` en cian sobre fondo negro. Es una prueba estatica: todavia
no muestra datos OBD ni inicializa la segunda pantalla. La comunicacion SPI
no comprueba que la pantalla este conectada; hay que verificar la imagen.

Conexion propuesta, usando SPI3 a 10 MHz:

| Pantalla | ESP32-S3 |
|---|---|
| SCL / SCK | GPIO12 |
| SDA / MOSI | GPIO11 |
| CS | GPIO10 |
| DC | GPIO9 |
| RST | GPIO8 |
| GND | GND |
| VCC | Alimentacion segun el modulo |
| BL / LED | Alimentacion o control segun el modulo |

Comprobar el esquema del modulo antes de conectar VCC y la retroiluminacion;
las senales del ESP32-S3 son de 3,3 V. No alimentar directamente desde un
GPIO una retroiluminacion que requiera mas corriente de la admisible. No se
controla BL por software en esta etapa. Verificar tambien que los GPIO
propuestos esten disponibles en la placa concreta.

Para una segunda pantalla se preve compartir SCK, MOSI y DC, y reservar
GPIO13 para su CS. Su reset y retroiluminacion se concretaran en la siguiente
etapa. El MCP2515 conserva SPI2 y sus pines actuales.

## MCP2515 y OBD-II

Controlador MCP2515 con cristal de 8 MHz, CAN clasico de 11 bits a 500 kbit/s.
Se reserva SPI2 para el MCP2515 y SPI3 queda libre para las pantallas.
Asignacion provisional:

| MCP2515 | ESP32-S3 |
|---|---|
| SCK | GPIO4 |
| MOSI | GPIO5 |
| MISO | GPIO6 |
| CS | GPIO7 |
| INT | GPIO15, reservado; el controlador usa sondeo |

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
