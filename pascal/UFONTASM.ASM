; UFONTASM.ASM -- complete byte-exact raw assembly reconstruction of the
; original UFONT module at 0x150C0..0x182DD (0x321E bytes including the TP5
; unit-init stub).  Assembled by TASM 2.01 and linked by UFONT.PAS via {$L}.
; All 5144 instructions retain the original encodings and offsets; only
; relocated operands (U/version data, code-segment operands) differ.

        extrn   U:word
        extrn   VERSIONCHARS:byte

CODE    segment byte public
        assume  cs:CODE

        public  INITIALIZE
        public  GETCURRENTMODE
        public  SETDISPLAYMODE
        public  GETVERSIONSTRING
        public  SETPAGE
        public  INITLIBRARY
        public  SELECTFONT
        public  GETACTIVEFONT
        public  LOADFONT
        public  CREATEBUILTINFONT
        public  UNLOADFONT
        public  SETFONTCOLORS
        public  SETFONTSTYLE
        public  SETFONTFIELD0C
        public  SETFONTFLAGS
        public  SETFONTFIELD14
        public  SETFONTSPACING
        public  SETFONTYADJUST
        public  SETFONTRENDERMODE
        public  DRAWGLYPH
        public  INSTALLDRIVERS
        public  SETFONTSCALE
        public  DRAWSTRING

INITIALIZE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short L_0027
        cmp ax, 15h
        jbe short L_002E
L_0027:
        mov word ptr [bp-2], 0FFFAh
        jmp short L_0036
L_002E:
        mov word ptr [U], ax
        mov word ptr [bp-2], 0
L_0036:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
GETCURRENTMODE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [U]
        mov word ptr [bp-2], ax
        cmp ax, 0
        jl short L_0062
        cmp ax, 15h
        jle short L_0067
L_0062:
        mov word ptr [bp-2], 0FFFAh
L_0067:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf
SETDISPLAYMODE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov word ptr [bp-2], 0
        mov ax, word ptr [U]
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        cmp ax, 0
        jae short L_0099
        mov word ptr [bp-2], ax
        jmp short L_00FD
L_0099:
        mov di, ax
        mov ax, dx
        mov es, ax
        mov bx, word ptr [bp+6]
        cmp bx, 1
        jne short L_00D5
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short L_00CB
        push bx
        push bp
        mov ah, 0Fh
        int 10h
        pop bp
        pop bx
        cmp al, byte ptr es:[di+16h]
        je short L_00FD
        mov al, byte ptr es:[di+16h]
        push bp
        mov ah, 0
        int 10h
        pop bp
        jmp short L_00FD
L_00CB:
        mov ax, 2
        db 9Ah
        dw offset L_0922
        dw seg CODE
        jmp short L_00FD
L_00D5:
        cmp bx, 0
        jne short L_00F8
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short L_00EE
        mov al, 3
        push bp
        mov ah, 0
        int 10h
        pop bp
        jmp short L_00FD
L_00EE:
        mov ax, 20h
        db 9Ah
        dw offset L_0922
        dw seg CODE
        jmp short L_00FD
L_00F8:
        mov word ptr [bp-2], 0FFF9h
L_00FD:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
L_010A:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short L_0126
        cmp ax, 15h
        jbe short L_012D
L_0126:
        mov word ptr [bp-2], 0FFFAh
        jmp short L_0155
L_012D:
        mov di, offset U+8E6h
        mov ax, 28h
        mov cx, word ptr [bp+6]
        mul cx
        add di, ax
        mov ax, seg U
        mov es, ax
        mov ax, di
        mov dx, es
        mov bl, byte ptr es:[di]
        cmp bl, byte ptr [bp+6]
        je short L_0152
        mov word ptr [bp-2], 0FC19h
        jmp short L_0155
L_0152:
        mov word ptr [bp-2], ax
L_0155:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
GETVERSIONSTRING:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+8]
        mov es, ax
        mov di, word ptr [bp+6]
        mov ax, seg U
        mov ds, ax
        mov si, offset VERSIONCHARS
        mov cx, 4
        cld
        rep movsb
        mov byte ptr es:[di], 0
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
L_019D:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short L_01B9
        cmp ax, 32h
        jbe short L_01C0
L_01B9:
        mov word ptr [bp-2], 0F82Fh
        jmp short L_01DB
L_01C0:
        mov di, offset U+41Eh
        mov ax, 18h
        mov cx, word ptr [bp+6]
        mul cx
        add di, ax
        mov ax, seg U
        mov es, ax
        mov bx, di
        mov dx, es
        mov word ptr [bp-2], 0
L_01DB:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETPAGE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [U]
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        cmp ax, 0
        jae short L_020A
        mov word ptr [bp-2], ax
        jmp short L_022A
L_020A:
        mov di, ax
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        xor ah, ah
        cmp al, byte ptr es:[di+1Dh]
        jbe short L_0222
        mov word ptr [bp-2], 0FFF8h
        jmp short L_022A
L_0222:
        mov word ptr [U+4h], ax
        mov word ptr [bp-2], 0
L_022A:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
INITLIBRARY:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov word ptr [bp-2], 0
        mov word ptr [U], 0FFFFh
        mov word ptr [U+2h], 0FFFFh
        mov word ptr [U+4h], 0
        mov word ptr [U+41Ah], 0FFFFh
        mov si, offset U+41Eh
        mov word ptr [si], 0
        mov word ptr [si+6], 102h
        mov word ptr [si+8], 0Fh
        mov word ptr [si+0Ah], 0
        mov word ptr [si+0Ch], 4
        mov word ptr [si+0Eh], 0
        mov word ptr [si+10h], 0
        mov word ptr [si+12h], 0
        mov word ptr [si+14h], 0
        mov word ptr [si+16h], 0
        mov cx, 32h
L_029A:
        add si, 18h
        mov word ptr [si], 0FFFFh
        loop L_029A
        mov word ptr [U+410h], 1
        mov word ptr [U+412h], 1
        mov word ptr [U+414h], 0
        mov byte ptr [U+41Ch], 0
        mov si, offset U+416h
        mov byte ptr [si], 0
        mov byte ptr [si+1], 55h
        mov byte ptr [si+2], 0AAh
        mov byte ptr [si+3], 0FFh
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0
        mul cx
        add bx, ax
        mov byte ptr [bx], 0
        mov byte ptr [bx+16h], 4
        mov byte ptr [bx+17h], 2
        mov word ptr [bx+18h], 140h
        mov word ptr [bx+1Ah], 0C8h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0B800h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 1
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 1
        mul cx
        add bx, ax
        mov byte ptr [bx], 1
        mov byte ptr [bx+16h], 6
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 0C8h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0B800h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 2
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 2
        mul cx
        add bx, ax
        mov byte ptr [bx], 2
        mov byte ptr [bx+16h], 0Dh
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 140h
        mov word ptr [bx+1Ah], 0C8h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 8
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 2000h
        mov word ptr [bx+22h], 3
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 3
        mul cx
        add bx, ax
        mov byte ptr [bx], 3
        mov byte ptr [bx+16h], 0Eh
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 0C8h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 4
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 4000h
        mov word ptr [bx+22h], 3
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 4
        mul cx
        add bx, ax
        mov byte ptr [bx], 4
        mov byte ptr [bx+16h], 0Fh
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 15Eh
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 2
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 8000h
        mov word ptr [bx+22h], 0
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 5
        mul cx
        add bx, ax
        mov byte ptr [bx], 5
        mov byte ptr [bx+16h], 10h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 15Eh
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 2
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 8000h
        mov word ptr [bx+22h], 3
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 6
        mul cx
        add bx, ax
        mov byte ptr [bx], 6
        mov byte ptr [bx+16h], 11h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 1E0h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 0
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 7
        mul cx
        add bx, ax
        mov byte ptr [bx], 7
        mov byte ptr [bx+16h], 12h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 1E0h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 4
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 8
        mul cx
        add bx, ax
        mov byte ptr [bx], 8
        mov byte ptr [bx+16h], 13h
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 140h
        mov word ptr [bx+1Ah], 0C8h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 9
        mul cx
        add bx, ax
        mov byte ptr [bx], 9
        mov byte ptr [bx+16h], 0
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 2D0h
        mov word ptr [bx+1Ah], 15Ch
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 2
        mov word ptr [bx+1Eh], 0B000h
        mov word ptr [bx+20h], 8000h
        mov word ptr [bx+22h], 0
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Ah
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Ah
        mov byte ptr [bx+16h], 29h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 4
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Bh
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Bh
        mov byte ptr [bx+16h], 2Dh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 15Eh
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Ch
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Ch
        mov byte ptr [bx+16h], 2Eh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 1E0h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Dh
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Dh
        mov byte ptr [bx+16h], 30h
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Eh
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Eh
        mov byte ptr [bx+16h], 58h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 4
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 0Fh
        mul cx
        add bx, ax
        mov byte ptr [bx], 0Fh
        mov byte ptr [bx+16h], 59h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 0
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 10h
        mul cx
        add bx, ax
        mov byte ptr [bx], 10h
        mov byte ptr [bx+16h], 5Eh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 190h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 11h
        mul cx
        add bx, ax
        mov byte ptr [bx], 11h
        mov byte ptr [bx+16h], 5Fh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 1E0h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 12h
        mul cx
        add bx, ax
        mov byte ptr [bx], 12h
        mov byte ptr [bx+16h], 16h
        mov byte ptr [bx+17h], 1
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 4
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 4
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 13h
        mul cx
        add bx, ax
        mov byte ptr [bx], 13h
        mov byte ptr [bx+16h], 1Ah
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 190h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 14h
        mul cx
        add bx, ax
        mov byte ptr [bx], 14h
        mov byte ptr [bx+16h], 1Bh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 280h
        mov word ptr [bx+1Ah], 1E0h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov bx, offset U+8E6h
        mov ax, 28h
        mov cx, 15h
        mul cx
        add bx, ax
        mov byte ptr [bx], 15h
        mov byte ptr [bx+16h], 1Dh
        mov byte ptr [bx+17h], 8
        mov word ptr [bx+18h], 320h
        mov word ptr [bx+1Ah], 258h
        mov byte ptr [bx+1Ch], 1
        mov byte ptr [bx+1Dh], 1
        mov word ptr [bx+1Eh], 0A000h
        mov word ptr [bx+20h], 0
        mov word ptr [bx+22h], 5
        mov word ptr [bx+24h], 0
        mov word ptr [bx+26h], 0
        mov si, offset U+6h
        mov byte ptr [si], 45h
        inc si
        mov byte ptr [si], 4Dh
        inc si
        mov byte ptr [si], 4Dh
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 0
        inc si
        mov si, offset U+0C56h
        mov byte ptr [si], 35h
        inc si
        mov byte ptr [si], 2Dh
        inc si
        mov byte ptr [si], 2Eh
        inc si
        mov byte ptr [si], 7
        inc si
        mov byte ptr [si], 5Bh
        inc si
        mov byte ptr [si], 2
        inc si
        mov byte ptr [si], 57h
        inc si
        mov byte ptr [si], 57h
        inc si
        mov byte ptr [si], 2
        inc si
        mov byte ptr [si], 3
        inc si
        mov byte ptr [si], 0
        inc si
        mov byte ptr [si], 0
        inc si
        mov si, offset U+0C62h
        mov byte ptr [si], 61h
        inc si
        mov byte ptr [si], 50h
        inc si
        mov byte ptr [si], 52h
        inc si
        mov byte ptr [si], 0Fh
        inc si
        mov byte ptr [si], 19h
        inc si
        mov byte ptr [si], 6
        inc si
        mov byte ptr [si], 19h
        inc si
        mov byte ptr [si], 19h
        inc si
        mov byte ptr [si], 2
        inc si
        mov byte ptr [si], 0Dh
        inc si
        mov byte ptr [si], 0Bh
        inc si
        mov byte ptr [si], 0Ch
        inc si
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf
L_0922:
        push ax
        cmp al, 2
        je short L_0934
        mov si, offset U+0C62h
        mov bx, 720h
        push bx
        mov bx, 7D0h
        push bx
        jmp short L_093F
