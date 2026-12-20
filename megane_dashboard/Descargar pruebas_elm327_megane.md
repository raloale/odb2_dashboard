# Pruebas de ELM327 Bluetooth con Renault Mégane II 1.5 dCi (2008)

## 1. Entorno

| Elemento | Valor comprobado |
|---|---|
| Vehículo | Renault Mégane II 1.5 dCi, 2008 |
| Adaptador | ELM327 Bluetooth, informa `ELM327 v2.1` |
| App de contraste | Car Scanner en Android |
| Equipo de pruebas | Portátil Windows 11 |
| Puerto Bluetooth SPP | `COM6`, saliente |
| Velocidad serie | `38400` baudios |
| Protocolo ECU | ISO 15765-4 CAN, 11 bits, 500 kbit/s |
| Código ELM | Protocolo `6` |
| Fecha de detección de PIDs | `2026-12-17T19:19:35` |

## 2. Configuración Bluetooth en Windows 11

Inicialmente Windows emparejaba el ELM327 pero no mostraba puerto COM. Se resolvió mediante el diálogo de configuración Bluetooth:

1. Conectar el ELM327 al OBD-II y poner el contacto.
2. Desconectar Car Scanner y, si procede, desactivar temporalmente el Bluetooth del teléfono para liberar el adaptador.
3. Emparejar el dispositivo en Windows 11 (PIN habitual `1234` o `0000`, si se solicita).
4. Abrir `Win + R` → `control bthprops.cpl` (alternativa: Configuración → Bluetooth y dispositivos → Dispositivos → Más opciones de Bluetooth).
5. En **Puertos COM**, seleccionar **Agregar → Saliente (el equipo inicia la conexión)** y elegir el ELM327.
6. Se obtuvo el puerto `COM6`. Para listar puertos:

```powershell
python -m serial.tools.list_ports -v
```

Se observó inicialmente `PermissionError(13, 'Acceso denegado.', None, 5)` al abrir `COM6`. Tras revisar la asignación/ocupación del puerto, una ejecución posterior abrió COM6 correctamente. Este error ocurre antes de comunicarse con la ECU; no indica fallo del protocolo CAN. Cerrar otros monitores serie o scripts si reaparece.

## 3. Prueba serie inicial y sincronización

Instalar biblioteca:

```powershell
python -m pip install pyserial
```

La primera prueba abrió el puerto, pero mostraba respuestas desfasadas, como `>LM327 v2.1`, `>K` y `>1 0C 0C 84`. El motivo probable era la lectura incorrecta del terminador `>` y restos de respuestas anteriores.

Se corrigió el lector para enviar `comando + '\r'`, esperar el prompt `>`, sincronizar después de `ATZ`, limpiar el búfer antes de cada comando y mostrar `repr()` de la respuesta completa.

## 4. Transcripción real de la prueba corregida

```text
>>> ATZ
'ATZ\r\r\rELM327 v2.1\r\r>'

>>> ATE0
'ATE0\rOK\r\r>'

>>> ATL0
'OK\r\r>'

>>> ATS0
'OK\r\r>'

>>> ATH0
'OK\r\r>'

>>> ATI
'ELM327 v2.1\r\r>'

>>> ATSP6
'OK\r\r>'

>>> ATDPN
'6\r\r>'

>>> 010C
'410C0C7C\r\r>'

>>> 0105
'410573\r\r>'

>>> 010B
'410B5B\r\r>'

>>> ATRV
'14.9V\r\r>'
```

### Decodificación

| Comando | Respuesta | Interpretación |
|---|---|---|
| `ATZ` / `ATI` | `ELM327 v2.1` | Identificación reportada por adaptador |
| `ATSP6` | `OK` | Selecciona ISO 15765-4 CAN, 11 bits, 500 kbit/s |
| `ATDPN` | `6` | Confirma protocolo seleccionado |
| `010C` | `410C0C7C` | `(0x0C*256+0x7C)/4` = **799 rpm** |
| `0105` | `410573` | `0x73-40` = **75 °C** |
| `010B` | `410B5B` | `0x5B` = **91 kPa absolutos** |
| `ATRV` | `14.9V` | **14,9 V** medidos/reportados por el ELM327 |

