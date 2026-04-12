# Controller Project

This is a separate PlatformIO project for the handheld Teensy-based controller.

Current scope:
- read 4 buttons locally
- print button events to `Serial` at `115200`

Current assumptions:
- each button connects its input pin to `GND` when pressed
- Teensy internal pull-ups are enabled with `INPUT_PULLUP`
- button pins are:
  - forward: `2`
  - backward: `3`
  - left: `4`
  - right: `5`

If your wiring uses different pins, update the constants in `src/main.cpp`.
