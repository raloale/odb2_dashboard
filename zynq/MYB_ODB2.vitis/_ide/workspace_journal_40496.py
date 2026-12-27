# 2026-12-23T13:39:53.861230200
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

platform = client.get_component(name="design_odb2_A0")
status = platform.build()

comp = client.get_component(name="ODB2_App")
comp.build()

status = platform.build()

comp.build()

