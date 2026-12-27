#include "gc9a01_port.h"
#include "FreeRTOS.h"
#include "task.h"
#include "xgpio.h"
#include "xparameters.h"
#include "xspi.h"
#include <string.h>
#define DC 1U
#define RST0 2U
#define RST1 4U
static XSpi spi;
static XGpio gpio;
static u32 gpio_value = RST0 | RST1;
static int ready = 0;
static u8 rx[256];

static void write_gpio(void) { XGpio_DiscreteWrite(&gpio, 1, gpio_value); }

void gc9a01_port_dc(int high) {
  if (high)
    gpio_value |= DC;
  else
    gpio_value &= ~DC;
  write_gpio();
}

static int select_id(u8 id) {
  if (id > 1)
    return XST_INVALID_PARAM;
  return XSpi_SetSlaveSelect(&spi, (u32)1U << id);
}

static int transfer(u8 id, const u8 *p, u32 n) {
  int s = select_id(id);
  if (s != XST_SUCCESS)
    return s;
  while (n) {
    u32 k = n > sizeof(rx) ? sizeof(rx) : n;
    /* XSpi polling transfer uses non-const send pointer but does not modify it.
     */
    s = XSpi_Transfer(&spi, (u8 *)p, rx, k);
    if (s != XST_SUCCESS)
      break;
    p += k;
    n -= k;
  }
  (void)XSpi_SetSlaveSelect(&spi, 0);
  return s;
}

static int transfer_bytes(const u8 *data, u32 length)
{
    if (length && data == NULL)
        return XST_INVALID_PARAM;

    int status = XST_SUCCESS;

    while (length > 0)
    {
        u32 chunk = length;

        if (chunk > sizeof(rx))
            chunk = sizeof(rx);

        status = XSpi_Transfer(
            &spi,
            (u8 *)data,
            rx,
            chunk
        );

        if (status != XST_SUCCESS)
            return status;

        data += chunk;
        length -= chunk;
    }

    return status;
}

int gc9a01_port_begin(u8 id)
{
    if (!ready || id > 1)
        return XST_FAILURE;

    return XSpi_SetSlaveSelect(
        &spi,
        (u32)1U << id
    );
}

int gc9a01_port_end(void)
{
    if (!ready)
        return XST_FAILURE;

    return XSpi_SetSlaveSelect(&spi, 0);
}

int gc9a01_port_init(void) {
  if (ready)
    return XST_SUCCESS;
  XGpio_Config *g = XGpio_LookupConfig(XPAR_AXI_GPIO_0_BASEADDR);
  XSpi_Config *c = XSpi_LookupConfig(XPAR_AXI_QUAD_SPI_0_BASEADDR);
  int s;
  if (!g || !c)
    return XST_FAILURE;
  s = XGpio_CfgInitialize(&gpio, g, g->BaseAddress);
  if (s != XST_SUCCESS)
    return s;
  XGpio_SetDataDirection(&gpio, 1, 0);
  write_gpio();
  s = XSpi_CfgInitialize(&spi, c, c->BaseAddress);
  if (s != XST_SUCCESS)
    return s;
  s = XSpi_SetOptions(&spi, XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION);
  if (s != XST_SUCCESS)
    return s;
  XSpi_Start(&spi);
  XSpi_IntrGlobalDisable(&spi);
  s = XSpi_SetSlaveSelect(&spi, 0);
  if (s != XST_SUCCESS)
    return s;
  ready = 1;
  return XST_SUCCESS;
}

int gc9a01_port_reset(u8 id) {
  if (!ready || id > 1)
    return XST_FAILURE;
  u32 mask = id ? RST1 : RST0;
  gpio_value |= mask;
  write_gpio();
  vTaskDelay(pdMS_TO_TICKS(10));
  gpio_value &= ~mask;
  write_gpio();
  vTaskDelay(pdMS_TO_TICKS(20));
  gpio_value |= mask;
  write_gpio();
  vTaskDelay(pdMS_TO_TICKS(120));
  return XST_SUCCESS;
}

int gc9a01_port_command(
    u8 id,
    u8 cmd,
    const u8 *data,
    u32 len
)
{
    if (len && data == NULL)
        return XST_INVALID_PARAM;

    int status = gc9a01_port_begin(id);

    if (status != XST_SUCCESS)
        return status;

    // Comando
    gc9a01_port_dc(0);

    status = transfer_bytes(&cmd, 1);

    // Parametros
    if (status == XST_SUCCESS && len > 0)
    {
        gc9a01_port_dc(1);

        status = transfer_bytes(data, len);
    }

    int end_status = gc9a01_port_end();

    return (status != XST_SUCCESS)
        ? status
        : end_status;
}

int gc9a01_port_pixels(
    u8 id,
    const u8 *data,
    u32 len
)
{
    if (len && data == NULL)
        return XST_INVALID_PARAM;

    int status = gc9a01_port_begin(id);

    if (status != XST_SUCCESS)
        return status;

    gc9a01_port_dc(1);

    status = transfer_bytes(data, len);

    int end_status = gc9a01_port_end();

    return (status != XST_SUCCESS)
        ? status
        : end_status;
}

int gc9a01_port_probe(u8 id, const u8 *data, u32 len) {
  return gc9a01_port_pixels(id, data, len);
}

int gc9a01_port_write_raw(
    const u8 *data,
    u32 len
)
{
    if (!ready)
        return XST_FAILURE;

    return transfer_bytes(data, len);
}

int gc9a01_port_begin_ramwr(u8 id)
{
    const u8 cmd = 0x2C;

    int status = gc9a01_port_begin(id);

    if (status != XST_SUCCESS)
        return status;

    gc9a01_port_dc(0);

    status = gc9a01_port_write_raw(&cmd, 1);

    if (status != XST_SUCCESS)
    {
        gc9a01_port_end();
        return status;
    }

    gc9a01_port_dc(1);

    return XST_SUCCESS;
}