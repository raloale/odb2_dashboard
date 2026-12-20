#include <SPI.h>
#include <mcp_can.h>
#include <ctype.h>
#include <string.h>

// ELM327 parcial: solo laboratorio aislado, NO conectar al vehiculo.
MCP_CAN CAN0(10);
const byte CAN_INT = 2;
char line[32];
byte used = 0;
bool echoOn = true, spacesOn = true, headersOn = false, linefeedsOn = false;
byte protocol = 6;

void endLine()
{
	Serial.print('\r');
	if (linefeedsOn)
		Serial.print('\n');
}
void prompt()
{
	endLine();
	Serial.print('>');
}
void result(const char *s)
{
	Serial.print(s);
	prompt();
}
void printHex(byte b)
{
	if (b < 16)
		Serial.print('0');
	Serial.print(b, HEX);
}
void printResponse(byte *buf, byte len, unsigned long id)
{
	if (headersOn)
	{
		Serial.print(id, HEX);
		Serial.print(' ');
	}
	// ISO-TP single frame: byte 0 = payload length, then service/pid/data.
	for (byte i = headersOn ? 0 : 1; i < len; i++)
	{
		if (!headersOn && i > buf[0])
			break;
		if (i > (headersOn ? 0 : 1) && spacesOn)
			Serial.print(' ');
		printHex(buf[i]);
	}
	endLine();
}
void obdQuery(byte service, byte pid, bool hasPid)
{
	byte tx[8] = {0};
	tx[0] = hasPid ? 2 : 1;
	tx[1] = service;
	if (hasPid)
		tx[2] = pid;
	if (CAN0.sendMsgBuf(0x7DF, 0, 8, tx) != CAN_OK)
	{
		result("CAN ERROR");
		return;
	}
	unsigned long start = millis();
	bool received = false;
	while (millis() - start < 1100)
	{
		if (digitalRead(CAN_INT) == LOW)
		{
			unsigned long id;
			byte len = 0, rx[8];
			if (CAN0.readMsgBuf(&id, &len, rx) != CAN_OK)
				continue;
			if ((id & 0xC0000000UL) || id < 0x7E8 || id > 0x7EF || len < 3)
				continue;
			if ((rx[0] & 0xF0) != 0 || rx[0] > 7 || rx[0] + 1 > len)
				continue;
			if (rx[1] != (byte)(service + 0x40) || (hasPid && rx[2] != pid))
				continue;
			printResponse(rx, len, id);
			received = true;
			break;
		}
	}
	if (!received)
	{
		Serial.print("NO DATA");
		endLine();
	}
	Serial.print('>');
}
int nibble(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}
void handle(char *s)
{
	// Ignore whitespace, uppercase, accept AT commands and 01xx.
	char clean[32];
	byte n = 0;
	for (byte i = 0; s[i] && n < 31; ++i)
		if (s[i] != ' ' && s[i] != '\t')
			clean[n++] = toupper((unsigned char)s[i]);
	clean[n] = 0;
	if (echoOn)
	{
		Serial.print(s);
		endLine();
	}
	if (strcmp(clean, "ATZ") == 0 || strcmp(clean, "ATWS") == 0)
	{
		echoOn = true;
		spacesOn = true;
		headersOn = false;
		linefeedsOn = false;
		protocol = 6;
		Serial.print("ELM327 SIM 1.0");
		prompt();
		return;
	}
	if (strcmp(clean, "ATI") == 0)
	{
		result("ELM327 SIM 1.0");
		return;
	}
	if (strcmp(clean, "ATE0") == 0)
	{
		echoOn = false;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATE1") == 0)
	{
		echoOn = true;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATS0") == 0)
	{
		spacesOn = false;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATS1") == 0)
	{
		spacesOn = true;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATL0") == 0)
	{
		linefeedsOn = false;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATL1") == 0)
	{
		linefeedsOn = true;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATH0") == 0)
	{
		headersOn = false;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATH1") == 0)
	{
		headersOn = true;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATSP6") == 0 || strcmp(clean, "ATSP0") == 0)
	{
		protocol = 6;
		result("OK");
		return;
	}
	if (strcmp(clean, "ATDPN") == 0)
	{
		result("6");
		return;
	}
	if (strcmp(clean, "ATDP") == 0)
	{
		result("ISO 15765-4 CAN (11 bit ID, 500 kbaud)");
		return;
	}
	if (strcmp(clean, "ATRV") == 0)
	{
		result("12.4V");
		return;
	} // valor sintetico
	if (n == 4 && clean[0] == '0' && clean[1] == '1' && nibble(clean[2]) >= 0 && nibble(clean[3]) >= 0)
	{
		obdQuery(0x01, (nibble(clean[2]) << 4) | nibble(clean[3]), true);
		return;
	}
	result("?");
}
void setup()
{
	Serial.begin(38400);
	pinMode(CAN_INT, INPUT);
	if (CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK)
	{
		// Fail closed: do not pretend that CAN works.
		while (true)
		{
			delay(1000);
		}
	}
	CAN0.setMode(MCP_NORMAL);
}
void loop()
{
	while (Serial.available())
	{
		char c = Serial.read();
		if (c == '\r' || c == '\n')
		{
			if (used)
			{
				line[used] = 0;
				handle(line);
				used = 0;
			}
			else if (c == '\r')
				Serial.print('>');
		}
		else if (used < sizeof(line) - 1)
			line[used++] = c;
		else
			used = 0;
	}
}
