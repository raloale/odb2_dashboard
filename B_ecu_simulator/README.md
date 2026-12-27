# ECU simulator con diagnóstico serie

Sketch para Arduino Uno R3 + MCP2515/TJA1050, cristal 8 MHz. Instalar biblioteca **MCP_CAN_lib** de Cory J. Fowler. Mantiene las respuestas OBD-II del simulador previo y añade mensajes de inicialización, recepción y transmisión.

1. Abrir `arduino_ecu_simulator_debug.ino` en Arduino IDE, compilar y cargar al Arduino que simula la ECU.
2. Abrir **Monitor serie a 115200 baudios**. Es independiente del enlace CAN a 500 kbit/s.
3. Comprobar `MCP2515 initialization: CAN_OK` y `ECU SIMULATOR READY`.
4. Con el Zynq enviando PID `010C` cada 5 segundos, observar líneas `RX #...` y `TX response #...`.
5. Cada 5 segundos se muestra `[ALIVE] ... RX=... TX=...`, incluso sin recibir tramas. Si `RX=0` sigue así, el Arduino no está recibiendo ninguna trama válida en CAN.

Ejemplo ilustrativo (datos simulados):

```text
MCP2515 initialization: CAN_OK
CAN mode: NORMAL (ACK enabled)
ECU SIMULATOR READY. Waiting for requests...
RX #1 CAN ID=0x7DF DLC=8 DATA=02 01 0C 00 00 00 00 00
OBD Mode 01 PID=0x0C
TX response #1 status=CAN_OK
  TX ID=0x7E8 DLC=8 DATA=04 41 0C 0C 80 00 00 00
```

Si `CAN0.begin()` falla, revisar alimentación, SPI y cristal. Si inicializa pero no hay RX, revisar transceptores, terminación, CANH/CANL, masa aislada y temporización. Este banco debe permanecer **desconectado del vehículo**. Los valores de RPM, MAP, MAF y rail son sintéticos.
