"""Prepare a 128 x 64 XBM payload for the LiFiLink image transmitter."""

import argparse
from pathlib import Path

from PIL import Image


def image_to_binary(image):
    """Pack black pixels LSB-first for XBM, then send each byte MSB-first."""
    pixels = image.convert("L").resize((128, 64)).convert("1")
    values = pixels.convert("L").tobytes()
    packed = bytearray(1024)
    for i, pixel in enumerate(values):
        if pixel == 0:
            packed[i // 8] |= 1 << (i % 8)
    return "".join(f"{value:08b}" for value in packed)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Image to convert")
    parser.add_argument("--port", help="Optional serial port, e.g. COM5")
    args = parser.parse_args()
    with Image.open(args.source) as image:
        bits = image_to_binary(image)
    if not args.port:
        print(bits)
        return

    import time
    import serial

    with serial.Serial(args.port, 9600, timeout=1, write_timeout=20) as device:
        time.sleep(3)  # Some ESP32 boards reset when the serial port opens.
        device.write((bits + "\n").encode("ascii"))
        device.flush()
        print("Sending over light. Keep the optical path clear for about 7 minutes.")
        deadline = time.monotonic() + 480
        while time.monotonic() < deadline:
            response = device.readline()
            if b"Transmission complete" in response:
                print("Transmission complete. Check the receiver display.")
                return
            if b"Invalid input" in response:
                raise SystemExit("Transmitter rejected the frame.")
        raise SystemExit("No completion message. Check the port and firmware mode.")


if __name__ == "__main__":
    main()
