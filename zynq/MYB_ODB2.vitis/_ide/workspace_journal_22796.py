# 2026-12-27T15:38:46.718074100
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

comp = client.get_component(name="ODB2_App")
comp.build()

comp.build()

vitis.dispose()

