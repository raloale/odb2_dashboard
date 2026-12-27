# 2026-12-22T16:58:00.765541500
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

vitis.dispose()

