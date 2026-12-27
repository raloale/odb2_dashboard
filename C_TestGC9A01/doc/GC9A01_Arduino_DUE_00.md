# Prueba GC9A01 con Arduino Due (SPI directo a 3,3 V)

## Objetivo y resultado

Validar una pantalla circular GC9A01 de 240 x 240 con el Arduino Due, sin conversor de niveles. **Resultado confirmado por el usuario:** montaje funcionando correctamente durante mas de 5 minutos, con el sketch de colores y contador. Frecuencia SPI inicial: 1 MHz. No se ha probado todavia la segunda pantalla ni CAN.

## Material

- Arduino Due (GPIO de 3,3 V, **no tolerantes a 5 V**).
- Pantalla GC9A01 SPI de 8 pines: VCC, GND, SCL, SDA, DC, CS, RST y BL.
- Arduino IDE con paquete `Arduino SAM Boards (32-bits ARM Cortex-M3)`.
- Bibliotecas `Adafruit GFX Library`, `Adafruit GC9A01A` y `SPI`.

## Cableado

| GC9A01 | Arduino Due |
|---|---|
| VCC | 3,3 V regulados |
| GND | GND comun |
| SCL | SCK del conector SPI de 6 pines |
| SDA | MOSI del conector SPI de 6 pines |
| DC | D7 |
| CS | D10 |
| RST | D6 |
| BL | Segun requisitos del modulo, tras verificar consumo/circuito |

**Atencion:** en Due, SCK y MOSI se toman del conector SPI de 6 pines, **no** de D13 y D11 como en Uno. No se usa TXS0108E. Si hay fuente externa de 3,3 V, compartir GND y no unir en paralelo dos salidas de alimentacion regulada.

## Sketch completo

```cpp
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

#define TFT_CS 10
#define TFT_DC 7
#define TFT_RST 6
#define SPI_FREQ 1000000UL

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
uint32_t lastUpdate = 0;
uint32_t counter = 0;

void testColors() {
  Serial.println("ROJO");
  tft.fillScreen(GC9A01A_RED); delay(1000);
  Serial.println("VERDE");
  tft.fillScreen(GC9A01A_GREEN); delay(1000);
  Serial.println("AZUL");
  tft.fillScreen(GC9A01A_BLUE); delay(1000);
  Serial.println("BLANCO");
  tft.fillScreen(GC9A01A_WHITE); delay(1000);
  Serial.println("NEGRO");
  tft.fillScreen(GC9A01A_BLACK); delay(500);
}

void drawDashboard() {
  tft.fillScreen(GC9A01A_BLACK);
  tft.drawCircle(120, 120, 115, GC9A01A_CYAN);
  tft.drawCircle(120, 120, 110, GC9A01A_BLUE);
  tft.setTextColor(GC9A01A_WHITE);
  tft.setTextSize(2);
  tft.setCursor(52, 65); tft.print("ARDUINO");
  tft.setCursor(95, 90); tft.print("DUE");
  tft.setTextColor(GC9A01A_YELLOW);
  tft.setCursor(65, 125); tft.print("SPI TEST");
}

void updateCounter() {
  ++counter;
  tft.fillRect(55, 155, 135, 35, GC9A01A_BLACK);
  tft.setTextColor(GC9A01A_GREEN);
  tft.setTextSize(3);
  tft.setCursor(80, 160);
  tft.print(counter);
  Serial.print("Contador: ");
  Serial.println(counter);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  digitalWrite(TFT_CS, HIGH);
  pinMode(TFT_CS, OUTPUT);
  Serial.println("GC9A01 - ARDUINO DUE");
  tft.begin(SPI_FREQ);
  tft.setRotation(0);
  testColors();
  drawDashboard();
  lastUpdate = millis();
  Serial.println("Dashboard iniciado");
}

void loop() {
  uint32_t now = millis();
  if (now - lastUpdate >= 1000) {
    lastUpdate = now;
    updateCounter();
  }
}
```

## Ejecucion y validacion

1. En Arduino IDE seleccionar **Arduino Due (Programming Port)** y conectar el USB al puerto de programacion.
2. Verificar alimentacion a 3,3 V y masa comun.
3. Cargar el sketch y abrir monitor serie a 115200 baudios.
4. Comprobar rojo, verde, azul, blanco y negro; despues los circulos y el contador cada segundo.
5. Dejar funcionando al menos 5-10 minutos. El usuario ya ha confirmado mas de 5 minutos sin incidencias.
6. Solo despues de estabilizar el montaje, probar opcionalmente `SPI_FREQ` a 4 MHz y 8 MHz, verificando integridad de imagen.

## Siguiente fase (pendiente)

Conectar segunda GC9A01 al mismo MOSI y SCK, compartir DC y RST si el montaje lo permite y asignar CS independiente (por ejemplo D9). Validar ambas antes de incorporar MCP2515/TJA1050 y los indicadores de velocidad/RPM.

## Interpretacion del resultado

El Due funciona sin TXS0108E y con referencia de masa comun. Esto valida pantalla y SPI a 3,3 V, pero **no demuestra** que el TXS0108E del montaje Uno estuviera defectuoso: el usuario sospecha que faltaba la conexion GND comun en aquella prueba.
