#include "gc9a01_port.h"
#include "xparameters.h"
#include "xspi.h"
#include "xgpio.h"
#include "FreeRTOS.h"
#include "task.h"
#define DC_BIT 1U
#define RESET0_BIT 2U
#define RESET1_BIT 4U
#define SPI_CHUNK 256U
static XSpi spi;
static XGpio gpio;
static u32 gpio_state=RESET0_BIT|RESET1_BIT;
static u8 rx[SPI_CHUNK];
static int ready=0;
static int active=-1;
static void gpio_commit(void){XGpio_DiscreteWrite(&gpio,1,gpio_state);}
void gc9a01_port_dc(int high){if(high)gpio_state|=DC_BIT;else gpio_state&=~DC_BIT;gpio_commit();}
int gc9a01_port_init(void){
    if(ready)return XST_SUCCESS;
    XGpio_Config *g=XGpio_LookupConfig(XPAR_AXI_GPIO_0_BASEADDR);
    XSpi_Config *c=XSpi_LookupConfig(XPAR_AXI_QUAD_SPI_0_BASEADDR);
    int s;
    if(!g||!c)return XST_FAILURE;
    s=XGpio_CfgInitialize(&gpio,g,g->BaseAddress);if(s!=XST_SUCCESS)return s;
    XGpio_SetDataDirection(&gpio,1,0);gpio_commit();
    s=XSpi_CfgInitialize(&spi,c,c->BaseAddress);if(s!=XST_SUCCESS)return s;
    s=XSpi_SetOptions(&spi,XSP_MASTER_OPTION|XSP_MANUAL_SSELECT_OPTION);
    if(s!=XST_SUCCESS)return s;
    XSpi_Start(&spi);
    XSpi_IntrGlobalDisable(&spi);
    s=XSpi_SetSlaveSelect(&spi,0);if(s!=XST_SUCCESS)return s;
    ready=1;return XST_SUCCESS;
}
int gc9a01_port_reset(u8 id){
    if(!ready||id>1||active!=-1)return XST_FAILURE;
    u32 bit=id?RESET1_BIT:RESET0_BIT;
    gpio_state|=bit;gpio_commit();vTaskDelay(pdMS_TO_TICKS(10));
    gpio_state&=~bit;gpio_commit();vTaskDelay(pdMS_TO_TICKS(20));
    gpio_state|=bit;gpio_commit();vTaskDelay(pdMS_TO_TICKS(120));
    return XST_SUCCESS;
}
int gc9a01_port_begin(u8 id){
    if(!ready||id>1||active!=-1)return XST_FAILURE;
    int s=XSpi_SetSlaveSelect(&spi,1U<<id);
    if(s==XST_SUCCESS)active=id;
    return s;
}
int gc9a01_port_end(void){
    if(!ready||active==-1)return XST_FAILURE;
    int s=XSpi_SetSlaveSelect(&spi,0);
    active=-1;return s;
}
int gc9a01_port_write_raw(const u8 *data,u32 len){
    if(!ready||active==-1||(len&&!data))return XST_FAILURE;
    while(len){
        u32 n=len>SPI_CHUNK?SPI_CHUNK:len;
        int s=XSpi_Transfer(&spi,(u8 *)data,rx,n);
        if(s!=XST_SUCCESS)return s;
        data+=n;len-=n;
    }
    return XST_SUCCESS;
}
int gc9a01_port_command(u8 id,u8 cmd,const u8 *data,u32 len){
    if(len&&!data)return XST_INVALID_PARAM;
    int s=gc9a01_port_begin(id);if(s!=XST_SUCCESS)return s;
    gc9a01_port_dc(0);
    s=gc9a01_port_write_raw(&cmd,1);
    if(s==XST_SUCCESS&&len){gc9a01_port_dc(1);s=gc9a01_port_write_raw(data,len);}
    int e=gc9a01_port_end();return s!=XST_SUCCESS?s:e;
}
int gc9a01_port_begin_ramwr(u8 id){
    const u8 cmd=0x2C;
    int s=gc9a01_port_begin(id);if(s!=XST_SUCCESS)return s;
    gc9a01_port_dc(0);
    s=gc9a01_port_write_raw(&cmd,1);
    if(s!=XST_SUCCESS){(void)gc9a01_port_end();return s;}
    gc9a01_port_dc(1);return XST_SUCCESS;
}
int gc9a01_port_pixels(u8 id,const u8 *data,u32 len){
    if(len&&!data)return XST_INVALID_PARAM;
    int s=gc9a01_port_begin(id);if(s!=XST_SUCCESS)return s;
    gc9a01_port_dc(1);s=gc9a01_port_write_raw(data,len);
    int e=gc9a01_port_end();return s!=XST_SUCCESS?s:e;
}
int gc9a01_port_probe(u8 id,const u8 *data,u32 len){return gc9a01_port_pixels(id,data,len);}
