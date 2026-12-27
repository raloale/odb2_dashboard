#ifndef COMMAND_CONSOLE_H
#define COMMAND_CONSOLE_H

#include <Arduino.h>

class CommandConsole
{
public:
    typedef void (*Handler)(Stream &stream, uint8_t argc, const char *const argv[]);

    struct Command
    {
        const char *name;
        const char *description;
        Handler handler;
    };

    CommandConsole(Stream &stream, const Command *commands, uint8_t commandCount);
    void begin();
    void poll();

private:
    static const uint8_t kLineCapacity = 64;
    static const uint8_t kMaxArguments = 8;

    void execute();
    void printHelp();

    Stream &stream_;
    const Command *commands_;
    uint8_t commandCount_;
    char line_[kLineCapacity];
    uint8_t length_;
    bool overflow_;
    bool previousWasCR_;
};

#endif
