/******************************************************************************
* Copyright (C) 2025 Indra Sistemas, S,A.  All rights reserved.
******************************************************************************/

/*****************************************************************************
* @file trigger.c
*
* FIXME Description
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver   Who       Date     Changes
* ----- --------- -------- -----------------------------------------------
* 1.00a ralonso   06/01/25 First release
*
* </pre>
******************************************************************************/

/*** 1. Includes *************************************************************/
#include "sht3x.h"

#include "xparameters.h"
#include "trace.h"

#include "xiicps.h"

/*** 2. Definitions **********************************************************/
#define TRACE_SENSORS_TAG    "sht3x"

#define SHT3X_I2C_ADDR 0x44
#define SHT3X_CMD_MEASURE_HIGHREP 0x2400

/*** 3. Types/Structures *****************************************************/

/*** 4. Data/Variables *******************************************************/
XIicPs Iic;

/*** 5. Internal Api Prototypes **********************************************/
void SSD1306_WriteCommand(u8 command);
void SSD1306_WriteData(u8 data);

XIicPs Iic;

int8_t sht3x_init(I2C_Device *device){
    Iic = device->Iic;
    return XST_SUCCESS;    
}

int8_t sht3x_readTemperature(sht3x_data_t *data) {
    u8 WriteBuffer[2];
    u8 ReadBuffer[6];
    int Status;
    char buffer[50];

    // Send measurement command
    WriteBuffer[0] = (SHT3X_CMD_MEASURE_HIGHREP >> 8) & 0xFF;
    WriteBuffer[1] = SHT3X_CMD_MEASURE_HIGHREP & 0xFF;
    Status = XIicPs_MasterSendPolled(&Iic, WriteBuffer, 2, SHT3X_I2C_ADDR);
    if (Status != XST_SUCCESS) {
        xil_printf("IIC Send Failed\r\n");
        return 1;
    }

    // Wait for measurement to complete
    usleep(50000);

    // Read measurement data
    Status = XIicPs_MasterRecvPolled(&Iic, ReadBuffer, 6, SHT3X_I2C_ADDR);
    if (Status != XST_SUCCESS) {
        xil_printf("IIC Receive Failed\r\n");
        return 2;
    }

    // Calculate temperature
    u16 TempRaw = (ReadBuffer[0] << 8) | ReadBuffer[1];
    //xil_printf("Temperature: %d \r\n", TempRaw);
    data->temperature = -45.0 + 175.0 * ((float)TempRaw / 65535.0);

    // Calculate humidity
    u16 HumRaw = (ReadBuffer[3] << 8) | ReadBuffer[4];
    //xil_printf("Temperature: %d \r\n", HumRaw);
    data->humidity = 100.0 * ((float)HumRaw / 65535.0);

    // Convert float to string and print
    //snprintf(buffer, sizeof(buffer), "Temperature: %.2f C\r\n", Temperature);
    //xil_printf("%s", buffer);
    //snprintf(buffer, sizeof(buffer), "Humidity: %.2f %%\r\n", Humidity);
    //xil_printf("%s", buffer);
    return 0;
}

