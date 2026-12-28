#include "shell_cli.h"
#include "shell_cli_cmd.h"
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "trace.h"
#include "version.h"
#include "systemPort.h"
// #define SHELL_PROMPT "NRZ>"

#define TRACE_SHELL_LEVEL	4

int shell_arg_parser(char *cmd_line, int len,  shell_cmd_args *args);
TaskHandle_t shell_task_handle;

//#define  SHELL_CLI_TASK_PRIO              18u
#define  SHELL_CLI_TASK_PRIO              (configMAX_PRIORITIES - 3)
#define  SHELL_CLI_TASK_STK_SIZE         4*1024u//4*1024u

/* Start Task Stack.                                    */
//static  CPU_STK  Shell_CLI_TaskStk[SHELL_CLI_TASK_STK_SIZE];
/* Start Task TCB.                                      */
//static  OS_TCB   Shell_CLI_TaskTCB;

int shell_str_len(char *str)
{
     int i = 0;

     while(str[i++] != 0);

     return i - 1;
}

int shell_str_cmp(char *str1, char *str2, int len1, int len2)
{
     int i;

     if(len1 > len2) return 1;

     for(i = 0; i < len1; i++) {
          if(str1[i] != str2[i]) return 2;
     }

     // make sure we matched a whole command, and not only
     // a containing substring ...
     if(len2 > len1 && str2[i] != ' ') {
          return 2;
     }

     return 0;
}

int shell_parse_int(char *str)
{

     int val = 0;
     int i   = 0;

     char c;

     while((c = str[i++]) != 0) {

          if(c < '0' || c > '9') break;

          val = val * 10 + (c - '0');
     }

     return val;
}

int shell_arg_parser(char *cmd_line, int len,  shell_cmd_args *args)
{
     int i;
     int j;
     int spos = 0;
     int argc = 0;

     for(i = 0; i < len; i++) {
          if(cmd_line[i] == ' ' || i == len - 1) {
               // catch last argument ...
               if(i == len - 1) i++;

               // ignore first since it is the cmd itself
               if(spos == 0) {
                    spos = i;
               } else {
                    if(argc >= SHELL_MAX_ARGS) return 1;

                    // argument value to long
                    if(i - spos > SHELL_MAX_ARG_LEN) return 2;

                    for(j = 0; j < i - spos - 1; j++) {
                         args->args[argc].val[j] = cmd_line[spos + 1 + j];
                    }
                    args->args[argc++].val[j] = 0;
                    spos = i;
               }
          }
     }

     args->count = argc;

     return 0;
}

int shell_process_cmds(shell_cmds *cmds, char *cmd_line)
{
     int i;
     int ret;
     int cmd_len;
     int cmd_line_len;

     shell_cmd_args args;

     for(i = 0; i < cmds->count; i++) {

          cmd_line_len 	= shell_str_len(cmd_line);
          cmd_len 		= shell_str_len((char *)(cmds->cmds[i].cmd));

          if(shell_str_cmp((char *)(cmds->cmds[i].cmd), cmd_line, cmd_len, cmd_line_len) == 0) {
               ret = shell_arg_parser(cmd_line, cmd_line_len, &args);

               if(ret == 1)
                    return SHELL_PROCESS_ERR_ARGS_MAX;
               if(ret == 2)
                    return SHELL_PROCESS_ERR_ARGS_LEN;

               return (cmds->cmds[i].func)(&args);
          }
     }

     return SHELL_PROCESS_ERR_CMD_UNKN;
}

void shell_printf( const char *fmt,... )
{
	va_list ap;
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	fflush(stdout);
}

void shell_flush(void)
{
	fflush(stdin);
	fflush(stdout);
	fsync(fileno(stdout));
}


void shell_prompt(void)
{
	shell_printf("\n\r%s %d.%d.%d>", FW_DESCRIPTION, FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_REVISION);
	//shell_printf("\n\r%s",SHELL_PROMPT);
}

void shell_error(void)
{
	shell_printf("\n\rERROR\n\r");
}

void shell_errorArguments(void)
{
	shell_printf("\n\rInvalid arguments\n\r");
}


int shell_getChar(void)
{
	int res;
	res = getchar_unlocked();
	if(res == EOF){
		clearerr(stdin);
	}
	if(res>0){
		return res;
	}
	return 0;
}

void shell_putChar(char c)
{
	putchar_unlocked(c);
	fflush(stdout);
	fsync(fileno(stdout));
}
int8_t shell_cli_init(void)
{
     BaseType_t res;
	TRACE(TRACE_SHELL_LEVEL,"Shell Task Start\n\r");
	/*OSTaskCreate(&Shell_CLI_TaskTCB,
					 "Shell CLI Start Task",
					  shell_cli_task,
					  DEF_NULL,
					  SHELL_CLI_TASK_PRIO,
					 &Shell_CLI_TaskStk[0],
					 (SHELL_CLI_TASK_STK_SIZE / 10u),
					 SHELL_CLI_TASK_STK_SIZE,
					  0u,
					  0u,
					  DEF_NULL,
					 (OS_OPT_TASK_STK_CLR),
					 &err);*/
     res = systemTaskCreate(&shell_cli_task, "shell_task", configMINIMAL_STACK_SIZE*4, NULL, SHELL_CLI_TASK_PRIO, &shell_task_handle);
     if(res == pdPASS && shell_task_handle != NULL )
          return 0;
     else
          return -1;

}
