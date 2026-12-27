# Prueba GC9A01 con Arduino Uno R3 y TXS0108E

## Objetivo y estado

Validar una pantalla circular GC9A01 de 240 x 240 por SPI, con secuencia de colores y contador cada segundo.

**Estado final: PRUEBA CONFIRMADA POR EL USUARIO.** El montaje Arduino Uno R3 + TXS0108E + GC9A01 funciona tras conectar una **masa (GND) común** entre los componentes.

### Historial del diagnóstico

1. **Montaje inicial:** la retroiluminación permanecía encendida, pero la imagen se ponía negra de forma intermitente; el contador reaparecía sin reiniciar el Arduino.
2. **Hipótesis inicial:** posible problema de integridad de señales con el TXS0108E.
3. **Hallazgo del usuario:** posiblemente faltaba conectar GND de la pantalla con GND del Uno.
4. **Corrección aplicada:** conexión de GND común.
5. **Resultado de repetición:** el usuario confirma que la prueba con el Uno y GND común funciona.

**Conclusión:** la falta de referencia de masa común es la explicación más probable del fallo inicial. La repetición valida el montaje corregido, pero no demuestra mediante medición aislada que esa fuera la única causa. **No hay evidencia de que el TXS0108E estuviera defectuoso.**

## Material

- Arduino Uno R3, logica de 5 V.
- Pantalla GC9A01 SPI de 8 pines: VCC, GND, SCL, SDA, DC, CS, RST y BL.
- Modulo TXS0108E, cables cortos y alimentacion regulada de 3,3 V con corriente suficiente.
- Arduino IDE, bibliotecas `Adafruit GFX Library` y `Adafruit GC9A01A`.

## Cableado

| Arduino Uno | TXS0108E lado B (5 V) | TXS0108E lado A (3,3 V) | GC9A01 | Color |
|---|---|---|---|---|
| D13 SCK | B1 | A1 | SCL | <span style="display:inline-block; width:12px; height:12px; background:brown; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Marron |
| D11 MOSI | B2 | A2 | SDA | <span style="display:inline-block; width:12px; height:12px; background:red; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Rojo |
| D7 | B3 | A3 | DC | <span style="display:inline-block; width:12px; height:12px; background:orange; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Naranja |
| D6 | B4 | A4 | RST | <span style="display:inline-block; width:12px; height:12px; background:yellow; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Amarillo |
| D10 | B5 | A5 | CS | <span style="display:inline-block; width:12px; height:12px; background:blue; border-radius:2px; vertical-align:middle; margin-right:6px;"></span> Azul |

- `VCCA` del TXS0108E a 3,3 V; `VCCB` a 5 V; `OE` a 3,3 V (por ejemplo, mediante 10 kohm, habilitando solo despues de estabilizar las alimentaciones).
- `GND` de **Uno, TXS0108E, fuente de 3,3 V y pantalla conectados entre si**. Es imprescindible aunque se usen fuentes separadas.
- `VCC` de GC9A01 a 3,3 V. `BL`: conectar solo tras confirmar el circuito y consumo de retroiluminacion del modulo. No asumir que el pin de 3,3 V del Uno soporta la carga.
- No aplicar salidas de 5 V del Uno directamente a las entradas del GC9A01.

## Sketch de prueba

```cpp
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

#define TFT_CS 10
#define TFT_DC 7
#define TFT_RST 6

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
uint32_t lastUpdate = 0;
uint16_t counter = 0;

void setup() {
  Serial.begin(115200);
  digitalWrite(TFT_CS, HIGH);
  pinMode(TFT_CS, OUTPUT);
  Serial.println("GC9A01 UNO: inicio");
  tft.begin(1000000); // 1 MHz; probar 250000 si hay fallos
  tft.setRotation(0);
  tft.fillScreen(GC9A01A_RED); delay(1000);
  tft.fillScreen(GC9A01A_GREEN); delay(1000);
  tft.fillScreen(GC9A01A_BLUE); delay(1000);
  tft.fillScreen(GC9A01A_BLACK);
  tft.drawCircle(120, 120, 115, GC9A01A_CYAN);
  tft.setTextColor(GC9A01A_WHITE);
  tft.setTextSize(2);
  tft.setCursor(55, 90);
  tft.print("SPI TEST");
  lastUpdate = millis();
}

void loop() {
  uint32_t now = millis();
  if (now - lastUpdate >= 1000) {
    lastUpdate = now;
    ++counter;
    tft.fillRect(45, 140, 150, 40, GC9A01A_BLACK);
    tft.setCursor(65, 145);
    tft.setTextColor(GC9A01A_YELLOW);
    tft.setTextSize(3);
    tft.print(counter);
    Serial.println(counter);
  }
}
```

## Verificación y diagnóstico (montaje corregido)

1. Con la alimentacion desconectada, comprobar continuidad entre todas las masas.
2. Medir 3,3 V en VCC del display y VCCA, 5 V en VCCB, y nivel alto estable en OE.
3. Comprobar que las salidas A del conversor no superan 3,3 V.
4. Ejecutar la secuencia rojo, verde, azul y observar el contador. **La prueba con GND común ha sido confirmada como funcional por el usuario**; no se ha comunicado una duración exacta de estabilidad para el Uno.
5. Si vuelve a fallar, probar `tft.begin(250000)` y revisar con osciloscopio SCK, CS, RST y alimentacion en los pines de la pantalla.

**Nota:** la pantalla no devuelve una confirmación de inicialización en este cableado; el monitor serie solo confirma que se ejecutaron las instrucciones. El TXS0108E puede presentar limitaciones en SPI con cables largos o cargas capacitivas, pero **el montaje actual ha quedado validado con GND común**.
