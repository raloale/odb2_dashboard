/******************************************************************************
* Copyright (C) 2025 Indra Sistemas, S.A..  All rights reserved.
* License-Identifier: 
******************************************************************************/

/*** 0. Info *****************************************************************/
/**
* @file scl3300.c
*
* Radar signal processing library (source)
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

/*** 1. Includes *************************************************************/
#include "scl3300.h"
#include "trace.h"
#include "xparameters.h"
#include "xspi.h" /* SPI device driver */
#include "xspi_l.h"
#include <stdbool.h>
#include <stdint.h>

/*** 2. Definitions **********************************************************/
#define SCL3300_TAG "scl3300"
#define SPI_SCL3300_BASEADDR XPAR_XSPI_1_BASEADDR

#define SCL3300_FAILURE 1
#define SCL3300_OK 0

#define CS_DISABLE 0x00
#define CS_ENABLE 0x01

/*** 3. Types/Structures *****************************************************/

/*** 4. Data/Variables *******************************************************/
static XSpi SpiInstance; /* The instance of the SPI device */

uint8_t spi_tx_buffer[4] = {0, 0, 0, 0};
uint8_t spi_rx_buffer[4] = {0, 0, 0, 0};

uint8_t crcerr, statuserr;

uint8_t scl3300_mode;
uint8_t scl3300_status = 1;         // scl3300_status 
                                    // bit0: SCL3300 [0] on | [1] off -- always actived
                                    // bit1: SCL3300 initialize (startup)

/*** 5. Internal Api Prototypes **********************************************/
uint32_t scl3300_transfer(uint32_t regData);

static uint8_t CalculateCRC(uint32_t Data);
static uint8_t CRC8(uint8_t BitValue, uint8_t CRC);
static float calculateAngle(int16_t data);
static float calculateAcceleration(int16_t data);
static float calculateTemperature(int16_t data);

/*** 6. Functions ************************************************************/

uint8_t scl3300_get_status(void){
    return scl3300_status;
}

int8_t scl3300_init(void) {
  int Status;
  XSpi_Config *ConfigPtr; /* Pointer to Configuration data */

  /*
   * Initialize the SPI driver so that it is  ready to use.
   */
  ConfigPtr = XSpi_LookupConfig(SPI_SCL3300_BASEADDR);
  if (ConfigPtr == NULL) {
    TRACE_ERR(TRACE_SENSORS, SCL3300_TAG,
              "SPI Initialization Failed: XST_DEVICE_NOT_FOUND \r\n");
    return XST_DEVICE_NOT_FOUND;
  }

  Status = XSpi_CfgInitialize(&SpiInstance, ConfigPtr, ConfigPtr->BaseAddress);
  if (Status != XST_SUCCESS) {
    TRACE_ERR(TRACE_SENSORS, SCL3300_TAG,
              "SPI Initialization Failed: XST_FAILURE \r\n");
    return XST_FAILURE;
  }

  /*
   * Perform a self-test to ensure that the hardware was built correctly.
  Status = XSpi_SelfTest(&SpiInstance);
  if (Status != XST_SUCCESS) {
    TRACE_ERR(TRACE_SENSORS, SCL3300_TAG, "SPI SelfTest Failed: XST_FAILURE
  \r\n"); return XST_FAILURE;
  }
   */

  /*
   * Run loopback test only in case of standard SPI mode.
  if (SpiInstance.SpiMode != XSP_STANDARD_MODE) {
    return XST_SUCCESS;
  }
   */

  /*
   * Set the Spi device as a master and in loopback mode.
   */
  Status = XSpi_SetOptions(&SpiInstance,
                           XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION);
  if (Status != XST_SUCCESS) {
    TRACE_ERR(TRACE_SENSORS, SCL3300_TAG,
              "SPI Config Failed: XST_FAILURE \r\n");
    return XST_FAILURE;
  }

  // Set SPI mode to Mode 0 (CPOL = 0, CPHA = 0)
  // XSpi_SetOptions(&SpiInstance, XSP_CLK_ACTIVE_LOW_OPTION |
  // XSP_CLK_PHASE_1_OPTION);

  // Start the SPI driver so that the device is enabled.
  XSpi_Start(&SpiInstance);

  // Disable Global interrupt to use polled mode operation
  XSpi_IntrGlobalDisable(&SpiInstance);

  // Desactivar esclavo (activo bajo)
  // XSpi_SetSlaveSelect(&SpiInstance, 0x01);

  return XST_SUCCESS;
}


