# Prueba validada: dos pantallas GC9A01 con Arduino Due

## Objetivo y resultado

Controlar dos pantallas TFT circulares GC9A01 de 240 x 240 por el mismo bus SPI del Arduino Due, mostrando velocidad y RPM simuladas de forma independiente.

**Estado: FUNCIONAL, confirmado por el usuario.** Ambas pantallas funcionan con **dos resets independientes**. No se ha confirmado una duración concreta de la prueba dual ni un ensayo de frecuencias superiores. No se utiliza LVGL ni CAN en esta fase.

## Hardware

- Arduino Due, lógica de 3,3 V (GPIO no tolerantes a 5 V).
- 2 módulos GC9A01 SPI de 8 pines: VCC, GND, SCL, SDA, DC, CS, RST, BL.
- Alimentación regulada de 3,3 V con capacidad para ambos módulos y su retroiluminación, según consumo medido o especificado.
- Cables cortos y masa común.

## Cableado definitivo de la prueba

| Señal | Pantalla 1 (velocidad) | Pantalla 2 (RPM) | Arduino Due | Cable |
|---|---|---|---|---|
| VCC | VCC | VCC | 3,3 V regulados | - |
| GND | GND | GND | GND común | <span style="display:inline-block; width:12px; height:12px; background:black; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Negro |
| SCL | SCL | SCL | SCK del conector SPI de 6 pines |<span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Marron |
| SDA | SDA | SDA | MOSI del conector SPI de 6 pines |<span style="display:inline-block; width:12px; height:12px; background:red; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Rojo |
| DC | DC | DC | D7 (compartido) | <span style="display:inline-block; width:12px; height:12px; background:orange; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Naranja |
| CS | CS | - | D10 | <span style="display:inline-block; width:12px; height:12px; background:yellow; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Amarillo |
| CS | - | CS | D9 | <span style="display:inline-block; width:12px; height:12px; background:green; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Verde |
| RST | RST | - | **D6** | <span style="display:inline-block; width:12px; height:12px; background:blue; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Azul |
| RST | - | RST | **D5** | <span style="display:inline-block; width:12px; height:12px; background:blue; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Azul |

**Precauciones:**

- En Due, MOSI y SCK están en el conector SPI de 6 pines, no en D11/D13 del Uno.
- Los dos `CS` deben permanecer en alto cuando su pantalla no está seleccionada.
- Los resets **no** están compartidos: D6 y D5. Esto evita reiniciar accidentalmente la primera pantalla al inicializar la segunda.
- Todas las masas, incluida la fuente externa si se utiliza, deben estar conectadas. No unir directamente dos salidas reguladas de 3,3 V.
- No se necesita TXS0108E; no aplicar 5 V a las entradas de la pantalla ni a los GPIO del Due.

## Software

Arduino IDE con paquete `Arduino SAM Boards (32-bits ARM Cortex-M3)` y placa `Arduino Due (Programming Port)`; bibliotecas `Adafruit GFX Library`, `Adafruit GC9A01A` y `SPI`.

### Sketch completo

