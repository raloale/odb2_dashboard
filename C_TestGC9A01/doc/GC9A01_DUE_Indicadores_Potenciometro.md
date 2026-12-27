# Iteración: indicadores circulares GC9A01 con Arduino Due y potenciómetro

## Objetivo y estado

Evolución del montaje **ya validado** de dos pantallas GC9A01 de 240 × 240 en Arduino Due. Esta versión añade indicadores circulares de velocidad y RPM, con arcos de progreso y valores centrales.

- **Pantalla 1 (velocidad):** lectura de potenciómetro lineal de 10 kΩ conectado a A0; escala de 0 a 220 km/h.
- **Pantalla 2 (RPM):** simulación automática entre 0 y 6000 RPM.
- **Estado:** código propuesto, **pendiente de probar** con potenciómetro y nuevos indicadores. El montaje dual anterior sí fue confirmado funcional.
- Biblioteca gráfica: `Adafruit_GFX` + `Adafruit_GC9A01A`, sin LVGL.

## Conexiones

| Elemento | Arduino Due |
|---|---|
| GC9A01 #1 SCL / SDA | SCK / MOSI del conector SPI de 6 pines |
| GC9A01 #2 SCL / SDA | Los mismos SCK / MOSI |
| DC de ambas | D7 |
| CS pantalla velocidad | D10 |
| CS pantalla RPM | D9 |
| RST pantalla velocidad | D6 |
| RST pantalla RPM | D5 |
| VCC pantallas | 3,3 V regulados |
| GND pantallas | GND común |
| BL | Según circuito y consumo de los módulos |
| Potenciómetro extremo 1 | 3,3 V |
| Potenciómetro cursor | A0 |
| Potenciómetro extremo 3 | GND |

**Seguridad:** el Due y sus entradas analógicas **no toleran 5 V**. Alimentar el potenciómetro solo a 3,3 V, compartir GND con las pantallas y verificar capacidad de la fuente para las retroiluminaciones.

## Parámetros

| Parámetro | Valor |
|---|---|
| SPI propuesto | 4 MHz (volver a 1 MHz si hay inestabilidad) |
| Periodo de actualización objetivo | 100 ms |
| Resolución ADC | 12 bits (0–4095) |
| Filtro velocidad | EMA: 0,85 anterior + 0,15 nueva lectura |
| Escala angular | 270° desde 135° |
| Segmentos del arco | 90 |
| Simulación RPM | ±50 RPM cada 100 ms |

## Código completo para Arduino Due