L_0934:
        mov si, offset U+0C56h
        mov bx, 0
        push bx
        mov bx, 4000h
        push bx
L_093F:
        mov ah, al
        mov al, ah
        mov dx, 3B8h
        out dx, al
        mov cx, 0Ch
        xor ah, ah
        cld
L_094D:
        mov al, ah
        mov dx, 3B4h
        out dx, al
        lodsb
        mov bl, al
        mov al, bl
        mov dx, 3B5h
        out dx, al
        inc ah
        loop L_094D
        pop cx
        mov ax, 0B000h
        mov es, ax
        xor di, di
        pop ax
        rep stosw
        pop bx
        add bl, 8
        mov al, bl
        mov dx, 3B8h
        out dx, al
        retf
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        cmp ax, 3
        je short L_0995
        cmp ax, 1
        je short L_0995
        mov ax, 1
L_0995:
        mov dx, 3BFh
        out dx, al
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SELECTFONT:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        cmp ax, 0
        je short L_09CD
        mov word ptr [bp-2], ax
        jmp short L_09EA
L_09CD:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short L_09E2
        mov word ptr [bp-2], 0F82Fh
        jmp short L_09EA
L_09E2:
        mov word ptr [U+41Ah], ax
        mov word ptr [bp-2], 0
L_09EA:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
GETACTIVEFONT:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [U+41Ah]
        mov word ptr [bp-2], ax
        cmp ax, 0
        jl short L_0A16
        cmp ax, 32h
        jle short L_0A1B
L_0A16:
        mov word ptr [bp-2], 0F82Fh
L_0A1B:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+0Ah]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        cmp ax, 0
        je short L_0A48
        mov word ptr [bp-2], ax
        jmp short L_0A61
L_0A48:
        mov si, bx
        mov ax, dx
        mov ds, ax
        mov ax, word ptr [bp+8]
        mov es, ax
        mov di, word ptr [bp+6]
        mov cx, 18h
        cld
        rep movsb
        mov word ptr [bp-2], 0
L_0A61:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
L_0A6E:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        xor ax, ax
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov bx, 1
        mov cx, 32h
L_0A8D:
        add si, 18h
        cmp word ptr [si], -1
        je short L_0A9F
        inc bx
        loop L_0A8D
        mov word ptr [bp-2], 0F82Eh
        jmp short L_0AA2
L_0A9F:
        mov word ptr [bp-2], bx
L_0AA2:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf
L_0AAD:
        push bp
        mov bp, sp
        sub sp, 4
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset L_0A6E
        dw seg CODE
        cmp ax, 0
        jg short L_0ACD
        mov word ptr [bp-2], 0F82Eh
        jmp short L_0B32
L_0ACD:
        mov word ptr [bp-4], ax
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        push bx
        mov di, bx
        mov ax, dx
        mov es, ax
        xor ax, ax
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov cx, 18h
        cld
        rep movsb
        pop di
        mov ax, word ptr [bp-4]
        mov word ptr es:[di], ax
        mov ax, word ptr [bp+8]
        mov word ptr es:[di+4], ax
        mov bx, word ptr [bp+6]
        mov word ptr es:[di+2], bx
        push ax
        push bx
        db 9Ah
        dw offset L_0EA4
        dw seg CODE
        cmp ax, 0
        je short L_0B13
        mov word ptr [bp-2], ax
        jmp short L_0B32
L_0B13:
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov ax, word ptr [si+32h]
        mov word ptr es:[di+14h], ax
        mov word ptr es:[di+12h], 0
        mov word ptr es:[di+16h], 0
        mov ax, word ptr [bp-4]
        mov word ptr [bp-2], ax
L_0B32:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
        push bp
        mov bp, sp
        sub sp, 4
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset L_0A6E
        dw seg CODE
        cmp ax, 0
        jg short L_0B5F
        mov word ptr [bp-2], 0F82Eh
        jmp short L_0B9B
L_0B5F:
        mov word ptr [bp-4], ax
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        push bx
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        cmp ax, 0
        je short L_0B82
        mov word ptr [bp-2], ax
        jmp short L_0B9B
L_0B82:
        mov si, bx
        mov ax, dx
        mov ds, ax
        mov cx, 18h
        cld
        rep movsb
        pop di
        mov ax, word ptr [bp-4]
        mov word ptr es:[di], ax
        mov ax, word ptr [bp-4]
        mov word ptr [bp-2], ax
L_0B9B:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
L_0BA8:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        cmp ax, 0
        je short L_0BCA
        mov word ptr [bp-2], ax
        jmp short L_0BDA
L_0BCA:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov word ptr es:[di], 0FFFFh
        mov word ptr [bp-2], 0
L_0BDA:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov si, offset U+6h
        mov byte ptr [si], 45h
        inc si
        mov byte ptr [si], 4Dh
        inc si
        mov byte ptr [si], 4Dh
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 58h
        inc si
        mov byte ptr [si], 30h
        inc si
        mov si, offset U+6h
        mov al, 67h
        mov ah, 35h
        int 21h
        mov di, 0Ah
        cld
        mov cx, 8
        repe cmpsb
        je short L_0C34
        mov word ptr [bp-2], 0FFEBh
        jmp short L_0C39
L_0C34:
        mov word ptr [bp-2], 0
L_0C39:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf
L_0C44:
        push bp
        mov bp, sp
        sub sp, 8Ah
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        push ds
        cld
        mov ax, word ptr [bp+8]
        mov ds, ax
        mov ax, ss
        mov es, ax
        mov si, word ptr [bp+6]
        mov cl, byte ptr [si]
        xor ch, ch
        inc si
        mov di, bp
        sub di, 8Ah
        mov word ptr [bp+8], es
        mov word ptr [bp+6], di
        rep movsb
        mov byte ptr es:[di], 0
        pop ds
        push ds
        mov dx, word ptr [bp+6]
        mov ax, word ptr [bp+8]
        mov ds, ax
        mov al, 0
        mov ah, 3Dh
        int 21h
        pop ds
        mov word ptr [bp-4], ax
        jae short L_0C9A
        mov word ptr [bp-2], 0FFFFh
        mov dx, 0FFFFh
        db 0E9h
        dw L_0D30 - $ - 2
L_0C9A:
        mov si, offset U+10h
        push ds
        mov bx, word ptr [bp-4]
        mov cx, 54h
        mov dx, si
        mov ax, ds
        mov ds, ax
        mov ah, 3Fh
        int 21h
        pop ds
        cmp ax, 54h
        je short L_0CBE
        mov word ptr [bp-2], 0F830h
        mov dx, 0FFFFh
        jmp short L_0D25
L_0CBE:
        mov ax, word ptr [si+24h]
        mov word ptr [bp-6], ax
        mov ax, word ptr [si+26h]
        mov word ptr [bp-8], ax
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ah], ax
        mov dx, word ptr [si+4Ah]
        mov ax, word ptr [si+48h]
        mov bx, word ptr [bp-4]
        mov cx, dx
        mov dx, ax
        mov al, 0
        mov ah, 42h
        int 21h
        push ds
        mov bx, word ptr [bp-4]
        mov cx, 202h
        mov dx, si
        mov ax, ds
        mov ds, ax
        mov ah, 3Fh
        int 21h
        pop ds
        mov cx, word ptr [bp-8]
        sub cx, word ptr [bp-6]
        inc cx
        xor dx, dx
L_0CFE:
        mov ax, word ptr [si+2]
        sub ax, word ptr [si]
        mov bx, ax
        shr ax, 1
        shr ax, 1
        shr ax, 1
        and bx, 7
        je short L_0D11
        inc ax
L_0D11:
        add dx, ax
        inc si
        inc si
        loop L_0CFE
        mov ax, word ptr [bp-0Ah]
        mul dx
        add ax, 456h
        adc dx, 0
        mov word ptr [bp-2], ax
L_0D25:
        push dx
        push bx
        mov bx, word ptr [bp-4]
        mov ah, 3Eh
        int 21h
        pop bx
        pop dx
L_0D30:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
L_0D3D:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov bx, word ptr [bp+6]
        cmp bx, 0
        je short L_0D63
        cmp bx, 1
        je short L_0D7C
        mov word ptr [bp-2], 0FFE8h
        mov dx, 0FFFFh
        jmp short L_0D8B
L_0D63:
        mov ah, 42h
        int 67h
        or ah, ah
        je short L_0D75
        mov word ptr [bp-2], 0FFEAh
        mov dx, 0FFFFh
        jmp short L_0D8B
L_0D75:
        mov ax, 4000h
        mul bx
        jmp short L_0D88
L_0D7C:
        mov bx, 0FFFFh
        mov ah, 48h
        int 21h
        mov ax, 10h
        mul bx
L_0D88:
        mov word ptr [bp-2], ax
L_0D8B:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
L_0D98:
        push bp
        mov bp, sp
        sub sp, 4
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov dx, word ptr [bp+8]
        mov ax, word ptr [bp+6]
        mov bx, word ptr [bp+0Eh]
        cmp bx, 0
        je short L_0DC2
        cmp bx, 1
        je short L_0E0F
        mov word ptr [bp-2], 0FFE8h
        db 0E9h
        dw L_0E48 - $ - 2
L_0DC2:
        mov bx, 4000h
        div bx
        or dx, dx
        je short L_0DCC
        inc ax
L_0DCC:
        mov word ptr [bp-4], ax
        mov ah, 42h
        int 67h
        or ah, ah
        je short L_0DDE
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0E48
L_0DDE:
        cmp word ptr [bp-4], bx
        jbe short L_0DEA
        mov word ptr [bp-2], 0FFE9h
        jmp short L_0E48
L_0DEA:
        mov bx, word ptr [bp-4]
        mov ah, 43h
        int 67h
        or ah, ah
        je short L_0DFC
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0E48
L_0DFC:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov word ptr es:[di], dx
        mov word ptr es:[di+2], 0
        jmp short L_0E43
L_0E0F:
        cmp dx, 10h
        jb short L_0E1B
        mov word ptr [bp-2], 0FFE6h
        jmp short L_0E48
L_0E1B:
        mov bx, 10h
        div bx
        inc ax
        mov bx, ax
        mov ah, 48h
        int 21h
        jae short L_0E30
        mov word ptr [bp-2], 0FFE6h
        jmp short L_0E48
L_0E30:
        mov dx, ax
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov word ptr es:[di], 0
        mov word ptr es:[di+2], dx
L_0E43:
        mov word ptr [bp-2], 0
L_0E48:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 10
L_0E55:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+8]
        cmp ax, 0
        je short L_0E6E
        jmp short L_0E80
L_0E6E:
        mov dx, word ptr [bp+6]
        mov ah, 45h
        int 67h
        or ah, ah
        je short L_0E92
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0E97
L_0E80:
        mov ax, word ptr [bp+8]
        mov es, ax
        mov ah, 49h
        int 21h
        jae short L_0E92
        mov word ptr [bp-2], 0FFE7h
        jmp short L_0E97
L_0E92:
        mov word ptr [bp-2], 0
L_0E97:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
L_0EA4:
        push bp
        mov bp, sp
        sub sp, 8
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+8]
        cmp ax, 0
        je short L_0EBD
        jmp short L_0F1A
L_0EBD:
        mov dx, word ptr [bp+6]
        mov word ptr [bp-4], dx
        mov ah, 4Ch
        int 67h
        or ah, ah
        je short L_0ED2
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0F25
L_0ED2:
        mov word ptr [bp-6], bx
        xor ax, ax
        mov word ptr [bp-8], ax
        mov cx, word ptr [bp-6]
        mov ax, 0FFFFh
        cmp cx, 4
        jbe short L_0EE8
        mov cx, 4
