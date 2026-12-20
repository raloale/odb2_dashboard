# Proyecto: dashboard OBD-II para Renault Mégane II 1.5 dCi (2008)

## 1. Objetivo y decisiones

Construir un dashboard de parámetros de la ECU en tiempo real, inicialmente mediante un **ELM327 Bluetooth conectado a Windows 11**, y posteriormente mediante **Arduino Uno R3 + MCP2515 + TJA1050**. Separar adquisición, decodificación, visualización y registro para poder cambiar de interfaz sin rehacer el dashboard.

**Configuración confirmada:**

| Elemento | Dato |
|---|---|
| Vehículo | Renault Mégane II, 1.5 dCi, año 2008 |
| Protocolo OBD-II | ISO 15765-4 CAN, ID de 11 bits, 500 kbit/s |
| ELM327 | Bluetooth, se identifica como `ELM327 v2.1` (identificación reportada, no certificación de autenticidad) |
| Windows | Windows 11 |
| Puerto serie funcional | `COM6`, 38400 baudios |
| Microcontrolador previsto | Arduino Uno R3 |
| Controlador CAN | MCP2515, cristal de 8 MHz |
| Transceptor CAN | TJA1050 |
| Interfaz gráfica | Python, PySide6 y PyQtGraph |

## 2. Arquitectura

**Etapa validada:** ECU → OBD-II → ELM327 Bluetooth → puerto COM6 → Python → PySide6 → CSV.

**Etapa futura:** ECU → CAN-H/CAN-L → TJA1050 → MCP2515 → SPI → Arduino Uno → USB serie → Python → mismo dashboard.

El **MCP2515** gestiona tramas, identificadores, arbitraje, CRC, errores, filtros e interrupciones CAN; se comunica con Arduino por SPI. El **TJA1050** convierte las señales digitales TXCAN/RXCAN a señales físicas diferenciales CAN-H/CAN-L y viceversa. El MCP2515 por sí solo no se conecta directamente al bus diferencial. El ELM327 añade la capa de comandos AT y consultas OBD-II; con MCP2515 habrá que implementar el intercambio OBD y, para mensajes largos, ISO-TP.

### Cableado previsto Arduino Uno R3 ↔ módulo MCP2515/TJA1050

| Módulo | Arduino Uno |
|---|---|
| VCC | 5 V (solo si el módulo admite alimentación y lógica de 5 V) |
| GND | GND |
| CS | D10 |
| SO / MISO | D12 |
| SI / MOSI | D11 |
| SCK | D13 |
| INT | D2 |

Conector OBD-II: pin **6 CAN-H**, **14 CAN-L**, **5 masa de señal** (comprobar masa y cableado); pin **16 +12 V** del vehículo, **no conectar directamente** al módulo de 5 V. Alimentar inicialmente Arduino por USB. Revisar la resistencia de terminación de 120 Ω que traen muchos módulos: no añadir una tercera terminación a un bus ya terminado. Hacer las primeras pruebas en modo `listen-only` y con el vehículo estacionado.

## 3. Comunicación CAN y OBD-II

Configuración del MCP2515 prevista: `CAN_500KBPS`, `MCP_8MHZ`, identificadores estándar de 11 bits. Para RPM, petición funcional `0x7DF` con datos `02 01 0C 00 00 00 00 00`; respuestas habituales de ECU en `0x7E8`–`0x7EF`. La lectura activa debe iniciarse tras verificar cableado y bus. No asumir que las tramas propietarias Renault estén disponibles en el conector OBD-II.

El modo pasivo permite escuchar CAN sin transmitir, pero puede haber poco o ningún tráfico espontáneo en el conector de diagnóstico. Para respuestas OBD largas se requiere ISO-TP (no basta con leer una sola trama CAN).

## 4. PIDs anunciados por la ECU

Se ejecutó un detector con `0100` y `0120`; respuestas reales:

- `0100` → `4100983B0011` (mapa `983B0011`)
- `0120` → `4120A0000000` (mapa `A0000000`)

La ECU anunció **12 PIDs**, de los cuales uno (`20`) es un indicador de disponibilidad del siguiente bloque y no un sensor de medida. El resultado de la detección es:

