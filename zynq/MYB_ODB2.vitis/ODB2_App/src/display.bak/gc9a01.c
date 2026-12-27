#include "gc9a01.h"
#include "gc9a01_port.h"
#include "FreeRTOS.h"
#include "task.h"
#define TRY(expr) do{int _s=(expr);if(_s!=XST_SUCCESS)return _s;}while(0)
static int cmd(u8 id,u8 c){return gc9a01_port_command(id,c,0,0);}
static int reg(u8 id,u8 c,u8 v){return gc9a01_port_command(id,c,&v,1);}
int gc9a01_init(u8 id){
    TRY(gc9a01_port_reset(id));
    /* Common GC9A01A initialization sequence; validate with your module. */
    TRY(cmd(id,0xEF));TRY(reg(id,0xEB,0x14));
    TRY(cmd(id,0xFE));TRY(cmd(id,0xEF));
    {const u8 a[]={0x40,0x40,0x40};TRY(gc9a01_port_command(id,0xB6,a,3));}
    TRY(reg(id,0x36,0x08)); /* BGR order */
    TRY(reg(id,0x3A,0x05)); /* RGB565 */
    TRY(reg(id,0x90,0x08));
    {const u8 a[]={0x18,0x18,0x18,0x18};TRY(gc9a01_port_command(id,0xBD,a,4));}
    {const u8 a[]={0x6F,0x6F,0x6F,0x6F};TRY(gc9a01_port_command(id,0xBC,a,4));}
    TRY(reg(id,0xFF,0x60));TRY(reg(id,0xC3,0x13));TRY(reg(id,0xC4,0x13));
    TRY(reg(id,0xC9,0x22));TRY(reg(id,0xBE,0x11));
    {const u8 a[]={0x10,0x0E};TRY(gc9a01_port_command(id,0xE1,a,2));}
    {const u8 a[]={0x0E,0x10};TRY(gc9a01_port_command(id,0xDF,a,2));}
    {const u8 a[]={0x45,0x09,0x08,0x08,0x26,0x2A};TRY(gc9a01_port_command(id,0xF0,a,6));}
    {const u8 a[]={0x43,0x70,0x72,0x36,0x37,0x6F};TRY(gc9a01_port_command(id,0xF1,a,6));}
    {const u8 a[]={0x45,0x09,0x08,0x08,0x26,0x2A};TRY(gc9a01_port_command(id,0xF2,a,6));}
    {const u8 a[]={0x43,0x70,0x72,0x36,0x37,0x6F};TRY(gc9a01_port_command(id,0xF3,a,6));}
    TRY(reg(id,0xED,0x1B));TRY(reg(id,0xAE,0x77));TRY(reg(id,0xCD,0x63));
    {const u8 a[]={0x07,0x07,0x04};TRY(gc9a01_port_command(id,0x70,a,3));}
    TRY(reg(id,0xE8,0x34));
    {const u8 a[]={0x0F,0x02,0x01};TRY(gc9a01_port_command(id,0x62,a,3));}
    {const u8 a[]={0x0F,0x01,0x02};TRY(gc9a01_port_command(id,0x63,a,3));}
    {const u8 a[]={0x38,0x0F,0x01,0x08,0x08,0x08,0x0F,0x08};TRY(gc9a01_port_command(id,0x66,a,8));}
    {const u8 a[]={0x00,0x00,0x00,0x07,0x01,0x3F,0x3F};TRY(gc9a01_port_command(id,0x67,a,7));}
    {const u8 a[]={0x2D,0x0B,0x04};TRY(gc9a01_port_command(id,0x74,a,3));}
    {const u8 a[]={0x3F,0x3F};TRY(gc9a01_port_command(id,0x98,a,2));}
    TRY(cmd(id,0x35));TRY(cmd(id,0x21));TRY(cmd(id,0x11));
    vTaskDelay(pdMS_TO_TICKS(120));TRY(cmd(id,0x29));
    vTaskDelay(pdMS_TO_TICKS(20));return XST_SUCCESS;
}
int gc9a01_set_window(u8 id,u16 x0,u16 y0,u16 x1,u16 y1){
    if(x0>x1||y0>y1||x1>=240||y1>=240)return XST_INVALID_PARAM;
    u8 a[]={x0>>8,x0&255,x1>>8,x1&255};
    u8 b[]={y0>>8,y0&255,y1>>8,y1&255};
    TRY(gc9a01_port_command(id,0x2A,a,4));
    TRY(gc9a01_port_command(id,0x2B,b,4));
    return cmd(id,0x2C);
}
int gc9a01_fill(u8 id, u16 color)
{
    static u8 line[240 * 2];

    int status;

    // Preparar una linea RGB565
    for (u32 i = 0; i < 240; i++)
    {
        line[i * 2] = (u8)(color >> 8);
        line[i * 2 + 1] = (u8)(color & 0xFF);
    }

    // Configurar ventana completa
    status = gc9a01_set_window(
        id,
        0, 0,
        239, 239
    );

    if (status != XST_SUCCESS)
        return status;

    // Abrir transaccion de datos
    //status = gc9a01_port_begin(id);
    status = gc9a01_port_begin_ramwr(id);

    if (status != XST_SUCCESS)
        return status;

    gc9a01_port_dc(1);

    // Enviar las 240 lineas
    for (u32 y = 0; y < 240; y++)
    {
        status = gc9a01_port_write_raw(
            line,
            sizeof(line)
        );

        if (status != XST_SUCCESS)
            break;
    }

    int end_status = gc9a01_port_end();

    return (status != XST_SUCCESS)
        ? status
        : end_status;
}