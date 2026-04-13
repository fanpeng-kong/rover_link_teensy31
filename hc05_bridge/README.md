# HC-05 AT Bridge

Temporary Teensy firmware for configuring an HC-05 over AT commands.

## Wiring

- Teensy `RX1` pin `0` <- HC-05 `TXD`
- Teensy `TX1` pin `1` -> HC-05 `RXD`
- HC-05 `KEY/EN` held high during power-up for AT mode

## Serial Settings

- USB serial monitor: `9600`
- HC-05 AT serial on `Serial1`: `38400`

## Usage

1. Upload this firmware to the Teensy connected to the HC-05 you want to configure.
2. Open the serial monitor at `9600`.
3. Set line ending to `Both NL & CR` if your terminal supports it.
4. Type `AT` and expect `OK`.

## Common Commands

- `AT`
- `AT+VERSION?`
- `AT+ROLE?`
- `AT+ADDR?`
- `AT+UART?`
- `AT+ROLE=0` for slave
- `AT+ROLE=1` for master
- `AT+CMODE=0` to connect only to bound address
- `AT+BIND=<addr>` bind to the other HC-05 address

## Address Note

- Some firmware returns addresses like `1234:56:ABCDEF`
- `AT+BIND` often expects commas instead: `AT+BIND=1234,56,ABCDEF`

## Pairing Recipe Used In This Project

Slave module:

```text
AT+ORGL
AT+ROLE=0
AT+UART=9600,0,0
AT+CMODE=1
AT+ADDR?
```

Master module:

```text
AT+ORGL
AT+ROLE=1
AT+UART=9600,0,0
AT+CMODE=0
AT+BIND=<slave address with commas>
```

After configuration:
- power both modules off
- remove `KEY/EN` from forced high
- power them on again in normal mode
