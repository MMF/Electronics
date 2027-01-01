# Snake

<img src="SB-Connection.png" alt="Snake: an 8×8 LED game for Arduino UNO, with a joystick and a MAX7219 matrix connected to the board" width="720">

The classic Snake game on an 8×8 LED matrix, played with an analog joystick. It runs entirely on an Arduino UNO and needs no extra libraries.

- **Tilt** the stick to steer. Eat the blinking dot to grow.
- **Avoid** the walls and your own body.
- **Press** the stick after a game over to play again.

## Parts

- Arduino UNO or compatible board
- 8×8 LED matrix module with a MAX7219 driver
- Analog joystick module with GND, +5V, VRx, VRy and SW pins
- 10 jumper wires
- USB cable

## Wiring

The picture above is an overview. Use these tables for the exact pins.

**LED matrix**

| MAX7219 | UNO |
| --- | --- |
| VCC | 5V |
| GND | GND |
| DIN | 12 |
| CS | 10 |
| CLK | 11 |

**Joystick**

| Joystick | UNO |
| --- | --- |
| GND | GND |
| +5V | 3 |
| VRx | A0 |
| VRy | A1 |
| SW | 2 |

Pin 3 is set to output 5V for the joystick, so you don't need a breadboard to share the UNO's 5V pin. **Never power the matrix from pin 3**: it draws more current than a pin can supply.

## Setup

1. Open [`sketch_jan1a.ino`](sketch_jan1a.ino) in the Arduino IDE. If it offers to move the file into a folder named `sketch_jan1a`, accept.
2. Select the Arduino Uno board and its port, then upload.

## Start a game

The joystick is calibrated each time the board starts, so it works whichever way you hold it.

1. All the LEDs light up for one second as a test. Leave the stick alone until an arrow appears.
2. When the **up** arrow appears, push the stick up, then let go.
3. When the **right** arrow appears, push the stick right, then let go.
4. The game starts.

If the arrows appear again, both pushes were read on the same axis. Repeat them.

The snake starts 3 dots long and speeds up with each dot you eat. When the game ends, the screen flashes and shows a sad face. Your score, the number of dots eaten, is printed to the Serial Monitor at 9600 baud.

## Settings

Change these at the top of the sketch, then upload again:

| Setting | Default | What it does |
| --- | --- | --- |
| `BRIGHTNESS` | `2` | LED brightness, from 0 to 15 |
| `START_DELAY` | `400` | Milliseconds per step at the start; lower is faster |
| `MIN_DELAY` | `150` | Milliseconds per step at top speed |
| `SPEED_UP` | `10` | Milliseconds removed from each step per dot eaten |

## Troubleshooting

| Problem | Try |
| --- | --- |
| The matrix stays dark | Check VCC and GND, and that DIN, CS and CLK go to pins 12, 10 and 11. Use the module's input side (DIN, not DOUT). |
| Stuck on an arrow | Open the Serial Monitor at 9600 baud and move the stick. `VRx` and `VRy` should change; if not, check the joystick wiring. |
| The arrow skips ahead by itself | Check the joystick's power wire, press the UNO's reset button, and don't touch the stick during the LED test. |
| The snake turns the wrong way | Press reset and calibrate again, following the arrows as they appear on the matrix. |