| PID | Función |
|---|---|
| `01` | Estado MIL y número de DTC |
| `04` | Carga calculada |
| `05` | Temperatura refrigerante |
| `0B` | Presión absoluta MAP |
| `0C` | RPM |
| `0D` | Velocidad |
| `0F` | Temperatura de admisión |
| `10` | Caudal de aire MAF |
| `1C` | Estándar OBD |
| `20` | Mapa de disponibilidad 21–40 |
| `21` | Distancia con MIL encendido |
| `23` | Presión absoluta del rail |

El mapa `0120` no anuncia `0140`; no se siguió consultando bloques posteriores. No aparecen anunciados, entre otros, `0111` acelerador, `012C/012D` EGR, `0133` barométrica, `0142` tensión ECU, `015C` temperatura aceite o `015E` caudal combustible. **Esto solo describe el modo OBD-II estándar; no excluye parámetros propietarios Renault.**

### Decodificación de parámetros principales

- RPM (`010C`): `(256*A+B)/4` rpm.
- Temperatura refrigerante (`0105`) y admisión (`010F`): `A-40` °C.
- MAP (`010B`): `A` kPa, presión **absoluta**.
- MAF (`0110`): `(256*A+B)/100` g/s.
- Carga (`0104`): `100*A/255` %.
- Rail (`0123`): `10*(256*A+B)` kPa = `(256*A+B)/10` bar.
- Velocidad (`010D`): `A` km/h.
- MIL/DTC (`0101`): bit 7 de A indica MIL, bits 0–6 de A indican número de DTC.
- Distancia con MIL (`0121`): `256*A+B` km.
- `ATRV`: tensión reportada por el **adaptador ELM327**, no necesariamente tensión interna ECU.

Para presión de turbo relativa: `boost = MAP - presión atmosférica`, si se conoce esta última. No usar un valor atmosférico supuesto como medida real.

## 5. Dashboard en Python

Se desarrollaron dos versiones en un único archivo:

- **v1:** `megane_dashboard.py`. Instrumentación RPM/velocidad, tarjetas de temperatura, MAP, carga, tensión, gráficas de tiempo, log ELM, registro CSV, conexión COM en hilo independiente.
- **v2:** `megane_dashboard_v2.py`. Añade MAF, presión rail, MIL, recuento DTC, distancia con MIL y pestaña de inyección/admisión con gráficas de rail, MAF y carga, y relaciones RPM/rail, RPM/MAF, MAP/MAF. El recuento DTC **no equivale a leer los códigos individuales** (para ello hace falta servicio 03).

Dependencias: `pip install PySide6 pyqtgraph pyserial`. Ejecución: `python megane_dashboard_v2.py`. Elegir `COM6`, `38400`, pulsar **Conectar**. La adquisición consulta PIDs secuencialmente: la frecuencia depende del ELM327 y la ECU, no es una tasa garantizada. El CSV registra `timestamp,sensor,value,unit`, con milisegundos. La pestaña Diagnóstico muestra los comandos y respuestas originales. No se debe abrir COM6 simultáneamente desde el dashboard y otro script.

**Estado de verificación:** se comprobó sintaxis de los scripts, pero no se validó en este entorno la interfaz gráfica con PySide6 ni la adquisición real de v2; debe probarse en Windows 11. Los PIDs anunciados pueden devolver `NO DATA` o valores no disponibles en ciertas condiciones.

## 6. Mejoras pendientes

1. Probar v2 con el ELM327 real, especialmente `0110` (MAF) y `0123` (rail), y verificar unidades y rangos.
2. Activar solo los PIDs disponibles y permitir configurar prioridades/cadencias de consulta para no saturar el adaptador.
3. Leer y decodificar códigos de avería mediante servicio 03, sin borrar DTC.
4. Alarmas configurables de temperatura, presión y tensión, con umbrales específicos y no supuestos.
5. Reproducción de sesiones CSV y exportación/análisis posterior.
6. Desarrollar firmware Arduino MCP2515 con recepción pasiva y luego OBD-II activo, integrándolo mediante una interfaz de adquisición común.

## 7. Archivos relacionados

- `test_elm327.py`: prueba manual de comandos AT y PIDs.
- `detect_pids_elm327.py`: detector de mapas de PIDs.
- `pids_detectados.json`: evidencia de los mapas y lista de PIDs detectados.
- `megane_dashboard.py`: primera versión.
- `megane_dashboard_v2.py`: segunda versión.
- `pruebas_elm327_megane.md`: documentación detallada de conexión, pruebas y resultados.
