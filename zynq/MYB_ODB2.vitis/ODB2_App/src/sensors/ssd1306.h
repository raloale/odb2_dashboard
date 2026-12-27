/******************************************************************************
* Copyright (C) 2025 Indra Sistemas, S.A..  All rights reserved.
* License-Identifier: 
******************************************************************************/

/*** 0. Info *****************************************************************/
/**
* @file dsp.h
*
* SSD1306 sensor libraryt (header)
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who        Date     Changes
* ----- ---------- -------- -----------------------------------------------
* 1.00a ralonso    22/08/25 First release
*
* </pre>
******************************************************************************/

#ifndef SSD1306_H_
#define SSD1306_H_

/*** 1. Includes *************************************************************/
#include <sys/_stdint.h>
#include "xiicps.h"
#include "I2Cbus.h"

/*** 2. Definitions **********************************************************/

/*** 3. Types/Structures *****************************************************/

/*** 4. Data/Variables *******************************************************/

/*** 5. Api Prototypes *******************************************************/

#ifdef __cplusplus
extern "C" {
#endif

int8_t ssd1306_init(I2C_Device *device);

void ssd1306_display();
void ssd1306_clearDisplay(void);

void ssd1306_setCursor(int16_t x, int16_t y);
int16_t ssd1306_getCursorX(void);
int16_t ssd1306_getCursorY(void);

void ssd1306_setTextColor(uint16_t c, uint16_t b);
void ssd1306_setTextSize(uint8_t s);

void ssd1306_draw_char(char c, uint8_t fontsize, int page, int col) ;
void ssd1306_print(const char *str, uint8_t fontsize, int page, int col);

void ssd1506_draw_logo(uint8_t logo);

#ifdef __cplusplus
}
#endif

#endif /* SSD1306_H_ */