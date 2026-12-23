; header_bruteforce.asm - exhaustively emulate the TPC e_minalloc path.
;
; Inputs swept:
;   stack bytes  0x0000..0xFFFF        (all 65536 values, valid or not)
;   heap-min     0x0000..0xFFFF paras  (all 65536 values, valid or not)
;
; Constants from the v2.0 build:
;   e_ss         = 0x25EB
;   image_paras  = 0x2371
;   (code_paras - code_base cancels: [0x4914] == [0x18fa])
;
; Exact linker arithmetic:
;   stack_paras = ((stack_bytes + 15) >> 4)      ; 16-bit, truncating
;   delta       = stack_paras + 0x25EB - 0x2371  ; 16-bit wrap
;   ax          = heap_min + delta                ; 16-bit
;   if carry: ax = 0xFFFF                         ; the linker clamp
;   e_minalloc  = ax
;
; Build:
;   nasm -f bin -o hdrbrute.com header_bruteforce.asm
; Run:
;   hdrbrute.com > result.txt

bits 16
org 0x100

E_SS        equ 0x25EB
IMAGE_PARAS equ 0x2371

start:
    mov dx, header
    mov ah, 0x09
    int 0x21

    xor si, si                  ; stack bytes
    mov word [matches], 0

.stack_loop:
    mov ax, si
    add ax, 15                  ; exact 16-bit truncation
    shr ax, 4                   ; stack_paras
    add ax, E_SS
    sub ax, IMAGE_PARAS         ; delta
    mov bp, ax                  ; BP = delta

    xor bx, bx                  ; heap-min paragraphs
.heap_loop:
    mov ax, bx
    add ax, bp
    jnc .no_clamp
    mov ax, 0xFFFF              ; linker overflow clamp
.no_clamp:
    test ax, ax
    jnz .next

    ; Found min = 0.  Print stack bytes and heap-min paragraphs.
    inc word [matches]
    mov [found_stack], si
    mov [found_heap], bx
    call print_found

.next:
    inc bx
    jnz .heap_loop

    inc si
    jnz .stack_loop

    mov dx, msg_total
    mov ah, 0x09
    int 0x21
    mov ax, [matches]
    call print_hex16
    call newline

    mov ax, 0x4c00
    int 0x21

; ---------------------------------------------------------------------------
print_found:
    mov dx, msg_match
    mov ah, 0x09
    int 0x21

    mov ax, [found_stack]
    call print_hex16

    mov dx, msg_heap
    mov ah, 0x09
    int 0x21

    mov ax, [found_heap]
    call print_hex16
    call newline
    ret

print_hex16:
    push ax
    push bx
    push cx
    push dx
    mov bx, ax
    mov cx, 4
.digit:
    rol bx, 4
    mov dl, bl
    and dl, 0x0f
    add dl, '0'
    cmp dl, '9'
    jbe .out
    add dl, 7
.out:
    mov ah, 0x02
    int 0x21
    dec cx
    jnz .digit
    pop dx
    pop cx
    pop bx
    pop ax
    ret

newline:
    mov dx, crlf
    mov ah, 0x09
    int 0x21
    ret

; ---------------------------------------------------------------------------
header     db 'Scanning stack 0000..FFFF x heap-min 0000..FFFF', 13, 10, '$'
msg_match  db 'match: stack=$'
msg_heap   db ' heap-min=$'
msg_total  db 'matches=$'
crlf       db 13, 10, '$'

found_stack dw 0
found_heap  dw 0
matches     dw 0
