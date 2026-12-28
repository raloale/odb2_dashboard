#include "shell_cli_cmd.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "trace.h"
#include "version.h"
#include "systemPort.h"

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
     .count 	= 3,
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

