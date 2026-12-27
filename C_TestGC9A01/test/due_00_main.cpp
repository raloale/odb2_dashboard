#include <Arduino.h>
#include <CommandConsole.h>
#include <string.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

// ==========================================
// CONFIGURACION
// ==========================================

#define TFT1_CS 10
#define TFT2_CS 9

#define TFT_DC 7
#define TFT1_RST 6
#define TFT2_RST 5

#define SPI_FREQ 1000000UL

// Dos pantallas SPI independientes
Adafruit_GC9A01A tft1(TFT1_CS, TFT_DC, TFT1_RST);
Adafruit_GC9A01A tft2(TFT2_CS, TFT_DC, TFT2_RST);

// ==========================================
// VARIABLES
// ==========================================

uint32_t lastUpdate = 0;

uint16_t speed = 0;
uint16_t rpm = 0;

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
// INICIALIZACION
// ==========================================

void initDisplays()
{
    Serial.println("Inicializando GC9A01 #1");

    tft1.begin(SPI_FREQ);
    tft1.setRotation(0);

    Serial.println("Inicializando GC9A01 #2");

    tft2.begin(SPI_FREQ);
    tft2.setRotation(0);

    Serial.println("Pantallas inicializadas");
}

// ==========================================
// DIBUJAR VELOCIMETRO
// ==========================================

void drawSpeedometer()
{
    tft1.fillScreen(GC9A01A_BLACK);

    // Circulos exteriores
    tft1.drawCircle(
        120, 120, 115,
        GC9A01A_CYAN);

    tft1.drawCircle(
        120, 120, 110,
        GC9A01A_BLUE);

    // Titulo
    tft1.setTextColor(GC9A01A_WHITE);
    tft1.setTextSize(2);

    tft1.setCursor(85, 55);
    tft1.print("SPEED");

    // Unidades
    tft1.setTextColor(GC9A01A_CYAN);
    tft1.setCursor(90, 175);
    tft1.print("km/h");
}

// ==========================================
// DIBUJAR TACOMETRO
// ==========================================

void drawTachometer()
{
    tft2.fillScreen(GC9A01A_BLACK);

    tft2.drawCircle(
        120, 120, 115,
        GC9A01A_YELLOW);

    tft2.drawCircle(
        120, 120, 110,
        GC9A01A_RED);

    tft2.setTextColor(GC9A01A_WHITE);
    tft2.setTextSize(2);

    tft2.setCursor(100, 55);
    tft2.print("RPM");

    tft2.setTextColor(GC9A01A_YELLOW);
    tft2.setCursor(75, 175);
    tft2.print("rev/min");
}

// ==========================================
// ACTUALIZAR VELOCIDAD
// ==========================================

void updateSpeed(uint16_t value)
{
    tft1.fillRect(
        45, 100,
        150, 55,
        GC9A01A_BLACK);

    tft1.setTextColor(GC9A01A_WHITE);
    tft1.setTextSize(4);

    if (value < 10)
        tft1.setCursor(108, 110);
    else if (value < 100)
        tft1.setCursor(84, 110);
    else
        tft1.setCursor(60, 110);

    tft1.print(value);
}

// ==========================================
// ACTUALIZAR RPM
// ==========================================

void updateRPM(uint16_t value)
{
    tft2.fillRect(
        35, 100,
        170, 55,
        GC9A01A_BLACK);

    tft2.setTextColor(GC9A01A_YELLOW);
    tft2.setTextSize(3);

    if (value < 1000)
        tft2.setCursor(85, 115);
    else
        tft2.setCursor(65, 115);

    tft2.print(value);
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
    Serial.println("==========================");
    Serial.println(" DUAL GC9A01 - ARDUINO DUE");
    Serial.println("==========================");

    // Desactivar ambos CS antes de inicializar
    digitalWrite(TFT1_CS, HIGH);
    digitalWrite(TFT2_CS, HIGH);

    pinMode(TFT1_CS, OUTPUT);
    pinMode(TFT2_CS, OUTPUT);

    initDisplays();

    drawSpeedometer();
    drawTachometer();

    updateSpeed(speed);
    updateRPM(rpm);

    lastUpdate = millis();

    Serial.println("Dashboard iniciado");
}

void loop()
{
    console.poll();

    uint32_t now = millis();

    if (now - lastUpdate >= 1000)
    {
        lastUpdate = now;

        speed += 10;
        rpm += 250;

        if (speed > 220)
            speed = 0;

        if (rpm > 6000)
            rpm = 0;

        updateSpeed(speed);
        updateRPM(rpm);

        Serial.print("Speed: ");
        Serial.print(speed);

        Serial.print(" km/h | RPM: ");
        Serial.println(rpm);
    }
}