L_0EE8:
        mov dx, word ptr [bp-4]
        mov bx, word ptr [bp-8]
        inc word ptr [bp-8]
        inc ax
        push ax
        mov ah, 44h
        int 67h
        or ah, ah
        pop ax
        loope L_0EE8
        je short L_0F05
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0F25
L_0F05:
        mov ah, 41h
        int 67h
        or ah, ah
        je short L_0F14
        mov word ptr [bp-2], 0FFEAh
        jmp short L_0F25
L_0F14:
        mov dx, bx
        xor bx, bx
        jmp short L_0F20
L_0F1A:
        mov dx, word ptr [bp+8]
        mov bx, word ptr [bp+6]
L_0F20:
        mov word ptr [bp-2], 0
L_0F25:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
L_0F32:
        push bp
        mov bp, sp
        sub sp, 96h
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        push ds
        cld
        mov ax, word ptr [bp+0Ch]
        mov ds, ax
        mov ax, ss
        mov es, ax
        mov si, word ptr [bp+0Ah]
        mov cl, byte ptr [si]
        xor ch, ch
        inc si
        mov di, bp
        sub di, 96h
        mov word ptr [bp+0Ch], es
        mov word ptr [bp+0Ah], di
        rep movsb
        mov byte ptr es:[di], 0
        pop ds
        push ds
        mov dx, word ptr [bp+0Ah]
        mov ax, word ptr [bp+0Ch]
        mov ds, ax
        mov al, 0
        mov ah, 3Dh
        int 21h
        pop ds
        mov word ptr [bp-4], ax
        jae short L_0F85
        mov word ptr [bp-2], 0FFFFh
        db 0E9h
        dw L_1148 - $ - 2
L_0F85:
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_0EA4
        dw seg CODE
        cmp ax, 0
        je short L_0F9D
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_1141 - $ - 2
L_0F9D:
        mov word ptr [bp+8], dx
        mov word ptr [bp+6], bx
        mov ax, dx
        mov es, ax
        mov di, bx
        mov si, di
        push ds
        mov bx, word ptr [bp-4]
        mov cx, 54h
        mov dx, si
        mov ax, es
        mov ds, ax
        mov ah, 3Fh
        int 21h
        pop ds
        mov ax, word ptr es:[di+50h]
        mov word ptr [bp-0Eh], ax
        mov bx, 54h
        mov word ptr es:[di+44h], bx
        mov word ptr es:[di+46h], 0
        push bx
        mov ax, word ptr es:[di+48h]
        mov bx, word ptr [bp-4]
        mov cx, 0
        mov dx, ax
        mov al, 0
        mov ah, 42h
        int 21h
        pop bx
        add bx, 200h
        mov word ptr es:[di+48h], bx
        add si, bx
        push bx
        push ds
        mov bx, word ptr [bp-4]
        mov cx, 202h
        mov dx, si
        mov ax, es
        mov ds, ax
        mov ah, 3Fh
        int 21h
        pop ds
        mov ax, word ptr es:[di+4Ch]
        mov bx, word ptr [bp-4]
        mov cx, 0
        mov dx, ax
        mov al, 0
        mov ah, 42h
        int 21h
        pop bx
        add bx, 202h
        mov ax, es
        mov word ptr es:[di+4Eh], ax
        mov word ptr es:[di+4Ch], bx
        push si
        push di
        mov ax, es
        mov ds, ax
        mov cx, word ptr es:[di+26h]
        sub cx, word ptr es:[di+24h]
        inc cx
        mov word ptr [bp-12h], cx
        mov di, word ptr es:[di+44h]
        inc si
        inc si
L_103B:
        lodsw
        sub ax, word ptr [si-4]
        stosw
        loop L_103B
        pop di
        pop si
        mov ax, word ptr es:[di+4Ch]
        mov word ptr [bp-16h], ax
        mov ax, word ptr es:[di+52h]
        mov word ptr [bp-0Ch], ax
        mov di, word ptr es:[di+48h]
        mov word ptr [bp-14h], di
        mov ax, seg U
        mov ds, ax
L_105E:
        mov si, offset U+10h
        push ds
        mov bx, word ptr [bp-4]
        mov cx, word ptr [bp-0Eh]
        mov dx, si
        mov ax, ds
        mov ds, ax
        mov ah, 3Fh
        int 21h
        pop ds
        jae short L_107D
        mov word ptr [bp-2], 0FFFDh
        db 0E9h
        dw L_1141 - $ - 2
L_107D:
        mov cx, word ptr [bp-12h]
        mov bx, word ptr [bp-16h]
L_1083:
        push cx
        mov ax, word ptr es:[di]
        and ax, 7
        mov word ptr [bp-10h], ax
        mov si, word ptr es:[di]
        shr si, 1
        shr si, 1
        shr si, 1
        add si, offset U+10h
        mov ax, word ptr es:[di+2]
        sub ax, word ptr es:[di]
        je short L_10E9
        mov dx, ax
        mov cl, 3
        shr ax, cl
        and dx, 7
        je short L_10AF
        inc ax
L_10AF:
        mov cl, dl
        xor cl, 7
        inc cl
        and cl, 7
        mov ch, 0FFh
        shl ch, cl
        xor cl, cl
        or cx, word ptr [bp-10h]
        mov dx, ax
        cmp dx, 0
        je short L_10E9
        dec dx
        je short L_10DB
L_10CC:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        mov byte ptr es:[bx], ah
        inc bx
        dec dx
        jne short L_10CC
L_10DB:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        and ah, ch
        mov byte ptr es:[bx], ah
        inc bx
L_10E9:
        inc di
        inc di
        pop cx
        loop L_1083
        dec word ptr [bp-0Ch]
        je short L_10FC
        mov word ptr [bp-16h], bx
        mov di, word ptr [bp-14h]
        db 0E9h
        dw L_105E - $ - 2
L_10FC:
        mov ax, word ptr [bp+8]
        mov es, ax
        mov si, word ptr [bp+6]
        xor dx, dx
        mov word ptr es:[si+50h], 0
        mov di, word ptr es:[si+48h]
        mov cx, word ptr [bp-12h]
        mov bx, word ptr es:[di]
L_1116:
        mov ax, word ptr es:[di+2]
        sub ax, bx
        mov bx, ax
        shr ax, 1
        shr ax, 1
        shr ax, 1
        and bx, 7
        je short L_112A
        inc ax
L_112A:
        add dx, ax
        mov bx, word ptr es:[di+2]
        mov word ptr es:[di+2], dx
        inc di
        inc di
        loop L_1116
        mov word ptr es:[si+50h], dx
        mov word ptr [bp-2], 0
L_1141:
        mov bx, word ptr [bp-4]
        mov ah, 3Eh
        int 21h
L_1148:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 8
LOADFONT:
        push bp
        mov bp, sp
        sub sp, 10h
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset L_0A6E
        dw seg CODE
        cmp ax, 0
        jg short L_1176
        mov word ptr [bp-2], 0F82Eh
        db 0E9h
        dw L_1219 - $ - 2
L_1176:
        mov ax, word ptr [bp+0Ah]
        push ax
        db 9Ah
        dw offset L_0D3D
        dw seg CODE
        mov word ptr [bp-6], dx
        mov word ptr [bp-8], ax
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_0C44
        dw seg CODE
        mov si, ax
        mov di, dx
        cmp dx, -1
        jne short L_11A0
        mov word ptr [bp-2], ax
        jmp short L_1219
L_11A0:
        cmp dx, word ptr [bp-6]
        jb short L_11BE
        ja short L_11AC
        cmp bx, word ptr [bp-8]
        jbe short L_11BE
L_11AC:
        mov word ptr [bp-2], 0FFE6h
        cmp word ptr [bp+0Ah], 0
        jne short L_11BC
        mov word ptr [bp-2], 0FFE9h
L_11BC:
        jmp short L_1219
L_11BE:
        mov ax, word ptr [bp+0Ah]
        push ax
        lea ax, [bp-10h]
        push ss
        push ax
        push di
        push si
        db 9Ah
        dw offset L_0D98
        dw seg CODE
        cmp ax, 0
        je short L_11D8
        mov word ptr [bp-2], ax
        jmp short L_1219
L_11D8:
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        db 9Ah
        dw offset L_0F32
        dw seg CODE
        cmp ax, 0
        je short L_11F7
        mov word ptr [bp-2], ax
        jmp short L_1219
L_11F7:
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        db 9Ah
        dw offset L_0AAD
        dw seg CODE
        mov word ptr [bp-2], ax
        cmp ax, 0
        jge short L_1219
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        db 9Ah
        dw offset L_0E55
        dw seg CODE
L_1219:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
CREATEBUILTINFONT:
        push bp
        mov bp, sp
        sub sp, 0Ch
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset L_0A6E
        dw seg CODE
        cmp ax, 0
        jg short L_1247
        mov word ptr [bp-2], 0F82Eh
        db 0E9h
        dw L_13B1 - $ - 2
L_1247:
        mov ax, word ptr [bp+8]
        push ax
        lea ax, [bp-0Ch]
        push ss
        push ax
        xor ax, ax
        push ax
        mov ax, 456h
        push ax
        db 9Ah
        dw offset L_0D98
        dw seg CODE
        cmp ax, 0
        je short L_1267
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_13B1 - $ - 2
L_1267:
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        db 9Ah
        dw offset L_0EA4
        dw seg CODE
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov word ptr [si+46h], 0
        mov word ptr [si+44h], 54h
        mov word ptr [si+4Ah], 0
        mov word ptr [si+48h], 254h
        mov ax, word ptr [bp+6]
        cmp ax, 3
        jne short L_12D5
L_1296:
        mov word ptr [bp-6], 8
        mov word ptr [bp-8], 8
        mov word ptr [si+24h], 0
        mov word ptr [si+26h], 7Fh
        mov word ptr [si+2Ah], 6
        mov word ptr [si+2Eh], 2
        mov word ptr [si+32h], 8
        mov word ptr [si+34h], 8
        mov word ptr [si+50h], 1
        mov word ptr [si+52h], 8
        mov word ptr [si+4Eh], 0F000h
        mov word ptr [si+4Ch], 0FA6Eh
        db 0E9h
        dw L_136E - $ - 2
L_12D5:
        cmp ax, 2
        jne short L_1320
        mov word ptr [bp-6], 8
        mov word ptr [bp-8], 0Eh
        mov word ptr [si+24h], 0
        mov word ptr [si+26h], 0FFh
        mov word ptr [si+2Ah], 0Ah
        mov word ptr [si+2Eh], 4
        mov word ptr [si+32h], 8
        mov word ptr [si+34h], 8
        mov word ptr [si+50h], 1
        mov word ptr [si+52h], 0Eh
        push bp
        mov bh, 2
        mov al, 30h
        mov ah, 11h
        int 10h
        mov di, bp
        pop bp
        mov word ptr [si+4Eh], es
        mov word ptr [si+4Ch], di
        jmp short L_136E
L_1320:
        cmp ax, 6
        jne short L_136B
        mov word ptr [bp-6], 8
        mov word ptr [bp-8], 10h
        mov word ptr [si+24h], 0
        mov word ptr [si+26h], 0FFh
        mov word ptr [si+2Ah], 0Ch
        mov word ptr [si+2Eh], 4
        mov word ptr [si+32h], 8
        mov word ptr [si+34h], 8
        mov word ptr [si+50h], 1
        mov word ptr [si+52h], 10h
        push bp
        mov bh, 6
        mov al, 30h
        mov ah, 11h
        int 10h
        mov di, bp
        pop bp
        mov word ptr [si+4Eh], es
        mov word ptr [si+4Ch], di
        jmp short L_136E
