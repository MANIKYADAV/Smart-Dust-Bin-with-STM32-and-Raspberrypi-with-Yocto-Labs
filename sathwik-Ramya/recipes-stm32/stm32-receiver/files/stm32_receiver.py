#!/usr/bin/env python3
import serial

def parse_line(line):
    try:
        # Example line:
        # Bin Sensor: 7.25 cm | Servo Sensor: 12.40

        parts = line.split("|")

        bin_part = parts[0].split(":")[1].strip().replace("cm", "")
        servo_part = parts[1].split(":")[1].strip()

        bin_distance = float(bin_part)
        servo_distance = float(servo_part)

        return bin_distance, servo_distance

    except Exception:
        return None, None


def main():
    ser = serial.Serial("/dev/ttyS0", 115200, timeout=1)

    print("Waiting for STM32 data...")

    while True:
        line = ser.readline().decode(errors="ignore").strip()

        if not line:
            continue

        bin_d, servo_d = parse_line(line)

        if bin_d is not None:
            print(f"Bin: {bin_d} cm | Servo: {servo_d} cm")

            # You can now trigger logic here:
            if bin_d < 10:
                print(" BIN FULL")
            if servo_d < 10:
                print(" SERVO ACTIVE")

if __name__ == "__main__":
    main()
