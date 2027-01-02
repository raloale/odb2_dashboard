#ifndef __SHELLCLICMD_H_
#define __SHELLCLICMD_H_

#include "shell_cli.h"

void shell_cli_task(void *p_arg);
int shell_error_param(int count, int expected_count);
int shell_get_bool_param(char *str);
int shell_cmd_help(shell_cmd_args *args);
int shell_cmd_reset(shell_cmd_args *args);
int shell_cmd_version(shell_cmd_args *args);
int shell_cmd_led(shell_cmd_args *args);
int shell_cmd_obd(shell_cmd_args *args);
int shell_cmd_matrix(shell_cmd_args *args);

int8_t shell_bussy(void);

#endif
