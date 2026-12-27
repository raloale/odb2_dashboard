# Dual GC9A01 - Zynq-7020 / FreeRTOS / Vitis 2024.2

Entrega de 6 archivos fuente en `display/`. Version inicial para validar hardware, **no validada sobre la placa**.

## Hardware

- AXI Quad SPI: `0x41E00000`, Master, 2 SS, FIFO, 8 bits.
- AXI GPIO: `0x41200000`, canal 1, 3 bits de salida.
- PMOD J15: SCK Y7, MOSI T5, CS0 Y6, CS1 U5, DC V8, RST0 V6, RST1 W8.
- Alimentacion 3.3 V y GND comun. DC compartido; reset independiente.

## Integracion

1. Copiar `display/` dentro de las fuentes de la aplicacion FreeRTOS existente.
2. Asegurar que Vitis compila los cuatro archivos `.c` y que `display/` esta en las rutas de include.
3. Antes de `vTaskStartScheduler()` crear la tarea:

```c
#include "gc9a01_spi_test.h"
#include "FreeRTOS.h"
#include "task.h"

BaseType_t ok = xTaskCreate(vGc9a01SpiTestTask,
    "GC9A01", 2048, NULL, tskIDLE_PRIORITY+1, NULL);
```

4. Inicialmente `GC9A01_TEST_COLORS=0` (por defecto): enviar 8 bytes `AA 55 F0 0F A5 5A FF 00` por CS0 y CS1, separados por 500 ms y repetir. Observar SCK/MOSI/CS con osciloscopio.
5. Despues de validar senales, definir `GC9A01_TEST_COLORS=1` en opciones del compilador para probar inicializacion y alternancia rojo/azul cada segundo.

## Advertencias

- `XSpi_LookupConfig(BASEADDR)` y `XGpio_LookupConfig(BASEADDR)` asumen BSP SDT de Vitis 2024.2. En BSP clasico se usan DEVICE_ID.
- La transferencia usa polling y `XSP_MANUAL_SSELECT_OPTION`; una unica tarea puede usar el bus. No compartir el SPI con otras tareas sin mutex.
- Verificar con osciloscopio la polaridad y la correspondencia real CS0/CS1. Las salidas SPI triestado deben estar correctamente conectadas en Vivado.
- Para esta primera version los datos de recepcion SPI se descartan. La entrada MISO no debe quedar flotante.
- Los comandos de inicializacion son una secuencia comun GC9A01A, pendiente de validar en tus modulos.
- `gc9a01_fill` es una implementacion simple para pruebas, no optimizada para LVGL. Los datos RGB565 se envian en orden MSB primero.
- Si la imagen no aparece pese a haber actividad SPI, comprobar primero DC, CS, RESET, SPI mode y la secuencia de inicializacion.
