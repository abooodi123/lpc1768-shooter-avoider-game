# Shooter vs Avoider: a Two-Player Game on the LPC1768

A two-player game with physical controls. One player aims a joystick and fires; the other dodges by moving a hand above a laser distance sensor. The microcontroller runs the whole game, and a PC only draws it.

**Built with:** C++, Mbed OS, Python (pygame), NXP LPC1768, VL53L4CD time-of-flight sensor

![A round in auto-fire mode, ending when a bullet hits the avoider](docs/gameplay.gif)

*The real game code and viewer, recorded on a PC with scripted players. [Watch the demo video](docs/demo.mp4) to see an earlier version of the code played on the hardware.*

## How it plays

- The **shooter** (left) moves up and down with the joystick. Shots are fired with a button, or automatically every 0.7 seconds in auto-fire mode.
- The **avoider** (right) follows the other player's hand, from 20 mm to 300 mm above the sensor.
- The round ends when a bullet hits the avoider. The score is the time survived.

| Manual fire | Game over |
|---|---|
| ![Manual fire](docs/manual.png) | ![Game over](docs/game-over.png) |

## How it works

```mermaid
flowchart LR
    J[Joystick] -- ADC --> M
    B[Buttons] -- GPIO --> M
    T[Distance sensor] -- I2C --> M
    M[LPC1768<br>rules and collisions] -- USB serial --> V[PC viewer<br>pygame]
```

- **Firmware** ([`firmware/`](firmware)) is C++ on Mbed OS and updates the game about 20 times a second. The rules are in `game.cpp`, separate from the hardware code in `main.cpp`, so they can be tested on a PC.
- **Smooth control.** Joystick readings pass through a low-pass filter and a dead zone, and the stick sets the shooter's speed instead of its position.
- **Viewer** ([`viewer/`](viewer)) only draws what the board sends. It skips incomplete lines.

### Serial protocol

Every frame is one line of text at 115200 baud:

```
G:1 S:64 A:0 M:1 B:1,22,64;0,0,0;0,0,0 T:3700
```

| Field | Meaning |
|---|---|
| `G` | State: 0 waiting, 1 running, 2 game over |
| `S`, `A` | Vertical position of the shooter and the avoider (0 to 127) |
| `M` | Fire mode: 0 manual, 1 automatic |
| `B` | Three bullets, each as active, x, y |
| `T` | Survival time in milliseconds |

## Hardware

| Part | Connection |
|---|---|
| Joystick, vertical axis | p15 |
| Start button | p17 to GND |
| Fire button | p18 to GND |
| Fire mode button | p19 to GND |
| VL53L4CD time-of-flight sensor | I2C, on the pins set in the driver's `platform.cpp` |

## Build and run

1. Create an Mbed OS project for the LPC1768 and add the files in `firmware/`.
2. Add ST's VL53L4CD Ultra Lite Driver with an Mbed `platform.cpp` that defines the bus as `I2C i2c(SDA, SCL)`. The driver is not included here.
3. Build, copy the `.bin` file to the board's USB drive and press reset.
4. Start the viewer with the board's serial port:

```sh
pip install -r viewer/requirements.txt
python viewer/game_viewer.py COM14
```

To test the game rules on a PC:

```sh
g++ -std=c++14 -Ifirmware tests/test_game.cpp firmware/game.cpp -o tests/test_game
tests/test_game
```

## Authors

Built by Abdullah Ewidah and Kamal Alkatheri.
