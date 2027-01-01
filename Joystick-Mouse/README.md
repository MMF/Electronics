# Joystick Mouse

Use an analog joystick as a mouse for your Mac. An UNO R3 reads the joystick and sends its position over USB, and a Python script turns that into cursor movement and clicks.

- **Tilt** the stick to move the cursor: a small tilt is slow and precise, a big tilt is fast.
- **Press** the stick to left-click. Hold it down to drag.

## Parts

- UNO R3 board (the diagram shows an ELEGOO UNO R3)
- Analog joystick module with GND, +5V, VRx, VRy and SW pins
- 5 jumper wires
- USB cable

## Wiring

<img src="uno_joystick_wiring.png" alt="Wiring diagram: joystick module connected to an UNO R3" width="480">

| Joystick | UNO | Wire in diagram |
| --- | --- | --- |
| GND | GND | Black |
| +5V | 5V | Red |
| VRx | A0 | Blue |
| VRy | A1 | Green |
| SW | 2 | Orange |

## Setup

1. **Upload the sketch.** Open [`arduino_code.ino`](arduino_code.ino) in the Arduino IDE, select the Arduino Uno board and its port, and upload. If the IDE offers to move the file into a folder named `arduino_code`, accept.

2. **Install the Python packages.** From this folder:

   ```sh
   python3 -m venv .venv
   source .venv/bin/activate
   pip install pyserial pynput
   ```

3. **Allow cursor control.** In macOS, go to **System Settings → Privacy & Security → Accessibility** and enable the app you run the script from, such as Terminal.

4. **Run it.** Close the Arduino Serial Monitor first, since only one program should use the port.

   ```sh
   python joystick-mouse.py
   ```

Leave the joystick alone for about 3 seconds while the script measures its center. When it prints `Ready!`, start moving. Press `Control+C` to stop.

## Settings

Change these at the top of [`joystick-mouse.py`](joystick-mouse.py):

| Setting | Default | What it does |
| --- | --- | --- |
| `MAX_SPEED` | `12` | Higher makes the cursor faster |
| `DEAD_ZONE` | `40` | Raise it if the cursor drifts on its own |
| `INVERT_X` | `False` | Set to `True` if left and right are reversed |
| `INVERT_Y` | `False` | Set to `True` if up and down are reversed |
| `SWAP_XY` | `False` | Set to `True` if left/right moves the cursor up/down |

## How it works

About 100 times a second, the UNO sends a line of text at 115200 baud containing `x,y,button`, for example `512,510,0`. X and Y range from 0 to 1023, and the button is `1` when pressed.

The script finds the UNO by its USB vendor ID, averages 50 readings to find the stick's resting position, then converts each reading into cursor movement. Speed grows with the square of the tilt, so half tilt gives a quarter of the full speed.

## Troubleshooting

| Problem | Try |
| --- | --- |
| `UNO not found` | Check the USB cable and adapter. Boards with a different USB chip, such as a CH340, need their vendor ID added to `find_port()`. |
| `No joystick data` | Make sure the sketch is uploaded to the UNO. |
| The script runs but the cursor doesn't move | Check the Accessibility permission, then restart the terminal app. |
| The cursor drifts | Raise `DEAD_ZONE`, and don't touch the stick during startup. |
