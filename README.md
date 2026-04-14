# Rover Link

This repository contains a small two-Teensy robot car system:

- a car firmware project in the repository root
- a separate handheld controller project in `controller/`
- a temporary HC-05 AT-command bridge project in `hc05_bridge/`

The system currently supports:

- direct motor testing
- ultrasonic distance testing with an HC-SR04
- Bluetooth remote control from a second Teensy-based controller using HC-05 modules
- autonomous obstacle avoidance
- straight-line follow mode that maintains distance to an obstacle
- car-side runtime mode switching with a button and LED indicators

## Project Layout

- `platformio.ini`
  Car firmware project configuration
- `src/`
  Car firmware source
- `include/`
  Shared headers for the car firmware
- `controller/`
  Separate PlatformIO project for the handheld controller
- `hc05_bridge/`
  Separate PlatformIO project used to configure HC-05 modules in AT mode

## Hardware Overview

### Car Teensy

Motor driver wiring:
- Motor A is the right wheel
- Motor B is the left wheel
- `IN1 = 3`
- `IN2 = 4`
- `ENA = 5`
- `IN3 = 23`
- `IN4 = 22`
- `ENB = 21`

Ultrasonic sensor wiring:
- HC-SR04 `TRIG = 19`
- HC-SR04 `ECHO = 18`

Bluetooth wiring:
- Teensy `RX1` pin `0` <- HC-05 `TXD`
- Teensy `TX1` pin `1` -> HC-05 `RXD`

Mode hardware:
- mode button on `14`
- built-in LED on `13`
- button uses `INPUT_PULLUP` and should connect pin `14` to `GND` when pressed

### Controller Teensy

Button wiring:
- each button connects its Teensy input pin to `GND` when pressed
- internal pull-ups are enabled in firmware
- `FORWARD = 14`
- `BACKWARD = 17`
- `LEFT = 15`
- `RIGHT = 16`

Bluetooth wiring:
- Teensy `RX1` pin `0` <- HC-05 `TXD`
- Teensy `TX1` pin `1` -> HC-05 `RXD`

## Car Modes

The car now has three runtime modes selected by the hardware button on pin `14`.

Power-on default:
- `Controller`

Mode cycle order:
- `Controller`
- `Obstacle Avoid`
- `Straight Stop`
- then back to `Controller`

### Controller Mode

Behavior:
- accepts Bluetooth commands from the controller on `Serial1`
- command mapping:
  - `F` forward
  - `B` backward
  - `L` left
  - `R` right
  - `S` stop

LED pattern:
- 1 blink repeating

### Obstacle Avoid Mode

Behavior:
- drives forward while clear
- if obstacle distance is `<= 20 cm`:
  - reverse briefly
  - turn
  - pause
  - continue forward
- turn direction alternates after each avoidance event

LED pattern:
- 2 blinks repeating

### Straight Stop Mode

Behavior:
- works as a simple straight-line follow mode
- drives forward when the target is farther than `22 cm`
- holds position when the target is between `18 cm` and `22 cm`
- reverses when the target is closer than `18 cm`

LED pattern:
- 3 blinks repeating

## Controller Firmware

The controller reads four buttons, debounces them, and sends one-byte Bluetooth commands over `Serial1`:

- `F`
- `B`
- `L`
- `R`
- `S`

The controller also prints button and command logs over USB serial for debugging.

## Serial Settings

Current runtime serial settings:
- car USB serial: `9600`
- car HC-05 serial: `9600`
- controller USB serial: `9600`
- controller HC-05 serial: `9600`

HC-05 AT bridge settings:
- USB serial: `9600`
- HC-05 AT serial on `Serial1`: `38400`

## HC-05 Pairing Procedure

The following procedure worked for this project.

### Enter AT Mode

For each HC-05:
- tie `KEY/EN` to `3.3V`
- power the module on
- connect it to a Teensy running the `hc05_bridge` firmware
- open the USB serial monitor
- use `38400` on the HC-05 side through the bridge

AT mode check:
- send `AT`
- expect `OK`

### Slave Module

Use these commands on the car-side HC-05:

```text
AT+ORGL
AT+ROLE=0
AT+UART=9600,0,0
AT+CMODE=1
AT+ADDR?
```

Record the slave address from `AT+ADDR?`.

### Master Module

Use these commands on the controller-side HC-05:

```text
AT+ORGL
AT+ROLE=1
AT+UART=9600,0,0
AT+CMODE=0
AT+BIND=<slave address with commas>
```

Example:

```text
AT+BIND=98d3,91,fd548d
```

### Return To Normal Mode

After configuration:
- power off both modules
- remove `KEY/EN` from forced high
- power both modules back on normally

At that point the modules should auto-connect in normal runtime mode.

## Build And Upload

### Car

```bash
cd /home/fanpeng/Documents/PlatformIO/Projects/rover_link_teensy31
/home/fanpeng/.platformio/penv/bin/pio run
/home/fanpeng/.platformio/penv/bin/pio run -t upload
```

### Controller

```bash
cd /home/fanpeng/Documents/PlatformIO/Projects/rover_link_teensy31/controller
/home/fanpeng/.platformio/penv/bin/pio run
/home/fanpeng/.platformio/penv/bin/pio run -t upload
```

### HC-05 AT Bridge

```bash
cd /home/fanpeng/Documents/PlatformIO/Projects/rover_link_teensy31/hc05_bridge
/home/fanpeng/.platformio/penv/bin/pio run
/home/fanpeng/.platformio/penv/bin/pio run -t upload
```

## Known Notes

- The HC-SR04 is not an I2C device even if Teensy pins `18/19` are also labeled `SDA/SCL`.
- The HC-SR04 `ECHO` line should be level-shifted or divided appropriately for the Teensy.
- The HC-05 runtime link uses `Serial1`.
- With multiple Teensys attached, Linux device names such as `/dev/ttyACM0` and `/dev/ttyACM2` may move between uploads or reconnects.
