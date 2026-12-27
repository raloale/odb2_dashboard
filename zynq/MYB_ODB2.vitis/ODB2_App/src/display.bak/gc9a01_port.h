#ifndef GC9A01_PORT_H
#define GC9A01_PORT_H
#include "xil_types.h"
#include "xstatus.h"
int gc9a01_port_init(void);
int gc9a01_port_reset(u8 id);
int gc9a01_port_command(u8 id,u8 cmd,const u8 *data,u32 len);
int gc9a01_port_pixels(u8 id,const u8 *data,u32 len);
int gc9a01_port_probe(u8 id,const u8 *data,u32 len);
void gc9a01_port_dc(int high);
int gc9a01_port_begin(u8 id);

int gc9a01_port_end(void);

int gc9a01_port_write_raw(
    const u8 *data,
    u32 len
);
int gc9a01_port_begin_ramwr(u8 id);
#endif
