#include "shell_cli_cmd.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "trace.h"
#include "version.h"
#include "systemPort.h"
#include "rgb_led.h"
#include "obd2.h"
#include "led_matrix.h"

//int shell_config_device_default(void);
//void shell_config_sensors_default(void);
extern TaskHandle_t shell_task_handle;

/**
 * Commands for the M2M shell (machine-to-machine).
 * the description field must have the following format:
 *
 * <description>[;<int|str>:arg 1;<int|str>:arg n; ...]
 *
 */
shell_cmds m2m_shell_cmds = {
     .count 	= 6,
     .cmds	= {
          {
          .cmd		= "help",
          .desc	= "show command list",
          .func 	= shell_cmd_help,
          },
          {
          .cmd		= "ver",
          .desc	= "show version",
          .func 	= shell_cmd_version,
          },
          {
          .cmd		= "reset",
          .desc	= "system reset",
          .func 	= shell_cmd_reset,
          },
          {
          .cmd          = "led",
          .desc         = "set RGB LED: led <red> <green> <blue> (0-255), or led off",
          .func         = shell_cmd_led,
          },
          {
          .cmd          = "obd",
          .desc         = "OBD-II: obd init | rpm | speed | dtc",
          .func         = shell_cmd_obd,
          },
          {
          .cmd          = "matriz",
          .desc         = "matriz: color <r> <g> <b> | off | rotativo <rpm> <r> <g> <b> | encoder",
          .func         = shell_cmd_matrix,
          }
     },
};

int shell_error_param(int count, int expected_count)
{
     if(count != expected_count) {
    	 shell_printf("%wrong number of arguments\n\r");
          return 1;
     }

     return 0;
}

int shell_get_bool_param(char *str)
{
     int val = 1;

     if(shell_str_cmp("0", str, 1, shell_str_len(str)) == 0) {
          val = 0;
     }

     return val;
}

int shell_process(char *cmd_line)
{
     return shell_process_cmds(&m2m_shell_cmds, cmd_line);
}

void shell_cli_task(void *p_arg)
{
     char cmd_line[SHELL_MAX_CMD_LINE];
     size_t len = 0;
     int overflow = 0;
     int last_was_cr = 0;

     (void)p_arg;
     shell_prompt();

     for (;;) {
          int ch = shell_getChar();
          if (ch == 0) {
               vTaskDelay(pdMS_TO_TICKS(50));
               continue;
          }

          if (ch == '\n' && last_was_cr) {
               last_was_cr = 0;
               continue;
          }
          last_was_cr = (ch == '\r');

          if (ch == '\r' || ch == '\n') {
               if (overflow) {
                    shell_printf("\n\rCommand too long\n\r");
               } else if (len > 0) {
                    cmd_line[len] = '\0';
                    if (shell_process(cmd_line) != SHELL_PROCESS_OK) {
                         shell_error();
                    }
               }
               len = 0;
               overflow = 0;
               shell_prompt();
          } else if (ch == '\b' || ch == 127) {
               if (!overflow && len > 0) {
                    len--;
                    shell_printf("\b \b");
               }
          } else if (ch >= ' ' && ch <= '~') {
               if (len < sizeof(cmd_line) - 1 && !overflow) {
                    cmd_line[len++] = (char)ch;
                    shell_putChar((char)ch);
               } else {
                    overflow = 1;
               }
          }
     }
}

int shell_cmd_help(shell_cmd_args *args)
{
     int i;

     for(i = 0; i < m2m_shell_cmds.count; i++) {
    	 shell_printf("%s, %s\n\r",m2m_shell_cmds.cmds[i].cmd,m2m_shell_cmds.cmds[i].desc);
     }

     return 0;
}

int shell_cmd_version(shell_cmd_args *args)
{
     shell_printf(" ___       _____ _        _    ____  _   _ \n\r");
     shell_printf("|_ _|_ __ |  ___| |      / \\  / ___|| | | |\n\r");
     shell_printf(" | || '_ \\| |_  | |     / _ \\ \\___ \\| |_| |\n\r");
     shell_printf(" | || | | |  _| | |___ / ___ \\ ___) |  _  |\n\r");
     shell_printf("|___|_| |_|_|   |_____/_/   \\_\\____/|_| |_|\n\r\n\r");
     shell_printf("\t Version %d.%d.%d. Build: %s.  Indra Sistemas\n\r\n\r", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_REVISION, __DATE__);

     return 0;
}

int shell_cmd_reset(shell_cmd_args *args)
{
    shell_printf("System will be reset now\n\r");
    systemDelayMs(1000);
    systemReset();
    return 0;
}

