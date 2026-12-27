#include <Arduino.h>
#include <CommandConsole.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <math.h>

// ==========================================
// CONFIGURACION
// ==========================================

#define TFT1_CS 10
#define TFT2_CS 9

#define TFT_DC 7
#define TFT1_RST 6
#define TFT2_RST 5

#define POT_PIN     A0

#define SPI_FREQ 1000000UL
#define UPDATE_MS   100

// Dos pantallas SPI independientes
Adafruit_GC9A01A tftSpeed(
    TFT1_CS, TFT_DC, TFT1_RST
);

Adafruit_GC9A01A tftRPM(
    TFT2_CS, TFT_DC, TFT2_RST
);

// ==========================================
// COLORES RGB565
// ==========================================

#define COL_BLACK   0x0000
#define COL_WHITE   0xFFFF
#define COL_GRAY    0x4208
#define COL_DGRAY   0x2104
#define COL_CYAN    0x07FF
#define COL_BLUE    0x001F
#define COL_YELLOW  0xFFE0
#define COL_ORANGE  0xFD20
#define COL_RED     0xF800

// ==========================================
// GEOMETRIA
// ==========================================

#define CX          120
#define CY          120

#define ARC_R1       94
#define ARC_R2      106

#define START_ANGLE 135
#define ARC_DEGREES 270

#define SEGMENTS     90

// ==========================================
// ESTADO
// ==========================================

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

// ==========================================
// CONSOLA
// ==========================================

void resetCommand(Stream &stream, uint8_t argc, const char *const[])
{
    if (argc != 0)
    {
        stream.println(F("Uso: reset"));
        return;
    }

    stream.println(F("Reiniciando..."));
    stream.flush();
}

const CommandConsole::Command commands[] = {
    {"reset", "reinicia la placa", resetCommand},
};

CommandConsole console(Serial, commands, sizeof(commands) / sizeof(commands[0]));

// ==========================================
// FUNCIONES GEOMETRICAS
// ==========================================

void polarPoint(
    float angle,
    int radius,
    int &x,
    int &y
)
{
    float rad = angle * PI / 180.0f;

    x = CX + round(cos(rad) * radius);
    y = CY + round(sin(rad) * radius);
}

// ==========================================
// DIBUJAR SEGMENTO DE ARCO
// ==========================================

void drawArcSegment(
    Adafruit_GC9A01A &tft,
    int index,
    uint16_t color
)
{
    float angle =
        START_ANGLE +
        (float)index * ARC_DEGREES / SEGMENTS;

    int x1, y1, x2, y2;

    polarPoint(angle, ARC_R1, x1, y1);
    polarPoint(angle, ARC_R2, x2, y2);

    tft.drawLine(x1, y1, x2, y2, color);
}

// ==========================================
// DIBUJAR ESCALA
// ==========================================

void drawScale(
    Adafruit_GC9A01A &tft,
    int maxValue,
    uint16_t color
)
{
    for (int i = 0; i <= 10; i++)
    {
        float angle =
            START_ANGLE +
            (float)i * ARC_DEGREES / 10;

        int x1, y1, x2, y2;

        polarPoint(angle, 79, x1, y1);
        polarPoint(angle, 88, x2, y2);

        tft.drawLine(
            x1, y1,
            x2, y2,
            color
        );
    }

    // Arco de fondo
    for (int i = 0; i <= SEGMENTS; i++)
    {
        drawArcSegment(tft, i, COL_DGRAY);
    }
}

// ==========================================
// ACTUALIZAR ARCO
// ==========================================

void updateArc(
    Adafruit_GC9A01A &tft,
    int value,
    int maxValue,
    int &previousSegments,
    uint16_t color
)
{
    value = constrain(value, 0, maxValue);

    int segments =
        (long)value * SEGMENTS / maxValue;

    if (segments > previousSegments)
    {
        for (
            int i = previousSegments;
            i < segments;
            i++
        )
        {
            drawArcSegment(tft, i, color);
        }
    }
    else if (segments < previousSegments)
    {
        for (
            int i = segments;
            i < previousSegments;
            i++
        )
        {
            drawArcSegment(tft, i, COL_DGRAY);
        }
    }

    previousSegments = segments;
}

// ==========================================
// VALOR NUMERICO CENTRAL
// ==========================================

