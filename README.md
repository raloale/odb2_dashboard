# Banco CAN OBD-II: dos Arduino Uno R3 + MCP2515/TJA1050

## Objetivo

Simular una ECU de Renault Mégane II 1.5 dCi (2008) para probar el dashboard PySide6 sin utilizar el vehículo.

- **Arduino A / gateway:** emulación **parcial** de ELM327 en USB serie, traducción de consultas modo 01 a CAN.
- **Arduino B / ECU simulada:** responde a PIDs con datos **sintéticos**, usando CAN estándar de 11 bits a 500 kbit/s.
- **PC Windows 11:** prueba `test_gateway.py` y el dashboard `megane_dashboard_v2.py` del proyecto anterior.

> **Exclusivamente banco aislado.** No conectar estos sketches al bus del vehículo. No son una implementación general de ELM327 ni de ISO-TP.

## Hardware y cableado

Ambos Arduino Uno R3 llevan un módulo MCP2515/TJA1050 de cristal **8 MHz**:

| MCP2515 | Arduino Uno R3 |
|---|---|
| VCC | 5V (verificar compatibilidad del módulo) |
| GND | GND |
| CS | D10 |
| SO | D12 |
| SI | D11 |
| SCK | D13 |
| INT | D2 |

Entre módulos: **CAN-H ↔ CAN-H**, **CAN-L ↔ CAN-L**, **GND ↔ GND**. Cable corto, aproximadamente 0,3–0,5 m. Mantener **120 Ω en cada extremo**, total aproximado **60 Ω entre CAN-H y CAN-L con el equipo apagado**. Alimentar cada Uno por USB. No alimentar desde el conector OBD-II.

## Instalación

1. En Arduino IDE instalar la biblioteca **MCP_CAN_lib** de **Cory J. Fowler** (además de `SPI`, incluida con Arduino).
2. Abrir `arduino_b_ecu_simulator/arduino_b_ecu_simulator.ino`, seleccionar placa Uno R3 y cargar en **Arduino B**.
3. Abrir `arduino_a_gateway/arduino_a_gateway.ino` y cargar en **Arduino A**.
4. Conectar ambos módulos CAN como se indica arriba y alimentar ambos Arduinos.
5. En Windows localizar el **COM del Arduino A** (no usar el COM6 del ELM327 real si es otro puerto).
6. Instalar `pyserial`: `py -m pip install pyserial`.
7. Probar (sustituir COM7 por el puerto real):

```powershell
py test_gateway.py --port COM7
```

8. Para usar el dashboard v2 existente: `py megane_dashboard_v2.py`, seleccionar el COM del Arduino A y **38400 baudios**. Cerrar previamente `test_gateway.py` y cualquier monitor serie.

## Respuestas esperadas

- `ATI` → `ELM327 SIM 1.0`
- `ATDPN` → `6`
- `0100` → `4100983B0011`
- `0120` → `4120A0000000`
- `010C` → `410C0C80` al ralentí sintético (800 rpm), variable después.
- `0105` → `41057D` (85 °C sintéticos)
- `010B` → `410B5F` (95 kPa sintéticos al ralentí)
- `0110` → caudal MAF variable
- `0123` → presión rail variable
- `0142` → `NO DATA` (no anunciado por la ECU simulada)
- `ATRV` → `12.4V` **fijo y sintético**, no una medida eléctrica.

El escenario se repite cada **30 s**: ralentí (5 s), aceleración (10 s), crucero (7 s), desaceleración (8 s). Los valores son **inventados con fines de simulación**, no curvas calibradas ni registros reales del Mégane.

## Alcance y limitaciones

- Emulación parcial: `ATZ`, `ATWS`, `ATI`, `ATE0/1`, `ATL0/1`, `ATS0/1`, `ATH0/1`, `ATSP6/0`, `ATDPN`, `ATDP`, `ATRV` y consultas `01xx`.
- La pasarela solo interpreta **respuestas ISO-TP single-frame**. No implementa ISO-TP multitrama, servicios 03/04, filtros ELM completos, identificación VIN, adaptación automática de protocolos ni todos los comandos AT.
- El servicio 03 de lectura de códigos DTC individuales **no está implementado**; el PID `0101` devuelve MIL apagada y cero DTC.
- La ECU responde a `0x7DF` (y `0x7E0`) desde `0x7E8`. No emite tráfico espontáneo.
- El gateway espera **1,1 s** por respuesta; consultas no soportadas devuelven `NO DATA`. El rendimiento no reproduce exactamente el del ELM Bluetooth real.
- `ATSP0` se acepta solo como alias de protocolo 6, sin detección automática real.
- Los mapas de PIDs son los que se documentaron previamente para el vehículo, no un mapa calculado automáticamente a partir del simulador.
- Si no se recibe ninguna respuesta, verificar alimentación, cristal 8 MHz, 500 kbit/s, cableado CAN-H/CAN-L, masa y terminaciones.

## Pruebas recomendadas

1. `ATZ`, `ATI`, `ATDPN` comprueban el enlace USB y la emulación.
2. `0100`/`0120` comprueban los mapas de disponibilidad.
3. `010C`, `0110`, `0123` comprueban decodificación y variación del escenario.
4. `0142` comprueba el tratamiento de PID no disponible.
5. Abrir dashboard, verificar indicadores, gráficas y CSV con marcas temporales.

## Referencia de API

Biblioteca MCP_CAN_lib: https://github.com/coryjfowler/MCP_CAN_lib
