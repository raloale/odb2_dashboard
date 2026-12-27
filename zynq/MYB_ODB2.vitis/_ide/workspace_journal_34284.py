# 2026-12-27T15:22:04.577130100
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

comp = client.get_component(name="ODB2_App")
comp.build()

platform = client.get_component(name="design_odb2_A0")
status = platform.build()

status = comp.clean()

comp.build()

comp.build()

vitis.dispose()

