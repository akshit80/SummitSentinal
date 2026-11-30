import time
import serial
from serial import SerialException

from backend.parser import parse_packet
from backend.state import update_state, set_serial_status

SERIAL_PORT = "COM5"  # Change if the receiver uses another COM port.
BAUD_RATE = 115200


def read_serial():
    while True:
        connection = None
        try:
            print(f"Connecting to receiver on {SERIAL_PORT}...")
            connection = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
            set_serial_status(True)
            print(f"Connected to receiver on {SERIAL_PORT}")

            while True:
                line = connection.readline().decode("utf-8", errors="ignore").strip()
                if not line:
                    continue
                packet = parse_packet(line)
                if packet:
                    update_state(packet)
                    print("LoRa packet:", packet)

        except (SerialException, OSError) as exc:
            set_serial_status(False, exc)
            print(f"Serial connection error: {exc}")
            print("Retrying in 3 seconds...")
            time.sleep(3)
        finally:
            if connection is not None:
                try:
                    connection.close()
                except Exception:
                    pass
