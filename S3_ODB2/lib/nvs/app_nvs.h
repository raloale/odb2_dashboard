
#ifndef APP_NVS_H_
#define APP_NVS_H_
#include "stdint.h"
#include "systemPort.h"

int8_t nvs_Init(void);
int8_t nvs_Format(void);
int8_t nvs_ReadDebug(uint16_t *debug);
int8_t nvs_WriteDebug(uint16_t debug);

/** Factory Parameters **********************************/
int8_t nvs_ReadSerialNumber(uint32_t *serial_number);
int8_t nvs_WriteSerialNumber(uint32_t serial_number);

#endif

