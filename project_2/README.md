# Project 2: Assembly-Based Sensor Data Validation and Analysis

## Environment
- **Assembler:** NASM (`nasm -f elf64`)
- **Linker:** GNU `ld`
- **Architecture & OS:** x86-64 on Linux (Ubuntu WSL)

## Compilation
Assemble and link `sensor_analysis.asm`:
```bash
nasm -f elf64 sensor_analysis.asm -o sensor_analysis.o
ld sensor_analysis.o -o sensor_analysis
```

## Execution
```bash
./sensor_analysis
```

## Inputs
- `sensor_readings.txt`: Plain-text file containing one sensor reading per line.
- **Valid values:** Integers from `0` to `100` inclusive.
- **Invalid / edge cases handled:** Non-numeric strings (e.g., `invalid`), out-of-range integers (e.g., `-5`, `105`), empty lines, and both Unix (`LF`) and Windows (`CRLF`) line endings.

## Expected Output
When run against the sample `sensor_readings.txt`, the program prints:
```text
Total records: 7
Valid measurements: 4
Invalid measurements: 3
Sum of valid measurements: 115
Minimum measurement: 18
Maximum measurement: 42
```
