# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "D:\\Labs\\electrolabs_raloale\\odb2_dashboard\\zynq\\MYB_ODB2.vitis\\design_odb2_A0\\ps7_cortexa9_0\\freertos_ps7_cortexa9_0\\bsp\\include\\sleep.h"
  "D:\\Labs\\electrolabs_raloale\\odb2_dashboard\\zynq\\MYB_ODB2.vitis\\design_odb2_A0\\ps7_cortexa9_0\\freertos_ps7_cortexa9_0\\bsp\\include\\xiltimer.h"
  "D:\\Labs\\electrolabs_raloale\\odb2_dashboard\\zynq\\MYB_ODB2.vitis\\design_odb2_A0\\ps7_cortexa9_0\\freertos_ps7_cortexa9_0\\bsp\\include\\xtimer_config.h"
  "D:\\Labs\\electrolabs_raloale\\odb2_dashboard\\zynq\\MYB_ODB2.vitis\\design_odb2_A0\\ps7_cortexa9_0\\freertos_ps7_cortexa9_0\\bsp\\lib\\libxiltimer.a"
  )
endif()
