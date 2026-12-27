# Velocimetro LVGL 9.3 + CAN1 OBD-II

## Archivos
- `dashboard.c/.h`: velocimetro en display 0, escala 0-220, aguja, arco y estado CAN.
- `can1_speed_bridge.c/.h`: tarea FreeRTOS que consulta PID 0D por CAN1 cada segundo, y buzón seguro para LVGL.

## Integracion
1. Copia los cuatro archivos a `src/lvgl_port/` y agregalos a `USER_COMPILE_SOURCES` de `UserConfig.cmake`.
2. En `lvgl_gc9a01.c` agrega `#include "dashboard.h"` y `#include "can1_speed_bridge.h"`.
3. Sustituye `make_screen(disp[0], "VELOCIDAD", 0x102E55);` por `dashboard_speedometer_create(disp[0]);`. Conserva `make_screen(disp[1], "RPM", 0x501A30);`.
4. En el bucle de la tarea LVGL, ANTES de `lv_timer_handler()`, añade:

```c
static uint16_t shown=0;
static bool previous_valid=false;
uint16_t kmh=0;
bool valid=false;
bool changed=can1_speed_snapshot(&kmh,&valid);
if(changed || valid != previous_valid) {
    dashboard_speedometer_set(kmh,valid);
    previous_valid=valid;
}
```

5. **Conecta la instancia existente CAN1**: despues de inicializar CAN1 en modo normal a 500 kbps y antes de iniciar scheduler (o desde una tarea de inicializacion), llama `can1_speed_start(&Can1);` donde `Can1` es TU instancia `XCanPs` real. Si la instancia es privada en `can1_obd_sim.c`, expón una funcion que devuelva su puntero o invoca `can1_speed_start(&Can1)` desde ese mismo archivo. No inicialices un segundo `XCanPs`.
6. **Exclusividad CAN1**: detén cualquier tarea previa que reciba de CAN1 o consulte PIDs; dos consumidores de `XCanPs_Recv` perderían tramas. Si ya tienes un servicio CAN activo, la alternativa preferida es reutilizarlo: publica el PID 0D en un buzón, sin arrancar `can1_speed_start`.
7. `lv_conf.h`: habilita `LV_USE_ARC`, `LV_USE_LABEL`, fuentes Montserrat 14 y 28, y `LV_USE_LINE 1` si tu configuración incluye esa opción. La función `lv_line_set_points` usa `lv_point_precise_t` en LVGL 9.3.

## Protocolo
Solicitud estándar CAN 0x7DF: `02 01 0D 00 00 00 00 00`. Respuesta típica CAN 0x7E8-0x7EF: `03 41 0D AA 00 00 00 00`, velocidad = AA km/h. Caducidad de lectura 3 s; se muestra `SIN CAN` cuando no llegan respuestas. **No se simulan datos**.

## Limitaciones
- Integración con instancia CAN1 existente requiere enlazar su nombre real, que no está en los archivos compartidos.
- Polling a 10 ms, frecuencia de petición 1 Hz, sin ISO-TP multitrama (PID 0D es una respuesta de una trama).
- No llamar funciones LVGL desde la tarea CAN.
- El arco, escala y aguja son funcionales; las marcas numericas iniciales son 0 y 220 para minimizar redibujos con SPI actual.
- No se ha compilado en tu BSP ni validado en la placa.
