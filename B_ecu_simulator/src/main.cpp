#include <SPI.h>
#include <mcp_can.h>
#include <math.h>

// ECU simulada para banco aislado; datos sinteticos, NO mediciones del coche.
MCP_CAN CAN0(10);
const byte CAN_INT = 2;
const unsigned long PERIOD_MS = 30000UL;
void put16(byte *out, unsigned int x)
{
    out[0] = (byte)(x >> 8);
    out[1] = (byte)x;
}
void reply(byte pid, const byte *data, byte n)
{
    if (n > 4)
        return; // single frame: 41 PID + max 4 bytes
    byte tx[8] = {0};
    tx[0] = 2 + n;
    tx[1] = 0x41;
    tx[2] = pid;
    for (byte i = 0; i < n; i++)
        tx[3 + i] = data[i];
    CAN0.sendMsgBuf(0x7E8, 0, 8, tx);
}
void answer(byte pid)
{
    // Synthetic driving cycle: idle, acceleration, cruise, deceleration.
    unsigned long t = millis() % PERIOD_MS;
    float rpm, speed, map, maf, rail, load;
    if (t < 5000)
    {
        rpm = 800;
        speed = 0;
        load = 15;
        map = 95;
        rail = 300;
        maf = 9;
    }
    else if (t < 15000)
    {
        float f = (t - 5000) / 10000.0f;
        rpm = 800 + 2700 * f;
        speed = 90 * f;
        load = 20 + 65 * f;
        map = 95 + 115 * f;
        rail = 300 + 1050 * f;
        maf = 9 + 75 * f;
    }
    else if (t < 22000)
    {
        rpm = 2600;
        speed = 95;
        load = 45;
        map = 155;
        rail = 800;
        maf = 48;
    }
    else
    {
        float f = (t - 22000) / 8000.0f;
        rpm = 2600 - 1800 * f;
        speed = 95 * (1 - f);
        load = 40 - 25 * f;
        map = 155 - 60 * f;
        rail = 800 - 500 * f;
        maf = 48 - 39 * f;
    }
    byte d[4] = {0};
    unsigned int v = 0;
    switch (pid)
    {
    case 0x00:
    {
        byte b[] = {0x98, 0x3B, 0x00, 0x11};
        reply(pid, b, 4);
        return;
    }
    case 0x20:
    {
        byte b[] = {0xA0, 0x00, 0x00, 0x00};
        reply(pid, b, 4);
        return;
    }
    case 0x01:
    {
        byte b[] = {0x00, 0x00, 0x00, 0x00};
        reply(pid, b, 4);
        return;
    }
    case 0x04:
        d[0] = (byte)(load * 255 / 100);
        reply(pid, d, 1);
        return;
    case 0x05:
        d[0] = 85 + 40;
        reply(pid, d, 1);
        return;
    case 0x0B:
        d[0] = (byte)map;
        reply(pid, d, 1);
        return;
    case 0x0C:
        v = (unsigned int)(rpm * 4);
        put16(d, v);
        reply(pid, d, 2);
        return;
    case 0x0D:
        d[0] = (byte)speed;
        reply(pid, d, 1);
        return;
    case 0x0F:
        d[0] = 30 + 40;
        reply(pid, d, 1);
        return;
    case 0x10:
        v = (unsigned int)(maf * 100);
        put16(d, v);
        reply(pid, d, 2);
        return;
    case 0x1C:
        d[0] = 0x06;
        reply(pid, d, 1);
        return;
    case 0x21:
        d[0] = 0;
        d[1] = 0;
        reply(pid, d, 2);
        return;
    case 0x23:
        v = (unsigned int)(rail * 10);
        put16(d, v);
        reply(pid, d, 2);
        return;
    default:
        return; // unsupported => gateway returns NO DATA
    }
}
void setup()
{
    pinMode(CAN_INT, INPUT);
    if (CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK)
    {
        while (true)
            delay(1000);
    }
    CAN0.setMode(MCP_NORMAL);
}
void loop()
{
    if (digitalRead(CAN_INT) != LOW)
        return;
    unsigned long id;
    byte len = 0, rx[8];
    if (CAN0.readMsgBuf(&id, &len, rx) != CAN_OK)
        return;
    if ((id & 0xC0000000UL) || (id != 0x7DF && id != 0x7E0))
        return;
    if (len < 3 || rx[0] != 2 || rx[1] != 0x01)
        return;
    answer(rx[2]);
}
