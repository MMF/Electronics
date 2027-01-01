"""Moves the Mac cursor using joystick data from the UNO. Stop with Control+C."""

# How it works:
#   1. Find the UNO's USB port.
#   2. Learn where the joystick rests (its center).
#   3. Repeat forever: read the joystick, move the cursor, handle clicks.

import sys                                    # lets us stop with a message

import serial                                 # reads data from the USB port
from serial.tools import list_ports           # lists connected USB devices
from pynput.mouse import Button, Controller   # moves and clicks the mouse

# ---- Settings you can change ----
MAX_SPEED = 12      # higher = faster cursor
DEAD_ZONE = 40      # raise this if the cursor drifts on its own
INVERT_X = False    # True if left and right are reversed
INVERT_Y = False    # True if up and down are reversed
SWAP_XY = False     # True if left/right moves the cursor up/down


def find_port():
    # Check every connected device. "vid" is the ID of the company that made it.
    # We look for Arduino's ID so we don't open the USB hub by mistake.
    for port in list_ports.comports():
        if port.vid in (0x2341, 0x2A03):   # Arduino's USB IDs
            print("Found UNO at", port.device)
            return port.device
    # We only get here if no UNO was found.
    sys.exit("UNO not found. Check the USB cable and adapter.")


def read_joystick(uno):
    """Return (x, y, pressed), or None if the line is incomplete."""
    try:
        # The UNO sends a line of text such as "512,510,0".
        # readline() gets the line, decode() turns it into text,
        # and split(",") cuts it into three pieces.
        x, y, pressed = uno.readline().decode("ascii").split(",")

        # Turn the text into numbers. "pressed" becomes True or False.
        return int(x), int(y), int(pressed) == 1
    except ValueError:
        # The line was empty or damaged, so ignore it.
        # This is normal just after connecting.
        return None


def find_center(uno):
    """Average 50 readings while the stick is at rest."""
    # A real joystick rarely rests at exactly 512, so we measure it.
    samples = []
    for attempt in range(300):
        reading = read_joystick(uno)
        if reading:
            samples.append(reading)
        if len(samples) == 50:
            # s[0] is X and s[1] is Y. Add them all up, divide by 50.
            return (sum(s[0] for s in samples) / 50,
                    sum(s[1] for s in samples) / 50)
        # Still nothing after 6 tries: stop waiting.
        if not samples and attempt >= 5:
            break
    sys.exit("No joystick data. Is the sketch uploaded to the UNO?")


def speed(value, center):
    """Small tilt = slow and precise, big tilt = fast."""
    # How far the stick is from its center. Negative = the other direction.
    offset = value - center

    # Ignore tiny movements, or the cursor would drift at rest.
    if abs(offset) < DEAD_ZONE:
        return 0.0

    # Turn the distance into a tilt from 0.0 (none) to 1.0 (full).
    tilt = min((abs(offset) - DEAD_ZONE) / (512 - DEAD_ZONE), 1.0)

    # tilt * tilt makes small tilts extra slow: half tilt = quarter speed.
    # The last part puts the direction (+ or -) back.
    return MAX_SPEED * tilt * tilt * (1 if offset > 0 else -1)


def main():
    mouse = Controller()    # our remote control for the Mac's mouse
    was_pressed = False     # was the button down in the previous reading?
    left_x = left_y = 0.0   # fractions of a pixel carried to the next move

    # Open the USB port. 115200 must match Serial.begin() in the UNO code.
    # timeout=1 means: wait at most 1 second for each line.
    # "with" closes the port for us at the end.
    with serial.Serial(find_port(), 115200, timeout=1) as uno:
        print("Don't touch the joystick for 3 seconds...")
        center_x, center_y = find_center(uno)
        print("Ready! Move the joystick. Press Control+C to stop.")
        try:
            # This loop runs about 100 times a second.
            while True:
                reading = read_joystick(uno)
                if reading is None:
                    continue            # bad line: skip it, read the next
                x, y, pressed = reading

                # ---- Move the cursor ----
                # dx = pixels to move sideways, dy = pixels to move up/down.
                dx, dy = speed(x, center_x), speed(y, center_y)
                if SWAP_XY:
                    dx, dy = dy, dx
                left_x += -dx if INVERT_X else dx
                left_y += -dy if INVERT_Y else dy

                # The mouse moves in whole pixels. Move the whole part now
                # and keep the rest, so very slow movement still works.
                move_x, move_y = int(left_x), int(left_y)
                if move_x or move_y:
                    mouse.move(move_x, move_y)
                    left_x -= move_x
                    left_y -= move_y

                # ---- Click ----
                # Act only when the button changes. Holding the stick down
                # keeps the mouse button down, which lets you drag.
                if pressed != was_pressed:
                    if pressed:
                        mouse.press(Button.left)
                    else:
                        mouse.release(Button.left)
                    was_pressed = pressed
        except KeyboardInterrupt:
            # You pressed Control+C.
            print("\nStopped.")
        except serial.SerialException:
            # The USB cable was unplugged.
            print("\nUNO disconnected.")
        finally:
            # Always runs at the end. Lets go of the mouse button,
            # so it can't stay stuck down.
            if was_pressed:
                mouse.release(Button.left)


# Start the program when this file is run.
if __name__ == "__main__":
    main()
