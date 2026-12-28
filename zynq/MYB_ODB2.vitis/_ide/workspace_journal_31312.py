# 2026-12-27T15:42:34.905495500
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

vitis.dispose()

