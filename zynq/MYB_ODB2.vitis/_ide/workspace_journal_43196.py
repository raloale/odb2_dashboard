# 2026-12-22T12:36:13.437640400
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

platform = client.create_platform_component(name = "design_odb2_A0",hw_design = "$COMPONENT_LOCATION/../../MYB_ODB2/design_odb2_A0.xsa",os = "freertos",cpu = "ps7_cortexa9_0",domain_name = "freertos_ps7_cortexa9_0")

comp = client.create_app_component(name="ODB2_App",platform = "$COMPONENT_LOCATION/../design_odb2_A0/export/design_odb2_A0/design_odb2_A0.xpfm",domain = "freertos_ps7_cortexa9_0",template = "freertos_hello_world")

platform = client.get_component(name="design_odb2_A0")
status = platform.build()

comp = client.get_component(name="ODB2_App")
comp.build()

vitis.dispose()