L_136B:
        db 0E9h
        dw L_1296 - $ - 2
L_136E:
        mov ax, ds
        mov es, ax
        mov di, si
        add di, 54h
        cld
        mov ax, word ptr [bp-6]
        mov cx, 100h
        rep stosw
        xor ax, ax
        mov cx, 100h
L_1385:
        mov word ptr es:[di], ax
        add ax, word ptr [bp-8]
        inc di
        inc di
        loop L_1385
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        db 9Ah
        dw offset L_0AAD
        dw seg CODE
        mov word ptr [bp-2], ax
        cmp ax, 0
        jge short L_13B1
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        db 9Ah
        dw offset L_0E55
        dw seg CODE
L_13B1:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
UNLOADFONT:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        cmp ax, 0
        je short L_13E0
        mov word ptr [bp-2], ax
        jmp short L_141A
L_13E0:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short L_13F5
        mov word ptr [bp-2], 0F82Fh
        jmp short L_141A
L_13F5:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        db 9Ah
        dw offset L_0E55
        dw seg CODE
        cmp ax, 0
        je short L_140E
        mov word ptr [bp-2], ax
        jmp short L_141A
L_140E:
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset L_0BA8
        dw seg CODE
        mov word ptr [bp-2], ax
L_141A:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTCOLORS:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_1445
        mov word ptr [bp-2], ax
        jmp short L_1464
L_1445:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+8]
        mov word ptr es:[di+8], ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Ah], ax
        mov word ptr [bp-2], 0
L_1464:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
SETFONTSTYLE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_148F
        mov word ptr [bp-2], ax
        jmp short L_14AE
L_148F:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+8]
        mov bx, word ptr [bp+6]
        xchg ah, al
        or ax, bx
        mov word ptr es:[di+6], ax
        mov word ptr [bp-2], 0
L_14AE:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
SETFONTFIELD0C:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_14D9
        mov word ptr [bp-2], ax
        jmp short L_14F1
L_14D9:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Ch], ax
        mov word ptr [bp-2], 0
L_14F1:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTFLAGS:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_151C
        mov word ptr [bp-2], ax
        jmp short L_1534
L_151C:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Eh], ax
        mov word ptr [bp-2], 0
L_1534:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTFIELD14:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_155F
        mov word ptr [bp-2], ax
        jmp short L_1577
L_155F:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+14h], ax
        mov word ptr [bp-2], 0
L_1577:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTSPACING:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_15A2
        mov word ptr [bp-2], ax
        jmp short L_15BA
L_15A2:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+16h], ax
        mov word ptr [bp-2], 0
L_15BA:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTYADJUST:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_15E5
        mov word ptr [bp-2], ax
        jmp short L_15FD
L_15E5:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+12h], ax
        mov word ptr [bp-2], 0
L_15FD:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
SETFONTRENDERMODE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_1628
        mov word ptr [bp-2], ax
        jmp short L_1640
L_1628:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+10h], ax
        mov word ptr [bp-2], 0
L_1640:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 2
DRAWGLYPH:
        push bp
        mov bp, sp
        sub sp, 36h
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        cmp byte ptr [U+41Ch], 1
        je short L_1668
        db 9Ah
        dw offset INSTALLDRIVERS
        dw seg CODE
L_1668:
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        ja short L_1678
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_173D - $ - 2
L_1678:
        mov word ptr [bp-28h], ax
        mov bx, word ptr [U+4h]
        mov word ptr [bp-36h], bx
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        db 9Ah
        dw offset L_0EA4
        dw seg CODE
        cmp ax, 0
        je short L_16A8
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_173D - $ - 2
L_16A8:
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov bx, word ptr [bp+0Ah]
        cmp bx, word ptr [si+24h]
        jb short L_16BB
        cmp bx, word ptr [si+26h]
        jbe short L_16C2
L_16BB:
        mov word ptr [bp-2], 0F82Dh
        jmp short L_173D
L_16C2:
        sub bx, word ptr [si+24h]
        shl bx, 1
        push bx
        add bx, word ptr [si+44h]
        mov ax, word ptr [bx]
        mov word ptr [bp-24h], ax
        pop bx
        add bx, word ptr [si+48h]
        mov ax, word ptr [si+4Ch]
        add ax, word ptr [bx]
        mov word ptr [bp-22h], ax
        cmp word ptr [bp-24h], 0
        jg short L_16E9
        mov word ptr [bp-2], 0F82Dh
        jmp short L_173D
L_16E9:
        mov ax, word ptr es:[di+8]
        mov word ptr [bp-2Ch], ax
        mov ax, word ptr es:[di+0Ah]
        mov word ptr [bp-2Eh], ax
        mov ax, word ptr es:[di+0Eh]
        mov word ptr [bp-30h], ax
        mov ax, word ptr es:[di+10h]
        mov word ptr [bp-2Ah], ax
        mov ax, word ptr [si+52h]
        sub ax, word ptr [si+2Eh]
        add ax, word ptr es:[di+12h]
        mov word ptr [bp-32h], ax
        db 9Ah
        dw offset GETCURRENTMODE
        dw seg CODE
        cmp ax, 0
        jge short L_1721
        mov word ptr [bp-2], ax
        jmp short L_173D
L_1721:
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        cmp ax, 0
        jae short L_1733
        mov word ptr [bp-2], 0FC19h
        jmp short L_173D
L_1733:
        mov di, ax
        mov ax, dx
        mov es, ax
        jmp dword ptr es:[di+24h]
L_173D:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
INSTALLDRIVERS:
        mov ax, 0
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 191Eh
        mov word ptr [bx+26h], seg CODE
        mov ax, 1
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1CDEh
        mov word ptr [bx+26h], seg CODE
        mov ax, 2
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 3
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 4
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 5
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 6
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 7
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 8
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 224Eh
        mov word ptr [bx+26h], seg CODE
        mov ax, 9
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2416h
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Ah
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Bh
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 26FDh
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Ch
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 26FDh
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Dh
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 26FDh
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Eh
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Fh
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 10h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2A29h
        mov word ptr [bx+26h], seg CODE
        mov ax, 11h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2A29h
        mov word ptr [bx+26h], seg CODE
        mov ax, 12h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 1F7Ch
        mov word ptr [bx+26h], seg CODE
        mov ax, 13h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2CD7h
        mov word ptr [bx+26h], seg CODE
        mov ax, 14h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2CD7h
        mov word ptr [bx+26h], seg CODE
        mov ax, 15h
        push ax
        db 9Ah
        dw offset L_010A
        dw seg CODE
        mov bx, ax
        mov word ptr [bx+24h], 2CD7h
        mov word ptr [bx+26h], seg CODE
        mov byte ptr [U+41Ch], 1
        retf
        push ds
        mov ax, seg U
        mov ds, ax
        mov bx, offset U+416h
        mov al, byte ptr [bp-2Ch]
        xlatb
        mov ah, al
        mov word ptr [bp-2Ch], ax
        mov al, byte ptr [bp-2Eh]
        xlatb
        mov ah, al
        mov word ptr [bp-2Eh], ax
        pop ds
        mov word ptr [bp-10h], 50h
        mov dx, word ptr [bp+8]
        mov cl, 2
        shr dx, cl
        mov ax, word ptr [bp+6]
        shr ax, 1
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        mov bx, 2000h
        mov ax, word ptr [bp+6]
        test ax, 1
        je short L_1967
        add dx, bx
        mov bx, 0E050h
L_1967:
        mov word ptr [bp-4], bx
        mov word ptr [bp-34h], dx
        mov ax, word ptr [bp-24h]
        shl ax, 1
        mov cl, 7
        xor cl, al
        inc cl
        and cl, 7
        mov ch, 0FFh
        shl ch, cl
        xor cl, cl
        mov word ptr [bp-0Ah], cx
        mov ax, word ptr [bp-24h]
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_1999
        inc word ptr [bp-0Eh]
L_1999:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr [bp+8]
        shl ax, 1
        xor ah, ah
        and al, 7
        or word ptr [bp-0Ah], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, word ptr [bp-34h]
        mov ax, word ptr [si+50h]
        sub ax, word ptr [bp-0Eh]
        mov word ptr [bp-1Ch], ax
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        mov cx, word ptr [bp-0Ah]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_19E4
        cmp ax, 3
        jne short L_19D9
        db 0E9h
        dw L_1AD6 - $ - 2
L_19D9:
        cmp ax, 1
        jne short L_19E1
        db 0E9h
        dw L_1B43 - $ - 2
L_19E1:
        db 0E9h
        dw L_1BAF - $ - 2
L_19E4:
        cmp cx, 0FF00h
        jne short L_1A42
        mov cx, word ptr [bp-0Eh]
L_19ED:
        push di
        push cx
L_19EF:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
L_19F5:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short L_19F5
        test word ptr [bp-30h], 20h
        je short L_1A17
        mov ax, dx
        not dx
        and word ptr es:[di], dx
        and ax, word ptr [bp-2Ch]
        xchg ah, al
        or word ptr es:[di], ax
        jmp short L_1A28
L_1A17:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or ax, dx
        xchg ah, al
        mov word ptr es:[di], ax
L_1A28:
        inc si
        inc di
        inc di
        loop L_19EF
        pop cx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short L_19ED
        db 0E9h
        dw L_1C23 - $ - 2
L_1A42:
        mov bx, word ptr [bp-0Eh]
L_1A45:
        push di
        push bx
L_1A47:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
L_1A4D:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short L_1A4D
        test word ptr [bp-30h], 20h
        je short L_1A8D
        mov al, dh
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di+1], ax
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
        jmp short L_1AB8
L_1A8D:
        mov ax, 0FF00h
        ror ax, cl
        and word ptr es:[di], ax
        and word ptr es:[di+1], ax
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or dx, ax
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
L_1AB8:
        inc si
        inc di
        inc di
        dec bx
        jne short L_1A47
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        je short L_1AD3
        db 0E9h
        dw L_1A45 - $ - 2
L_1AD3:
        db 0E9h
        dw L_1C23 - $ - 2
L_1AD6:
        mov bx, word ptr [bp-0Eh]
L_1AD9:
        push di
        push bx
L_1ADB:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
L_1AE1:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short L_1AE1
        test word ptr [bp-30h], 20h
        je short L_1B0A
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di+1], ax
        jmp short L_1B29
L_1B0A:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or dx, ax
        mov al, dh
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di+1], ax
L_1B29:
        inc di
        inc di
        dec bx
        jne short L_1ADB
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1AD9
        db 0E9h
        dw L_1C23 - $ - 2
L_1B43:
        mov bx, word ptr [bp-0Eh]
L_1B46:
        push di
        push bx
L_1B48:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
L_1B4E:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short L_1B4E
        test word ptr [bp-30h], 20h
        je short L_1B77
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        and word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        and word ptr es:[di+1], ax
        jmp short L_1B96
L_1B77:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or dx, ax
        mov al, dh
        xor ah, ah
        ror ax, cl
        and word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        and word ptr es:[di+1], ax
L_1B96:
        inc di
        inc di
        dec bx
        jne short L_1B48
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1B46
        jmp short L_1C23
L_1BAF:
        mov bx, word ptr [bp-0Eh]
L_1BB2:
        push di
        push bx
L_1BB4:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
L_1BBA:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short L_1BBA
        test word ptr [bp-30h], 20h
        je short L_1BE3
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
        jmp short L_1C02
L_1BE3:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or dx, ax
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
L_1C02:
        inc di
        inc di
        dec bx
        jne short L_1BB4
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1BB2
        test word ptr [bp-30h], 5
        jne short L_1C23
        db 0E9h
        dw L_1CCC - $ - 2
