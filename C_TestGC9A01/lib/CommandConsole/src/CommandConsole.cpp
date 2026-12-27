#include "CommandConsole.h"

#include <string.h>

CommandConsole::CommandConsole(Stream &stream, const Command *commands,
							   uint8_t commandCount)
	: stream_(stream), commands_(commands), commandCount_(commandCount),
	  length_(0), overflow_(false), previousWasCR_(false) {}

void CommandConsole::begin()
{
	stream_.print(F("> "));
}

void CommandConsole::poll()
{
	while (stream_.available() > 0)
	{
		const char c = static_cast<char>(stream_.read());
		if (c == '\n' && previousWasCR_)
		{
			previousWasCR_ = false;
			continue;
		}
		previousWasCR_ = (c == '\r');
		if (c == '\r' || c == '\n')
		{
			stream_.println();
			if (overflow_)
			{
				stream_.println(F("Error: linea demasiado larga"));
			}
			else if (length_ > 0)
			{
				line_[length_] = '\0';
				execute();
			}
			length_ = 0;
			overflow_ = false;
			stream_.print(F("> "));
		}
		else if (c == '\b' || c == 127)
		{
			if (!overflow_ && length_ > 0)
			{
				--length_;
				stream_.print(F("\b \b"));
			}
		}
		else if (!overflow_)
		{
			if (length_ < kLineCapacity - 1)
			{
				line_[length_++] = c;
				if ((c >= ' ' && c <= '~') || c == '\t')
				{
					stream_.write(static_cast<uint8_t>(c == '\t' ? ' ' : c));
				}
			}
			else
			{
				overflow_ = true;
			}
		}
	}
}

void CommandConsole::execute()
{
	const char *arguments[kMaxArguments + 1];
	uint8_t count = 0;
	char *cursor = line_;

	while (*cursor != '\0')
	{
		while (*cursor == ' ' || *cursor == '\t')
		{
			++cursor;
		}
		if (*cursor == '\0')
		{
			break;
		}
		if (count == kMaxArguments + 1)
		{
			stream_.println(F("Error: demasiados argumentos"));
			return;
		}
		arguments[count++] = cursor;
		while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t')
		{
			++cursor;
		}
		if (*cursor != '\0')
		{
			*cursor++ = '\0';
		}
	}

	if (count == 0)
	{
		return;
	}
	if (strcmp(arguments[0], "help") == 0)
	{
		if (count != 1)
		{
			stream_.println(F("Uso: help"));
		}
		else
		{
			printHelp();
		}
		return;
	}
	for (uint8_t i = 0; i < commandCount_; ++i)
	{
		if (strcmp(arguments[0], commands_[i].name) == 0)
		{
			commands_[i].handler(stream_, count - 1, arguments + 1);
			return;
		}
	}
	stream_.println(F("Error: comando desconocido. Escriba help"));
}

void CommandConsole::printHelp()
{
	stream_.println(F("help - muestra los comandos"));
	for (uint8_t i = 0; i < commandCount_; ++i)
	{
		stream_.print(commands_[i].name);
		stream_.print(F(" - "));
		stream_.println(commands_[i].description);
	}
}
