#!/usr/bin/env python3
"""
set_rtc.py

Simple tool to send the host PC local time to the MCU over serial so the
firmware can parse and call `ds3231_set_time()`.

Format sent (one line, newline-terminated):
  H,M,S,DD,MM,YY,WD\n
Where:
  - H = hour (0-23)
  - M = minute (0-59)
  - S = second (0-59)
  - DD = day of month (1-31)
  - MM = month (1-12)
  - YY = year % 100 (e.g. 25)
  - WD = weekday (1-7) (Monday=1 if using isoweekday())

Usage:
  pip install pyserial
  python tools\set_rtc.py --port COM3 --baud 9600

The MCU should be listening on the same baud and parse the CSV line.
"""

import argparse
import sys
from datetime import datetime

try:
    import serial
except Exception as e:
    serial = None


def build_message(dt):
    # Use isoweekday (1=Monday, 7=Sunday). Adjust if MCU expects different mapping.
    weekday = dt.isoweekday()
    year2 = dt.year % 100
    return f"{dt.hour},{dt.minute},{dt.second},{dt.day},{dt.month},{year2},{weekday}\n"


def main():
    parser = argparse.ArgumentParser(description="Send PC time to MCU over serial to set RTC (DS3231).")
    parser.add_argument("--port", required=True, help="Serial port, e.g. COM3 or /dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=9600, help="Serial baud rate (default: 9600)")
    parser.add_argument("--now", action="store_true", help="Send current system time (default)")
    parser.add_argument("--time", help="Specify time manually as H:M:S:DD:MM:YYYY:WD (WD optional, 1=Mon..7=Sun)")
    parser.add_argument("--wait-for-boot", type=float, default=0.0, help="Seconds to wait before sending (useful after upload)")
    parser.add_argument("--show", action="store_true", help="Print message to stdout instead of sending (dry run)")
    args = parser.parse_args()

    if args.time:
        parts = args.time.split(":")
        if len(parts) < 6:
            print("--time format: H:M:S:DD:MM:YYYY[:WD]")
            sys.exit(1)
        h, m, s, dd, mm, yyyy = map(int, parts[:6])
        if len(parts) >= 7:
            wd = int(parts[6])
        else:
            # derive weekday from date
            wd = datetime(yyyy, mm, dd).isoweekday()
        dt = datetime(yyyy, mm, dd, h, m, s)
    else:
        dt = datetime.now()

    msg = build_message(dt)

    if args.show:
        print("Dry run: would send:", msg.strip())
        sys.exit(0)

    if args.wait_for_boot and args.wait_for_boot > 0:
        import time
        print(f"Waiting {args.wait_for_boot} s before sending...")
        time.sleep(args.wait_for_boot)

    if serial is None:
        print("pyserial not installed. Install with: pip install pyserial")
        sys.exit(1)

    try:
        with serial.Serial(args.port, args.baud, timeout=1) as ser:
            print(f"Opened {args.port} @ {args.baud}")
            # Flush any existing data
            ser.reset_input_buffer()
            ser.reset_output_buffer()

            print("Sending:", msg.strip())
            ser.write(msg.encode('ascii'))
            ser.flush()

            # Try to read any immediate response (optional)
            try:
                resp = ser.readline().decode('ascii', errors='ignore').strip()
                if resp:
                    print("Response:", resp)
            except Exception:
                pass

            print("Done.")

    except serial.SerialException as e:
        print("Serial error:", e)
        sys.exit(1)


if __name__ == '__main__':
    main()