L_1C23:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_1CA8
        mov dx, word ptr [bp+8]
        mov cl, 2
        shr dx, cl
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        push ax
        shr ax, 1
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        pop ax
        test ax, 1
        je short L_1C5F
        add dx, 2000h
L_1C5F:
        mov di, dx
        cmp cx, 0FF00h
        jne short L_1C79
        mov cx, word ptr [bp-0Eh]
L_1C6A:
        mov ax, 0FFFFh
        and ax, word ptr [bp-2Ch]
        mov word ptr es:[di], ax
        inc di
        inc di
        loop L_1C6A
        jmp short L_1CA8
L_1C79:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
L_1C84:
        mov ax, 0FF00h
        ror ax, cl
        and word ptr es:[di], ax
        and word ptr es:[di+1], ax
        mov dx, 0FFFFh
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        or word ptr es:[di+1], ax
        inc di
        inc di
        dec bx
        jne short L_1C84
L_1CA8:
        test word ptr [bp-30h], 1
        je short L_1CCC
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_1CCC:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
        mov word ptr [bp-8], 0FFFFh
        cmp word ptr [bp-2Ch], 0
        je short L_1CF3
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
L_1CF3:
        mov word ptr [bp-10h], 50h
        mov dx, word ptr [bp+8]
        mov cl, 3
        shr dx, cl
        mov ax, word ptr [bp+6]
        shr ax, 1
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        mov bx, 2000h
        mov ax, word ptr [bp+6]
        test ax, 1
        je short L_1D20
        add dx, bx
        mov bx, 0E050h
L_1D20:
        mov word ptr [bp-4], bx
        mov word ptr [bp-34h], dx
        mov ax, word ptr [bp-24h]
        mov cl, 7
        xor cl, al
        inc cl
        and cl, 7
        mov ch, 0FFh
        shl ch, cl
        xor cl, cl
        mov word ptr [bp-0Ah], cx
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_1D4D
        inc word ptr [bp-0Eh]
L_1D4D:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr [bp+8]
        xor ah, ah
        and al, 7
        or word ptr [bp-0Ah], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, word ptr [bp-34h]
        mov ax, word ptr [si+50h]
        sub ax, word ptr [bp-0Eh]
        mov word ptr [bp-1Ch], ax
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        mov cx, word ptr [bp-0Ah]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_1D96
        cmp ax, 3
        jne short L_1D8B
        db 0E9h
        dw L_1E31 - $ - 2
L_1D8B:
        cmp ax, 1
        jne short L_1D93
        db 0E9h
        dw L_1E59 - $ - 2
L_1D93:
        db 0E9h
        dw L_1E95 - $ - 2
L_1D96:
        cmp cx, 0FF00h
        jne short L_1DDC
        mov cx, word ptr [bp-0Eh]
L_1D9F:
        push di
        push cx
L_1DA1:
        test word ptr [bp-30h], 20h
        je short L_1DBB
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short L_1DC3
L_1DBB:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
L_1DC3:
        inc si
        inc di
        loop L_1DA1
        pop cx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short L_1D9F
        db 0E9h
        dw L_1EC5 - $ - 2
L_1DDC:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
L_1DE4:
        push di
        push bx
L_1DE6:
        test word ptr [bp-30h], 20h
        je short L_1E08
        mov al, byte ptr [si]
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di], ax
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        jmp short L_1E17
L_1E08:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
L_1E17:
        inc si
        inc di
        dec bx
        jne short L_1DE6
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short L_1DE4
        db 0E9h
        dw L_1EC5 - $ - 2
L_1E31:
        mov bx, word ptr [bp-0Eh]
L_1E34:
        push di
        push bx
L_1E36:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short L_1E36
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1E34
        jmp short L_1EC5
L_1E59:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
L_1E5F:
        push di
        test bx, bx
        je short L_1E75
        push bx
L_1E65:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short L_1E65
        pop bx
L_1E75:
        lodsb
        xor al, byte ptr [bp-8]
        and al, ch
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        add si, word ptr [bp-1Ch]
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1E5F
        jmp short L_1EC5
L_1E95:
        mov bx, word ptr [bp-0Eh]
L_1E98:
        push di
        push bx
L_1E9A:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short L_1E9A
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short L_1E98
        test word ptr [bp-30h], 5
        jne short L_1EC5
        db 0E9h
        dw L_1F6A - $ - 2
L_1EC5:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_1F46
        mov dx, word ptr [bp+8]
        mov cl, 3
        shr dx, cl
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        push ax
        shr ax, 1
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        pop ax
        test ax, 1
        je short L_1F01
        add dx, 2000h
L_1F01:
        mov di, dx
        cmp cx, 0FF00h
        jne short L_1F20
        mov cx, word ptr [bp-0Eh]
L_1F0C:
        mov al, 0FFh
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        or byte ptr es:[di], al
        inc di
        loop L_1F0C
        jmp short L_1F46
L_1F20:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
L_1F2B:
        mov al, 0FFh
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di], ax
        mov al, 0FFh
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short L_1F2B
L_1F46:
        test word ptr [bp-30h], 1
        je short L_1F6A
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_1F6A:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
        mov ax, word ptr es:[di+18h]
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-10h], ax
        mov al, 2
        mov ah, 0Fh
        mov dx, 3C4h
        out dx, ax
        mov ax, word ptr es:[di+20h]
        mov bx, word ptr [bp-36h]
        mul bx
        mov dx, ax
        mov ax, word ptr [bp+8]
        mov cl, 3
        shr ax, cl
        add dx, ax
        mov ax, word ptr [bp+6]
        cmp word ptr [bp-10h], 50h
        je short L_1FC0
        cmp word ptr [bp-10h], 64h
        je short L_1FCE
        mov cl, 3
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short L_1FE0
L_1FC0:
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short L_1FE0
L_1FCE:
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        add dx, ax
L_1FE0:
        mov word ptr [bp-34h], dx
        mov ax, word ptr [bp-24h]
        mov cl, 7
        xor cl, al
        inc cl
        and cl, 7
        mov ch, 0FFh
        shl ch, cl
        xor cl, cl
        mov word ptr [bp-0Ah], cx
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_200A
        inc word ptr [bp-0Eh]
L_200A:
        mov ax, word ptr [si+50h]
        mov word ptr [bp-12h], ax
        sub ax, word ptr [bp-0Eh]
        mov word ptr [bp-1Ch], ax
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr [bp+8]
        xor ah, ah
        xor al, 7
        inc al
        and al, 7
        or word ptr [bp-0Ah], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, word ptr [bp-34h]
        mov bx, word ptr [bp-2Ah]
        mov cl, 3
        shl bx, cl
        mov al, 3
        mov ah, bl
        mov dx, 3CEh
        out dx, ax
        mov al, 5
        mov ah, 0Ah
        mov dx, 3CEh
        out dx, ax
        mov al, 7
        mov ah, 0
        mov dx, 3CEh
        out dx, ax
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        mov cx, word ptr [bp-0Ah]
        cld
        cmp cx, 0FF00h
        je short L_2066
        jmp short L_209D
L_2066:
        mov cx, word ptr [bp-0Eh]
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        mov dx, 3CEh
        mov al, 8
L_2074:
        push di
        push cx
L_2076:
        mov ah, byte ptr [si]
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short L_2089
        not ah
        out dx, ax
        and byte ptr es:[di], bl
L_2089:
        inc si
        inc di
        loop L_2076
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-10h]
        dec word ptr [bp-0Ch]
        jne short L_2074
        db 0E9h
        dw L_2170 - $ - 2
L_209D:
        mov bx, 0FFh
        mov al, ch
        cbw
        cmp word ptr [bp-0Eh], 1
        jne short L_20AF
        mov bl, ch
        mov ah, ch
        xor al, al
L_20AF:
        shl ax, cl
        shl bx, cl
        mov byte ptr [bp-1Eh], ah
        mov byte ptr [bp-20h], al
        mov byte ptr [bp-0Ah], bh
        mov bx, word ptr [bp-0Eh]
        mov dx, 3CEh
        mov al, 8
L_20C4:
        push di
        push si
        push bx
        lodsw
        dec si
        test cl, cl
        jne short L_20D2
        dec bx
        jne short L_20F9
        jmp short L_2121
L_20D2:
        rol ax, cl
        push bx
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        push ax
        mov al, 8
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short L_20F5
        not ah
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bl
L_20F5:
        pop ax
        pop bx
        inc di
        dec bx
L_20F9:
        dec bx
        jle short L_2121
L_20FC:
        push bx
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        xchg ah, al
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short L_2118
        not ah
        out dx, ax
        and byte ptr es:[di], bl
L_2118:
        pop bx
        inc di
        lodsw
        dec si
        rol ax, cl
        dec bx
        jne short L_20FC
L_2121:
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        push ax
        xchg ah, al
        and ah, byte ptr [bp-1Eh]
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short L_2143
        not ah
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bl
L_2143:
        pop ax
        and ah, byte ptr [bp-20h]
        mov al, 8
        out dx, ax
        and byte ptr es:[di+1], bh
        test word ptr [bp-30h], 20h
        jne short L_215F
        not ah
        and ah, byte ptr [bp-20h]
        out dx, ax
        and byte ptr es:[di+1], bl
L_215F:
        pop bx
        pop si
        pop di
        add si, word ptr [bp-12h]
        add di, word ptr [bp-10h]
        dec word ptr [bp-0Ch]
        je short L_2170
        db 0E9h
        dw L_20C4 - $ - 2
L_2170:
        test word ptr [bp-30h], 5
        jne short L_217A
        db 0E9h
        dw L_221D - $ - 2
L_217A:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_21F9
        mov ax, word ptr [bp-32h]
        mul word ptr [bp-10h]
        mov di, word ptr [bp-34h]
        add di, ax
        cmp word ptr [bp-0Ah], 0FF00h
        je short L_21A4
        jmp short L_21BA
L_21A4:
        mov cx, word ptr [bp-0Eh]
        mov bh, byte ptr [bp-2Ch]
        mov al, 8
        mov ah, 0FFh
        mov dx, 3CEh
        out dx, ax
L_21B2:
        and byte ptr es:[di], bh
        inc di
        loop L_21B2
        jmp short L_21F9
L_21BA:
        mov cx, word ptr [bp-0Eh]
        mov bx, word ptr [bp-0Ah]
        mov bh, byte ptr [bp-2Ch]
        mov dx, 3CEh
        mov al, 8
        mov ah, 0FFh
        test bl, bl
        jne short L_21D3
        dec cx
        jne short L_21DE
        jmp short L_21E8
L_21D3:
        push ax
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        inc di
        dec cx
L_21DE:
        dec cx
        jle short L_21E8
L_21E1:
        out dx, ax
        and byte ptr es:[di], bh
        inc di
        loop L_21E1
L_21E8:
        push ax
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        and ah, byte ptr [bp-20h]
        out dx, ax
        and byte ptr es:[di+1], bh
L_21F9:
        test word ptr [bp-30h], 1
        je short L_221D
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_221D:
        mov al, 2
        mov ah, 0Fh
        mov dx, 3C4h
        out dx, ax
        mov dx, 3CEh
        mov al, 8
        mov ah, 0FFh
        out dx, ax
        mov al, 3
        mov ah, 0
        out dx, ax
        mov al, 5
        mov ah, 0
        out dx, ax
        mov al, 7
        mov ah, 0Fh
        out dx, ax
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
        mov ax, word ptr es:[di+18h]
        mov word ptr [bp-10h], ax
        mov ax, word ptr [bp+6]
        xchg ah, al
        mov dx, ax
        shr ax, 1
        shr ax, 1
        add dx, ax
        mov ax, word ptr [bp+8]
        add dx, ax
        mov ax, word ptr [bp-24h]
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_227C
        inc word ptr [bp-0Eh]
