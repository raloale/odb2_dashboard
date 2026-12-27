/*
 * spi_rf_config.h
 *
 *  Created on: Jun 15, 2024
 *  Author: ralonso
 */

#ifndef SCL3300_H_
#define SCL3300_H_

/* 0. INFO                        ==============================================
 *
 * This library requires SPI_MASTER Dave app, called SPI_MASTER_RF whit this configuration:
 *  - Bus Speed: 10Khz
 *  - 3 slave lines
 *  - MSB First
 *  - SPI Mode 0: Clock Low if inactive, Transmit on Rising, Receive on Falling
 *
 * */


/* 1. INCLUDE FILES (HEADER FILES)============================================== */

#include <sys/_stdint.h>

/* 2. DEFINITIONS   ============================================================ */
//Define allowed commands to SCL3300 inclinometer
#define RdAccX		0x040000f7
#define RdAccY		0x080000fd
#define RdAccZ		0x0c0000fb
#define RdSTO		0x100000e9
#define EnaAngOut	0xb0001f6f
#define RdAngX		0x240000c7
#define RdAngY		0x280000cd
#define RdAngZ		0x2c0000cb
#define RdTemp		0x140000ef
#define RdStatSum	0x180000e5
#define RdErrFlg1	0x1c0000e3
#define RdErrFlg2	0x200000c1
#define RdCMD		0x340000df
#define ChgMode1	0xb400001f
#define ChgMode2	0xb4000102
#define ChgMode3	0xb4000225
#define ChgMode4	0xb4000338
#define SetPwrDwn	0xb400046b
#define WakeUp		0xb400001f
#define SWreset		0xb4002098
#define RdWHOAMI	0x40000091
#define RdSer1		0x640000a7
#define RdSer2		0x680000AD
#define RdCurBank	0x7c0000b3
#define SwtchBnk0	0xfc000073
#define SwtchBnk1	0xfc00016e

/* 3. TYPES         ============================================================ */
typedef struct {
    float AccX;
    float AccY;
    float AccZ;
    //int16_t STO;
    float tempC;

    float AngX;
    float AngY;
    float AngZ;
    // uint16_t StatusSum;
    // uint16_t WHOAMI;
} SCL3300data_t;

/* 4. DATA         ============================================================ */

/* 5. API PROTOTYPES=========================================================== */

#ifdef __cplusplus
extern "C" {
#endif

uint8_t scl3300_get_status(void);
int8_t scl3300_init(void);
uint8_t scl3300_startup(uint8_t mode);

uint32_t scl3300_readSerialNumber(void);
uint8_t scl3300_readAngles(SCL3300data_t *data);
uint8_t scl3300_readAcceleration(SCL3300data_t *data);
uint8_t scl3300_readTemperature(SCL3300data_t *data);

#ifdef __cplusplus
}
#endif


#endif /* SCL3300_H_ */
