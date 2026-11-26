# Project 2: Assembly-Based Sensor Data Validation and Analysis

## Assembler & Execution Environment
* **Assembler:** NASM (`nasm -f elf64`)
* **Linker:** GNU `ld`
* **Architecture & OS:** x86-64 on Linux (Ubuntu WSL)

## Build & Execution Commands
`nasm -f elf64 sensor_analysis.asm -o sensor_analysis.o && ld sensor_analysis.o -o sensor_analysis && ./sensor_analysis`

## Execution Evidence
Tested with valid (`0`–`100`), invalid (`invalid`, `-5`, `105`), empty lines, and LF/CRLF line endings.
