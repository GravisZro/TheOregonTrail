; para_conv.asm - brute-force the TP5 {$M} heap paragraph conversion.
;
; The conversion routine is the one at TPC.EXE load offset 0x02AA:
;
;   value += 15
;   value >>= 4
;   if high word != 0 -> error
;
; This COM program loops over every input that can possibly succeed
; (0x000000..0x000FFFFF) and prints every value whose converted result is
; 0x63C0.  Inputs above 0x000FFFF0 always fail the high-word check.
;
; Build:
;   nasm -f bin -o paracnv.com para_conv.asm
;
; Run in DOS:
;   paracnv.com > result.txt

bits 16
org 0x100

start:
    mov dx, header
    mov ah, 0x09
    int 0x21

    mov word [counter], 0
    mov word [counter+2], 0
    mov word [matches], 0

.loop:
    mov ax, [counter]
    mov dx, [counter+2]
    call para_conv
    jc .next                    ; conversion rejected

    cmp ax, 0x63C0
    jne .next

    inc word [matches]

    mov dx, msg_bytes
    mov ah, 0x09
    int 0x21

    mov dl, [counter+2]
    and dl, 0x0f
    call print_nibble

    mov ax, [counter]
    call print_hex16

    mov dx, msg_para
    mov ah, 0x09
    int 0x21

    mov ax, 0x63C0
    call print_hex16
    call newline

.next:
    add word [counter], 1
    jnc .no_carry
    inc word [counter+2]
.no_carry:
    cmp word [counter+2], 0x0010
    jb .loop                    ; stop after 0x000FFFFF

    mov dx, msg_total
    mov ah, 0x09
    int 0x21
    mov ax, [matches]
    call print_hex16
    call newline

    mov ax, 0x4c00
    int 0x21

; ---------------------------------------------------------------------------
; TP5 heap conversion: DX:AX bytes -> AX paragraphs, CF=1 on error
; Exactly mirrors TPC.EXE 0x02AA.
; ---------------------------------------------------------------------------
para_conv:
    add ax, 15
    adc dx, 0
    jc .error

    mov cx, 4
.shift:
    shr dx, 1
    rcr ax, 1
    loop .shift

    or dx, dx
    jz .ok
.error:
    stc
    ret
.ok:
    clc
    ret

; ---------------------------------------------------------------------------
; output helpers
; ---------------------------------------------------------------------------
print_nibble:                   ; DL = 0..15
    add dl, '0'
    cmp dl, '9'
    jbe .out
    add dl, 7
.out:
    mov ah, 0x02
    int 0x21
    ret

print_hex16:                    ; AX = value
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
    call print_nibble
    loop .digit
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
counter   dd 0
matches   dw 0

header    db 'Searching 00000..FFFFF for paragraph 63C0', 13, 10, '$'
msg_bytes db 'bytes=0x$'
msg_para  db ' -> paragraphs=0x$'
msg_total db 'matches=$'
crlf      db 13, 10, '$'
