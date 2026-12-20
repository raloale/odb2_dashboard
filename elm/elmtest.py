import obd
import time

connection = obd.OBD("COM17")  # Ajusta el puerto COM

# Verificar que la conexión está establecida
if not connection.is_connected():
    print("Error: No se pudo conectar al dispositivo ELM327")
    exit(1)

print("Conexión establecida correctamente")

try:
    while True:
        response = connection.query(obd.commands.SPEED)
        if response.is_null():
            print("Sin respuesta del vehículo")
        else:
            print(f"Velocidad: {response.value}")
        time.sleep(1)
except KeyboardInterrupt:
    print("\nDeteniendo...")
finally:
    connection.close()
    print("Conexión cerrada")
