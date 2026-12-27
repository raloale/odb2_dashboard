# 2026-12-27T00:49:50.638173
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

vitis.dispose()

