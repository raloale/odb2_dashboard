# CAN1 loopback para integrar en proyecto FreeRTOS existente

**Plataforma:** Zynq-7020, Vitis 2024.2, CAN1 MIO8 TX / MIO9 RX, reloj CAN 100 MHz.

## Integración mínima

1. Copiar `can1_loopback.c` y `can1_loopback.h` al directorio de fuentes del proyecto **existente**. No reemplazar `main.c`, FreeRTOSConfig.h, linker script ni configuración del BSP.
2. Asegurar que el BSP incluye `canps` (`xcanps.h`), `FreeRTOS.h`, `task.h`, `xil_printf.h`.
3. Llamar desde una tarea FreeRTOS ya existente, solo una vez:

```c
#include "can1_loopback.h"

void DiagnosticsTask(void *arg)
{
    (void)arg;
    int status = CAN1_LoopbackRun();
    xil_printf("CAN1 diagnostics: %s\r\n", status == XST_SUCCESS ? "OK" : "ERROR");
    vTaskDelete(NULL);
}
```

Si no existe una tarea de diagnóstico, crearla desde el punto de inicialización del proyecto:

```c
xTaskCreate(DiagnosticsTask, "can1diag", 1024, NULL,
            tskIDLE_PRIORITY + 1, NULL);
```

`1024` es profundidad en **palabras** en FreeRTOS de Cortex-A9; ajustar al consumo real de pila. El planificador debe estar iniciado cuando se ejecute `CAN1_LoopbackRun()`.

## Qué prueba

- Selecciona la instancia cuya dirección base es `0xE0009000`, sin asumir que CAN1 tiene DeviceId 1 (en BSP con solo CAN1 podría ser 0).
- Configura `BRP=9`, `SJW=0`, `TS2=3`, `TS1=14`: 500 kbit/s nominales con CAN_REF_CLK de 100 MHz.
- Entra en loopback **interno**; envía una trama estándar ID `0x321`, DLC 8 y datos `11 22 33 44 55 66 77 88` (en empaquetado de palabras del driver).
- Recibe la trama y compara los 4 words de la estructura de frame.
- Informa `PASS` o `FAIL` por la consola configurada en `xil_printf`.

**No hace falta conectar TJA1050, ni Arduino, ni OBD-II.** Este test verifica el controlador CAN1 y el driver, no la ruta física MIO/transceptor/bus. Ejecutarlo **sin conexión al vehículo**.

## Limitaciones y precauciones

- El test hace reset y cambia el modo de CAN1. **No llamarlo si otro componente del proyecto ya utiliza CAN1**. Coordinar propiedad del periférico.
- Los timeouts dependen del tick FreeRTOS (1 ms o más); no hay espera infinita deliberada.
- No sustituye una prueba posterior en modo normal con segundo nodo que proporcione ACK.
- Verificar en `xparameters.h` y en el BSP que la instancia de CAN1 existe y tiene base `0xE0009000`.
- Si el proyecto usa SDT y no define `SDT`, revisar la macro de compilación del BSP y la firma de `XCanPs_LookupConfig`.
- La comparación `memcmp` es intencionalmente estricta; si falla, inspeccionar los 4 words impresos para identificar si difieren campos auxiliares como timestamp. En ese caso comparar solo ID, DLC y datos, sin declarar fallido el controlador.

Referencia oficial: https://xilinx.github.io/embeddedsw.github.io/canps/doc/html/api/xcanps__polled__example_8c.html
