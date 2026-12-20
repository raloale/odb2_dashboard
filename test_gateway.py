"""Prueba el gateway Arduino A con la ECU simulada Arduino B."""
import argparse
import time
import serial


def query(port, command, timeout=3):
    port.reset_input_buffer()
    port.write((command + '\r').encode('ascii'))
    port.flush()
    response = bytearray()
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        chunk = port.read(64)
        if chunk:
            response.extend(chunk)
            if b'>' in response:
                break
    text = response.decode('ascii', errors='replace')
    print(f'{command:>6}: {text!r}')
    return text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', default='COM7')
    args = ap.parse_args()
    with serial.Serial(args.port, 38400, timeout=0.2, write_timeout=2) as ser:
        time.sleep(2)
        ser.write(b'\r'); ser.flush()
        time.sleep(.3); ser.reset_input_buffer()
        for cmd in ('ATZ', 'ATE0', 'ATL0', 'ATS0', 'ATH0', 'ATI', 'ATSP6',
                    'ATDPN', '0100', '0120', '010C', '010D', '0105', '010B',
                    '010F', '0110', '0104', '0123', '0101', '0121', 'ATRV', '0142'):
            query(ser, cmd, 4)


if __name__ == '__main__':
    main()