static int parse_led_component(const char *text, uint8_t *component)
{
    unsigned int value = 0;

    if (*text == '\0') {
        return 1;
    }

    while (*text != '\0') {
        if (*text < '0' || *text > '9') {
            return 1;
        }
        value = value * 10 + (unsigned int)(*text++ - '0');
        if (value > 255) {
            return 1;
        }
    }

    *component = (uint8_t)value;
    return 0;
}

int shell_cmd_led(shell_cmd_args *args)
{
    uint8_t red = 0, green = 0, blue = 0;

    if (args->count == 1 && shell_str_cmp("off", args->args[0].val, 3,
                                          shell_str_len(args->args[0].val)) == 0) {
        // All components are already zero.
    } else if (args->count != 3 ||
               parse_led_component(args->args[0].val, &red) ||
               parse_led_component(args->args[1].val, &green) ||
               parse_led_component(args->args[2].val, &blue)) {
        shell_printf("Usage: led <red> <green> <blue> (0-255) | led off\n\r");
        return 1;
    }

    esp_err_t err = rgb_led_set_color(red, green, blue);
    if (err != ESP_OK) {
        shell_printf("LED error: %s\n\r", esp_err_to_name(err));
        return 1;
    }

    return 0;
}

static int parse_matrix_rpm(const char *text, uint16_t *rpm)
{
    unsigned value = 0;
    if (*text == '\0') return 1;
    while (*text != '\0') {
        if (*text < '0' || *text > '9') return 1;
        value = value * 10 + (unsigned)(*text++ - '0');
        if (value > LED_MATRIX_MAX_RPM) return 1;
    }
    if (value == 0) return 1;
    *rpm = (uint16_t)value;
    return 0;
}

int shell_cmd_matrix(shell_cmd_args *args)
{
    uint8_t red, green, blue;
    uint16_t rpm;
    esp_err_t err;
    if (args->count == 1 && strcmp(args->args[0].val, "off") == 0) {
        err = led_matrix_off();
    } else if (args->count == 1 && strcmp(args->args[0].val, "encoder") == 0) {
        err = led_matrix_encoder_start();
    } else if (args->count == 4 && strcmp(args->args[0].val, "color") == 0 &&
               !parse_led_component(args->args[1].val, &red) &&
               !parse_led_component(args->args[2].val, &green) &&
               !parse_led_component(args->args[3].val, &blue)) {
        err = led_matrix_set_color(red, green, blue);
    } else if (args->count == 5 && strcmp(args->args[0].val, "rotativo") == 0 &&
               !parse_matrix_rpm(args->args[1].val, &rpm) &&
               !parse_led_component(args->args[2].val, &red) &&
               !parse_led_component(args->args[3].val, &green) &&
               !parse_led_component(args->args[4].val, &blue)) {
        err = led_matrix_rotate(rpm, red, green, blue);
    } else {
        shell_printf("Usage: matriz color <r> <g> <b> | off | rotativo <rpm> <r> <g> <b> | encoder (RGB 0-255, RPM 1-300)\n\r");
        return 1;
    }
    if (err != ESP_OK) {
        shell_printf("Matrix error: %s\n\r", esp_err_to_name(err));
        return 1;
    }
    return 0;
}

int shell_cmd_obd(shell_cmd_args *args)
{
    if (args->count != 1) {
        shell_printf("Usage: obd init | rpm | speed | dtc\n\r");
        return 1;
    }

    esp_err_t err;
    uint16_t ecu_id;
    if (strcmp(args->args[0].val, "init") == 0) {
        err = obd2_init();
        if (err == ESP_OK) shell_printf("MCP2515 initialized\n\r");
    } else if (strcmp(args->args[0].val, "rpm") == 0) {
        uint16_t rpm;
        err = obd2_read_rpm(&rpm, &ecu_id);
        if (err == ESP_OK) shell_printf("ECU %03X: %u rpm\n\r", (unsigned)ecu_id, (unsigned)rpm);
    } else if (strcmp(args->args[0].val, "speed") == 0) {
        uint8_t speed;
        err = obd2_read_speed(&speed, &ecu_id);
        if (err == ESP_OK) shell_printf("ECU %03X: %u km/h\n\r", (unsigned)ecu_id, (unsigned)speed);
    } else if (strcmp(args->args[0].val, "dtc") == 0) {
        obd2_dtcs_t dtcs;
        err = obd2_read_dtcs(&dtcs);
        if (err == ESP_OK) {
            shell_printf("ECU %03X: %u DTC(s)\n\r", (unsigned)dtcs.ecu_id, (unsigned)dtcs.count);
            for (size_t i = 0; i < dtcs.count; i++) {
                shell_printf("%s\n\r", dtcs.codes[i]);
            }
        }
    } else {
        shell_printf("Usage: obd init | rpm | speed | dtc\n\r");
        return 1;
    }
    if (err != ESP_OK) {
        shell_printf("OBD error: %s\n\r", esp_err_to_name(err));
        return 1;
    }
    return 0;
}

