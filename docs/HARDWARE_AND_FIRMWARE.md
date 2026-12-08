# Hardware and Firmware Notes

## LCD

The code sends data to the lower four bits of PORTA and uses PORTB for the LCD control lines:

- PB0: Enable.
- PB1: Read/Write.
- PB2: Register Select.

The LCD initialization sequence configures a 4-bit interface.

## 4×4 Keypad

The firmware defines a 4×4 key map in keypad[4][4]. The port masks in main.c configure:

- PD0–PD3 as row inputs with pull-ups.
- PD4–PD7 as column outputs, selected one at a time.

Verify row/column orientation against the Proteus schematic.

## Clock

main.c defines F_CPU as 8 MHz. This value is used by AVR delay routines and should match the actual clock configuration.

## Arithmetic Behavior

The arithmetic evaluator accepts one operator between two operands. It supports +, -, *, and /. It detects division by zero, but it does not implement chained expressions or operator precedence.

## Equation Modes

- Linear: calculates X = -B / A when A is non-zero.
- Quadratic: calculates real roots when A is non-zero and the discriminant is non-negative.

## Rebuilding

The committed GccApplication1.hex is an existing output artifact. Rebuild it from main.c after source changes and update the firmware file referenced by the Proteus project if necessary.