L_227C:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, dx
        mov bx, word ptr [bp-10h]
        sub bx, word ptr [bp-24h]
        mov dx, word ptr [si+50h]
        sub dx, word ptr [bp-0Eh]
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_22B4
        cmp ax, 3
        je short L_22F1
        cmp ax, 1
        je short L_232D
        db 0E9h
        dw L_2369 - $ - 2
L_22B4:
        mov cx, word ptr [bp-24h]
L_22B7:
        push cx
        cmp cx, 8
        jbe short L_22C0
        mov cx, 8
L_22C0:
        lodsb
        mov ah, al
L_22C3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_22D4
        test word ptr [bp-30h], 20h
        jne short L_22D7
        mov al, byte ptr [bp-2Eh]
L_22D4:
        mov byte ptr es:[di], al
L_22D7:
        inc di
        loop L_22C3
        pop cx
        cmp cx, 8
        jbe short L_22E5
        sub cx, 8
        jmp short L_22B7
L_22E5:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short L_22B4
        db 0E9h
        dw L_23A3 - $ - 2
L_22F1:
        mov cx, word ptr [bp-24h]
L_22F4:
        push cx
        cmp cx, 8
        jbe short L_22FD
        mov cx, 8
L_22FD:
        lodsb
        mov ah, al
L_2300:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2311
        test word ptr [bp-30h], 20h
        jne short L_2314
        mov al, byte ptr [bp-2Eh]
L_2311:
        xor byte ptr es:[di], al
L_2314:
        inc di
        loop L_2300
        pop cx
        cmp cx, 8
        jbe short L_2322
        sub cx, 8
        jmp short L_22F4
L_2322:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short L_22F1
        jmp short L_23A3
L_232D:
        mov cx, word ptr [bp-24h]
L_2330:
        push cx
        cmp cx, 8
        jbe short L_2339
        mov cx, 8
L_2339:
        lodsb
        mov ah, al
L_233C:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_234D
        test word ptr [bp-30h], 20h
        jne short L_2350
        mov al, byte ptr [bp-2Eh]
L_234D:
        and byte ptr es:[di], al
L_2350:
        inc di
        loop L_233C
        pop cx
        cmp cx, 8
        jbe short L_235E
        sub cx, 8
        jmp short L_2330
L_235E:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short L_232D
        jmp short L_23A3
L_2369:
        mov cx, word ptr [bp-24h]
L_236C:
        push cx
        cmp cx, 8
        jbe short L_2375
        mov cx, 8
L_2375:
        lodsb
        mov ah, al
L_2378:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2389
        test word ptr [bp-30h], 20h
        jne short L_238C
        mov al, byte ptr [bp-2Eh]
L_2389:
        or byte ptr es:[di], al
L_238C:
        inc di
        loop L_2378
        pop cx
        cmp cx, 8
        jbe short L_239A
        sub cx, 8
        jmp short L_236C
L_239A:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short L_2369
L_23A3:
        test word ptr [bp-30h], 5
        jne short L_23AC
        jmp short L_2404
L_23AC:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_23E0
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        xchg ah, al
        mov di, ax
        shr ax, 1
        shr ax, 1
        add di, ax
        mov ax, word ptr [bp+8]
        add di, ax
        mov cx, word ptr [bp-24h]
        mov al, byte ptr [bp-2Ch]
L_23DD:
        stosb
        loop L_23DD
L_23E0:
        test word ptr [bp-30h], 1
        je short L_2404
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_2404:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
        mov word ptr [bp-8], 0FFFFh
        cmp word ptr [bp-2Ch], 0
        je short L_242B
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
L_242B:
        mov word ptr [bp-10h], 5Ah
        mov ax, word ptr [bp+6]
        xor ah, ah
        and al, 3
        mov byte ptr [bp-6], 4
        sub byte ptr [bp-6], al
        mov ax, word ptr es:[di+20h]
        mov bx, word ptr [bp-36h]
        mul bx
        mov cx, ax
        mov ax, word ptr [bp+6]
        mov bx, word ptr [bp+8]
        shr ax, 1
        rcr bx, 1
        shr ax, 1
        rcr bx, 1
        shr bx, 1
        mov ah, 5Ah
        mul ah
        add bx, ax
        add cx, bx
        mov dx, cx
        mov word ptr [bp-34h], dx
        mov ax, word ptr [bp-24h]
        mov cl, al
        xor cl, 7
        inc cl
        and cl, 7
        mov ch, 0FFh
        shl ch, cl
        xor cl, cl
        mov word ptr [bp-0Ah], cx
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_248E
        inc word ptr [bp-0Eh]
L_248E:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr [bp+8]
        xor ah, ah
        and al, 7
        or word ptr [bp-0Ah], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, word ptr [bp-34h]
        mov ax, word ptr [si+50h]
        sub ax, word ptr [bp-0Eh]
        mov word ptr [bp-1Ch], ax
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        mov cx, word ptr [bp-0Ah]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_24D7
        cmp ax, 3
        jne short L_24CC
        db 0E9h
        dw L_2584 - $ - 2
L_24CC:
        cmp ax, 1
        jne short L_24D4
        db 0E9h
        dw L_25B5 - $ - 2
L_24D4:
        db 0E9h
        dw L_25FA - $ - 2
L_24D7:
        cmp cx, 0FF00h
        jne short L_2526
        mov cx, word ptr [bp-0Eh]
L_24E0:
        push di
        push cx
L_24E2:
        test word ptr [bp-30h], 20h
        je short L_24FC
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short L_2504
L_24FC:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
L_2504:
        inc si
        inc di
        loop L_24E2
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short L_251E
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
L_251E:
        dec word ptr [bp-0Ch]
        jne short L_24E0
        db 0E9h
        dw L_2633 - $ - 2
L_2526:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
L_252E:
        push di
        push bx
L_2530:
        test word ptr [bp-30h], 20h
        je short L_2552
        mov al, byte ptr [si]
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di], ax
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        jmp short L_2561
L_2552:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
L_2561:
        inc si
        inc di
        dec bx
        jne short L_2530
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short L_257C
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
L_257C:
        dec word ptr [bp-0Ch]
        jne short L_252E
        db 0E9h
        dw L_2633 - $ - 2
L_2584:
        mov bx, word ptr [bp-0Eh]
L_2587:
        push di
        push bx
L_2589:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short L_2589
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short L_25AE
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
L_25AE:
        dec word ptr [bp-0Ch]
        jne short L_2587
        jmp short L_2633
L_25B5:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
L_25BB:
        push di
        test bx, bx
        je short L_25D1
        push bx
L_25C1:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short L_25C1
        pop bx
L_25D1:
        lodsb
        xor al, byte ptr [bp-8]
        and al, ch
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        add si, word ptr [bp-1Ch]
        pop di
        add di, 2000h
        dec byte ptr [bp-6]
        jne short L_25F3
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
L_25F3:
        dec word ptr [bp-0Ch]
        jne short L_25BB
        jmp short L_2633
L_25FA:
        mov bx, word ptr [bp-0Eh]
L_25FD:
        push di
        push bx
L_25FF:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short L_25FF
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, 2000h
        dec byte ptr [bp-6]
        jne short L_2624
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
L_2624:
        dec word ptr [bp-0Ch]
        jne short L_25FD
        test word ptr [bp-30h], 5
        jne short L_2633
        db 0E9h
        dw L_26EB - $ - 2
L_2633:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_26C7
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        xor ah, ah
        and al, 3
        mov byte ptr [bp-6], 4
        sub byte ptr [bp-6], al
        mov ax, word ptr es:[di+20h]
        mov bx, word ptr [bp-36h]
        mul bx
        mov cx, ax
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        mov bx, word ptr [bp+8]
        shr ax, 1
        rcr bx, 1
        shr ax, 1
        rcr bx, 1
        shr bx, 1
        mov ah, 5Ah
        mul ah
        add bx, ax
        add cx, bx
        mov dx, cx
        mov di, dx
        cmp cx, 0FF00h
        jne short L_26A1
        mov cx, word ptr [bp-0Eh]
L_268D:
        mov al, 0FFh
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        or byte ptr es:[di], al
        inc di
        loop L_268D
        jmp short L_26C7
L_26A1:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
L_26AC:
        mov al, 0FFh
        xor ah, ah
        ror ax, cl
        not ax
        and word ptr es:[di], ax
        mov al, 0FFh
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short L_26AC
L_26C7:
        test word ptr [bp-30h], 1
        je short L_26EB
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_26EB:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
        mov ax, word ptr es:[di+18h]
        mov word ptr [bp-10h], ax
        mov ax, word ptr [bp-10h]
        mov bx, word ptr [bp+6]
        mul bx
        mov bx, word ptr [bp+8]
        add ax, bx
        adc dx, 0
        mov byte ptr [bp-14h], dl
        mov dx, ax
        mov ax, word ptr [bp-24h]
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_272E
        inc word ptr [bp-0Eh]
L_272E:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        mov bx, word ptr [bp-10h]
        sub bx, word ptr [bp-24h]
        mov dx, word ptr [si+50h]
        sub dx, word ptr [bp-0Eh]
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_2781
        cmp ax, 3
        jne short L_2776
        db 0E9h
        dw L_27F6 - $ - 2
L_2776:
        cmp ax, 1
        jne short L_277E
        db 0E9h
        dw L_286B - $ - 2
L_277E:
        db 0E9h
        dw L_28DF - $ - 2
L_2781:
        mov cx, word ptr [bp-24h]
L_2784:
        push cx
        cmp cx, 8
        jbe short L_278D
        mov cx, 8
L_278D:
        lodsb
        mov ah, al
L_2790:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_27A1
        test word ptr [bp-30h], 20h
        jne short L_27A4
        mov al, byte ptr [bp-2Eh]
L_27A1:
        mov byte ptr es:[di], al
L_27A4:
        inc di
        jne short L_27C1
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_27C1:
        loop L_2790
        pop cx
        cmp cx, 8
        jbe short L_27CE
        sub cx, 8
        jmp short L_2784
L_27CE:
        add si, dx
        add di, bx
        jae short L_27EE
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_27EE:
        dec word ptr [bp-0Ch]
        jne short L_2781
        db 0E9h
        dw L_2951 - $ - 2
L_27F6:
        mov cx, word ptr [bp-24h]
L_27F9:
        push cx
        cmp cx, 8
        jbe short L_2802
        mov cx, 8
L_2802:
        lodsb
        mov ah, al
L_2805:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2816
        test word ptr [bp-30h], 20h
        jne short L_2819
        mov al, byte ptr [bp-2Eh]
L_2816:
        xor byte ptr es:[di], al
L_2819:
        inc di
        jne short L_2836
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_2836:
        loop L_2805
        pop cx
        cmp cx, 8
        jbe short L_2843
        sub cx, 8
        jmp short L_27F9
L_2843:
        add si, dx
        add di, bx
        jae short L_2863
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_2863:
        dec word ptr [bp-0Ch]
        jne short L_27F6
        db 0E9h
        dw L_2951 - $ - 2
L_286B:
        mov cx, word ptr [bp-24h]
L_286E:
        push cx
        cmp cx, 8
        jbe short L_2877
        mov cx, 8
L_2877:
        lodsb
        mov ah, al
L_287A:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_288B
        test word ptr [bp-30h], 20h
        jne short L_288E
        mov al, byte ptr [bp-2Eh]
L_288B:
        and byte ptr es:[di], al
L_288E:
        inc di
        jne short L_28AB
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_28AB:
        loop L_287A
        pop cx
        cmp cx, 8
        jbe short L_28B8
        sub cx, 8
        jmp short L_286E
L_28B8:
        add si, dx
        add di, bx
        jae short L_28D8
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_28D8:
        dec word ptr [bp-0Ch]
        jne short L_286B
        jmp short L_2951
L_28DF:
        mov cx, word ptr [bp-24h]
