# Project 1: Bank Transaction ELF Executable - Analysis Report

## Build Commands
gcc -Wall -O0 -fno-inline -o program program.c
strip program
gcc -Wall -O0 -g -fno-inline -o program_debug program.c

## Part B: Static Analysis (readelf & objdump)
- Architecture, ELF type, and entry point from readelf -h -l program
- Sections: .text, .data, .bss, .plt, .got from readelf -S program
- Dynamic linking check via readelf -d program and ldd program
- Reconstruct main() and the three user-defined functions via objdump -d -M intel program
- Identify conditional branch and loop instructions plus PLT/GOT dynamic calls for printf and malloc

## Part C: Dynamic Analysis (strace ./program)
- List at least five syscalls across startup, memory, I/O, and termination
- Relate malloc and printf to syscalls and note exit_group

## Part D: Debugging & Memory Inspection (gdb ./program_debug)
- Breakpoints at _start, main, and one user-defined function
- Call stack via backtrace and info frame
- Inspect global variable, heap array, and stack local variable; compare stack, heap, and global memory
