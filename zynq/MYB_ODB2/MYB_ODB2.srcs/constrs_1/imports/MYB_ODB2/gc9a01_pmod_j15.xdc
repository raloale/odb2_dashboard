# ============================================
# MYD-C7Z010/20-V2
# Zynq-7020 - PMOD J15
# 2 x GC9A01
# Bank 13 - 3.3V
# ============================================

# SPI CLOCK
set_property PACKAGE_PIN Y7 [get_ports spi_sck]
set_property IOSTANDARD LVCMOS33 [get_ports spi_sck]

# SPI MOSI
set_property PACKAGE_PIN T5 [get_ports spi_mosi]
set_property IOSTANDARD LVCMOS33 [get_ports spi_mosi]

# SPI CS0
set_property PACKAGE_PIN Y6 [get_ports {spi_cs_n[0]}]
set_property IOSTANDARD LVCMOS33 [get_ports {spi_cs_n[0]}]

# SPI CS1
set_property PACKAGE_PIN U5 [get_ports {spi_cs_n[1]}]
set_property IOSTANDARD LVCMOS33 [get_ports {spi_cs_n[1]}]

# DC compartido
set_property PACKAGE_PIN V8 [get_ports {gpio_rtl_0_tri_o[0]}]
set_property IOSTANDARD LVCMOS33 [get_ports {gpio_rtl_0_tri_o[0]}]

# RESET pantalla 1
set_property PACKAGE_PIN V6 [get_ports {gpio_rtl_0_tri_o[1]}]
set_property IOSTANDARD LVCMOS33 [get_ports {gpio_rtl_0_tri_o[1]}]

# RESET pantalla 2
set_property PACKAGE_PIN W8 [get_ports {gpio_rtl_0_tri_o[2]}]
set_property IOSTANDARD LVCMOS33 [get_ports {gpio_rtl_0_tri_o[2]}]
