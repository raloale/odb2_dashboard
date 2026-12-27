#include <Arduino.h>
#include <CommandConsole.h>
#include <string.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

// ==========================================
// CONFIGURACION ARDUINO DUE
// ==========================================

// Pines
#define TFT_CS    10
#define TFT_DC     7
#define TFT_RST    6

#define SPI_FREQ 1000000UL

// Pantalla
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);

// ==========================================
// VARIABLES
// ==========================================

uint32_t lastUpdate = 0;
uint32_t counter = 0;

void ledCommand(Stream &stream, uint8_t argc, const char *const argv[])
{
    if (argc != 1 || (strcmp(argv[0], "on") != 0 && strcmp(argv[0], "off") != 0))
    {
        stream.println(F("Uso: led on|off"));
        return;
    }

    const bool on = strcmp(argv[0], "on") == 0;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    stream.println(on ? F("LED encendido") : F("LED apagado"));
}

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
    {"led", "led on|off: controla el LED integrado", ledCommand},
    {"reset", "reinicia la placa", resetCommand},
};

CommandConsole console(Serial, commands, sizeof(commands) / sizeof(commands[0]));

// ==========================================
// FUNCIONES
// ==========================================

void testColors()
{
    Serial.println("TEST ROJO");
    tft.fillScreen(GC9A01A_RED);
    delay(1000);

    Serial.println("TEST VERDE");
    tft.fillScreen(GC9A01A_GREEN);
    delay(1000);

    Serial.println("TEST AZUL");
    tft.fillScreen(GC9A01A_BLUE);
    delay(1000);

    Serial.println("TEST BLANCO");
    tft.fillScreen(GC9A01A_WHITE);
    delay(1000);

    Serial.println("TEST NEGRO");
    tft.fillScreen(GC9A01A_BLACK);
    delay(500);
}

void drawDashboard()
{
    tft.fillScreen(GC9A01A_BLACK);

    // Circulos exteriores
    tft.drawCircle(
        120, 120, 115,
        GC9A01A_CYAN
    );

    tft.drawCircle(
        120, 120, 110,
        GC9A01A_BLUE
    );

    // Titulo
    tft.setTextColor(GC9A01A_WHITE);
    tft.setTextSize(2);

    tft.setCursor(52, 65);
    tft.print("ARDUINO");

    tft.setCursor(95, 90);
    tft.print("DUE");

    // Etiqueta
    tft.setTextColor(GC9A01A_YELLOW);
    tft.setCursor(65, 125);
    tft.print("SPI TEST");
}

void updateCounter()
{
    counter++;

    // Borrar zona del contador
    tft.fillRect(
        55, 155,
        135, 35,
        GC9A01A_BLACK
    );

    tft.setTextColor(GC9A01A_GREEN);
    tft.setTextSize(3);

    tft.setCursor(80, 160);
    tft.print(counter);

    Serial.print("Contador: ");
    Serial.println(counter);
}

// ==========================================
// SETUP
// ==========================================


void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
    
    Serial.begin(115200);
    
    Serial.println(F("Consola lista. Escriba help"));
    console.begin();
    
    Serial.println();
    Serial.println("=======================");
    Serial.println(" GC9A01 - ARDUINO DUE");
    Serial.println("=======================");

    // CS inactivo
    digitalWrite(TFT_CS, HIGH);
    pinMode(TFT_CS, OUTPUT);

    Serial.println("Inicializando GC9A01...");

    // Inicializacion SPI a 1 MHz
    tft.begin(SPI_FREQ);

    tft.setRotation(0);

    Serial.println("GC9A01 inicializada");

    // Secuencia de colores
    testColors();

    // Interfaz principal
    drawDashboard();

    Serial.println("Dashboard iniciado");
}

void loop()
{
    console.poll();

    uint32_t now = millis();

    if (now - lastUpdate >= 1000)
    {
        lastUpdate = now;
        updateCounter();
    }

}

