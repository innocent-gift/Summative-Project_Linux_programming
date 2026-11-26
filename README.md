# Linux Systems Programming Summative (Projects 1–5)

## Project 1: Bank Transaction ELF Executable (`project_1/`)
- **Compile:** `gcc -Wall -O0 -fno-inline -o program program.c && strip program` and `gcc -Wall -O0 -g -fno-inline -o program_debug program.c`
- **Run:** `./program` (plus `readelf`, `objdump`, `strace ./program`, and `gdb -q ./program_debug` for analysis)
- **Inputs:** Built-in transaction records in `program.c`
- **Expected Output:** Printed bank account summary (initial balance, deposits, withdrawals, final balance) and analysis report findings

## Project 2: NASM Sensor Validation (`project_2/`)
- **Compile:** `nasm -f elf64 sensor_analysis.asm -o sensor_analysis.o && ld sensor_analysis.o -o sensor_analysis`
- **Run:** `./sensor_analysis`
- **Inputs:** `sensor_readings.txt` (one reading per line; valid integers `0`–`100` inclusive)
- **Expected Output:** Total records, valid count, invalid count, sum, minimum, and maximum valid readings

## Project 3: Python C Extension (`project_3/`)
- **Compile:** `python3 setup.py build_ext --inplace`
- **Run:** `python3 test_sensor_processor.py`
- **Inputs:** Lists/tuples of float sensor readings, range bounds, window sizes, and edge/invalid test cases
- **Expected Output:** Results for `filter_readings`, `count_outliers`, `moving_average`, `maximum_difference`, and `sensor_summary`, plus expected exceptions on invalid inputs

## Project 4: Multithreaded Library Reservation (`project_4/`)
- **Compile:** `gcc -Wall -Wextra -pthread library_reservation.c -o library_reservation`
- **Run:** `./library_reservation`
- **Inputs:** 15 generated reservation requests over a shared queue of capacity 5 (even book IDs approved, odd rejected)
- **Expected Output:** Producer submissions (1s), consumer decisions (3s), monitor statistics (4s), and clean exit after 15 requests

## Project 5: Concurrent TCP Event Registration (`project_5/`)
- **Compile:** `gcc -Wall -Wextra -pthread event_server.c -o event_server` and `gcc -Wall -Wextra event_client.c -o event_client`
- **Run:** Tab 1: `./event_server | tee server.log` | Tab 2+: `./event_client`
- **Inputs:** Authorized Student IDs (`STU1001`–`STU1015`), invalid IDs for auth testing, event IDs (`101`–`103`), duplicate/full attempts, and `q` or disconnect
- **Expected Output:** Auth confirmation/rejection, event seat counts, registration confirmations/rejections, concurrent capacity enforcement, and clean session close