Estos son **valores medidos en esa sesión**, no constantes ni datos sintéticos. La lectura de RPM es coherente con ralentí. `ATRV` no sustituye al PID de tensión interna ECU `0142`.

## 5. Detección de PIDs soportados

Se preparó `detect_pids_elm327.py`, que interroga los mapas de disponibilidad de modo 01 y continúa solo si se anuncia el siguiente bloque.

Ejecutar con el dashboard cerrado:

```powershell
python detect_pids_elm327.py --port COM6 --baud 38400
```

El archivo de resultados adjuntado por el usuario, `pids_detectados.json`, contiene:

```json
{
  "timestamp": "2026-12-17T19:19:35",
  "port": "COM6",
  "baud": 38400,
  "protocol": "6",
  "queries": {
    "0100": {"raw": "4100983B0011\r\r>", "bitmaps": ["983B0011"]},
    "0120": {"raw": "4120A0000000\r\r>", "bitmaps": ["A0000000"]}
  },
  "warnings": []
}
```

**PIDs anunciados:**

| PID | Petición | Parámetro |
|---|---|---|
| 01 | `0101` | Estado MIL y número de DTC |
| 04 | `0104` | Carga calculada |
| 05 | `0105` | Temperatura refrigerante |
| 0B | `010B` | Presión MAP |
| 0C | `010C` | RPM |
| 0D | `010D` | Velocidad |
| 0F | `010F` | Temperatura admisión |
| 10 | `0110` | Caudal MAF |
| 1C | `011C` | Estándar OBD |
| 20 | `0120` | Mapa de disponibilidad del siguiente bloque |
| 21 | `0121` | Distancia con MIL encendido |
| 23 | `0123` | Presión absoluta del rail |

En total, **12 PIDs anunciados**, incluyendo el indicador de continuidad `20`; los mapas de disponibilidad `0100` y `0120` son consultas de descubrimiento. El bit de continuidad para `0140` no está activado en `A0000000`, por lo que se detuvo la exploración. No hubo advertencias en el informe.

### Fórmulas relevantes para próximas pruebas

| PID | Cálculo | Unidad |
|---|---|---|
| `0104` | `100*A/255` | % |
| `010D` | `A` | km/h |
| `010F` | `A-40` | °C |
| `0110` | `(256*A+B)/100` | g/s |
| `0121` | `256*A+B` | km |
| `0123` | `(256*A+B)/10` | bar |

La detección por mapa **no verifica todavía una respuesta numérica válida** para cada PID anunciado. Conviene consultar `0110` y `0123` individualmente y contrastar sus magnitudes en ralentí y bajo carga segura.

## 6. Repetición y diagnóstico

- Si `COM6` devuelve **Acceso denegado**: cerrar dashboard, terminales serie y otros scripts; confirmar que es puerto **saliente**.
- Si hay respuestas que comienzan con `>` o faltan caracteres: sincronizar el lector con el prompt `>` y esperar a que termine cada respuesta antes de enviar otro comando.
- Si `NO DATA`: el PID puede no estar disponible en ese estado, aunque esté anunciado, o la comunicación puede fallar.
- Si `UNABLE TO CONNECT`: revisar contacto, emparejamiento, protocolo y enlace con la ECU.
- Si hay respuestas incompletas: registrar la respuesta cruda, ampliar timeout y evitar consultas simultáneas.
- `38400` baudios es la velocidad del enlace serie virtual; **500 kbit/s** es la velocidad del bus CAN del vehículo.

## 7. Próximos ensayos sugeridos

1. Validar respuestas de `0110` (MAF), `0123` (rail), `0104` (carga), `0101` (MIL) y `0121` (distancia).
2. Comparar los valores con Car Scanner, con el vehículo estacionado.
3. Medir latencia por consulta y ajustar prioridades del dashboard.
4. Probar registro CSV en `megane_dashboard_v2.py` y comprobar marcas temporales.
5. Para códigos DTC individuales, utilizar servicio OBD-II `03` (lectura), sin ejecutar comandos de borrado.

> **Seguridad:** realizar pruebas estacionado y sin manipular el ordenador mientras se conduce. Las consultas documentadas son de lectura; no se ha enviado ningún comando de modificación o borrado de la ECU.