uint32_t scl3300_transfer(uint32_t regData) {
    XSpi_SetSlaveSelect(&SpiInstance, CS_ENABLE);

    spi_tx_buffer[0] = (regData >> 24) & 0xFF;
    spi_tx_buffer[1] = (regData >> 16) & 0xFF;
    spi_tx_buffer[2] = (regData >> 8) & 0xFF;
    spi_tx_buffer[3] = regData & 0xFF;

    XSpi_Transfer(&SpiInstance, spi_tx_buffer, spi_rx_buffer, 4);

    XSpi_SetSlaveSelect(&SpiInstance, CS_DISABLE);
    usleep(20);

    uint32_t scl3300_data = (spi_rx_buffer[0] << 24) | (spi_rx_buffer[1] << 16) | (spi_rx_buffer[2] << 8) | spi_rx_buffer[3];
    uint8_t crc = CalculateCRC(scl3300_data);

    TRACE(TRACE_SENSORS, SCL3300_TAG,
        " >> %02X %02X %02X %02X << %02X %02X %02X %02X CRC(%02X) \r\n", spi_tx_buffer[0],
        spi_tx_buffer[1], spi_tx_buffer[2], spi_tx_buffer[3], spi_rx_buffer[0],
        spi_rx_buffer[1], spi_rx_buffer[2], spi_rx_buffer[3], crc);

    // Check crc and update crcerr
    crcerr = (crc == spi_rx_buffer[0]);

    // Check RS spi_rx_buffer[3] & 0x3
    statuserr = ((spi_rx_buffer[3] & 0x03) == 0x01);

    return scl3300_data;
}

// Calculate CRC for 24 MSB's of the 32 bit dword
// (8 LSB's are the CRC field and are not included in CRC calculation)
uint8_t CalculateCRC(uint32_t Data) {
    uint8_t BitIndex;
    uint8_t BitValue;
    uint8_t CRC;
    CRC = 0xFF;
    for (BitIndex = 31; BitIndex > 7; BitIndex--) {
        BitValue = (uint8_t)((Data >> BitIndex) & 0x01);
        CRC = CRC8(BitValue, CRC);
    }
    CRC = (uint8_t)~CRC;
    return CRC;
}

uint8_t CRC8(uint8_t BitValue, uint8_t CRC) {
    uint8_t Temp;
    Temp = (uint8_t)(CRC & 0x80);
    if (BitValue == 0x01) {
        Temp ^= 0x80;
    }
    CRC <<= 1;
    if (Temp > 0) {
        CRC ^= 0x1D;
    }
    return CRC;
}

//Convert raw angle value to degrees tilt
float calculateAngle(int16_t data) { //two's complement value expected
    // Return Angle in degrees
    float angle = (data / 16384.) * 90.; // 16384 = 2^14
    return angle;
}

//Convert raw accelerometer value to g's of acceleration
float calculateAcceleration(int16_t data){
  if (scl3300_mode == 1) return (float)data / 6000.;
  if (scl3300_mode == 2) return (float)data / 3000.;
  if (scl3300_mode == 3) return (float)data / 12000.;
  if (scl3300_mode == 4) return (float)data / 12000.;
  return (float)data / 12000.; //Default should never be reached
}

// Routine to get temperature in degrees Celsius
float calculateTemperature(int16_t data) {
  // Return calculated temperature in degrees C
  float temperature = -273. + (data / 18.9);
  return temperature;
}

uint8_t scl3300_startup(uint8_t mode) {

  // if (!setFastRead) beginTransmission(); //Set up this SPI port/bus
  // XSpi_SetSlaveSelect(&SpiInstance, CS_ENABLE);

  // SW Reset  --> B4002098h
  scl3300_transfer(SwtchBnk0);
  scl3300_transfer(SWreset);
  // Wait 1ms
  usleep(1000);
  // Set Measurement mode -- if not set, mode2 is used
  switch (mode) {
  case 1: // Change to mode 1 --> 0xB400001F
    scl3300_transfer(ChgMode1);
    // Write ANG_CTRL Enable angle outputs --> 0xB0001F6F
    scl3300_transfer(EnaAngOut);
    usleep(25000); // Wait 100 ms - Settling of signal path, Mode 1
    scl3300_mode = 1;
    break;
  case 2: // Change to mode 2 --> 0xB4000102
    scl3300_transfer(ChgMode2);
    // Write ANG_CTRL Enable angle outputs --> 0xB0001F6F
    scl3300_transfer(EnaAngOut);
    usleep(15000); // Wait 15 ms - Settling of signal path, Mode 2
    scl3300_mode = 2;
    break;
  case 3: // Change to mode 3 --> 0xB4000225
    scl3300_transfer(ChgMode3);
    // Write ANG_CTRL Enable angle outputs --> 0xB0001F6F
    scl3300_transfer(EnaAngOut);
    usleep(100000); // Wait 100 ms - Settling of signal path, Modes 3 and 4
    scl3300_mode = 3;
    break;
  default: // Change to mode 4 --> 0xB4000338
    scl3300_transfer(ChgMode4);
    // Write ANG_CTRL Enable angle outputs --> 0xB0001F6F
    scl3300_transfer(EnaAngOut);
    usleep(100000); // Wait 100 ms - Settling of signal path, Modes 3 and 4
    scl3300_mode = 4;
    break;
  }

  // Read STATUS - Clear status summary
  scl3300_transfer(RdStatSum);
  scl3300_transfer(RdStatSum); // Again, due to off-response protocol used
  uint32_t response = scl3300_transfer(RdStatSum); // And now we can get the real status
  TRACE(TRACE_SENSORS, SCL3300_TAG, "[startup] statusResponse: %x \r\n", response);

  scl3300_transfer(RdWHOAMI);
  response = scl3300_transfer(RdWHOAMI);

  if (crcerr || statuserr) {
    scl3300_status = scl3300_status & ~(1 << 1); // bit1: RF initialize off
    return -1;
  }
  scl3300_status = scl3300_status | (1 << 1); // bit1: RF initialize on

  uint16_t id = (response >> 8) & 0xFFFF;
  TRACE(TRACE_SENSORS, SCL3300_TAG, "[startup] statusResponse: %04X \r\n", id);

  // if (!setFastRead) endTransmission(); //Let go of SPI port/bus
  // XSpi_SetSlaveSelect(&SpiInstance, CS_DISABLE);
  return (id == 0xc1);
}