void drawValue(
    Adafruit_GC9A01A &tft,
    int value,
    int &previousValue,
    uint16_t color,
    uint8_t textSize
)
{
    if (value == previousValue)
        return;

    previousValue = value;

    // Borrar solo la zona central
    tft.fillRect(
        35, 102,
        170, 52,
        COL_BLACK
    );

    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);

    int16_t x1, y1;
    uint16_t w, h;

    tft.setTextSize(textSize);

    tft.getTextBounds(
        buffer, 0, 0,
        &x1, &y1, &w, &h
    );

    int x = CX - w / 2;

    tft.setCursor(x, 113);
    tft.setTextColor(color);
    tft.print(buffer);
}

// ==========================================
// INICIALIZAR VELOCIMETRO
// ==========================================

void initSpeedometer()
{
    tftSpeed.fillScreen(COL_BLACK);

    drawScale(
        tftSpeed,
        220,
        COL_CYAN
    );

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

// ==========================================
// INICIALIZAR TACOMETRO
// ==========================================

void initTachometer()
{
    tftRPM.fillScreen(COL_BLACK);

    drawScale(
        tftRPM,
        6000,
        COL_YELLOW
    );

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

// ==========================================
// LEER POTENCIOMETRO
// ==========================================

int readSpeed()
{
    int raw = analogRead(POT_PIN);

    // Filtro exponencial para evitar saltos
    filteredADC =
        filteredADC * 0.85f +
        raw * 0.15f;

    int value =
        round(filteredADC * 220.0f / 4095.0f);

    return constrain(value, 0, 220);
}

// ==========================================
// SIMULACION RPM
// ==========================================

int simulateRPM()
{
    rpm += rpmDirection * 50;

    if (rpm >= 6000)
    {
        rpm = 6000;
        rpmDirection = -1;
    }

    if (rpm <= 0)
    {
        rpm = 0;
        rpmDirection = 1;
    }

    return rpm;
}

// ==========================================
// SETUP
// ==========================================

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    Serial.begin(115200);

delay(1000);

    Serial.println();
    Serial.println("DUAL GC9A01 DASHBOARD");

    // Desactivar CS
    digitalWrite(TFT1_CS, HIGH);
    digitalWrite(TFT2_CS, HIGH);

    pinMode(TFT1_CS, OUTPUT);
    pinMode(TFT2_CS, OUTPUT);

    // ADC del Due a 12 bits
    analogReadResolution(12);

    // Inicializar filtro con el valor real
    filteredADC = analogRead(POT_PIN);

    Serial.println("Inicializando pantallas");

    tftSpeed.begin(SPI_FREQ);
    tftRPM.begin(SPI_FREQ);

    tftSpeed.setRotation(0);
    tftRPM.setRotation(0);

    initSpeedometer();
    initTachometer();

    speed = readSpeed();

    updateArc(
        tftSpeed,
        speed,
        220,
        lastSpeedSegments,
        COL_CYAN
    );

    drawValue(
        tftSpeed,
        speed,
        lastSpeed,
        COL_WHITE,
        4
    );

    updateArc(
        tftRPM,
        rpm,
        6000,
        lastRPMSegments,
        COL_ORANGE
    );

    drawValue(
        tftRPM,
        rpm,
        lastRPM,
        COL_YELLOW,
        3
    );

    lastUpdate = millis();

    Serial.println("Dashboard iniciado");}

void loop()
{
    console.poll();
    
    uint32_t now = millis();
    
    if (now - lastUpdate >= UPDATE_MS)
    {
        lastUpdate = now;

        // Velocidad desde potenciometro
        speed = readSpeed();

        // RPM simuladas
        int currentRPM = simulateRPM();

        // Actualizar velocimetro
        updateArc(
            tftSpeed,
            speed,
            220,
            lastSpeedSegments,
            COL_CYAN
        );

        drawValue(
            tftSpeed,
            speed,
            lastSpeed,
            COL_WHITE,
            4
        );

        // Actualizar tacometro
        updateArc(
            tftRPM,
            currentRPM,
            6000,
            lastRPMSegments,
            COL_ORANGE
        );

        drawValue(
            tftRPM,
            currentRPM,
            lastRPM,
            COL_YELLOW,
            3
        );
    }

    // Diagnostico serie cada segundo
    if (now - lastSerial >= 1000)
    {
        lastSerial = now;

        Serial.print("ADC=");
        Serial.print(analogRead(POT_PIN));

        Serial.print(" SPEED=");
        Serial.print(speed);

        Serial.print(" RPM=");
        Serial.println(rpm);
    }
}
