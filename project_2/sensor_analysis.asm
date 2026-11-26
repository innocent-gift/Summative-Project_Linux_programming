; Project 2: Assembly-Based Sensor Data Validation and Analysis
; Assembler: NASM (x86-64 Linux)

section .data
    fname       db "sensor_readings.txt", 0
    err_open    db "Error: cannot open sensor_readings.txt", 10
    err_open_l  equ $ - err_open
    err_read    db "Error: cannot read sensor_readings.txt", 10
    err_read_l  equ $ - err_read

    m_tot       db "Total records: "
    m_tot_l     equ $ - m_tot
    m_val       db "Valid measurements: "
    m_val_l     equ $ - m_val
    m_inv       db "Invalid measurements: "
    m_inv_l     equ $ - m_inv
    m_sum       db "Sum of valid measurements: "
    m_sum_l     equ $ - m_sum
    m_min       db "Minimum measurement: "
    m_min_l     equ $ - m_min
    m_max       db "Maximum measurement: "
    m_max_l     equ $ - m_max
    m_na        db "N/A", 10
    m_na_l      equ $ - m_na

section .bss
    buf         resb 65536
    outbuf      resb 32
    tot_rec     resq 1
    val_cnt     resq 1
    inv_cnt     resq 1
    val_sum     resq 1
    min_v       resq 1
    max_v       resq 1

section .text
    global _start

_start:
    mov qword [tot_rec], 0
    mov qword [val_cnt], 0
    mov qword [inv_cnt], 0
    mov qword [val_sum], 0
    mov qword [min_v], 101
    mov qword [max_v], -1

    ; Open sensor_readings.txt (O_RDONLY = 0)
    mov rax, 2
    mov rdi, fname
    xor rsi, rsi
    xor rdx, rdx
    syscall
    cmp rax, 0
    jl open_fail
    mov r12, rax

    ; Read file contents into buffer in a loop
    xor r13, r13
read_more:
    mov rax, 0
    mov rdi, r12
    lea rsi, [buf + r13]
    mov rdx, 65536
    sub rdx, r13
    jz close_fd
    syscall
    cmp rax, 0
    jl read_fail
    je close_fd
    add r13, rax
    jmp read_more

close_fd:
    mov rax, 3
    mov rdi, r12
    syscall

    ; Scan buffer character by character for line breaks ('\n' = 10)
    xor r14, r14            ; current index
    xor r15, r15            ; line start index
scan_loop:
    cmp r14, r13
    jge end_scan
    cmp byte [buf + r14], 10
    je got_line
    inc r14
    jmp scan_loop

got_line:
    lea rdi, [buf + r15]
    mov rsi, r14
    sub rsi, r15
    call parse_line
    inc r14
    mov r15, r14
    jmp scan_loop

end_scan:
    ; Process final line if file does not end with '\n'
    cmp r15, r13
    jge print_all
    lea rdi, [buf + r15]
    mov rsi, r13
    sub rsi, r15
    call parse_line

print_all:
    mov rsi, m_tot
    mov rdx, m_tot_l
    call write_stdout
    mov rax, [tot_rec]
    call print_num

    mov rsi, m_val
    mov rdx, m_val_l
    call write_stdout
    mov rax, [val_cnt]
    call print_num

    mov rsi, m_inv
    mov rdx, m_inv_l
    call write_stdout
    mov rax, [inv_cnt]
    call print_num

    mov rsi, m_sum
    mov rdx, m_sum_l
    call write_stdout
    mov rax, [val_sum]
    call print_num

    mov rsi, m_min
    mov rdx, m_min_l
    call write_stdout
    cmp qword [val_cnt], 0
    je no_min
    mov rax, [min_v]
    call print_num
    jmp show_max
no_min:
    mov rsi, m_na
    mov rdx, m_na_l
    call write_stdout

show_max:
    mov rsi, m_max
    mov rdx, m_max_l
    call write_stdout
    cmp qword [val_cnt], 0
    je no_max
    mov rax, [max_v]
    call print_num
    jmp exit_ok
no_max:
    mov rsi, m_na
    mov rdx, m_na_l
    call write_stdout

exit_ok:
    mov rax, 60
    xor rdi, rdi
    syscall

open_fail:
    mov rax, 1
    mov rdi, 2
    mov rsi, err_open
    mov rdx, err_open_l
    syscall
    mov rax, 60
    mov rdi, 1
    syscall

read_fail:
    mov rax, 3
    mov rdi, r12
    syscall
    mov rax, 1
    mov rdi, 2
    mov rsi, err_read
    mov rdx, err_read_l
    syscall
    mov rax, 60
    mov rdi, 1
    syscall

; rdi = line start, rsi = line length
parse_line:
    inc qword [tot_rec]
    cmp rsi, 0
    je bad_line

    ; Strip trailing '\r' (13) for Windows CRLF line endings
    cmp byte [rdi + rsi - 1], 13
    jne check_len
    dec rsi

check_len:
    cmp rsi, 0
    je bad_line

    xor rax, rax
    xor rcx, rcx
digit_loop:
    cmp rcx, rsi
    jge range_check
    movzx rdx, byte [rdi + rcx]
    cmp dl, '0'
    jb bad_line
    cmp dl, '9'
    ja bad_line
    sub dl, '0'
    imul rax, rax, 10
    add rax, rdx
    cmp rax, 100
    ja bad_line
    inc rcx
    jmp digit_loop

range_check:
    inc qword [val_cnt]
    add [val_sum], rax
    cmp rax, [min_v]
    jge chk_max
    mov [min_v], rax
chk_max:
    cmp rax, [max_v]
    jle line_done
    mov [max_v], rax
line_done:
    ret

bad_line:
    inc qword [inv_cnt]
    ret

write_stdout:
    mov rax, 1
    mov rdi, 1
    syscall
    ret

; rax = unsigned integer to print followed by '\n'
print_num:
    mov byte [outbuf + 31], 10
    lea rdi, [outbuf + 30]
    mov rbx, 10
    xor rcx, rcx

    test rax, rax
    jnz div_loop
    mov byte [rdi], '0'
    dec rdi
    inc rcx
    jmp emit_num

div_loop:
    test rax, rax
    jz emit_num
    xor rdx, rdx
    div rbx
    add dl, '0'
    mov [rdi], dl
    dec rdi
    inc rcx
    jmp div_loop

emit_num:
    ; Digits are in [rdi + 1 .. outbuf + 30] (rcx bytes), '\n' is at outbuf + 31
    inc rcx
    lea rsi, [rdi + 1]
    mov rdx, rcx
    mov rax, 1
    mov rdi, 1
    syscall
    ret
