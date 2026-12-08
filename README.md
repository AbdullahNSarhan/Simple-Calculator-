# AVR Keypad and LCD Calculator

An embedded C calculator project for an AVR microcontroller. It uses a 4×4 matrix keypad for input and a character LCD for menus, expressions, and results.

The firmware includes a basic arithmetic mode and equation-solving modes for linear and quadratic equations.

## Features

- Enter a two-operand arithmetic expression using addition, subtraction, multiplication, or division.
- Clear the current expression with the keypad's C key.
- Display calculation results with up to four decimal places.
- Solve a linear equation in the form A·X + B = 0.
- Solve a quadratic equation and display real roots when the discriminant is non-negative.
- Handle division-by-zero and selected out-of-range cases with LCD error messages.

## Hardware Interface in the Source

| Interface | Source configuration |
| --- | --- |
| LCD data | PORTA low nibble, 4-bit mode |
| LCD control | PORTB pins PB0–PB2 |
| Matrix keypad | PORTD; PD0–PD3 are rows and PD4–PD7 are columns |
| CPU clock setting | F_CPU = 8 MHz |

The exact MCU model and electrical wiring should be confirmed from the Proteus project before hardware deployment.

## Circuit Diagram

The repository includes the Proteus schematic for the calculator's ATmega32, LCD, and 4×4 keypad arrangement.

![Proteus schematic of the AVR calculator with an ATmega32, character LCD, and 4×4 matrix keypad](image.png)

Use the current source and [hardware notes](docs/HARDWARE_AND_FIRMWARE.md) as the reference when checking pin assignments or reproducing the circuit.

## Repository Contents

| File | Purpose |
| --- | --- |
| main.c | AVR C firmware source |
| Project 2.pdsprj | Proteus circuit/simulation project |
| GccApplication1.hex | Prebuilt firmware image |
| image.png | Project image/reference |

## Build and Simulation

1. Open the Proteus project to inspect the circuit and selected MCU.
2. Configure an AVR-GCC toolchain for that exact MCU and the 8 MHz clock expected by the source.
3. Build main.c and generate a new HEX file after source changes.
4. Load the HEX file into the MCU component in Proteus and run the simulation.

The repository does not contain a build-system file or a verified compiler command. The committed HEX is provided as an existing build artifact.

## Limitations

The expression evaluator in the current source splits the input into a left operand, one arithmetic operator, and a right operand. It is not a general mathematical-expression parser and does not implement operator precedence or chained expressions.

The quadratic solver displays real roots only; complex roots are not calculated.

See [docs/HARDWARE_AND_FIRMWARE.md](docs/HARDWARE_AND_FIRMWARE.md) for implementation details.
