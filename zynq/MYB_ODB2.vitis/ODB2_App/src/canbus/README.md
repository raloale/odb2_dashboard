# Velocimetro y cuentarrevoluciones LVGL 9.3 + CAN1 OBD-II

## Archivos
- `dashboard.c/.h`: velocimetro en display 0 (0-220 km/h) y cuentarrevoluciones en display 1 (0-6000 rpm), con aguja y arco.
- `can1_speed_bridge.c/.h`: tarea FreeRTOS que consulta los PID 0D y 0C por CAN1, y buzones independientes para LVGL.

## Integracion
1. Agrega los archivos de `lvgl_port/` y `canbus/` a `USER_COMPILE_SOURCES` de `UserConfig.cmake`.
2. En `lvgl_gc9a01.c` agrega `#include "dashboard.h"` y `#include "can1_speed_bridge.h"`.
3. Crea los indicadores con `dashboard_speedometer_create(disp[0]);` y `dashboard_rpm_create(disp[1]);`.
4. En el bucle de la tarea LVGL, ANTES de `lv_timer_handler()`, añade:

```c
static bool previous_valid=false;
uint16_t kmh=0;
bool valid=false;
bool changed=can1_speed_snapshot(&kmh,&valid);
if(changed || valid != previous_valid) {
    dashboard_speedometer_set(kmh,valid);
    previous_valid=valid;
}
/* Aplicar lo mismo a can1_rpm_snapshot y dashboard_rpm_set. */
```

5. **Conecta la instancia existente CAN1**: despues de inicializar CAN1 en modo normal a 500 kbps y antes de iniciar scheduler (o desde una tarea de inicializacion), llama `can1_speed_start(&Can1);` donde `Can1` es TU instancia `XCanPs` real. Si la instancia es privada en `can1_obd_sim.c`, expón una funcion que devuelva su puntero o invoca `can1_speed_start(&Can1)` desde ese mismo archivo. No inicialices un segundo `XCanPs`.
6. **Exclusividad CAN1**: detén cualquier tarea previa que reciba de CAN1 o consulte PIDs; dos consumidores de `XCanPs_Recv` perderían tramas. Si ya tienes un servicio CAN activo, la alternativa preferida es reutilizarlo: publica el PID 0D en un buzón, sin arrancar `can1_speed_start`.
7. `lv_conf.h`: habilita `LV_USE_ARC`, `LV_USE_LABEL`, fuentes Montserrat 14 y 28, y `LV_USE_LINE 1` si tu configuración incluye esa opción. La función `lv_line_set_points` usa `lv_point_precise_t` en LVGL 9.3.

## Protocolo
Solicitudes estándar CAN 0x7DF: `02 01 0D 00 00 00 00 00` y `02 01 0C 00 00 00 00 00`. Respuestas típicas CAN 0x7E8-0x7EF: `03 41 0D AA ...` (velocidad = AA km/h) y `04 41 0C AA BB ...` (rpm = (256 * AA + BB) / 4). Cada lectura caduca independientemente a los 3 s y muestra `--` cuando deja de recibir respuestas. Los valores visualizados se limitan a la escala del indicador. **No se simulan datos**.

## Limitaciones
- Integración con instancia CAN1 existente requiere enlazar su nombre real, que no está en los archivos compartidos.
- Polling a 10 ms, peticiones alternas cada 500 ms (1 Hz por PID), sin ISO-TP multitrama.
- No llamar funciones LVGL desde la tarea CAN.
- Los indicadores muestran solo los extremos de cada escala para minimizar redibujos con SPI.
- Los cambios se han compilado con el BSP del proyecto; falta validarlos en la placa.
