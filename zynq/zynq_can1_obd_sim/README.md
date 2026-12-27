# CAN1 Zynq-7020 ↔ Arduino ECU simulada

## Entorno
- Vitis 2024.2, FreeRTOS, Zynq-7020, CAN1 PS, MIO8 TX / MIO9 RX.
- CAN reference clock 100 MHz, bitrate 500 kbit/s, ID estándar 11 bits.
- Arduino Uno R3 con MCP2515/TJA1050 de cristal 8 MHz y firmware `arduino_b_ecu_simulator.ino` del banco anterior.
- **Solo banco de laboratorio aislado. No conectar al vehículo.**

## Hardware
- Zynq CAN1_TX (MIO8) → TJA1050 TXD (pin 1).
- TJA1050 RXD (pin 4) → adaptación 5 V a 3,3 V → Zynq CAN1_RX (MIO9).
- TJA1050 VCC pin 3 → 5 V; GND pin 2 → GND; S pin 8 → GND (modo normal).
- TJA1050 CANH pin 7 ↔ módulo Arduino CANH; CANL pin 6 ↔ módulo Arduino CANL; GND ↔ GND.
- Dos terminaciones de 120 ohmios, una en cada extremo. Con equipos apagados, resistencia esperada CANH-CANL ~60 ohmios.
- Alimentar Zynq y Arduino por sus fuentes apropiadas, nunca alimentar desde OBD-II.
- El TJA1050 requiere 5 V; su salida RXD **no debe entrar directamente** a MIO9 de 3,3 V sin verificar/adaptar niveles.

## Integración en proyecto FreeRTOS existente

1. Cargar en el Arduino B el sketch `arduino_b_ecu_simulator.ino` del paquete de simulación anterior.
2. Copiar `can1_obd_sim.c` y `can1_obd_sim.h` a `src` del proyecto existente. No reemplazar `main.c` ni BSP.
3. Comprobar que el BSP incluye el driver `canps` y que CAN1 está disponible en base `0xE0009000`.
4. **Desactivar temporalmente la prueba de loopback** y cualquier otra tarea que utilice CAN1. Esta prueba reinicializa el periférico.
5. Desde una tarea FreeRTOS existente, después de iniciar el scheduler:

```c
#include "can1_obd_sim.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "FreeRTOS.h"
#include "task.h"

void CanDiagnosticTask(void *arg)
{
    (void)arg;
    int rc = CAN1_OBD_SimulatorTest();
    xil_printf("CAN1 external: %s\r\n", rc == XST_SUCCESS ? "PASS" : "FAIL");
    vTaskDelete(NULL);
}
```

Si la tarea no existe, crearla con `xTaskCreate(CanDiagnosticTask, "can_ext", 1024, NULL, tskIDLE_PRIORITY+1, NULL);` antes de iniciar el scheduler. Dimensionar pila según proyecto.

## Qué hace

- Inicializa CAN1, configura BRP=9, TS1=14, TS2=3, SJW=0 (registros), entra en **modo normal**.
- Envía peticiones OBD-II modo 01 a ID `0x7DF`, una por una.
- Espera respuesta de ID `0x7E8` con servicio `0x41`, PID coincidente y trama ISO-TP single-frame.
- Consulta `010C` RPM, `010D` velocidad, `0105` refrigerante, `010B` MAP, `0110` MAF, `0123` presión rail.
- Muestra la trama y la medida por UART. Los valores del Arduino son **sintéticos** y cambian con su ciclo de 30 s.
- Al finalizar solicita modo configuración, para dejar de transmitir.

## Ejemplo orientativo

```text
CAN1 OBD simulator test: NORMAL 500 kbps
RX 7E8: 04 41 0c 0c 80 00 00 00
RPM = 800
RX 7E8: 03 41 0d 00 00 00 00 00
Speed = 0 km/h
...
CAN1 OBD test: 6/6 PIDs OK
CAN1 external: PASS
```

Los valores exactos varían según el instante del escenario.

## Diagnóstico

- `CAN1 init FAILED`: comprobar BSP, base, reloj, modo, driver.
- `TX FIFO full` o `send failed`: comprobar controlador y estados de error.
- `timeout`: revisar CANH/CANL, GND común, terminaciones, TJA1050 S, alimentación, conversión RXD, Arduino ejecutando el sketch, cristal 8 MHz y 500 kbit/s.
- Si no hay ACK, el CAN1 puede retransmitir y entrar en error. **El loopback interno no prueba el transceptor ni el cableado físico.**
- Si hay respuestas pero no se decodifican, inspeccionar ID/DLC y el orden de bytes; las palabras de datos se empaquetan en orden little-endian en Zynq.
- Esta versión usa polling y tramas single-frame, no ISO-TP multitrama ni interrupciones.

**Validación:** fuente preparada para Vitis 2024.2, pero no compilada contra tu BSP ni ejecutada sobre hardware; resolver cualquier diferencia de API local antes de conectarlo.
