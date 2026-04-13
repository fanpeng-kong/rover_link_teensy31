# HC-05 AT Bridge

Temporary Teensy firmware for configuring an HC-05 over AT commands.

Wiring assumptions:
- Teensy `RX1` pin `0` <- HC-05 `TXD`
- Teensy `TX1` pin `1` -> HC-05 `RXD`
- HC-05 `KEY/EN` held high during power-up for AT mode

Serial settings:
- USB serial monitor: `115200`
- HC-05 AT serial on `Serial1`: `38400`

Usage:
1. Upload this firmware to the Teensy connected to the HC-05 you want to configure.
2. Open the serial monitor at `115200`.
3. Set line ending to `Both NL & CR` if your terminal supports it.
4. Type `AT` and expect `OK`.

Common commands:
- `AT`
- `AT+VERSION?`
- `AT+ROLE?`
- `AT+ADDR?`
- `AT+UART?`
- `AT+ROLE=0` for slave
- `AT+ROLE=1` for master
- `AT+CMODE=0` to connect only to bound address
- `AT+BIND=<addr>` bind to the other HC-05 address

Address note:
- Some firmware returns addresses like `1234:56:ABCDEF`
- `AT+BIND` often expects commas instead: `AT+BIND=1234,56,ABCDEF`
