#include <SPI.h>
#include <mcp_can.h>

// Arduino Uno R3 + MCP2515/TJA1050 (8 MHz). SOLO BANCO AISLADO.
#define CAN_CS 10
#define CAN_INT 2
MCP_CAN CAN0(CAN_CS);
unsigned long rxCount = 0, txCount = 0, lastHeartbeat = 0;

void hexByte(byte b) {
  if (b < 16) Serial.print('0');
  Serial.print(b, HEX);
}
void dumpFrame(const char *prefix, unsigned long id, byte len, const byte *data) {
  Serial.print(prefix);
  Serial.print(" ID=0x"); Serial.print(id, HEX);
  Serial.print(" DLC="); Serial.print(len);
  Serial.print(" DATA=");
  for (byte i=0; i<len; i++) { hexByte(data[i]); Serial.print(' '); }
  Serial.println();
}
void put16(byte *d, unsigned int n) { d[0]=(byte)(n>>8); d[1]=(byte)n; }
void reply(byte pid, const byte *data, byte n) {
  byte tx[8] = {0};
  tx[0] = 2+n; tx[1]=0x41; tx[2]=pid;
  for (byte i=0; i<n; ++i) tx[3+i]=data[i];
  byte rc = CAN0.sendMsgBuf(0x7E8, 0, 8, tx);
  Serial.print("TX response #"); Serial.print(++txCount);
  Serial.print(" status="); Serial.println(rc == CAN_OK ? "CAN_OK" : "CAN_ERROR");
  dumpFrame("  TX", 0x7E8, 8, tx);
}
void answer(byte pid) {
  // Valores inventados para ensayar el dashboard, no medidas reales.
  unsigned long t = millis()%30000UL;
  float rpm, speed, map, maf, rail, load;
  if (t < 5000) { rpm=800; speed=0; map=95; maf=9; rail=300; load=15; }
  else if (t < 15000) {
    float f=(t-5000)/10000.0f;
    rpm=800+2700*f; speed=90*f; map=95+115*f;
    maf=9+75*f; rail=300+1050*f; load=20+65*f;
  } else if (t < 22000) { rpm=2600; speed=95; map=155; maf=48; rail=800; load=45; }
  else {
    float f=(t-22000)/8000.0f;
    rpm=2600-1800*f; speed=95*(1-f); map=155-60*f;
    maf=48-39*f; rail=800-500*f; load=40-25*f;
  }
  byte d[4]={0}; unsigned int v;
  switch(pid) {
    case 0x00: { const byte b[4]={0x98,0x3B,0x00,0x11}; reply(pid,b,4); break; }
    case 0x20: { const byte b[4]={0xA0,0,0,0}; reply(pid,b,4); break; }
    case 0x01: { const byte b[4]={0,0,0,0}; reply(pid,b,4); break; }
    case 0x04: d[0]=(byte)(load*255/100); reply(pid,d,1); break;
    case 0x05: d[0]=125; reply(pid,d,1); break;
    case 0x0B: d[0]=(byte)map; reply(pid,d,1); break;
    case 0x0C: v=(unsigned int)(rpm*4); put16(d,v); reply(pid,d,2); break;
    case 0x0D: d[0]=(byte)speed; reply(pid,d,1); break;
    case 0x0F: d[0]=70; reply(pid,d,1); break;
    case 0x10: v=(unsigned int)(maf*100); put16(d,v); reply(pid,d,2); break;
    case 0x1C: d[0]=6; reply(pid,d,1); break;
    case 0x21: d[0]=0; d[1]=0; reply(pid,d,2); break;
    case 0x23: v=(unsigned int)(rail*10); put16(d,v); reply(pid,d,2); break;
    default:
      Serial.print("PID 0x"); hexByte(pid);
      Serial.println(" unsupported: no response");
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(CAN_INT, INPUT);
  Serial.println();
  Serial.println("=== ECU OBD-II SIMULATOR DEBUG ===");
  Serial.println("Arduino Uno R3 | MCP2515 8 MHz | CAN 500 kbps | 11-bit");
  Serial.println("CS=D10 INT=D2 | RX requests: 0x7DF / 0x7E0 | TX responses: 0x7E8");
  Serial.println("Initializing MCP2515...");
  byte rc = CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ);
  if (rc != CAN_OK) {
    Serial.print("ERROR: CAN0.begin() returned "); Serial.println(rc);
    while (true) delay(1000);
  }
  Serial.println("MCP2515 initialization: CAN_OK");
  CAN0.setMode(MCP_NORMAL);
  Serial.println("CAN mode: NORMAL (ACK enabled)");
  Serial.println("ECU SIMULATOR READY. Waiting for requests...");
}
void loop() {
  if (digitalRead(CAN_INT) == LOW) {
    unsigned long id; byte len=0, rx[8]={0};
    byte rc = CAN0.readMsgBuf(&id, &len, rx);
    if (rc == CAN_OK) {
      ++rxCount;
      Serial.print("RX #"); Serial.print(rxCount); Serial.print(' ');
      dumpFrame("CAN", id, len, rx);
      if ((id & 0xC0000000UL) == 0 && (id==0x7DF || id==0x7E0) &&
          len>=3 && rx[0]==2 && rx[1]==0x01) {
        Serial.print("OBD Mode 01 PID=0x"); hexByte(rx[2]); Serial.println();
        answer(rx[2]);
      } else Serial.println("Ignored (not a supported OBD request)");
    } else {
      Serial.print("CAN RX error code="); Serial.println(rc);
    }
  }
  if (millis()-lastHeartbeat >= 5000UL) {
    lastHeartbeat=millis();
    Serial.print("[ALIVE] uptime_ms="); Serial.print(millis());
    Serial.print(" RX="); Serial.print(rxCount);
    Serial.print(" TX="); Serial.println(txCount);
  }
}
