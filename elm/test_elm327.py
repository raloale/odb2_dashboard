import serial
import time

PORT = "COM6"
BAUDRATE = 38400


def send_command(ser, cmd, timeout=5):

    # Eliminar datos pendientes
    ser.reset_input_buffer()

    print(f"\n>>> {cmd}")

    ser.write((cmd + "\r").encode("ascii"))
    ser.flush()

    response = bytearray()
    start = time.monotonic()

    while time.monotonic() - start < timeout:

        data = ser.read(1)

        if data:
            response.extend(data)

            if data == b">":
                break

    text = response.decode(
        "ascii",
        errors="replace"
    )

    print(repr(text))

    return text


with serial.Serial(
    port=PORT,
    baudrate=BAUDRATE,
    timeout=0.2,
    write_timeout=3
) as ser:

    time.sleep(2)

    # Sincronizar con el ELM327
    ser.write(b"\r")
    ser.flush()
    time.sleep(0.5)
    ser.reset_input_buffer()

    send_command(ser, "ATZ", timeout=8)
    time.sleep(1)

    send_command(ser, "ATE0")
    send_command(ser, "ATL0")
    send_command(ser, "ATS0")
    send_command(ser, "ATH0")

    send_command(ser, "ATI")

    # CAN 11 bits / 500 kbit/s
    send_command(ser, "ATSP6")

    # Consultar protocolo
    send_command(ser, "ATDPN")

    # Consultar RPM
    send_command(ser, "010C", timeout=10)

    # Temperatura refrigerante
    send_command(ser, "0105", timeout=10)

    # Presion MAP
    send_command(ser, "010B", timeout=10)

    # Tension del adaptador
    send_command(ser, "ATRV")