L_28E2:
        push cx
        cmp cx, 8
        jbe short L_28EB
        mov cx, 8
L_28EB:
        lodsb
        mov ah, al
L_28EE:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_28FF
        test word ptr [bp-30h], 20h
        jne short L_2902
        mov al, byte ptr [bp-2Eh]
L_28FF:
        or byte ptr es:[di], al
L_2902:
        inc di
        jae short L_291F
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_291F:
        loop L_28EE
        pop cx
        cmp cx, 8
        jbe short L_292C
        sub cx, 8
        jmp short L_28E2
L_292C:
        add si, dx
        add di, bx
        jae short L_294C
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_294C:
        dec word ptr [bp-0Ch]
        jne short L_28DF
L_2951:
        test word ptr [bp-30h], 5
        jne short L_295B
        db 0E9h
        dw L_29EA - $ - 2
L_295B:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_29C6
        mov ax, word ptr [bp-10h]
        mov bx, word ptr [bp+6]
        add bx, word ptr [bp-32h]
        mul bx
        mov bx, word ptr [bp+8]
        add ax, bx
        adc dx, 0
        mov byte ptr [bp-14h], dl
        mov di, ax
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        mov cx, word ptr [bp-24h]
        mov al, byte ptr [bp-2Ch]
L_29A4:
        mov byte ptr es:[di], al
        inc di
        jae short L_29C4
        inc byte ptr [bp-14h]
        push dx
        push ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        pop dx
L_29C4:
        loop L_29A4
L_29C6:
        test word ptr [bp-30h], 1
        je short L_29EA
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_29EA:
        push ax
        mov al, 0
        mov ah, al
        shl ah, 1
        shl ah, 1
        shl ah, 1
        or al, ah
        or al, 40h
        mov dx, 3CDh
        out dx, al
        pop ax
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
L_2A10:
        push bx
        push dx
        mov bh, byte ptr [bp-14h]
        add bh, 5
        mov byte ptr [bp-14h], bh
        mov al, 9
        mov ah, bh
        mov dx, 3CEh
        out dx, ax
        pop dx
        pop bx
        mov di, word ptr [bp+8]
        retf
        mov ax, word ptr es:[di+18h]
        mov word ptr [bp-10h], ax
        mov ax, word ptr [bp+6]
        mov bx, ax
        mov cl, 5
        shr bx, cl
        mov byte ptr [bp-14h], bl
        shl bx, cl
        sub ax, bx
        xchg ah, al
        shl ax, 1
        mov dx, ax
        shr ax, 1
        shr ax, 1
        add dx, ax
        mov ax, word ptr [bp+8]
        add dx, ax
        mov ax, word ptr [bp-24h]
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_2A66
        inc word ptr [bp-0Eh]
L_2A66:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, dx
        mov al, 0Fh
        mov ah, 5
        mov dx, 3CEh
        out dx, ax
        mov al, byte ptr [bp-14h]
        mov ah, al
        shl al, 1
        shl al, 1
        add al, ah
        mov byte ptr [bp-14h], al
        mov al, 9
        mov ah, byte ptr [bp-14h]
        mov dx, 3CEh
        out dx, ax
        mov bx, word ptr [bp-10h]
        sub bx, word ptr [bp-24h]
        mov dx, word ptr [si+50h]
        sub dx, word ptr [bp-0Eh]
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_2AC0
        cmp ax, 3
        je short L_2B08
        cmp ax, 1
        jne short L_2ABD
        db 0E9h
        dw L_2B52 - $ - 2
L_2ABD:
        db 0E9h
        dw L_2B9B - $ - 2
L_2AC0:
        mov cx, word ptr [bp-24h]
L_2AC3:
        push cx
        cmp cx, 8
        jbe short L_2ACC
        mov cx, 8
L_2ACC:
        lodsb
        mov ah, al
L_2ACF:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2AE3
        test word ptr [bp-30h], 20h
        je short L_2AE0
        inc di
        jmp short L_2AE4
L_2AE0:
        mov al, byte ptr [bp-2Eh]
L_2AE3:
        stosb
L_2AE4:
        loop L_2ACF
        pop cx
        cmp cx, 8
        jbe short L_2AF1
        sub cx, 8
        jmp short L_2AC3
L_2AF1:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short L_2B00
        db 9Ah
        dw offset L_2A10
        dw seg CODE
L_2B00:
        dec word ptr [bp-0Ch]
        jne short L_2AC0
        db 0E9h
        dw L_2BE2 - $ - 2
L_2B08:
        mov cx, word ptr [bp-24h]
L_2B0B:
        push cx
        cmp cx, 8
        jbe short L_2B14
        mov cx, 8
L_2B14:
        lodsb
        mov ah, al
L_2B17:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2B2A
        test word ptr [bp-30h], 20h
        jne short L_2B27
        jmp short L_2B2D
L_2B27:
        mov al, byte ptr [bp-2Eh]
L_2B2A:
        xor byte ptr es:[di], al
L_2B2D:
        inc di
        loop L_2B17
        pop cx
        cmp cx, 8
        jbe short L_2B3B
        sub cx, 8
        jmp short L_2B0B
L_2B3B:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short L_2B4A
        db 9Ah
        dw offset L_2A10
        dw seg CODE
L_2B4A:
        dec word ptr [bp-0Ch]
        jne short L_2B08
        db 0E9h
        dw L_2BE2 - $ - 2
L_2B52:
        mov cx, word ptr [bp-24h]
L_2B55:
        push cx
        cmp cx, 8
        jbe short L_2B5E
        mov cx, 8
L_2B5E:
        lodsb
        mov ah, al
L_2B61:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2B74
        test word ptr [bp-30h], 20h
        jne short L_2B71
        jmp short L_2B77
L_2B71:
        mov al, byte ptr [bp-2Eh]
L_2B74:
        and byte ptr es:[di], al
L_2B77:
        inc di
        loop L_2B61
        pop cx
        cmp cx, 8
        jbe short L_2B85
        sub cx, 8
        jmp short L_2B55
L_2B85:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short L_2B94
        db 9Ah
        dw offset L_2A10
        dw seg CODE
L_2B94:
        dec word ptr [bp-0Ch]
        jne short L_2B52
        jmp short L_2BE2
L_2B9B:
        mov cx, word ptr [bp-24h]
L_2B9E:
        push cx
        cmp cx, 8
        jbe short L_2BA7
        mov cx, 8
L_2BA7:
        lodsb
        mov ah, al
L_2BAA:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2BBD
        test word ptr [bp-30h], 20h
        jne short L_2BBA
        jmp short L_2BC0
L_2BBA:
        mov al, byte ptr [bp-2Eh]
L_2BBD:
        or byte ptr es:[di], al
L_2BC0:
        inc di
        loop L_2BAA
        pop cx
        cmp cx, 8
        jbe short L_2BCE
        sub cx, 8
        jmp short L_2B9E
L_2BCE:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short L_2BDD
        db 9Ah
        dw offset L_2A10
        dw seg CODE
L_2BDD:
        dec word ptr [bp-0Ch]
        jne short L_2B9B
L_2BE2:
        test word ptr [bp-30h], 5
        jne short L_2BEB
        jmp short L_2C65
L_2BEB:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_2C41
        mov ax, word ptr [bp+6]
        add ax, word ptr [bp-32h]
        mov bx, ax
        mov cl, 5
        shr bx, cl
        push bx
        mov bh, bl
        shl bl, 1
        shl bl, 1
        add bl, bh
        mov byte ptr [bp-14h], bl
        pop bx
        shl bx, cl
        sub ax, bx
        xchg ah, al
        shl ax, 1
        mov di, ax
        shr ax, 1
        shr ax, 1
        add di, ax
        mov ax, word ptr [bp+8]
        add di, ax
        mov al, 9
        mov ah, byte ptr [bp-14h]
        mov dx, 3CEh
        out dx, ax
        mov cx, word ptr [bp-24h]
        mov al, byte ptr [bp-2Ch]
L_2C3E:
        stosb
        loop L_2C3E
L_2C41:
        test word ptr [bp-30h], 1
        je short L_2C65
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
L_2C65:
        mov word ptr [bp-2], 0
        mov al, 9
        mov ah, 0
        mov dx, 3CEh
        out dx, ax
        mov al, 0Fh
        mov ah, 0
        mov dx, 3CEh
        out dx, ax
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
L_2C87:
        inc byte ptr [bp-14h]
        push dx
        push ax
        push bx
        mov bh, byte ptr [bp-14h]
        mov bl, bh
        and bl, 1
        mov al, 0F9h
        mov ah, bl
        mov dx, 3C4h
        out dx, ax
        mov bl, bh
        and bl, 2
        shl bl, 1
        shl bl, 1
        shl bl, 1
        shl bl, 1
        mov dx, 3CCh
        in al, dx
        and al, 0DFh
        or bl, al
        mov al, bl
        mov dx, 3C2h
        out dx, al
        mov al, 0F6h
        mov dx, 3C4h
        out dx, al
        inc dx
        in al, dx
        mov bl, bh
        shr bl, 1
        shr bl, 1
        add bl, 7
        not bl
        and bl, 5
        and al, 0F0h
        or al, bl
        out dx, al
        pop bx
        pop ax
        pop dx
        retf
        mov ax, word ptr es:[di+18h]
        mov word ptr [bp-10h], ax
        mov ax, word ptr [bp-10h]
        mov bx, word ptr [bp+6]
        mul bx
        mov bx, word ptr [bp+8]
        add ax, bx
        adc dx, 0
        mov byte ptr [bp-14h], dl
        mov dx, ax
        mov ax, word ptr [bp-24h]
        mov bx, ax
        mov cl, 3
        shr ax, cl
        mov word ptr [bp-0Eh], ax
        shl ax, cl
        cmp ax, bx
        je short L_2D08
        inc word ptr [bp-0Eh]
L_2D08:
        mov ax, word ptr [si+52h]
        mov word ptr [bp-0Ch], ax
        mov ax, word ptr es:[di+1Eh]
        mov es, ax
        mov di, dx
        mov al, 6
        mov ah, 0EAh
        mov dx, 3C4h
        out dx, ax
        push ax
        push bx
        mov bh, byte ptr [bp-14h]
        mov bl, bh
        and bl, 1
        mov al, 0F9h
        mov ah, bl
        mov dx, 3C4h
        out dx, ax
        mov bl, bh
        and bl, 2
        shl bl, 1
        shl bl, 1
        shl bl, 1
        shl bl, 1
        mov dx, 3CCh
        in al, dx
        and al, 0DFh
        or bl, al
        mov al, bl
        mov dx, 3C2h
        out dx, al
        mov al, 0F6h
        mov dx, 3C4h
        out dx, al
        inc dx
        in al, dx
        mov bl, bh
        shr bl, 1
        shr bl, 1
        add bl, 7
        not bl
        and bl, 5
        and al, 0F0h
        or al, bl
        out dx, al
        pop bx
        pop ax
        mov bx, word ptr [bp-10h]
        sub bx, word ptr [bp-24h]
        mov dx, word ptr [si+50h]
        sub dx, word ptr [bp-0Eh]
        mov ax, word ptr [si+4Eh]
        mov ds, ax
        mov si, word ptr [bp-22h]
        cld
        mov ax, word ptr [bp-2Ah]
        cmp ax, 0
        je short L_2D95
        cmp ax, 3
        je short L_2DE0
        cmp ax, 1
        jne short L_2D92
        db 0E9h
        dw L_2E2B - $ - 2
L_2D92:
        db 0E9h
        dw L_2E75 - $ - 2
L_2D95:
        mov cx, word ptr [bp-24h]
L_2D98:
        push cx
        cmp cx, 8
        jbe short L_2DA1
        mov cx, 8
L_2DA1:
        lodsb
        mov ah, al
