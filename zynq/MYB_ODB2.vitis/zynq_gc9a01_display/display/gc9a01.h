#ifndef GC9A01_H
#define GC9A01_H
#include "xil_types.h"
int gc9a01_init(u8 id);
int gc9a01_set_window(u8 id,u16 x0,u16 y0,u16 x1,u16 y1);
int gc9a01_fill(u8 id,u16 rgb565);
#endif
