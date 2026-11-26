# Summative Linux Programming Assessment (`Projects 1–5`)

This repository contains the source code, build artifacts, test scripts, logs, and documentation for the five-part Linux systems programming summative assessment.

## Environment & Prerequisites
* **OS & Architecture:** Linux (x86-64, e.g., Ubuntu on WSL2)
* **Tools:** `gcc`, `nasm`, `ld`, `python3` with `setuptools` / Python development headers, `readelf`, `objdump`, `strace`, and `gdb`

---

## Project 1: ELF Reverse Engineering & GDB (`./project_1`)

### Compilation
Build both the stripped target binary and the debugging binary from `program.c`:

```bash
cd ~/Summative-Project_Linux_programming/project_1
gcc -Wall -O0 -fno-inline -o program program.c
strip program
gcc -Wall -O0 -g -fno-inline -o program_debug program.c
