/*
 * sht3x.h
 */

#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "xiicps.h"
#include "xparameters.h"
#include "xil_printf.h"

#define IIC_BASEADDR XPAR_I2C0_BASEADDR

typedef struct {
    XIicPs Iic;
    u16 DeviceId;
    u32 I2CAddress;
} I2C_Device;

int I2C_Init(I2C_Device *device);
int I2C_Write(I2C_Device *device, u8 *data, int length, u16 device_address);
int I2C_Read(I2C_Device *device, u8 *buffer, int length);

#endif // I2C_BUS_H