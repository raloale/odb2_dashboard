#include "gc9a01_port.h"
#include "xparameters.h"
#include "xspi.h"
#include "xgpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#define DC 1U
#define RST0 2U
#define RST1 4U
static XSpi spi;
static XGpio gpio;
static u32 gpio_value=RST0|RST1;
static int ready=0;
static u8 rx[256];
static void write_gpio(void){XGpio_DiscreteWrite(&gpio,1,gpio_value);}
void gc9a01_port_dc(int high){if(high)gpio_value|=DC;else gpio_value&=~DC;write_gpio();}
static int select_id(u8 id){if(id>1)return XST_INVALID_PARAM;return XSpi_SetSlaveSelect(&spi,(u32)1U<<id);}
static int transfer(u8 id,const u8 *p,u32 n){
    int s=select_id(id);if(s!=XST_SUCCESS)return s;
    while(n){u32 k=n>sizeof(rx)?sizeof(rx):n;
        /* XSpi polling transfer uses non-const send pointer but does not modify it. */
        s=XSpi_Transfer(&spi,(u8 *)p,rx,k);
        if(s!=XST_SUCCESS)break;
        p+=k;n-=k;
    }
    (void)XSpi_SetSlaveSelect(&spi,0);
    return s;
}
int gc9a01_port_init(void){
    if(ready)return XST_SUCCESS;
    XGpio_Config *g=XGpio_LookupConfig(XPAR_AXI_GPIO_0_BASEADDR);
    XSpi_Config *c=XSpi_LookupConfig(XPAR_AXI_QUAD_SPI_0_BASEADDR);
    int s;if(!g||!c)return XST_FAILURE;
    s=XGpio_CfgInitialize(&gpio,g,g->BaseAddress);if(s!=XST_SUCCESS)return s;
    XGpio_SetDataDirection(&gpio,1,0);write_gpio();
    s=XSpi_CfgInitialize(&spi,c,c->BaseAddress);if(s!=XST_SUCCESS)return s;
    s=XSpi_SetOptions(&spi,XSP_MASTER_OPTION|XSP_MANUAL_SSELECT_OPTION);
    if(s!=XST_SUCCESS)return s;
    XSpi_Start(&spi);XSpi_IntrGlobalDisable(&spi);
    s=XSpi_SetSlaveSelect(&spi,0);if(s!=XST_SUCCESS)return s;
    ready=1;return XST_SUCCESS;
}
int gc9a01_port_reset(u8 id){
    if(!ready||id>1)return XST_FAILURE;
    u32 mask=id?RST1:RST0;
    gpio_value|=mask;write_gpio();vTaskDelay(pdMS_TO_TICKS(10));
    gpio_value&=~mask;write_gpio();vTaskDelay(pdMS_TO_TICKS(20));
    gpio_value|=mask;write_gpio();vTaskDelay(pdMS_TO_TICKS(120));
    return XST_SUCCESS;
}
int gc9a01_port_command(u8 id,u8 cmd,const u8 *data,u32 len){
    if(!ready||id>1||(len&&!data))return XST_FAILURE;
    gc9a01_port_dc(0);int s=transfer(id,&cmd,1);
    if(s!=XST_SUCCESS||!len)return s;
    gc9a01_port_dc(1);return transfer(id,data,len);
}
int gc9a01_port_pixels(u8 id,const u8 *data,u32 len){
    if(!ready||id>1||(len&&!data))return XST_FAILURE;
    gc9a01_port_dc(1);return len?transfer(id,data,len):XST_SUCCESS;
}
int gc9a01_port_probe(u8 id,const u8 *data,u32 len){return gc9a01_port_pixels(id,data,len);}
