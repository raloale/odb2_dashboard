# MYIR MYD-C7Z010/20-V2, Zynq-7020, J15 PMOD
# Pin mapping from user-provided board schematic and Bank 13 pin table.
# IMPORTANT: Confirm VDDIO_13_PL / Bank 13 VCCO is 3.3 V before enabling LVCMOS33.
# Rename port names to match your synthesized top-level ports if necessary.

# J15 pin 1: IO_B13_LP13 - SPI SCK
set_property PACKAGE_PIN Y7 [get_ports {spi_sck}]
# J15 pin 2: IO_B13_LP19 - SPI MOSI
set_property PACKAGE_PIN T5 [get_ports {spi_mosi}]
# J15 pin 3: IO_B13_LN13 - SPI SS0 active low
set_property PACKAGE_PIN Y6 [get_ports {spi_cs0_n}]
# J15 pin 4: IO_B13_LN19 - SPI SS1 active low
set_property PACKAGE_PIN U5 [get_ports {spi_cs1_n}]
# J15 pin 5: IO_B13_LP15 - shared D/C
set_property PACKAGE_PIN V8 [get_ports {dc}]
# J15 pin 6: IO_B13_LP22 - display 1 reset active low
set_property PACKAGE_PIN V6 [get_ports {rst1_n}]
# J15 pin 7: IO_B13_LN15 - display 2 reset active low
set_property PACKAGE_PIN W8 [get_ports {rst2_n}]
# J15 pin 8: IO_B13_LN22 - W6 (unused)
# J15 pins 9/10: DGND; pins 11/12: VDDIO_13_PL

# Enable only after confirming Bank 13 VCCO = 3.3 V:
# set_property IOSTANDARD LVCMOS33 [get_ports {spi_sck spi_mosi spi_cs0_n spi_cs1_n dc rst1_n rst2_n}]
