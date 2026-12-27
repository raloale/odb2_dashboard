# LVGL 9 + dos GC9A01, Zynq-7020 / FreeRTOS / Vitis 2024.2

Esta entrega agrega un puerto LVGL al driver GC9A01 **ya validado**. No reemplaza los seis archivos de `display/`.

## Integracion

1. Conserva `gc9a01_port.c/.h` y `gc9a01.c/.h` de la version Adafruit que funciona en ambas pantallas.
2. Incorpora LVGL 9.x al proyecto y compila sus fuentes, incluyendo widgets y fuentes. Agrega las rutas de includes de LVGL y de `display/`.
3. Copia `lvgl_gc9a01.c/.h` a tu proyecto. En `main.c` incluye `lvgl_gc9a01.h`.
4. Sustituye la tarea de prueba de colores por:

```c
BaseType_t ok = xTaskCreate(vLvglGc9a01Task, "LVGL", 4096, NULL,
                            tskIDLE_PRIORITY + 1, NULL);
configASSERT(ok == pdPASS);
vTaskStartScheduler();
```

5. Asegura heap suficiente para LVGL y pila de tarea. En `lv_conf.h` configura `LV_COLOR_DEPTH 16`, `LV_USE_OS LV_OS_NONE` y habilita `LV_USE_LABEL 1`. Configura la memoria de LVGL acorde a la RAM disponible (por ejemplo 64 KiB iniciales). `LV_FONT_DEFAULT` debe estar habilitada.
6. Desactiva la antigua tarea `vGc9a01SpiTestTask`: ambas no deben acceder al mismo SPI simultaneamente.

## Comportamiento

Crea dos pantallas LVGL de 240x240, cada una con buffer parcial de 240x20x2 = 9600 bytes. La pantalla 0 muestra velocidad y la pantalla 1 revoluciones, ambas recibidas por CAN1. El velocimetro usa tonos azules y el cuentarrevoluciones tonos violetas; los valores y unidades se muestran debajo del recorrido de las agujas. Cada `flush_cb` envia una ventana por SPI con el driver actual, invirtiendo los bytes RGB565 para el orden esperado por GC9A01.

## Consideraciones

- La funcion `gc9a01_set_window()` debe existir con firma `(id, x0, y0, x1, y1)` y devolver 0 en exito; lo mismo para `gc9a01_port_begin_ramwr`, `gc9a01_port_write_raw` y `gc9a01_port_end`. Ajusta nombres/tipos si tu version validada difiere.
- Este puerto es **sin DMA**, sin sincronizacion TE y con SPI en polling. La actualizacion inicial completa puede mostrar barrido.
- Toda llamada a LVGL debe realizarse desde la tarea LVGL, o protegerse con un mutex. No llames a LVGL desde otras tareas CAN sin sincronizacion.
- Cada indicador muestra `--` si su lectura CAN ha caducado.
- `lv_tick_set_cb` obtiene los milisegundos del tick FreeRTOS. La configuracion actual es de 100 Hz (10 ms por tick); si se cambia a una frecuencia que no divide 1000, hay que adaptar la conversion.
- No se ha compilado contra tu BSP ni probado fisicamente: valida las firmas de tu driver y el `lv_conf.h` de tu version LVGL.
