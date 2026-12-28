# 2026-12-27T15:46:45.854485800
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

platform = client.get_component(name="design_odb2_A0")
status = platform.build()

comp = client.get_component(name="ODB2_App")
comp.build()

vitis.dispose()

