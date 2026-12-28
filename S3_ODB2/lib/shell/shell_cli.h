#ifndef __SHELL_CLI_H_
#define __SHELL_CLI_H_

#include <stdint.h>

/**
 * max number of character for a command line passed to the shell
 */
#define SHELL_MAX_CMD_LINE	128

/**
 * max number of arguments passed with one command to the shell
 */
#define SHELL_MAX_ARGS 		 3

/**
 * max number of character for a single argument form a command line passed to the shell
 */
#define SHELL_MAX_ARG_LEN	128

/**
 * return code given when processing of a command line was OK
 */
#define SHELL_PROCESS_OK		 0

/**
 * ERROR maximum number of arguments was reached
 */
#define SHELL_PROCESS_ERR_ARGS_MAX	0xfff0

/**
 * ERROR maximum number of chars for an argument was reached
 */
#define SHELL_PROCESS_ERR_ARGS_LEN	0xfff1

/**
 * ERROR unknown command
 */
#define SHELL_PROCESS_ERR_CMD_UNKN 0xfff2

/**
 * Single command argument
 */
typedef struct {
     /**
      * Value representing the argument
      */
     char 			val[SHELL_MAX_ARG_LEN];
} shell_cmd_arg;

/**
 * All arguments from a single command line
 */
typedef struct {
     /**
      * Number of arguments
      */
     uint16_t			count;

     /**
      * The arguments
      */
     shell_cmd_arg		args[SHELL_MAX_ARGS];
} shell_cmd_args;

/**
 * Definition of a single shell command
 */
typedef struct {
     /**
      * Name of the command
      */
     const char 		*cmd;

     /**
      * Description of the command
      */
     const char		*desc;

     /**
      * Functino called when executing the commmand
      */
     int (*func)(shell_cmd_args *args);
} shell_cmd;

/**
 * All shell commands knwon by the shell
 */
typedef struct {
     /**
      * Number of commands
      */
     uint16_t			count;

     /**
      * The commands
      */
     shell_cmd			cmds[];
} shell_cmds;

/**
 * Return the length of a given string.
 *
 * @param[in]	str	string for which to calculate the length
 * @return		length of str
 */
int shell_str_len(char *str);

/**
 * Comapre str1 with given length len1 to str2 with given length len2.
 *
 * @param[in] 	str1	first string
 * @param[in] 	str2	second string
 * @param[in] 	len1	length of first string
 * @param[in] 	len2	length of second string
 * @return	0 if str1 euqals str2, 1 if len1 > len2, 2 if str1 != str2
 */
int shell_str_cmp(char *str1, char *str2, int len1, int len2);

/**
 * Parse the integer value from str and return it.
 *
 * @param[in]	str from which to parse the integer value.
 * @return	the integer value of str
 */
int shell_parse_int(char *str);

/**
 * Process a command line string given in cmd_line against the
 * commands given by cmds. If the command form cmd_line matches
 * against a command string defined in cmds, the function callback
 * for that command is executet.
 * <br/>
 * Note: the arguments form the command line are passed to the command
 * function, but the command function is responsible for checkeing the arguemts.
 *
 * @param[in]	*cmds	pointer to shell commands structure
 * @param[in]	*cmd_line	pointer to command line string
 * @return 	SHELL_PROCESS_OK if command and arguments where understood,
 * 			SHELL_PROCESS_ERR_ARGS_MAX if to many arguments are given,
 * 			SHELL_PROCESS_ERR_ARGS_LEN if an argument string was too long,
 * 			SHELL_PROCESS_ERR_CMD_UNK if the command was unknown
 */
int shell_process_cmds(shell_cmds *cmds, char *cmd_line);

/**
 * Process a command line. For details see {@link shell_process_cmds}.
 * This method has to be implemented by a specific shell. The implementation
 * must pass a valid {@link shell_cmds} struct to {@link shell_process_cmds}.
 *
 * @param[in]	*cmd_line see {@link shell_process_cmds}
 * @return 	see {@link shell_process_cmds}
 */
int shell_process(char *cmd_line);



void shell_printf( const char *fmt,... );
void shell_flush(void);
void shell_prompt(void);
void shell_error(void);
int shell_getChar(void);
void shell_errorArguments(void);

void shell_putChar(char c);

void shell_event();

int8_t shell_cli_init(void);


#endif
