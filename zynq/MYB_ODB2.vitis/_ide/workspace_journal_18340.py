# 2026-12-27T00:52:47.385869600
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

vitis.dispose()

