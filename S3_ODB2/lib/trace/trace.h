/*
 * trace.h
 *
 *  Created on: 20 de may. de 2020
 *      Author: Adrian - NARRANZ Soluciones S.L.
 */

#ifndef DRIVER_HG_INC_TRACE_H_
#define DRIVER_HG_INC_TRACE_H_

#define TRACE_APP          	(1<<0)      // NVS, SHELL, WD
#define TRACE_LIGHT       	(1<<1)
#define TRACE_MODBUS       	(1<<2)
#define TRACE_GPIO			(1<<3)
#define TRACE_POT		    (1<<4)
#define TRACE_SHT30		    (1<<5)
#define TRACE_ADC		    (1<<6)
#define TRACE_OTA		    (1<<7)

#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* Set the top value of priority. If the level of trace is lower than this
   the message is showed */
void trace_setLevel(int8_t level);

int8_t trace_init(void);
int8_t trace_deinit(void);

/* Return current level */
int8_t trace_getLevel(void);

/* Write in stdout a format message */
void trace(int8_t level, const char *fmt,... );
void trace_hex(int8_t level,uint8_t *string, uint16_t len);

/* We must use the following macros */

#if _TRACE_ENABLE == TRUE
    #define TRACE(a...) 		trace(a)
	#define TRACE_HEX(a...)		trace_hex(a)
#else
    #define TRACE(a...)
	#define TRACE_HEX(a...)
#endif


#endif /* DRIVER_HG_INC_TRACE_H_ */
