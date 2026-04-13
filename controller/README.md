# Controller Project

This is a separate PlatformIO project for the handheld Teensy-based controller.

This firmware reads four buttons, debounces them, and sends one-byte motion
commands over Bluetooth using an HC-05 connected to `Serial1`.

## Wiring

Buttons:
- each button connects its input pin to `GND` when pressed
- Teensy internal pull-ups are enabled with `INPUT_PULLUP`
- `FORWARD = 14`
- `BACKWARD = 17`
- `LEFT = 15`
- `RIGHT = 16`

Bluetooth:
- Teensy `RX1` pin `0` <- HC-05 `TXD`
- Teensy `TX1` pin `1` -> HC-05 `RXD`

## Commands Sent

The controller sends single-byte commands:
- `F` forward
- `B` backward
- `L` left
- `R` right
- `S` stop

When no direction button is pressed, the controller sends `S`.

## Serial Settings

- USB serial debug: `9600`
- HC-05 runtime serial on `Serial1`: `9600`

## Usage

Build:

```bash
cd /home/fanpeng/Documents/PlatformIO/Projects/260411-140655-teensy31/controller
/home/fanpeng/.platformio/penv/bin/pio run
```

Upload:

```bash
/home/fanpeng/.platformio/penv/bin/pio run -t upload
```

Monitor:

```bash
/home/fanpeng/.platformio/penv/bin/pio device monitor -b 9600
```
