# Controller Project

This is a separate PlatformIO project for the handheld Teensy-based controller.

Current scope:
- read 4 buttons locally
- print button events to `Serial` at `115200`
- send drive commands over Bluetooth with an HC-05 on `Serial1`

Current assumptions:
- each button connects its input pin to `GND` when pressed
- Teensy internal pull-ups are enabled with `INPUT_PULLUP`
- button pins are:
  - forward: `2`
  - backward: `3`
  - left: `4`
  - right: `5`

If your wiring uses different pins, update the constants in `src/main.cpp`.

Bluetooth assumptions:
- Teensy `Serial1` is used for the HC-05
- controller sends single-byte commands:
  - `F` forward
  - `B` backward
  - `L` left
  - `R` right
  - `S` stop
- default HC-05 baud is `9600`