uint32_t scl3300_readSerialNumber(void) {
    uint8_t errorflag = 0;

    // Change active register bank to #1
    uint32_t response = scl3300_transfer(SwtchBnk1);
    if (crcerr || statuserr) errorflag = 1;

    // Read registers READ_SERIAL1 - 0x640000A7
    response = scl3300_transfer(RdSer1);
    if (crcerr || statuserr) errorflag = 1;

    // Read registers READ_SERIAL2 - 0x680000AD
    response = scl3300_transfer(RdSer2);
    if (crcerr || statuserr) errorflag = 1;
    uint32_t sn = (response >> 8) & 0xFFFF;

    // SPI Request SWITCH_TO_BANK_0 - 0xFC000073
    response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;
    sn =  ((response << 8) & 0xFFFF0000) | sn;
    TRACE(TRACE_SENSORS, SCL3300_TAG, "serial number: %08X %d\r\n", sn, sn);

    if (crcerr || statuserr || errorflag) return 0;
    return sn;
}


uint8_t scl3300_readAngles(SCL3300data_t *data) {
    uint8_t errorflag = 0;

    // Change active register bank to #0
    uint32_t response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;

    response = scl3300_transfer(RdAngX);
    if (crcerr || statuserr) errorflag = 1;

    response = scl3300_transfer(RdAngY);
    if (crcerr || statuserr) errorflag = 1;
    // read AngX
    data->AngX = calculateAngle((int16_t) ((response >> 8) & 0xFFFF));

    response = scl3300_transfer(RdAngZ);
    if (crcerr || statuserr) errorflag = 1;
    // read AngY
    data->AngY = calculateAngle((int16_t) ((response >> 8) & 0xFFFF));

    response = scl3300_transfer(RdTemp);
    if (crcerr || statuserr) errorflag = 1;
    // read AngZ
    data->AngZ = calculateAngle((int16_t) ((response >> 8) & 0xFFFF));

    // Change active register bank to #0
    response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;
    // read AccZ
    data->tempC = calculateTemperature((int16_t) ((response >> 8) & 0xFFFF));

    return errorflag;
}

uint8_t scl3300_readAcceleration(SCL3300data_t *data){
    uint8_t errorflag = 0;

    // Change active register bank to #0
    uint32_t response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;

    response = scl3300_transfer(RdAccX);
    if (crcerr || statuserr) errorflag = 1;

    response = scl3300_transfer(RdAccY);
    if (crcerr || statuserr) errorflag = 1;
    // read AccX
    data->AccX = calculateAcceleration((int16_t) ((response >> 8) & 0xFFFF));

    response = scl3300_transfer(RdAccZ);
    if (crcerr || statuserr) errorflag = 1;
    // read AccY
    data->AccY = calculateAcceleration((int16_t) ((response >> 8) & 0xFFFF));

    // Change active register bank to #0
    response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;
    // read AccZ
    data->AccZ = calculateAcceleration((int16_t) ((response >> 8) & 0xFFFF));

    return errorflag;
}

uint8_t scl3300_readTemperature(SCL3300data_t *data){
    uint8_t errorflag = 0;

    // Change active register bank to #0
    uint32_t response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;

    response = scl3300_transfer(RdTemp);
    if (crcerr || statuserr) errorflag = 1;

    // Change active register bank to #0
    response = scl3300_transfer(SwtchBnk0);
    if (crcerr || statuserr) errorflag = 1;
    // read AccZ
    data->tempC = calculateTemperature((int16_t) ((response >> 8) & 0xFFFF));

    return errorflag;
}
