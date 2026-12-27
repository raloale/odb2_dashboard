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

/*** Include Files ***********************************************************/
#include "I2Cbus.h"

#include "xparameters.h"
#include "trace.h"

#include "xiicps.h"

/*** Constant Definitions ****************************************************/

#define TRACE_SENSORS_TAG    "I2C"

#define IIC_BASEADDR XPAR_I2C0_BASEADDR


/*** Type Definitions ********************************************************/

/*** Macros (Inline Functions) Definitions ***********************************/

/*** Function Prototypes *****************************************************/


/*** Variable Definitions ****************************************************/

int I2C_Init(I2C_Device *device) {
    XIicPs_Config *ConfigPtr;
    int Status;

    ConfigPtr = XIicPs_LookupConfig(IIC_BASEADDR);
    if (ConfigPtr == NULL) {
        return XST_FAILURE;
    }

    device->I2CAddress = ConfigPtr->BaseAddress;

    Status = XIicPs_CfgInitialize(&device->Iic, ConfigPtr, ConfigPtr->BaseAddress);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    XIicPs_SetSClk(&device->Iic, 100000); // Set I2C clock to 100kHz

    return XST_SUCCESS;
}

int I2C_Write(I2C_Device *device, u8 *data, int length, u16 device_address) {
    int Status;

    //IicPs_MasterSend(&device->Iic, data, length, device_address);

    return XIicPs_MasterSendPolled(&device->Iic, data, length, device_address);
}

int I2C_Read(I2C_Device *device, u8 *buffer, int length) {
    int Status;

    Status = XIicPs_MasterRecvPolled(&device->Iic, buffer, length, device->I2CAddress);
    if (Status != XST_SUCCESS) {
        xil_printf("IIC Read Failed\r\n");
        return XST_FAILURE;
    }

    return XST_SUCCESS;
}

