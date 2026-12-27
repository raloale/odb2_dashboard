/******************************************************************************
* Copyright (C) 2025 Indra Sistemas, S.A..  All rights reserved.
* License-Identifier: 
******************************************************************************/

/*** 0. Info *****************************************************************/
/**
* @file dsp.h
*
* SHT3x sensor libraryt (header)
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who        Date     Changes
* ----- ---------- -------- -----------------------------------------------
* 1.00a ralonso    01/02/25 First release
*
* </pre>
******************************************************************************/

#ifndef SHT3X_H_
#define SHT3X_H_

/*** 1. Includes *************************************************************/
#include <sys/_stdint.h>
#include "xiicps.h"
#include "I2Cbus.h"

/*** 2. Definitions **********************************************************/

/*** 3. Types/Structures *****************************************************/
typedef struct {
    float temperature;
    float humidity;
} sht3x_data_t;

/*** 4. Data/Variables *******************************************************/

/*** 5. Api Prototypes *******************************************************/

#ifdef __cplusplus
extern "C" {
#endif

int8_t sht3x_init(I2C_Device *device);
int8_t sht3x_readTemperature(sht3x_data_t *data);

#ifdef __cplusplus
}
#endif

#endif /* SHT3X_H_ */