# 2026-12-22T12:33:11.077851700
import vitis

client = vitis.create_client()
client.set_workspace(path="MYB_ODB2.vitis")

vitis.dispose()

