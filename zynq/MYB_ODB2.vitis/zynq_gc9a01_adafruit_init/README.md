# GC9A01A - prueba de inicializacion basada en Adafruit

Target: MYD-C7Z010-20-V2, Zynq-7020, Vitis 2024.2 SDT, FreeRTOS, AXI Quad SPI 0x41E00000, AXI GPIO 0x41200000.

## Uso

Copiar los seis archivos de `display/` a tu proyecto. Sustituir versiones anteriores, no compilar archivos duplicados. Crear la tarea `vGc9a01SpiTestTask` desde el `main` existente antes del scheduler:

```c
#include "gc9a01_spi_test.h"
BaseType_t ok=xTaskCreate(vGc9a01SpiTestTask,"GC9A01",2048,NULL,tskIDLE_PRIORITY+1,NULL);
```

Por defecto prueba **solo la pantalla 0**, rojo/azul alternados cada 5 s. Para activar ambas, definir `GC9A01_TEST_SECOND_DISPLAY=1` en el compilador.

## Cambios

- Inicializacion adaptada de la tabla `initcmd` de Adafruit_GC9A01A (incluye 0x84-0x8F, parametros B6, gamma, etc.).
- 150 ms tras 0x11 y tras 0x29, como Adafruit.
- Comando y argumentos bajo una unica seleccion CS.
- Ventana 2A/2B y RAMWR 2C con CS continuo durante todos los pixeles.
- RGB565 MSB primero.

Fuente de referencia: https://github.com/adafruit/Adafruit_GC9A01A/blob/main/Adafruit_GC9A01A.cpp

## Limitaciones

No se ha compilado contra el BSP real ni probado fisicamente. El driver requiere `XSpi_LookupConfig(BASEADDR)` y `XGpio_LookupConfig(BASEADDR)` del BSP SDT. Acceso SPI exclusivamente desde una tarea, sin mutex. Si persiste pantalla negra, verificar que los datos alcanzan los terminales del display y que se transmiten 115200 bytes de color tras 2C. No modificar el bitstream que ya transmite SPI correctamente.