```cpp
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <math.h>

#define TFT1_CS    10
#define TFT2_CS     9
#define TFT_DC      7
#define TFT1_RST    6
#define TFT2_RST    5
#define POT_PIN     A0
#define SPI_FREQ    4000000UL
#define UPDATE_MS   100

Adafruit_GC9A01A tftSpeed(TFT1_CS, TFT_DC, TFT1_RST);
Adafruit_GC9A01A tftRPM(TFT2_CS, TFT_DC, TFT2_RST);

#define COL_BLACK   0x0000
#define COL_WHITE   0xFFFF
#define COL_GRAY    0x4208
#define COL_DGRAY   0x2104
#define COL_CYAN    0x07FF
#define COL_BLUE    0x001F
#define COL_YELLOW  0xFFE0
#define COL_ORANGE  0xFD20
#define COL_RED     0xF800

#define CX          120
#define CY          120
#define ARC_R1       94
#define ARC_R2      106
#define START_ANGLE 135
#define ARC_DEGREES 270
#define SEGMENTS     90

uint32_t lastUpdate = 0;
uint32_t lastSerial = 0;
float filteredADC = 0;
int speed = 0;
int rpm = 0;
int lastSpeed = -1;
int lastRPM = -1;
int lastSpeedSegments = 0;
int lastRPMSegments = 0;
int rpmDirection = 1;

void polarPoint(float angle, int radius, int &x, int &y) {
    float rad = angle * PI / 180.0f;
    x = CX + round(cos(rad) * radius);
    y = CY + round(sin(rad) * radius);
}

void drawArcSegment(Adafruit_GC9A01A &tft, int index, uint16_t color) {
    float angle = START_ANGLE + (float)index * ARC_DEGREES / SEGMENTS;
    int x1, y1, x2, y2;
    polarPoint(angle, ARC_R1, x1, y1);
    polarPoint(angle, ARC_R2, x2, y2);
    tft.drawLine(x1, y1, x2, y2, color);
}

void drawScale(Adafruit_GC9A01A &tft, int maxValue, uint16_t color) {
    (void)maxValue;
    for (int i = 0; i <= 10; i++) {
        float angle = START_ANGLE + (float)i * ARC_DEGREES / 10;
        int x1, y1, x2, y2;
        polarPoint(angle, 79, x1, y1);
        polarPoint(angle, 88, x2, y2);
        tft.drawLine(x1, y1, x2, y2, color);
    }
    for (int i = 0; i <= SEGMENTS; i++) {
        drawArcSegment(tft, i, COL_DGRAY);
    }
}

void updateArc(Adafruit_GC9A01A &tft, int value, int maxValue,
               int &previousSegments, uint16_t color) {
    value = constrain(value, 0, maxValue);
    int segments = (long)value * SEGMENTS / maxValue;
    if (segments > previousSegments) {
        for (int i = previousSegments; i < segments; i++)
            drawArcSegment(tft, i, color);
    } else if (segments < previousSegments) {
        for (int i = segments; i < previousSegments; i++)
            drawArcSegment(tft, i, COL_DGRAY);
    }
    previousSegments = segments;
}

void drawValue(Adafruit_GC9A01A &tft, int value,
               int &previousValue, uint16_t color, uint8_t textSize) {
    if (value == previousValue) return;
    previousValue = value;
    tft.fillRect(35, 102, 170, 52, COL_BLACK);
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);
    int16_t x1, y1;
    uint16_t w, h;
    tft.setTextSize(textSize);
    tft.getTextBounds(buffer, 0, 0, &x1, &y1, &w, &h);
    int x = CX - w / 2;
    tft.setCursor(x, 113);
    tft.setTextColor(color);
    tft.print(buffer);
}

void initSpeedometer() {
    tftSpeed.fillScreen(COL_BLACK);
    drawScale(tftSpeed, 220, COL_CYAN);
    tftSpeed.setTextSize(2);
    tftSpeed.setTextColor(COL_WHITE);
    tftSpeed.setCursor(85, 55);
    tftSpeed.print("SPEED");
    tftSpeed.setTextColor(COL_CYAN);
    tftSpeed.setCursor(90, 175);
    tftSpeed.print("km/h");
    tftSpeed.setTextSize(1);
    tftSpeed.setTextColor(COL_GRAY);
    tftSpeed.setCursor(32, 192);
    tftSpeed.print("0");
    tftSpeed.setCursor(194, 192);
    tftSpeed.print("220");
}

void initTachometer() {
    tftRPM.fillScreen(COL_BLACK);
    drawScale(tftRPM, 6000, COL_YELLOW);
    tftRPM.setTextSize(2);
    tftRPM.setTextColor(COL_WHITE);
    tftRPM.setCursor(100, 55);
    tftRPM.print("RPM");
    tftRPM.setTextColor(COL_YELLOW);
    tftRPM.setCursor(72, 175);
    tftRPM.print("rev/min");
    tftRPM.setTextSize(1);
    tftRPM.setTextColor(COL_GRAY);
    tftRPM.setCursor(32, 192);
    tftRPM.print("0");
    tftRPM.setCursor(190, 192);
    tftRPM.print("6000");
}

int readSpeed() {
    int raw = analogRead(POT_PIN);
    filteredADC = filteredADC * 0.85f + raw * 0.15f;
    int value = round(filteredADC * 220.0f / 4095.0f);
    return constrain(value, 0, 220);
}

int simulateRPM() {
    rpm += rpmDirection * 50;
    if (rpm >= 6000) { rpm = 6000; rpmDirection = -1; }
    if (rpm <= 0) { rpm = 0; rpmDirection = 1; }
    return rpm;
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("DUAL GC9A01 DASHBOARD");
    digitalWrite(TFT1_CS, HIGH);
    digitalWrite(TFT2_CS, HIGH);
    pinMode(TFT1_CS, OUTPUT);
    pinMode(TFT2_CS, OUTPUT);
    analogReadResolution(12);
    filteredADC = analogRead(POT_PIN);
    Serial.println("Inicializando pantallas");
    tftSpeed.begin(SPI_FREQ);
    tftRPM.begin(SPI_FREQ);
    tftSpeed.setRotation(0);
    tftRPM.setRotation(0);
    initSpeedometer();
    initTachometer();
    speed = readSpeed();
    updateArc(tftSpeed, speed, 220, lastSpeedSegments, COL_CYAN);
    drawValue(tftSpeed, speed, lastSpeed, COL_WHITE, 4);
    updateArc(tftRPM, rpm, 6000, lastRPMSegments, COL_ORANGE);
    drawValue(tftRPM, rpm, lastRPM, COL_YELLOW, 3);
    lastUpdate = millis();
    Serial.println("Dashboard iniciado");
}

void loop() {
    uint32_t now = millis();
    if (now - lastUpdate >= UPDATE_MS) {
        lastUpdate = now;
        speed = readSpeed();
        int currentRPM = simulateRPM();
        updateArc(tftSpeed, speed, 220, lastSpeedSegments, COL_CYAN);
        drawValue(tftSpeed, speed, lastSpeed, COL_WHITE, 4);
        updateArc(tftRPM, currentRPM, 6000, lastRPMSegments, COL_ORANGE);
        drawValue(tftRPM, currentRPM, lastRPM, COL_YELLOW, 3);
    }
    if (now - lastSerial >= 1000) {
        lastSerial = now;
        Serial.print("ADC=");
        Serial.print(analogRead(POT_PIN));
        Serial.print(" SPEED=");
        Serial.print(speed);
        Serial.print(" RPM=");
        Serial.println(rpm);
    }
}
```

## Conversión del ADC a velocidad

`velocidad = round(ADC_filtrado × 220 / 4095)`.

| Tensión aproximada en A0 | ADC (12 bits) | Velocidad aproximada |
|---|---:|---:|
| 0 V | 0 | 0 km/h |
| 0,825 V | 1024 | 55 km/h |
| 1,65 V | 2048 | 110 km/h |
| 2,475 V | 3071 | 165 km/h |
| 3,3 V | 4095 | 220 km/h |

El filtro exponencial suaviza ruido y variaciones del cursor. Las RPM se simulan con incrementos/decrementos de 50 cada 100 ms (500 RPM/s).

## Validación pendiente

1. Conectar potenciómetro a 3,3 V, A0 y GND, sin aplicar 5 V.
2. Comprobar que el valor de velocidad responde al giro del cursor y que el arco cian crece/disminuye.
3. Comprobar que el tacómetro sube y baja automáticamente entre 0 y 6000 RPM.
4. Vigilar parpadeos y monitor serie a 115200 baudios (`ADC`, `SPEED`, `RPM`).
5. Si hay errores gráficos, bajar `SPI_FREQ` de 4 MHz a **1 MHz**, valor validado en la prueba dual anterior.

**Siguiente iteración propuesta:** agujas radiales, escalas numéricas, zona roja y colores dinámicos, antes de integrar datos CAN reales.