```cpp
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

#define TFT1_CS   10
#define TFT2_CS    9
#define TFT_DC     7
#define TFT1_RST   6
#define TFT2_RST   5
#define SPI_FREQ   1000000UL

Adafruit_GC9A01A tft1(TFT1_CS, TFT_DC, TFT1_RST);
Adafruit_GC9A01A tft2(TFT2_CS, TFT_DC, TFT2_RST);

uint32_t lastUpdate = 0;
uint16_t speed = 0;
uint16_t rpm = 0;

void initDisplays() {
  Serial.println("Inicializando GC9A01 #1");
  tft1.begin(SPI_FREQ);
  tft1.setRotation(0);
  Serial.println("Inicializando GC9A01 #2");
  tft2.begin(SPI_FREQ);
  tft2.setRotation(0);
}

void drawSpeedometer() {
  tft1.fillScreen(GC9A01A_BLACK);
  tft1.drawCircle(120, 120, 115, GC9A01A_CYAN);
  tft1.drawCircle(120, 120, 110, GC9A01A_BLUE);
  tft1.setTextColor(GC9A01A_WHITE);
  tft1.setTextSize(2);
  tft1.setCursor(85, 55);
  tft1.print("SPEED");
  tft1.setTextColor(GC9A01A_CYAN);
  tft1.setCursor(90, 175);
  tft1.print("km/h");
}

void drawTachometer() {
  tft2.fillScreen(GC9A01A_BLACK);
  tft2.drawCircle(120, 120, 115, GC9A01A_YELLOW);
  tft2.drawCircle(120, 120, 110, GC9A01A_RED);
  tft2.setTextColor(GC9A01A_WHITE);
  tft2.setTextSize(2);
  tft2.setCursor(100, 55);
  tft2.print("RPM");
  tft2.setTextColor(GC9A01A_YELLOW);
  tft2.setCursor(75, 175);
  tft2.print("rev/min");
}

void updateSpeed(uint16_t value) {
  tft1.fillRect(45, 100, 150, 55, GC9A01A_BLACK);
  tft1.setTextColor(GC9A01A_WHITE);
  tft1.setTextSize(4);
  if (value < 10) tft1.setCursor(108, 110);
  else if (value < 100) tft1.setCursor(84, 110);
  else tft1.setCursor(60, 110);
  tft1.print(value);
}

void updateRPM(uint16_t value) {
  tft2.fillRect(35, 100, 170, 55, GC9A01A_BLACK);
  tft2.setTextColor(GC9A01A_YELLOW);
  tft2.setTextSize(3);
  if (value < 1000) tft2.setCursor(85, 115);
  else tft2.setCursor(65, 115);
  tft2.print(value);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  // Desactivar los dos CS antes de inicializar SPI
  digitalWrite(TFT1_CS, HIGH);
  digitalWrite(TFT2_CS, HIGH);
  pinMode(TFT1_CS, OUTPUT);
  pinMode(TFT2_CS, OUTPUT);
  Serial.println("DUAL GC9A01 - ARDUINO DUE");
  initDisplays();
  drawSpeedometer();
  drawTachometer();
  updateSpeed(speed);
  updateRPM(rpm);
  lastUpdate = millis();
  Serial.println("Dashboard iniciado");
}

void loop() {
  uint32_t now = millis();
  if (now - lastUpdate >= 1000) {
    lastUpdate = now;
    speed += 10;
    rpm += 250;
    if (speed > 220) speed = 0;
    if (rpm > 6000) rpm = 0;
    updateSpeed(speed);
    updateRPM(rpm);
    Serial.print("Speed: ");
    Serial.print(speed);
    Serial.print(" km/h | RPM: ");
    Serial.println(rpm);
  }
}
```

## Comportamiento esperado y verificado

- Pantalla 1: `SPEED`, círculos cian/azul, valor de velocidad entre 0 y 220 km/h, incremento de 10 cada segundo.
- Pantalla 2: `RPM`, círculos amarillo/rojo, valor de revoluciones entre 0 y 6000, incremento de 250 cada segundo.
- Monitor serie a 115200 baudios con ambos valores.
- **Confirmación real:** el usuario indica que ambas pantallas funcionan con RST1=D6 y RST2=D5.

## Comprobaciones para futuras repeticiones

1. Desconectar alimentación antes de modificar cableado.
2. Verificar GND común y alimentación de 3,3 V bajo carga.
3. Comprobar CS1=D10, CS2=D9, RST1=D6 y RST2=D5.
4. Cargar el sketch y verificar ambos displays durante 5-10 minutos.
5. Si se desea, aumentar SPI gradualmente de 1 MHz a 4 MHz y luego 8 MHz, repitiendo la prueba. **Estas velocidades mayores no están validadas.**

## Siguiente etapa

Diseñar escalas, arcos y agujas de velocímetro/tacómetro; después integrar adquisición CAN. El destino final del dashboard será un ESP32-S3 con dos GC9A01 y CAN. Esta prueba no incluye todavía MCP2515/TJA1050 ni lectura OBD-II.
