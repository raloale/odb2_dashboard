# Consola serie para Arduino Uno

El proyecto incluye la biblioteca `CommandConsole`, independiente de los
comandos de la aplicación. Compilar y cargar el entorno `uno` de PlatformIO y
abrir el monitor serie a **115200 baudios**. Enviar cada comando terminado en
CR, LF o CRLF después del indicador `> `:

La consola muestra los caracteres recibidos y permite borrarlos con retroceso.
Desactivar el eco local del monitor serie para evitar caracteres duplicados.

- `help`: muestra los comandos disponibles.
- `led on` / `led off`: enciende o apaga el LED integrado (pin 13).
- `reset`: reinicia la placa mediante el watchdog.

Los comandos distinguen mayúsculas y minúsculas. Se aceptan espacios y
tabuladores como separadores; las líneas están limitadas a 63 caracteres y
los comandos a ocho argumentos. Las líneas demasiado largas se descartan.
Algunos bootloaders antiguos no gestionan correctamente el reinicio por
watchdog; usar el bootloader Optiboot habitual del Uno si se produce un bucle
de reinicios.

## Añadir comandos

En `src/main.cpp`, definir una función con la firma
`void handler(Stream &stream, uint8_t argc, const char *const argv[])` y
añadir su nombre, descripción y función a la tabla `commands`. `argc` y
`argv` contienen únicamente los argumentos, sin el nombre del comando.
La tabla y sus cadenas deben permanecer válidas durante toda la vida de la
consola. `help` está reservado por la biblioteca y se genera a partir de
esa tabla. Llamar a `console.poll()` frecuentemente desde `loop()`.
Después de inicializar el puerto serie, llamar a `console.begin()` para mostrar
el primer indicador.