L_2DA4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2DB5
        test word ptr [bp-30h], 20h
        jne short L_2DB8
        mov al, byte ptr [bp-2Eh]
L_2DB5:
        mov byte ptr es:[di], al
L_2DB8:
        inc di
        jne short L_2DC0
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2DC0:
        loop L_2DA4
        pop cx
        cmp cx, 8
        jbe short L_2DCD
        sub cx, 8
        jmp short L_2D98
L_2DCD:
        add si, dx
        add di, bx
        jae short L_2DD8
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2DD8:
        dec word ptr [bp-0Ch]
        jne short L_2D95
        db 0E9h
        dw L_2EBD - $ - 2
L_2DE0:
        mov cx, word ptr [bp-24h]
L_2DE3:
        push cx
        cmp cx, 8
        jbe short L_2DEC
        mov cx, 8
L_2DEC:
        lodsb
        mov ah, al
L_2DEF:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2E00
        test word ptr [bp-30h], 20h
        jne short L_2E03
        mov al, byte ptr [bp-2Eh]
L_2E00:
        xor byte ptr es:[di], al
L_2E03:
        inc di
        jne short L_2E0B
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2E0B:
        loop L_2DEF
        pop cx
        cmp cx, 8
        jbe short L_2E18
        sub cx, 8
        jmp short L_2DE3
L_2E18:
        add si, dx
        add di, bx
        jae short L_2E23
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2E23:
        dec word ptr [bp-0Ch]
        jne short L_2DE0
        db 0E9h
        dw L_2EBD - $ - 2
L_2E2B:
        mov cx, word ptr [bp-24h]
L_2E2E:
        push cx
        cmp cx, 8
        jbe short L_2E37
        mov cx, 8
L_2E37:
        lodsb
        mov ah, al
L_2E3A:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2E4B
        test word ptr [bp-30h], 20h
        jne short L_2E4E
        mov al, byte ptr [bp-2Eh]
L_2E4B:
        and byte ptr es:[di], al
L_2E4E:
        inc di
        jne short L_2E56
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2E56:
        loop L_2E3A
        pop cx
        cmp cx, 8
        jbe short L_2E63
        sub cx, 8
        jmp short L_2E2E
L_2E63:
        add si, dx
        add di, bx
        jae short L_2E6E
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2E6E:
        dec word ptr [bp-0Ch]
        jne short L_2E2B
        jmp short L_2EBD
L_2E75:
        mov cx, word ptr [bp-24h]
L_2E78:
        push cx
        cmp cx, 8
        jbe short L_2E81
        mov cx, 8
L_2E81:
        lodsb
        mov ah, al
L_2E84:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short L_2E95
        test word ptr [bp-30h], 20h
        jne short L_2E98
        mov al, byte ptr [bp-2Eh]
L_2E95:
        or byte ptr es:[di], al
L_2E98:
        inc di
        jae short L_2EA0
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2EA0:
        loop L_2E84
        pop cx
        cmp cx, 8
        jbe short L_2EAD
        sub cx, 8
        jmp short L_2E78
L_2EAD:
        add si, dx
        add di, bx
        jae short L_2EB8
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2EB8:
        dec word ptr [bp-0Ch]
        jne short L_2E75
L_2EBD:
        test word ptr [bp-30h], 5
        jne short L_2EC7
        db 0E9h
        dw L_2F78 - $ - 2
L_2EC7:
        mov ax, word ptr [bp-28h]
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short L_2F52
        mov ax, word ptr [bp-10h]
        mov bx, word ptr [bp+6]
        add bx, word ptr [bp-32h]
        mul bx
        mov bx, word ptr [bp+8]
        add ax, bx
        adc dx, 0
        mov byte ptr [bp-14h], dl
        mov di, ax
        push ax
        push bx
        mov bh, byte ptr [bp-14h]
        mov bl, bh
        and bl, 1
        mov al, 0F9h
        mov ah, bl
        mov dx, 3C4h
        out dx, ax
        mov bl, bh
        and bl, 2
        shl bl, 1
        shl bl, 1
        shl bl, 1
        shl bl, 1
        mov dx, 3CCh
        in al, dx
        and al, 0DFh
        or bl, al
        mov al, bl
        mov dx, 3C2h
        out dx, al
        mov al, 0F6h
        mov dx, 3C4h
        out dx, al
        inc dx
        in al, dx
        mov bl, bh
        shr bl, 1
        shr bl, 1
        add bl, 7
        not bl
        and bl, 5
        and al, 0F0h
        or al, bl
        out dx, al
        pop bx
        pop ax
        mov cx, word ptr [bp-24h]
        mov al, byte ptr [bp-2Ch]
L_2F45:
        mov byte ptr es:[di], al
        inc di
        jae short L_2F50
        db 9Ah
        dw offset L_2C87
        dw seg CODE
L_2F50:
        loop L_2F45
L_2F52:
        test word ptr [bp-30h], 1
        je short L_2F78
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
        jmp short L_2FC9
L_2F78:
        push ax
        push bx
        mov bh, 0
        mov bl, bh
        and bl, 1
        mov al, 0F9h
        mov ah, bl
        mov dx, 3C4h
        out dx, ax
        mov bl, bh
        and bl, 2
        shl bl, 1
        shl bl, 1
        shl bl, 1
        shl bl, 1
        mov dx, 3CCh
        in al, dx
        and al, 0DFh
        or bl, al
        mov al, bl
        mov dx, 3C2h
        out dx, al
        mov al, 0F6h
        mov dx, 3C4h
        out dx, al
        inc dx
        in al, dx
        mov bl, bh
        shr bl, 1
        shr bl, 1
        add bl, 7
        not bl
        and bl, 5
        and al, 0F0h
        or al, bl
        out dx, al
        pop bx
        pop ax
        mov al, 6
        mov ah, 0AEh
        mov dx, 3C4h
        out dx, ax
L_2FC9:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 6
SETFONTSCALE:
        push bp
        mov bp, sp
        sub sp, 2
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        mov ax, word ptr [bp+8]
        mov word ptr [U+410h], ax
        mov bx, word ptr [bp+6]
        mov word ptr [U+412h], bx
        mov word ptr [U+414h], 1
        cmp ax, 1
        jne short L_300D
        cmp bx, 1
        jne short L_300D
        mov word ptr [U+414h], 0
L_300D:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 4
DRAWSTRING:
        push bp
        mov bp, sp
        sub sp, 92h
        push ds
        push es
        push si
        push di
        mov ax, seg U
        mov ds, ax
        push ds
        cld
        mov ax, word ptr [bp+0Ch]
        mov ds, ax
        mov ax, ss
        mov es, ax
        mov si, word ptr [bp+0Ah]
        mov cl, byte ptr [si]
        xor ch, ch
        inc si
        mov di, bp
        sub di, 92h
        mov word ptr [bp+0Ch], es
        mov word ptr [bp+0Ah], di
        rep movsb
        mov byte ptr es:[di], 0
        pop ds
        db 9Ah
        dw offset GETACTIVEFONT
        dw seg CODE
        cmp ax, 0
        jae short L_3065
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_3211 - $ - 2
L_3065:
        push ax
        db 9Ah
        dw offset L_019D
        dw seg CODE
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr es:[di+6]
        mov word ptr [bp-10h], ax
        mov ax, word ptr es:[di+0Ch]
        mov word ptr [bp-12h], ax
        mov ax, word ptr es:[di+14h]
        mov word ptr [bp-8], ax
        mov ax, word ptr es:[di+16h]
        mov word ptr [bp-0Ah], ax
        test word ptr es:[di+0Eh], 10h
        jne short L_309A
        mov word ptr [bp-8], 0
L_309A:
        cmp word ptr [U+414h], 1
        jne short L_30B3
        mov ax, word ptr [U+410h]
        mul word ptr [bp+8]
        mov word ptr [bp+8], ax
        mov ax, word ptr [U+412h]
        mul word ptr [bp+6]
        mov word ptr [bp+6], ax
L_30B3:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        db 9Ah
        dw offset L_0EA4
        dw seg CODE
        mov word ptr [bp-4], dx
        mov word ptr [bp-6], bx
        cmp ax, 0
        je short L_30D3
        mov word ptr [bp-2], ax
        db 0E9h
        dw L_3211 - $ - 2
L_30D3:
        mov ax, word ptr [bp-4]
        mov ds, ax
        mov si, word ptr [bp-6]
        push si
        mov si, word ptr [si+44h]
        mov ax, seg U
        mov es, ax
        mov di, offset U+10h
        mov cx, 200h
        rep movsb
        pop si
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        cld
        mov al, 0
        mov cx, 80h
        repne scasb
        sub di, word ptr [bp+0Ah]
        dec di
        cmp di, 0
        ja short L_310E
        mov word ptr [bp-2], 0
        db 0E9h
        dw L_3211 - $ - 2
L_310E:
        mov word ptr [bp-0Ch], di
        mov word ptr [bp-0Eh], 0
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov cx, word ptr [bp-0Ch]
L_3121:
        mov al, byte ptr es:[di]
        xor ah, ah
        cmp ax, word ptr [si+24h]
        jb short L_315B
        cmp ax, word ptr [si+26h]
        ja short L_315B
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short L_3158
        mov bl, byte ptr es:[di]
        xor bh, bh
        sub bx, word ptr [si+24h]
        shl bx, 1
        add bx, offset U+10h
        push es
        mov ax, seg U
        mov es, ax
        mov ax, word ptr es:[bx]
        pop es
        cmp cx, 1
        je short L_3158
        add ax, word ptr [bp-0Ah]
L_3158:
        add word ptr [bp-0Eh], ax
L_315B:
        inc di
        loop L_3121
        mov bx, word ptr [bp-10h]
        cmp bx, 108h
        je short L_31AC
        cmp bh, 2
        jne short L_3176
        mov ax, word ptr [bp-0Eh]
        shr ax, 1
        sub word ptr [bp+8], ax
        jmp short L_3183
L_3176:
        cmp bh, 4
        jne short L_3183
        mov ax, word ptr [bp-0Eh]
        sub word ptr [bp+8], ax
        jmp short L_3183
L_3183:
        cmp bl, 1
        jne short L_3190
        mov ax, word ptr [si+52h]
        sub word ptr [bp+6], ax
        jmp short L_31AC
L_3190:
        cmp bl, 2
        jne short L_319D
        mov ax, word ptr [si+2Ah]
        sub word ptr [bp+6], ax
        jmp short L_31AC
L_319D:
        cmp bl, 4
        jne short L_31AC
        mov ax, word ptr [si+52h]
        shr ax, 1
        sub word ptr [bp+6], ax
        jmp short L_31AC
L_31AC:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
L_31B4:
        mov al, byte ptr es:[di]
        xor ah, ah
        cmp ax, word ptr [si+24h]
        jb short L_3206
        cmp ax, word ptr [si+26h]
        ja short L_3206
        push ax
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        db 9Ah
        dw offset DRAWGLYPH
        dw seg CODE
        test word ptr [bp-12h], 8
        je short L_31E0
        mov ax, word ptr [si+52h]
        add word ptr [bp+6], ax
        jmp short L_3206
L_31E0:
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short L_3203
        mov bl, byte ptr es:[di]
        xor bh, bh
        sub bx, word ptr [si+24h]
        shl bx, 1
        add bx, offset U+10h
        push es
        mov ax, seg U
        mov es, ax
        mov ax, word ptr es:[bx]
        pop es
        add ax, word ptr [bp-0Ah]
L_3203:
        add word ptr [bp+8], ax
L_3206:
        inc di
        dec word ptr [bp-0Ch]
        jne short L_31B4
        mov word ptr [bp-2], 0
L_3211:
        mov ax, word ptr [bp-2]
        pop di
        pop si
        pop es
        pop ds
        mov sp, bp
        pop bp
        retf 8

CODE ends
end
