/*
 * trace.c
 *
 *  Created on: 31 de jul. de 2023
 *      Author: Alberto - NARRANZ Soluciones S.L.
 */

#include "trace.h"

int8_t trace_level = 0;

int8_t trace_init(void)
{
	trace_level = 0;
	return 0;
}

int8_t trace_deinit(void)
{
    return 0;
}

void trace_setLevel(int8_t level)
{
	trace_level = level;
}

int8_t trace_getLevel(void)
{
    return 0;
}


void trace(int8_t level, const char *fmt,... )
{
	if(level & trace_level)
	{
		va_list ap;
		va_start(ap, fmt);
		vprintf(fmt, ap);
		va_end(ap);
	}
}

void trace_hex(int8_t level, uint8_t *string, uint16_t len)
{
	uint16_t i;
	if(level & trace_level){
		for(i = 0; i < len; i++)
			TRACE(level,  " %02X", string[i]);
		TRACE(level, "\r\n");
	}
}
