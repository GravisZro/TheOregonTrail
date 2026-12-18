; UFONT.ASM -- readable Turbo Assembler reconstruction of UFONT (0x150C0..0x182DD).
; Uses macros for the uniform far-call wrapper, far calls, and long jumps.
; All instruction encodings and offsets match the original module.

UFONT_PROLOGUE  MACRO   stack
        push    bp
        mov     bp, sp
        sub     sp, stack
        push    ds
        push    es
        push    si
        push    di
        mov     ax, seg U
        mov     ds, ax
ENDM

UFONT_EPILOGUE  MACRO   cleanup
        pop     di
        pop     si
        pop     es
        pop     ds
        mov     sp, bp
        pop     bp
        IF      cleanup EQ 0
        retf
        ELSE
        retf    cleanup
        ENDIF
ENDM

UFONT_FARCALL   MACRO   target
        db      9Ah
        dw      offset target
        dw      seg CODE
ENDM

UFONT_LONGJMP   MACRO   target
        db      0E9h
        dw      target - $ - 2
ENDM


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
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short INITIALIZE_invalidMode
        cmp ax, 15h
        jbe short INITIALIZE_ok
INITIALIZE_invalidMode:
        mov word ptr [bp-2], 0FFFAh
        jmp short INITIALIZE_done
INITIALIZE_ok:
        mov word ptr [U], ax
        mov word ptr [bp-2], 0
INITIALIZE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
GETCURRENTMODE:
        UFONT_PROLOGUE 2
        mov ax, word ptr [U]
        mov word ptr [bp-2], ax
        cmp ax, 0
        jl short GETCURRENTMODE_invalidMode
        cmp ax, 15h
        jle short GETCURRENTMODE_done
GETCURRENTMODE_invalidMode:
        mov word ptr [bp-2], 0FFFAh
GETCURRENTMODE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 0
SETDISPLAYMODE:
        UFONT_PROLOGUE 2
        mov word ptr [bp-2], 0
        mov ax, word ptr [U]
        push ax
        UFONT_FARCALL ResolveDriverRecord
        cmp ax, 0
        jae short SETDISPLAYMODE_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_aboveEq_ax_0:
        mov di, ax
        mov ax, dx
        mov es, ax
        mov bx, word ptr [bp+6]
        cmp bx, 1
        jne short SETDISPLAYMODE_ne_bx_1
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short SETDISPLAYMODE_eq_es_di_9
        push bx
        push bp
        mov ah, 0Fh
        int 10h
        pop bp
        pop bx
        cmp al, byte ptr es:[di+16h]
        je short SETDISPLAYMODE_done
        mov al, byte ptr es:[di+16h]
        push bp
        mov ah, 0
        int 10h
        pop bp
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_eq_es_di_9:
        mov ax, 2
        UFONT_FARCALL SetMdaCrtcMode
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_ne_bx_1:
        cmp bx, 0
        jne short SETDISPLAYMODE_invalidArgument
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short SETDISPLAYMODE_eq_es_di_9_2
        mov al, 3
        push bp
        mov ah, 0
        int 10h
        pop bp
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_eq_es_di_9_2:
        mov ax, 20h
        UFONT_FARCALL SetMdaCrtcMode
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_invalidArgument:
        mov word ptr [bp-2], 0FFF9h
SETDISPLAYMODE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
ResolveDriverRecord:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short ResolveDriverRecord_invalidMode
        cmp ax, 15h
        jbe short ResolveDriverRecord_belowEq_ax_15h
ResolveDriverRecord_invalidMode:
        mov word ptr [bp-2], 0FFFAh
        jmp short ResolveDriverRecord_done_2
ResolveDriverRecord_belowEq_ax_15h:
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
        je short ResolveDriverRecord_done
        mov word ptr [bp-2], 0FC19h
        jmp short ResolveDriverRecord_done_2
ResolveDriverRecord_done:
        mov word ptr [bp-2], ax
ResolveDriverRecord_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
GETVERSIONSTRING:
        UFONT_PROLOGUE 2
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
        UFONT_EPILOGUE 4
ResolveFontSlot:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        cmp ax, 0
        jb short ResolveFontSlot_badFontObject
        cmp ax, 32h
        jbe short ResolveFontSlot_belowEq_ax_32h
ResolveFontSlot_badFontObject:
        mov word ptr [bp-2], 0F82Fh
        jmp short ResolveFontSlot_done
ResolveFontSlot_belowEq_ax_32h:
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
ResolveFontSlot_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETPAGE:
        UFONT_PROLOGUE 2
        mov ax, word ptr [U]
        push ax
        UFONT_FARCALL ResolveDriverRecord
        cmp ax, 0
        jae short SETPAGE_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETPAGE_done
SETPAGE_aboveEq_ax_0:
        mov di, ax
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        xor ah, ah
        cmp al, byte ptr es:[di+1Dh]
        jbe short SETPAGE_ok
        mov word ptr [bp-2], 0FFF8h
        jmp short SETPAGE_done
SETPAGE_ok:
        mov word ptr [U+4h], ax
        mov word ptr [bp-2], 0
SETPAGE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
INITLIBRARY:
        UFONT_PROLOGUE 2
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
INITLIBRARY_loop:
        add si, 18h
        mov word ptr [si], 0FFFFh
        loop INITLIBRARY_loop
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
        UFONT_EPILOGUE 0
SetMdaCrtcMode:
        push ax
        cmp al, 2
        je short SetMdaCrtcMode_eq_al_2
        mov si, offset U+0C62h
        mov bx, 720h
        push bx
        mov bx, 7D0h
        push bx
        jmp short SetMdaCrtcMode_jump
SetMdaCrtcMode_eq_al_2:
        mov si, offset U+0C56h
        mov bx, 0
        push bx
        mov bx, 4000h
        push bx
SetMdaCrtcMode_jump:
        mov ah, al
        mov al, ah
        mov dx, 3B8h
        out dx, al
        mov cx, 0Ch
        xor ah, ah
        cld
SetMdaCrtcMode_loop:
        mov al, ah
        mov dx, 3B4h
        out dx, al
        lodsb
        mov bl, al
        mov al, bl
        mov dx, 3B5h
        out dx, al
        inc ah
        loop SetMdaCrtcMode_loop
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
SetVideoControl:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        cmp ax, 3
        je short SetVideoControl_ok
        cmp ax, 1
        je short SetVideoControl_ok
        mov ax, 1
SetVideoControl_ok:
        mov dx, 3BFh
        out dx, al
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SELECTFONT:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL ResolveFontSlot
        cmp ax, 0
        je short SELECTFONT_eq_ax_0
        mov word ptr [bp-2], ax
        jmp short SELECTFONT_done
SELECTFONT_eq_ax_0:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short SELECTFONT_ok
        mov word ptr [bp-2], 0F82Fh
        jmp short SELECTFONT_done
SELECTFONT_ok:
        mov word ptr [U+41Ah], ax
        mov word ptr [bp-2], 0
SELECTFONT_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
GETACTIVEFONT:
        UFONT_PROLOGUE 2
        mov ax, word ptr [U+41Ah]
        mov word ptr [bp-2], ax
        cmp ax, 0
        jl short GETACTIVEFONT_badFontObject
        cmp ax, 32h
        jle short GETACTIVEFONT_done
GETACTIVEFONT_badFontObject:
        mov word ptr [bp-2], 0F82Fh
GETACTIVEFONT_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 0
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+0Ah]
        push ax
        UFONT_FARCALL ResolveFontSlot
        cmp ax, 0
        je short GETACTIVEFONT_eq_ax_0
        mov word ptr [bp-2], ax
        jmp short GETACTIVEFONT_done_2
GETACTIVEFONT_eq_ax_0:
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
GETACTIVEFONT_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
FindFreeFontSlot:
        UFONT_PROLOGUE 2
        xor ax, ax
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov bx, 1
        mov cx, 32h
FindFreeFontSlot_loop:
        add si, 18h
        cmp word ptr [si], -1
        je short FindFreeFontSlot_done
        inc bx
        loop FindFreeFontSlot_loop
        mov word ptr [bp-2], 0F82Eh
        jmp short FindFreeFontSlot_done_2
FindFreeFontSlot_done:
        mov word ptr [bp-2], bx
FindFreeFontSlot_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 0
RegisterFont:
        UFONT_PROLOGUE 4
        UFONT_FARCALL FindFreeFontSlot
        cmp ax, 0
        jg short RegisterFont_gt_ax_0
        mov word ptr [bp-2], 0F82Eh
        jmp short RegisterFont_done
RegisterFont_gt_ax_0:
        mov word ptr [bp-4], ax
        push ax
        UFONT_FARCALL ResolveFontSlot
        push bx
        mov di, bx
        mov ax, dx
        mov es, ax
        xor ax, ax
        push ax
        UFONT_FARCALL ResolveFontSlot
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
        UFONT_FARCALL LockBlock
        cmp ax, 0
        je short RegisterFont_eq_ax_0
        mov word ptr [bp-2], ax
        jmp short RegisterFont_done
RegisterFont_eq_ax_0:
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov ax, word ptr [si+32h]
        mov word ptr es:[di+14h], ax
        mov word ptr es:[di+12h], 0
        mov word ptr es:[di+16h], 0
        mov ax, word ptr [bp-4]
        mov word ptr [bp-2], ax
RegisterFont_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
        UFONT_PROLOGUE 4
        UFONT_FARCALL FindFreeFontSlot
        cmp ax, 0
        jg short RegisterFont_gt_ax_0_2
        mov word ptr [bp-2], 0F82Eh
        jmp short RegisterFont_done_2
RegisterFont_gt_ax_0_2:
        mov word ptr [bp-4], ax
        push ax
        UFONT_FARCALL ResolveFontSlot
        push bx
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL ResolveFontSlot
        cmp ax, 0
        je short RegisterFont_eq_ax_0_2
        mov word ptr [bp-2], ax
        jmp short RegisterFont_done_2
RegisterFont_eq_ax_0_2:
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
RegisterFont_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
UnregisterFont:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL ResolveFontSlot
        cmp ax, 0
        je short UnregisterFont_ok
        mov word ptr [bp-2], ax
        jmp short UnregisterFont_done
UnregisterFont_ok:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov word ptr es:[di], 0FFFFh
        mov word ptr [bp-2], 0
UnregisterFont_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
        UFONT_PROLOGUE 2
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
        je short UnregisterFont_ok_2
        mov word ptr [bp-2], 0FFEBh
        jmp short UnregisterFont_done_2
UnregisterFont_ok_2:
        mov word ptr [bp-2], 0
UnregisterFont_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 0
CalcFontFileSize:
        UFONT_PROLOGUE 8Ah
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
        jae short CalcFontFileSize_aboveEq
        mov word ptr [bp-2], 0FFFFh
        mov dx, 0FFFFh
        UFONT_LONGJMP CalcFontFileSize_done
CalcFontFileSize_aboveEq:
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
        je short CalcFontFileSize_eq_ax_54h
        mov word ptr [bp-2], 0F830h
        mov dx, 0FFFFh
        jmp short CalcFontFileSize_jump
CalcFontFileSize_eq_ax_54h:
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
CalcFontFileSize_loop:
        mov ax, word ptr [si+2]
        sub ax, word ptr [si]
        mov bx, ax
        shr ax, 1
        shr ax, 1
        shr ax, 1
        and bx, 7
        je short CalcFontFileSize_eq_bx
        inc ax
CalcFontFileSize_eq_bx:
        add dx, ax
        inc si
        inc si
        loop CalcFontFileSize_loop
        mov ax, word ptr [bp-0Ah]
        mul dx
        add ax, 456h
        adc dx, 0
        mov word ptr [bp-2], ax
CalcFontFileSize_jump:
        push dx
        push bx
        mov bx, word ptr [bp-4]
        mov ah, 3Eh
        int 21h
        pop bx
        pop dx
CalcFontFileSize_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
GetAvailableMemory:
        UFONT_PROLOGUE 2
        mov bx, word ptr [bp+6]
        cmp bx, 0
        je short GetAvailableMemory_eq_bx_0
        cmp bx, 1
        je short GetAvailableMemory_eq_bx_1
        mov word ptr [bp-2], 0FFE8h
        mov dx, 0FFFFh
        jmp short GetAvailableMemory_done_2
GetAvailableMemory_eq_bx_0:
        mov ah, 42h
        int 67h
        or ah, ah
        je short GetAvailableMemory_eq_ah
        mov word ptr [bp-2], 0FFEAh
        mov dx, 0FFFFh
        jmp short GetAvailableMemory_done_2
GetAvailableMemory_eq_ah:
        mov ax, 4000h
        mul bx
        jmp short GetAvailableMemory_done
GetAvailableMemory_eq_bx_1:
        mov bx, 0FFFFh
        mov ah, 48h
        int 21h
        mov ax, 10h
        mul bx
GetAvailableMemory_done:
        mov word ptr [bp-2], ax
GetAvailableMemory_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
AllocateBlock:
        UFONT_PROLOGUE 4
        mov dx, word ptr [bp+8]
        mov ax, word ptr [bp+6]
        mov bx, word ptr [bp+0Eh]
        cmp bx, 0
        je short AllocateBlock_eq_bx_0
        cmp bx, 1
        je short AllocateBlock_eq_bx_1
        mov word ptr [bp-2], 0FFE8h
        UFONT_LONGJMP AllocateBlock_done
AllocateBlock_eq_bx_0:
        mov bx, 4000h
        div bx
        or dx, dx
        je short AllocateBlock_eq_dx
        inc ax
AllocateBlock_eq_dx:
        mov word ptr [bp-4], ax
        mov ah, 42h
        int 67h
        or ah, ah
        je short AllocateBlock_eq_ah
        mov word ptr [bp-2], 0FFEAh
        jmp short AllocateBlock_done
AllocateBlock_eq_ah:
        cmp word ptr [bp-4], bx
        jbe short AllocateBlock_belowEq_bp_minus_4_bx
        mov word ptr [bp-2], 0FFE9h
        jmp short AllocateBlock_done
AllocateBlock_belowEq_bp_minus_4_bx:
        mov bx, word ptr [bp-4]
        mov ah, 43h
        int 67h
        or ah, ah
        je short AllocateBlock_eq_ah_2
        mov word ptr [bp-2], 0FFEAh
        jmp short AllocateBlock_done
AllocateBlock_eq_ah_2:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov word ptr es:[di], dx
        mov word ptr es:[di+2], 0
        jmp short AllocateBlock_ok
AllocateBlock_eq_bx_1:
        cmp dx, 10h
        jb short AllocateBlock_below_dx_10h
        mov word ptr [bp-2], 0FFE6h
        jmp short AllocateBlock_done
AllocateBlock_below_dx_10h:
        mov bx, 10h
        div bx
        inc ax
        mov bx, ax
        mov ah, 48h
        int 21h
        jae short AllocateBlock_aboveEq
        mov word ptr [bp-2], 0FFE6h
        jmp short AllocateBlock_done
AllocateBlock_aboveEq:
        mov dx, ax
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov word ptr es:[di], 0
        mov word ptr es:[di+2], dx
AllocateBlock_ok:
        mov word ptr [bp-2], 0
AllocateBlock_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 10
FreeBlock:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+8]
        cmp ax, 0
        je short FreeBlock_eq_ax_0
        jmp short FreeBlock_jump
FreeBlock_eq_ax_0:
        mov dx, word ptr [bp+6]
        mov ah, 45h
        int 67h
        or ah, ah
        je short FreeBlock_ok
        mov word ptr [bp-2], 0FFEAh
        jmp short FreeBlock_done
FreeBlock_jump:
        mov ax, word ptr [bp+8]
        mov es, ax
        mov ah, 49h
        int 21h
        jae short FreeBlock_ok
        mov word ptr [bp-2], 0FFE7h
        jmp short FreeBlock_done
FreeBlock_ok:
        mov word ptr [bp-2], 0
FreeBlock_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
LockBlock:
        UFONT_PROLOGUE 8
        mov ax, word ptr [bp+8]
        cmp ax, 0
        je short LockBlock_eq_ax_0
        jmp short LockBlock_ok
LockBlock_eq_ax_0:
        mov dx, word ptr [bp+6]
        mov word ptr [bp-4], dx
        mov ah, 4Ch
        int 67h
        or ah, ah
        je short LockBlock_eq_ah
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_eq_ah:
        mov word ptr [bp-6], bx
        xor ax, ax
        mov word ptr [bp-8], ax
        mov cx, word ptr [bp-6]
        mov ax, 0FFFFh
        cmp cx, 4
        jbe short LockBlock_belowEq_cx_4
        mov cx, 4
LockBlock_belowEq_cx_4:
        mov dx, word ptr [bp-4]
        mov bx, word ptr [bp-8]
        inc word ptr [bp-8]
        inc ax
        push ax
        mov ah, 44h
        int 67h
        or ah, ah
        pop ax
        loope LockBlock_belowEq_cx_4
        je short LockBlock_eq
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_eq:
        mov ah, 41h
        int 67h
        or ah, ah
        je short LockBlock_eq_ah_2
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_eq_ah_2:
        mov dx, bx
        xor bx, bx
        jmp short LockBlock_ok_2
LockBlock_ok:
        mov dx, word ptr [bp+8]
        mov bx, word ptr [bp+6]
LockBlock_ok_2:
        mov word ptr [bp-2], 0
LockBlock_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
LoadFontData:
        UFONT_PROLOGUE 96h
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
        jae short LoadFontData_aboveEq
        mov word ptr [bp-2], 0FFFFh
        UFONT_LONGJMP LoadFontData_done_2
LoadFontData_aboveEq:
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL LockBlock
        cmp ax, 0
        je short LoadFontData_eq_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP LoadFontData_done
LoadFontData_eq_ax_0:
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
LoadFontData_loop:
        lodsw
        sub ax, word ptr [si-4]
        stosw
        loop LoadFontData_loop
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
LoadFontData_target:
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
        jae short LoadFontData_aboveEq_2
        mov word ptr [bp-2], 0FFFDh
        UFONT_LONGJMP LoadFontData_done
LoadFontData_aboveEq_2:
        mov cx, word ptr [bp-12h]
        mov bx, word ptr [bp-16h]
LoadFontData_loop_2:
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
        je short LoadFontData_eq_2
        mov dx, ax
        mov cl, 3
        shr ax, cl
        and dx, 7
        je short LoadFontData_eq_dx
        inc ax
LoadFontData_eq_dx:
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
        je short LoadFontData_eq_2
        dec dx
        je short LoadFontData_eq
LoadFontData_ne:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        mov byte ptr es:[bx], ah
        inc bx
        dec dx
        jne short LoadFontData_ne
LoadFontData_eq:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        and ah, ch
        mov byte ptr es:[bx], ah
        inc bx
LoadFontData_eq_2:
        inc di
        inc di
        pop cx
        loop LoadFontData_loop_2
        dec word ptr [bp-0Ch]
        je short LoadFontData_eq_3
        mov word ptr [bp-16h], bx
        mov di, word ptr [bp-14h]
        UFONT_LONGJMP LoadFontData_target
LoadFontData_eq_3:
        mov ax, word ptr [bp+8]
        mov es, ax
        mov si, word ptr [bp+6]
        xor dx, dx
        mov word ptr es:[si+50h], 0
        mov di, word ptr es:[si+48h]
        mov cx, word ptr [bp-12h]
        mov bx, word ptr es:[di]
LoadFontData_loop_3:
        mov ax, word ptr es:[di+2]
        sub ax, bx
        mov bx, ax
        shr ax, 1
        shr ax, 1
        shr ax, 1
        and bx, 7
        je short LoadFontData_eq_bx
        inc ax
LoadFontData_eq_bx:
        add dx, ax
        mov bx, word ptr es:[di+2]
        mov word ptr es:[di+2], dx
        inc di
        inc di
        loop LoadFontData_loop_3
        mov word ptr es:[si+50h], dx
        mov word ptr [bp-2], 0
LoadFontData_done:
        mov bx, word ptr [bp-4]
        mov ah, 3Eh
        int 21h
LoadFontData_done_2:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 8
LOADFONT:
        UFONT_PROLOGUE 10h
        UFONT_FARCALL FindFreeFontSlot
        cmp ax, 0
        jg short LOADFONT_gt_ax_0
        mov word ptr [bp-2], 0F82Eh
        UFONT_LONGJMP LOADFONT_done
LOADFONT_gt_ax_0:
        mov ax, word ptr [bp+0Ah]
        push ax
        UFONT_FARCALL GetAvailableMemory
        mov word ptr [bp-6], dx
        mov word ptr [bp-8], ax
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL CalcFontFileSize
        mov si, ax
        mov di, dx
        cmp dx, -1
        jne short LOADFONT_ne_dx_minus_1
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_ne_dx_minus_1:
        cmp dx, word ptr [bp-6]
        jb short LOADFONT_below_dx_bp_minus_6
        ja short LOADFONT_outOfMemory
        cmp bx, word ptr [bp-8]
        jbe short LOADFONT_below_dx_bp_minus_6
LOADFONT_outOfMemory:
        mov word ptr [bp-2], 0FFE6h
        cmp word ptr [bp+0Ah], 0
        jne short LOADFONT_ne_bp_plus_0Ah_0
        mov word ptr [bp-2], 0FFE9h
LOADFONT_ne_bp_plus_0Ah_0:
        jmp short LOADFONT_done
LOADFONT_below_dx_bp_minus_6:
        mov ax, word ptr [bp+0Ah]
        push ax
        lea ax, [bp-10h]
        push ss
        push ax
        push di
        push si
        UFONT_FARCALL AllocateBlock
        cmp ax, 0
        je short LOADFONT_eq_ax_0
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_eq_ax_0:
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        UFONT_FARCALL LoadFontData
        cmp ax, 0
        je short LOADFONT_eq_ax_0_2
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_eq_ax_0_2:
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        UFONT_FARCALL RegisterFont
        mov word ptr [bp-2], ax
        cmp ax, 0
        jge short LOADFONT_done
        mov ax, word ptr [bp-0Eh]
        push ax
        mov ax, word ptr [bp-10h]
        push ax
        UFONT_FARCALL FreeBlock
LOADFONT_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
CREATEBUILTINFONT:
        UFONT_PROLOGUE 0Ch
        UFONT_FARCALL FindFreeFontSlot
        cmp ax, 0
        jg short CREATEBUILTINFONT_gt_ax_0
        mov word ptr [bp-2], 0F82Eh
        UFONT_LONGJMP CREATEBUILTINFONT_done
CREATEBUILTINFONT_gt_ax_0:
        mov ax, word ptr [bp+8]
        push ax
        lea ax, [bp-0Ch]
        push ss
        push ax
        xor ax, ax
        push ax
        mov ax, 456h
        push ax
        UFONT_FARCALL AllocateBlock
        cmp ax, 0
        je short CREATEBUILTINFONT_eq_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP CREATEBUILTINFONT_done
CREATEBUILTINFONT_eq_ax_0:
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        UFONT_FARCALL LockBlock
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov word ptr [si+46h], 0
        mov word ptr [si+44h], 54h
        mov word ptr [si+4Ah], 0
        mov word ptr [si+48h], 254h
        mov ax, word ptr [bp+6]
        cmp ax, 3
        jne short CREATEBUILTINFONT_ne_ax_3
CREATEBUILTINFONT_target:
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
        UFONT_LONGJMP CREATEBUILTINFONT_jump
CREATEBUILTINFONT_ne_ax_3:
        cmp ax, 2
        jne short CREATEBUILTINFONT_ne_ax_2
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
        jmp short CREATEBUILTINFONT_jump
CREATEBUILTINFONT_ne_ax_2:
        cmp ax, 6
        jne short CREATEBUILTINFONT_ne_ax_6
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
        jmp short CREATEBUILTINFONT_jump
CREATEBUILTINFONT_ne_ax_6:
        UFONT_LONGJMP CREATEBUILTINFONT_target
CREATEBUILTINFONT_jump:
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
CREATEBUILTINFONT_loop:
        mov word ptr es:[di], ax
        add ax, word ptr [bp-8]
        inc di
        inc di
        loop CREATEBUILTINFONT_loop
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        UFONT_FARCALL RegisterFont
        mov word ptr [bp-2], ax
        cmp ax, 0
        jge short CREATEBUILTINFONT_done
        mov ax, word ptr [bp-0Ah]
        push ax
        mov ax, word ptr [bp-0Ch]
        push ax
        UFONT_FARCALL FreeBlock
CREATEBUILTINFONT_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
UNLOADFONT:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL ResolveFontSlot
        cmp ax, 0
        je short UNLOADFONT_eq_ax_0
        mov word ptr [bp-2], ax
        jmp short UNLOADFONT_done
UNLOADFONT_eq_ax_0:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short UNLOADFONT_eq_es_di_ax
        mov word ptr [bp-2], 0F82Fh
        jmp short UNLOADFONT_done
UNLOADFONT_eq_es_di_ax:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        UFONT_FARCALL FreeBlock
        cmp ax, 0
        je short UNLOADFONT_eq_ax_0_2
        mov word ptr [bp-2], ax
        jmp short UNLOADFONT_done
UNLOADFONT_eq_ax_0_2:
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL UnregisterFont
        mov word ptr [bp-2], ax
UNLOADFONT_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTCOLORS:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTCOLORS_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTCOLORS_done
SETFONTCOLORS_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+8]
        mov word ptr es:[di+8], ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Ah], ax
        mov word ptr [bp-2], 0
SETFONTCOLORS_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
SETFONTSTYLE:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTSTYLE_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTSTYLE_done
SETFONTSTYLE_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+8]
        mov bx, word ptr [bp+6]
        xchg ah, al
        or ax, bx
        mov word ptr es:[di+6], ax
        mov word ptr [bp-2], 0
SETFONTSTYLE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
SETFONTFIELD0C:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTFIELD0C_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTFIELD0C_done
SETFONTFIELD0C_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Ch], ax
        mov word ptr [bp-2], 0
SETFONTFIELD0C_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTFLAGS:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTFLAGS_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTFLAGS_done
SETFONTFLAGS_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Eh], ax
        mov word ptr [bp-2], 0
SETFONTFLAGS_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTFIELD14:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTFIELD14_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTFIELD14_done
SETFONTFIELD14_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+14h], ax
        mov word ptr [bp-2], 0
SETFONTFIELD14_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTSPACING:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTSPACING_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTSPACING_done
SETFONTSPACING_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+16h], ax
        mov word ptr [bp-2], 0
SETFONTSPACING_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTYADJUST:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTYADJUST_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTYADJUST_done
SETFONTYADJUST_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+12h], ax
        mov word ptr [bp-2], 0
SETFONTYADJUST_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTRENDERMODE:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTRENDERMODE_aboveEq_ax_0
        mov word ptr [bp-2], ax
        jmp short SETFONTRENDERMODE_done
SETFONTRENDERMODE_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+10h], ax
        mov word ptr [bp-2], 0
SETFONTRENDERMODE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
DRAWGLYPH:
        UFONT_PROLOGUE 36h
        cmp byte ptr [U+41Ch], 1
        je short DRAWGLYPH_after_INSTALLDRIVERS
        UFONT_FARCALL INSTALLDRIVERS
DRAWGLYPH_after_INSTALLDRIVERS:
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        ja short DRAWGLYPH_above_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWGLYPH_done
DRAWGLYPH_above_ax_0:
        mov word ptr [bp-28h], ax
        mov bx, word ptr [U+4h]
        mov word ptr [bp-36h], bx
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        UFONT_FARCALL LockBlock
        cmp ax, 0
        je short DRAWGLYPH_eq_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWGLYPH_done
DRAWGLYPH_eq_ax_0:
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov bx, word ptr [bp+0Ah]
        cmp bx, word ptr [si+24h]
        jb short DRAWGLYPH_badCharacter
        cmp bx, word ptr [si+26h]
        jbe short DRAWGLYPH_belowEq_bx_si_plus_26h
DRAWGLYPH_badCharacter:
        mov word ptr [bp-2], 0F82Dh
        jmp short DRAWGLYPH_done
DRAWGLYPH_belowEq_bx_si_plus_26h:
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
        jg short DRAWGLYPH_gt_bp_minus_24h_0
        mov word ptr [bp-2], 0F82Dh
        jmp short DRAWGLYPH_done
DRAWGLYPH_gt_bp_minus_24h_0:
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
        UFONT_FARCALL GETCURRENTMODE
        cmp ax, 0
        jge short DRAWGLYPH_ge_ax_0
        mov word ptr [bp-2], ax
        jmp short DRAWGLYPH_done
DRAWGLYPH_ge_ax_0:
        push ax
        UFONT_FARCALL ResolveDriverRecord
        cmp ax, 0
        jae short DRAWGLYPH_aboveEq_ax_0
        mov word ptr [bp-2], 0FC19h
        jmp short DRAWGLYPH_done
DRAWGLYPH_aboveEq_ax_0:
        mov di, ax
        mov ax, dx
        mov es, ax
        jmp dword ptr es:[di+24h]
DRAWGLYPH_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
INSTALLDRIVERS:
        mov ax, 0
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackCga4
        mov word ptr [bx+26h], seg CODE
        mov ax, 1
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackCga2
        mov word ptr [bx+26h], seg CODE
        mov ax, 2
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 3
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 4
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 5
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 6
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 7
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 8
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackVga256
        mov word ptr [bx+26h], seg CODE
        mov ax, 9
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackHercules
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Ah
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Bh
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackBanked3Cd
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Ch
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackBanked3Cd
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Dh
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackBanked3Cd
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Eh
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 0Fh
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 10h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackGcReg9Bank
        mov word ptr [bx+26h], seg CODE
        mov ax, 11h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackGcReg9Bank
        mov word ptr [bx+26h], seg CODE
        mov ax, 12h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackEgaPlanar
        mov word ptr [bx+26h], seg CODE
        mov ax, 13h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackTsengBank
        mov word ptr [bx+26h], seg CODE
        mov ax, 14h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackTsengBank
        mov word ptr [bx+26h], seg CODE
        mov ax, 15h
        push ax
        UFONT_FARCALL ResolveDriverRecord
        mov bx, ax
        mov word ptr [bx+24h], offset CallbackTsengBank
        mov word ptr [bx+26h], seg CODE
        mov byte ptr [U+41Ch], 1
        retf
CallbackCga4:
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
        je short CallbackCga4_eq_ax
        add dx, bx
        mov bx, 0E050h
CallbackCga4_eq_ax:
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
        je short CallbackCga4_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackCga4_eq_ax_bx:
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
        je short CallbackCga4_eq_ax_0
        cmp ax, 3
        jne short CallbackCga4_ne_ax_3
        UFONT_LONGJMP CallbackCga4_target_2
CallbackCga4_ne_ax_3:
        cmp ax, 1
        jne short CallbackCga4_ne_ax_1
        UFONT_LONGJMP CallbackCga4_target_3
CallbackCga4_ne_ax_1:
        UFONT_LONGJMP CallbackCga4_target_4
CallbackCga4_eq_ax_0:
        cmp cx, 0FF00h
        jne short CallbackCga4_ne_cx_0FF00h
        mov cx, word ptr [bp-0Eh]
CallbackCga4_ne:
        push di
        push cx
CallbackCga4_loop:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_ne_2:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_ne_2
        test word ptr [bp-30h], 20h
        je short CallbackCga4_eq_bp_minus_30h
        mov ax, dx
        not dx
        and word ptr es:[di], dx
        and ax, word ptr [bp-2Ch]
        xchg ah, al
        or word ptr es:[di], ax
        jmp short CallbackCga4_jump_es_di
CallbackCga4_eq_bp_minus_30h:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or ax, dx
        xchg ah, al
        mov word ptr es:[di], ax
CallbackCga4_jump_es_di:
        inc si
        inc di
        inc di
        loop CallbackCga4_loop
        pop cx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_ne
        UFONT_LONGJMP CallbackCga4_jump_2
CallbackCga4_ne_cx_0FF00h:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_target:
        push di
        push bx
CallbackCga4_ne_3:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_ne_4:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_ne_4
        test word ptr [bp-30h], 20h
        je short CallbackCga4_eq_bp_minus_30h_2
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
        jmp short CallbackCga4_jump_es_di_plus_1
CallbackCga4_eq_bp_minus_30h_2:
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
CallbackCga4_jump_es_di_plus_1:
        inc si
        inc di
        inc di
        dec bx
        jne short CallbackCga4_ne_3
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        je short CallbackCga4_eq
        UFONT_LONGJMP CallbackCga4_target
CallbackCga4_eq:
        UFONT_LONGJMP CallbackCga4_jump_2
CallbackCga4_target_2:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_ne_5:
        push di
        push bx
CallbackCga4_ne_6:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_ne_7:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_ne_7
        test word ptr [bp-30h], 20h
        je short CallbackCga4_eq_bp_minus_30h_3
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di+1], ax
        jmp short CallbackCga4_jump
CallbackCga4_eq_bp_minus_30h_3:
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
CallbackCga4_jump:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_ne_6
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_ne_5
        UFONT_LONGJMP CallbackCga4_jump_2
CallbackCga4_target_3:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_ne_8:
        push di
        push bx
CallbackCga4_ne_9:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_ne_10:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_ne_10
        test word ptr [bp-30h], 20h
        je short CallbackCga4_eq_bp_minus_30h_4
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        and word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        and word ptr es:[di+1], ax
        jmp short CallbackCga4_jump_es_di_plus_1_2
CallbackCga4_eq_bp_minus_30h_4:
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
CallbackCga4_jump_es_di_plus_1_2:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_ne_9
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_ne_8
        jmp short CallbackCga4_jump_2
CallbackCga4_target_4:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_ne_11:
        push di
        push bx
CallbackCga4_ne_12:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_ne_13:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_ne_13
        test word ptr [bp-30h], 20h
        je short CallbackCga4_eq_bp_minus_30h_5
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
        jmp short CallbackCga4_jump_es_di_plus_1_3
CallbackCga4_eq_bp_minus_30h_5:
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
CallbackCga4_jump_es_di_plus_1_3:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_ne_12
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_ne_11
        test word ptr [bp-30h], 5
        jne short CallbackCga4_jump_2
        UFONT_LONGJMP CallbackCga4_ok
CallbackCga4_jump_2:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackCga4_eq_bp_minus_30h_6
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
        je short CallbackCga4_eq_ax_2
        add dx, 2000h
CallbackCga4_eq_ax_2:
        mov di, dx
        cmp cx, 0FF00h
        jne short CallbackCga4_ne_cx_0FF00h_2
        mov cx, word ptr [bp-0Eh]
CallbackCga4_loop_2:
        mov ax, 0FFFFh
        and ax, word ptr [bp-2Ch]
        mov word ptr es:[di], ax
        inc di
        inc di
        loop CallbackCga4_loop_2
        jmp short CallbackCga4_eq_bp_minus_30h_6
CallbackCga4_ne_cx_0FF00h_2:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga4_ne_14:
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
        jne short CallbackCga4_ne_14
CallbackCga4_eq_bp_minus_30h_6:
        test word ptr [bp-30h], 1
        je short CallbackCga4_ok
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackCga4_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
CallbackCga2:
        mov word ptr [bp-8], 0FFFFh
        cmp word ptr [bp-2Ch], 0
        je short CallbackCga2_eq_bp_minus_2Ch_0
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
CallbackCga2_eq_bp_minus_2Ch_0:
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
        je short CallbackCga2_eq_ax
        add dx, bx
        mov bx, 0E050h
CallbackCga2_eq_ax:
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
        je short CallbackCga2_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackCga2_eq_ax_bx:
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
        je short CallbackCga2_eq_ax_0
        cmp ax, 3
        jne short CallbackCga2_ne_ax_3
        UFONT_LONGJMP CallbackCga2_target
CallbackCga2_ne_ax_3:
        cmp ax, 1
        jne short CallbackCga2_ne_ax_1
        UFONT_LONGJMP CallbackCga2_target_2
CallbackCga2_ne_ax_1:
        UFONT_LONGJMP CallbackCga2_target_3
CallbackCga2_eq_ax_0:
        cmp cx, 0FF00h
        jne short CallbackCga2_ne_cx_0FF00h
        mov cx, word ptr [bp-0Eh]
CallbackCga2_ne:
        push di
        push cx
CallbackCga2_loop:
        test word ptr [bp-30h], 20h
        je short CallbackCga2_eq_bp_minus_30h
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short CallbackCga2_jump_es_di
CallbackCga2_eq_bp_minus_30h:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
CallbackCga2_jump_es_di:
        inc si
        inc di
        loop CallbackCga2_loop
        pop cx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_ne
        UFONT_LONGJMP CallbackCga2_jump
CallbackCga2_ne_cx_0FF00h:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga2_ne_2:
        push di
        push bx
CallbackCga2_ne_3:
        test word ptr [bp-30h], 20h
        je short CallbackCga2_eq_bp_minus_30h_2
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
        jmp short CallbackCga2_jump_es_di_2
CallbackCga2_eq_bp_minus_30h_2:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
CallbackCga2_jump_es_di_2:
        inc si
        inc di
        dec bx
        jne short CallbackCga2_ne_3
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_ne_2
        UFONT_LONGJMP CallbackCga2_jump
CallbackCga2_target:
        mov bx, word ptr [bp-0Eh]
CallbackCga2_ne_4:
        push di
        push bx
CallbackCga2_ne_5:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_ne_5
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_ne_4
        jmp short CallbackCga2_jump
CallbackCga2_target_2:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
CallbackCga2_ne_6:
        push di
        test bx, bx
        je short CallbackCga2_eq_bx
        push bx
CallbackCga2_ne_7:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_ne_7
        pop bx
CallbackCga2_eq_bx:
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
        jne short CallbackCga2_ne_6
        jmp short CallbackCga2_jump
CallbackCga2_target_3:
        mov bx, word ptr [bp-0Eh]
CallbackCga2_ne_8:
        push di
        push bx
CallbackCga2_ne_9:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_ne_9
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_ne_8
        test word ptr [bp-30h], 5
        jne short CallbackCga2_jump
        UFONT_LONGJMP CallbackCga2_ok
CallbackCga2_jump:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackCga2_eq_bp_minus_30h_3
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
        je short CallbackCga2_eq_ax_2
        add dx, 2000h
CallbackCga2_eq_ax_2:
        mov di, dx
        cmp cx, 0FF00h
        jne short CallbackCga2_ne_cx_0FF00h_2
        mov cx, word ptr [bp-0Eh]
CallbackCga2_loop_2:
        mov al, 0FFh
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        or byte ptr es:[di], al
        inc di
        loop CallbackCga2_loop_2
        jmp short CallbackCga2_eq_bp_minus_30h_3
CallbackCga2_ne_cx_0FF00h_2:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga2_ne_10:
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
        jne short CallbackCga2_ne_10
CallbackCga2_eq_bp_minus_30h_3:
        test word ptr [bp-30h], 1
        je short CallbackCga2_ok
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackCga2_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
CallbackEgaPlanar:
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
        je short CallbackEgaPlanar_eq_bp_minus_10h_50h
        cmp word ptr [bp-10h], 64h
        je short CallbackEgaPlanar_eq_bp_minus_10h_64h
        mov cl, 3
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short CallbackEgaPlanar_jump
CallbackEgaPlanar_eq_bp_minus_10h_50h:
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short CallbackEgaPlanar_jump
CallbackEgaPlanar_eq_bp_minus_10h_64h:
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        add dx, ax
CallbackEgaPlanar_jump:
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
        je short CallbackEgaPlanar_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackEgaPlanar_eq_ax_bx:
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
        je short CallbackEgaPlanar_eq_cx_0FF00h
        jmp short CallbackEgaPlanar_jump_2
CallbackEgaPlanar_eq_cx_0FF00h:
        mov cx, word ptr [bp-0Eh]
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        mov dx, 3CEh
        mov al, 8
CallbackEgaPlanar_ne:
        push di
        push cx
CallbackEgaPlanar_loop:
        mov ah, byte ptr [si]
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_ne_bp_minus_30h
        not ah
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_ne_bp_minus_30h:
        inc si
        inc di
        loop CallbackEgaPlanar_loop
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-10h]
        dec word ptr [bp-0Ch]
        jne short CallbackEgaPlanar_ne
        UFONT_LONGJMP CallbackEgaPlanar_eq
CallbackEgaPlanar_jump_2:
        mov bx, 0FFh
        mov al, ch
        cbw
        cmp word ptr [bp-0Eh], 1
        jne short CallbackEgaPlanar_ne_bp_minus_0Eh_1
        mov bl, ch
        mov ah, ch
        xor al, al
CallbackEgaPlanar_ne_bp_minus_0Eh_1:
        shl ax, cl
        shl bx, cl
        mov byte ptr [bp-1Eh], ah
        mov byte ptr [bp-20h], al
        mov byte ptr [bp-0Ah], bh
        mov bx, word ptr [bp-0Eh]
        mov dx, 3CEh
        mov al, 8
CallbackEgaPlanar_target:
        push di
        push si
        push bx
        lodsw
        dec si
        test cl, cl
        jne short CallbackEgaPlanar_ne_cl
        dec bx
        jne short CallbackEgaPlanar_ne_2
        jmp short CallbackEgaPlanar_jump_3
CallbackEgaPlanar_ne_cl:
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
        jne short CallbackEgaPlanar_ne_bp_minus_30h_2
        not ah
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_ne_bp_minus_30h_2:
        pop ax
        pop bx
        inc di
        dec bx
CallbackEgaPlanar_ne_2:
        dec bx
        jle short CallbackEgaPlanar_jump_3
CallbackEgaPlanar_ne_3:
        push bx
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        xchg ah, al
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_ne_bp_minus_30h_3
        not ah
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_ne_bp_minus_30h_3:
        pop bx
        inc di
        lodsw
        dec si
        rol ax, cl
        dec bx
        jne short CallbackEgaPlanar_ne_3
CallbackEgaPlanar_jump_3:
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        push ax
        xchg ah, al
        and ah, byte ptr [bp-1Eh]
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_ne_bp_minus_30h_4
        not ah
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_ne_bp_minus_30h_4:
        pop ax
        and ah, byte ptr [bp-20h]
        mov al, 8
        out dx, ax
        and byte ptr es:[di+1], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_done
        not ah
        and ah, byte ptr [bp-20h]
        out dx, ax
        and byte ptr es:[di+1], bl
CallbackEgaPlanar_done:
        pop bx
        pop si
        pop di
        add si, word ptr [bp-12h]
        add di, word ptr [bp-10h]
        dec word ptr [bp-0Ch]
        je short CallbackEgaPlanar_eq
        UFONT_LONGJMP CallbackEgaPlanar_target
CallbackEgaPlanar_eq:
        test word ptr [bp-30h], 5
        jne short CallbackEgaPlanar_ne_bp_minus_30h_5
        UFONT_LONGJMP CallbackEgaPlanar_eq_bp_minus_30h_2
CallbackEgaPlanar_ne_bp_minus_30h_5:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackEgaPlanar_eq_bp_minus_30h
        mov ax, word ptr [bp-32h]
        mul word ptr [bp-10h]
        mov di, word ptr [bp-34h]
        add di, ax
        cmp word ptr [bp-0Ah], 0FF00h
        je short CallbackEgaPlanar_eq_bp_minus_0Ah_0FF00h
        jmp short CallbackEgaPlanar_jump_4
CallbackEgaPlanar_eq_bp_minus_0Ah_0FF00h:
        mov cx, word ptr [bp-0Eh]
        mov bh, byte ptr [bp-2Ch]
        mov al, 8
        mov ah, 0FFh
        mov dx, 3CEh
        out dx, ax
CallbackEgaPlanar_loop_2:
        and byte ptr es:[di], bh
        inc di
        loop CallbackEgaPlanar_loop_2
        jmp short CallbackEgaPlanar_eq_bp_minus_30h
CallbackEgaPlanar_jump_4:
        mov cx, word ptr [bp-0Eh]
        mov bx, word ptr [bp-0Ah]
        mov bh, byte ptr [bp-2Ch]
        mov dx, 3CEh
        mov al, 8
        mov ah, 0FFh
        test bl, bl
        jne short CallbackEgaPlanar_ne_bl
        dec cx
        jne short CallbackEgaPlanar_ne_4
        jmp short CallbackEgaPlanar_jump_5
CallbackEgaPlanar_ne_bl:
        push ax
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        inc di
        dec cx
CallbackEgaPlanar_ne_4:
        dec cx
        jle short CallbackEgaPlanar_jump_5
CallbackEgaPlanar_loop_3:
        out dx, ax
        and byte ptr es:[di], bh
        inc di
        loop CallbackEgaPlanar_loop_3
CallbackEgaPlanar_jump_5:
        push ax
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        and ah, byte ptr [bp-20h]
        out dx, ax
        and byte ptr es:[di+1], bh
CallbackEgaPlanar_eq_bp_minus_30h:
        test word ptr [bp-30h], 1
        je short CallbackEgaPlanar_eq_bp_minus_30h_2
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackEgaPlanar_eq_bp_minus_30h_2:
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
        UFONT_EPILOGUE 6
CallbackVga256:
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
        je short CallbackVga256_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackVga256_eq_ax_bx:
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
        je short CallbackVga256_eq_ax_0
        cmp ax, 3
        je short CallbackVga256_eq_ax_3
        cmp ax, 1
        je short CallbackVga256_eq_ax_1
        UFONT_LONGJMP CallbackVga256_ne
CallbackVga256_eq_ax_0:
        mov cx, word ptr [bp-24h]
CallbackVga256_jump:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8
        mov cx, 8
CallbackVga256_belowEq_cx_8:
        lodsb
        mov ah, al
CallbackVga256_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_below
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_ne_bp_minus_30h
        mov al, byte ptr [bp-2Eh]
CallbackVga256_below:
        mov byte ptr es:[di], al
CallbackVga256_ne_bp_minus_30h:
        inc di
        loop CallbackVga256_loop
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_2
        sub cx, 8
        jmp short CallbackVga256_jump
CallbackVga256_belowEq_cx_8_2:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_eq_ax_0
        UFONT_LONGJMP CallbackVga256_jump_5
CallbackVga256_eq_ax_3:
        mov cx, word ptr [bp-24h]
CallbackVga256_jump_2:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_3
        mov cx, 8
CallbackVga256_belowEq_cx_8_3:
        lodsb
        mov ah, al
CallbackVga256_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_below_2
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_ne_bp_minus_30h_2
        mov al, byte ptr [bp-2Eh]
CallbackVga256_below_2:
        xor byte ptr es:[di], al
CallbackVga256_ne_bp_minus_30h_2:
        inc di
        loop CallbackVga256_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_4
        sub cx, 8
        jmp short CallbackVga256_jump_2
CallbackVga256_belowEq_cx_8_4:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_eq_ax_3
        jmp short CallbackVga256_jump_5
CallbackVga256_eq_ax_1:
        mov cx, word ptr [bp-24h]
CallbackVga256_jump_3:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_5
        mov cx, 8
CallbackVga256_belowEq_cx_8_5:
        lodsb
        mov ah, al
CallbackVga256_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_below_3
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_ne_bp_minus_30h_3
        mov al, byte ptr [bp-2Eh]
CallbackVga256_below_3:
        and byte ptr es:[di], al
CallbackVga256_ne_bp_minus_30h_3:
        inc di
        loop CallbackVga256_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_6
        sub cx, 8
        jmp short CallbackVga256_jump_3
CallbackVga256_belowEq_cx_8_6:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_eq_ax_1
        jmp short CallbackVga256_jump_5
CallbackVga256_ne:
        mov cx, word ptr [bp-24h]
CallbackVga256_jump_4:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_7
        mov cx, 8
CallbackVga256_belowEq_cx_8_7:
        lodsb
        mov ah, al
CallbackVga256_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_below_4
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_ne_bp_minus_30h_4
        mov al, byte ptr [bp-2Eh]
CallbackVga256_below_4:
        or byte ptr es:[di], al
CallbackVga256_ne_bp_minus_30h_4:
        inc di
        loop CallbackVga256_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_belowEq_cx_8_8
        sub cx, 8
        jmp short CallbackVga256_jump_4
CallbackVga256_belowEq_cx_8_8:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_ne
CallbackVga256_jump_5:
        test word ptr [bp-30h], 5
        jne short CallbackVga256_ne_bp_minus_30h_5
        jmp short CallbackVga256_ok
CallbackVga256_ne_bp_minus_30h_5:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackVga256_eq_bp_minus_30h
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
CallbackVga256_loop_5:
        stosb
        loop CallbackVga256_loop_5
CallbackVga256_eq_bp_minus_30h:
        test word ptr [bp-30h], 1
        je short CallbackVga256_ok
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackVga256_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
CallbackHercules:
        mov word ptr [bp-8], 0FFFFh
        cmp word ptr [bp-2Ch], 0
        je short CallbackHercules_eq_bp_minus_2Ch_0
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
CallbackHercules_eq_bp_minus_2Ch_0:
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
        je short CallbackHercules_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackHercules_eq_ax_bx:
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
        je short CallbackHercules_eq_ax_0
        cmp ax, 3
        jne short CallbackHercules_ne_ax_3
        UFONT_LONGJMP CallbackHercules_target
CallbackHercules_ne_ax_3:
        cmp ax, 1
        jne short CallbackHercules_ne_ax_1
        UFONT_LONGJMP CallbackHercules_target_2
CallbackHercules_ne_ax_1:
        UFONT_LONGJMP CallbackHercules_target_3
CallbackHercules_eq_ax_0:
        cmp cx, 0FF00h
        jne short CallbackHercules_ne_cx_0FF00h
        mov cx, word ptr [bp-0Eh]
CallbackHercules_ne:
        push di
        push cx
CallbackHercules_loop:
        test word ptr [bp-30h], 20h
        je short CallbackHercules_eq_bp_minus_30h
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short CallbackHercules_jump_es_di
CallbackHercules_eq_bp_minus_30h:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
CallbackHercules_jump_es_di:
        inc si
        inc di
        loop CallbackHercules_loop
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_ne_2
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_ne_2:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_ne
        UFONT_LONGJMP CallbackHercules_jump
CallbackHercules_ne_cx_0FF00h:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
CallbackHercules_ne_3:
        push di
        push bx
CallbackHercules_ne_4:
        test word ptr [bp-30h], 20h
        je short CallbackHercules_eq_bp_minus_30h_2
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
        jmp short CallbackHercules_jump_es_di_2
CallbackHercules_eq_bp_minus_30h_2:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
CallbackHercules_jump_es_di_2:
        inc si
        inc di
        dec bx
        jne short CallbackHercules_ne_4
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_ne_5
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_ne_5:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_ne_3
        UFONT_LONGJMP CallbackHercules_jump
CallbackHercules_target:
        mov bx, word ptr [bp-0Eh]
CallbackHercules_ne_6:
        push di
        push bx
CallbackHercules_ne_7:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_ne_7
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_ne_8
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_ne_8:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_ne_6
        jmp short CallbackHercules_jump
CallbackHercules_target_2:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
CallbackHercules_ne_9:
        push di
        test bx, bx
        je short CallbackHercules_eq_bx
        push bx
CallbackHercules_ne_10:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_ne_10
        pop bx
CallbackHercules_eq_bx:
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
        jne short CallbackHercules_ne_11
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_ne_11:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_ne_9
        jmp short CallbackHercules_jump
CallbackHercules_target_3:
        mov bx, word ptr [bp-0Eh]
CallbackHercules_ne_12:
        push di
        push bx
CallbackHercules_ne_13:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_ne_13
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_ne_14
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_ne_14:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_ne_12
        test word ptr [bp-30h], 5
        jne short CallbackHercules_jump
        UFONT_LONGJMP CallbackHercules_ok
CallbackHercules_jump:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackHercules_eq_bp_minus_30h_3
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
        jne short CallbackHercules_ne_cx_0FF00h_2
        mov cx, word ptr [bp-0Eh]
CallbackHercules_loop_2:
        mov al, 0FFh
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        or byte ptr es:[di], al
        inc di
        loop CallbackHercules_loop_2
        jmp short CallbackHercules_eq_bp_minus_30h_3
CallbackHercules_ne_cx_0FF00h_2:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackHercules_ne_15:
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
        jne short CallbackHercules_ne_15
CallbackHercules_eq_bp_minus_30h_3:
        test word ptr [bp-30h], 1
        je short CallbackHercules_ok
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackHercules_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
CallbackBanked3Cd:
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
        je short CallbackBanked3Cd_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackBanked3Cd_eq_ax_bx:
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
        je short CallbackBanked3Cd_eq_ax_0
        cmp ax, 3
        jne short CallbackBanked3Cd_ne_ax_3
        UFONT_LONGJMP CallbackBanked3Cd_ne_2
CallbackBanked3Cd_ne_ax_3:
        cmp ax, 1
        jne short CallbackBanked3Cd_ne_ax_1
        UFONT_LONGJMP CallbackBanked3Cd_ne_4
CallbackBanked3Cd_ne_ax_1:
        UFONT_LONGJMP CallbackBanked3Cd_ne_6
CallbackBanked3Cd_eq_ax_0:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_jump:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8
        mov cx, 8
CallbackBanked3Cd_belowEq_cx_8:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_below
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_ne_bp_minus_30h
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_below:
        mov byte ptr es:[di], al
CallbackBanked3Cd_ne_bp_minus_30h:
        inc di
        jne short CallbackBanked3Cd_ne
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
CallbackBanked3Cd_ne:
        loop CallbackBanked3Cd_loop
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_2
        sub cx, 8
        jmp short CallbackBanked3Cd_jump
CallbackBanked3Cd_belowEq_cx_8_2:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_aboveEq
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
CallbackBanked3Cd_aboveEq:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_eq_ax_0
        UFONT_LONGJMP CallbackBanked3Cd_jump_5
CallbackBanked3Cd_ne_2:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_jump_2:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_3
        mov cx, 8
CallbackBanked3Cd_belowEq_cx_8_3:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_below_2
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_ne_bp_minus_30h_2
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_below_2:
        xor byte ptr es:[di], al
CallbackBanked3Cd_ne_bp_minus_30h_2:
        inc di
        jne short CallbackBanked3Cd_ne_3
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
CallbackBanked3Cd_ne_3:
        loop CallbackBanked3Cd_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_4
        sub cx, 8
        jmp short CallbackBanked3Cd_jump_2
CallbackBanked3Cd_belowEq_cx_8_4:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_aboveEq_2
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
CallbackBanked3Cd_aboveEq_2:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_ne_2
        UFONT_LONGJMP CallbackBanked3Cd_jump_5
CallbackBanked3Cd_ne_4:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_jump_3:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_5
        mov cx, 8
CallbackBanked3Cd_belowEq_cx_8_5:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_below_3
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_ne_bp_minus_30h_3
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_below_3:
        and byte ptr es:[di], al
CallbackBanked3Cd_ne_bp_minus_30h_3:
        inc di
        jne short CallbackBanked3Cd_ne_5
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
CallbackBanked3Cd_ne_5:
        loop CallbackBanked3Cd_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_6
        sub cx, 8
        jmp short CallbackBanked3Cd_jump_3
CallbackBanked3Cd_belowEq_cx_8_6:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_aboveEq_3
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
CallbackBanked3Cd_aboveEq_3:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_ne_4
        jmp short CallbackBanked3Cd_jump_5
CallbackBanked3Cd_ne_6:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_jump_4:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_7
        mov cx, 8
CallbackBanked3Cd_belowEq_cx_8_7:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_below_4
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_ne_bp_minus_30h_4
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_below_4:
        or byte ptr es:[di], al
CallbackBanked3Cd_ne_bp_minus_30h_4:
        inc di
        jae short CallbackBanked3Cd_aboveEq_4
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
CallbackBanked3Cd_aboveEq_4:
        loop CallbackBanked3Cd_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_belowEq_cx_8_8
        sub cx, 8
        jmp short CallbackBanked3Cd_jump_4
CallbackBanked3Cd_belowEq_cx_8_8:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_aboveEq_5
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
CallbackBanked3Cd_aboveEq_5:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_ne_6
CallbackBanked3Cd_jump_5:
        test word ptr [bp-30h], 5
        jne short CallbackBanked3Cd_ne_bp_minus_30h_5
        UFONT_LONGJMP CallbackBanked3Cd_eq_bp_minus_30h_2
CallbackBanked3Cd_ne_bp_minus_30h_5:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackBanked3Cd_eq_bp_minus_30h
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
CallbackBanked3Cd_loop_5:
        mov byte ptr es:[di], al
        inc di
        jae short CallbackBanked3Cd_aboveEq_6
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
CallbackBanked3Cd_aboveEq_6:
        loop CallbackBanked3Cd_loop_5
CallbackBanked3Cd_eq_bp_minus_30h:
        test word ptr [bp-30h], 1
        je short CallbackBanked3Cd_eq_bp_minus_30h_2
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackBanked3Cd_eq_bp_minus_30h_2:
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
        UFONT_EPILOGUE 6
HelperGcReg9Bank:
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
CallbackGcReg9Bank:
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
        je short CallbackGcReg9Bank_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackGcReg9Bank_eq_ax_bx:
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
        je short CallbackGcReg9Bank_eq_ax_0
        cmp ax, 3
        je short CallbackGcReg9Bank_eq_ax_3
        cmp ax, 1
        jne short CallbackGcReg9Bank_ne_ax_1
        UFONT_LONGJMP CallbackGcReg9Bank_ne
CallbackGcReg9Bank_ne_ax_1:
        UFONT_LONGJMP CallbackGcReg9Bank_ne_2
CallbackGcReg9Bank_eq_ax_0:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_jump:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8
        mov cx, 8
CallbackGcReg9Bank_belowEq_cx_8:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_below
        test word ptr [bp-30h], 20h
        je short CallbackGcReg9Bank_eq_bp_minus_30h
        inc di
        jmp short CallbackGcReg9Bank_jump_2
CallbackGcReg9Bank_eq_bp_minus_30h:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_below:
        stosb
CallbackGcReg9Bank_jump_2:
        loop CallbackGcReg9Bank_loop
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_2
        sub cx, 8
        jmp short CallbackGcReg9Bank_jump
CallbackGcReg9Bank_belowEq_cx_8_2:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_after_HelperGcReg9Bank
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_after_HelperGcReg9Bank:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_eq_ax_0
        UFONT_LONGJMP CallbackGcReg9Bank_jump_9
CallbackGcReg9Bank_eq_ax_3:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_jump_3:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_3
        mov cx, 8
CallbackGcReg9Bank_belowEq_cx_8_3:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_below_2
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_ne_bp_minus_30h
        jmp short CallbackGcReg9Bank_jump_4
CallbackGcReg9Bank_ne_bp_minus_30h:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_below_2:
        xor byte ptr es:[di], al
CallbackGcReg9Bank_jump_4:
        inc di
        loop CallbackGcReg9Bank_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_4
        sub cx, 8
        jmp short CallbackGcReg9Bank_jump_3
CallbackGcReg9Bank_belowEq_cx_8_4:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_after_HelperGcReg9Bank_2
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_after_HelperGcReg9Bank_2:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_eq_ax_3
        UFONT_LONGJMP CallbackGcReg9Bank_jump_9
CallbackGcReg9Bank_ne:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_jump_5:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_5
        mov cx, 8
CallbackGcReg9Bank_belowEq_cx_8_5:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_below_3
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_ne_bp_minus_30h_2
        jmp short CallbackGcReg9Bank_jump_6
CallbackGcReg9Bank_ne_bp_minus_30h_2:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_below_3:
        and byte ptr es:[di], al
CallbackGcReg9Bank_jump_6:
        inc di
        loop CallbackGcReg9Bank_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_6
        sub cx, 8
        jmp short CallbackGcReg9Bank_jump_5
CallbackGcReg9Bank_belowEq_cx_8_6:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_after_HelperGcReg9Bank_3
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_after_HelperGcReg9Bank_3:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_ne
        jmp short CallbackGcReg9Bank_jump_9
CallbackGcReg9Bank_ne_2:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_jump_7:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_7
        mov cx, 8
CallbackGcReg9Bank_belowEq_cx_8_7:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_below_4
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_ne_bp_minus_30h_3
        jmp short CallbackGcReg9Bank_jump_8
CallbackGcReg9Bank_ne_bp_minus_30h_3:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_below_4:
        or byte ptr es:[di], al
CallbackGcReg9Bank_jump_8:
        inc di
        loop CallbackGcReg9Bank_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_belowEq_cx_8_8
        sub cx, 8
        jmp short CallbackGcReg9Bank_jump_7
CallbackGcReg9Bank_belowEq_cx_8_8:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_after_HelperGcReg9Bank_4
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_after_HelperGcReg9Bank_4:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_ne_2
CallbackGcReg9Bank_jump_9:
        test word ptr [bp-30h], 5
        jne short CallbackGcReg9Bank_ne_bp_minus_30h_4
        jmp short CallbackGcReg9Bank_ok
CallbackGcReg9Bank_ne_bp_minus_30h_4:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackGcReg9Bank_eq_bp_minus_30h_2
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
CallbackGcReg9Bank_loop_5:
        stosb
        loop CallbackGcReg9Bank_loop_5
CallbackGcReg9Bank_eq_bp_minus_30h_2:
        test word ptr [bp-30h], 1
        je short CallbackGcReg9Bank_ok
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
CallbackGcReg9Bank_ok:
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
        UFONT_EPILOGUE 6
HelperTsengBankSwitch:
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
CallbackTsengBank:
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
        je short CallbackTsengBank_eq_ax_bx
        inc word ptr [bp-0Eh]
CallbackTsengBank_eq_ax_bx:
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
        je short CallbackTsengBank_eq_ax_0
        cmp ax, 3
        je short CallbackTsengBank_eq_ax_3
        cmp ax, 1
        jne short CallbackTsengBank_ne_ax_1
        UFONT_LONGJMP CallbackTsengBank_ne
CallbackTsengBank_ne_ax_1:
        UFONT_LONGJMP CallbackTsengBank_ne_2
CallbackTsengBank_eq_ax_0:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_jump:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8
        mov cx, 8
CallbackTsengBank_belowEq_cx_8:
        lodsb
        mov ah, al
CallbackTsengBank_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_below
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_ne_bp_minus_30h
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_below:
        mov byte ptr es:[di], al
CallbackTsengBank_ne_bp_minus_30h:
        inc di
        jne short CallbackTsengBank_after_HelperTsengBankSwitch
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch:
        loop CallbackTsengBank_loop
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_2
        sub cx, 8
        jmp short CallbackTsengBank_jump
CallbackTsengBank_belowEq_cx_8_2:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_2
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_2:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_eq_ax_0
        UFONT_LONGJMP CallbackTsengBank_jump_5
CallbackTsengBank_eq_ax_3:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_jump_2:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_3
        mov cx, 8
CallbackTsengBank_belowEq_cx_8_3:
        lodsb
        mov ah, al
CallbackTsengBank_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_below_2
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_ne_bp_minus_30h_2
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_below_2:
        xor byte ptr es:[di], al
CallbackTsengBank_ne_bp_minus_30h_2:
        inc di
        jne short CallbackTsengBank_after_HelperTsengBankSwitch_3
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_3:
        loop CallbackTsengBank_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_4
        sub cx, 8
        jmp short CallbackTsengBank_jump_2
CallbackTsengBank_belowEq_cx_8_4:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_4
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_4:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_eq_ax_3
        UFONT_LONGJMP CallbackTsengBank_jump_5
CallbackTsengBank_ne:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_jump_3:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_5
        mov cx, 8
CallbackTsengBank_belowEq_cx_8_5:
        lodsb
        mov ah, al
CallbackTsengBank_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_below_3
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_ne_bp_minus_30h_3
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_below_3:
        and byte ptr es:[di], al
CallbackTsengBank_ne_bp_minus_30h_3:
        inc di
        jne short CallbackTsengBank_after_HelperTsengBankSwitch_5
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_5:
        loop CallbackTsengBank_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_6
        sub cx, 8
        jmp short CallbackTsengBank_jump_3
CallbackTsengBank_belowEq_cx_8_6:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_6
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_6:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_ne
        jmp short CallbackTsengBank_jump_5
CallbackTsengBank_ne_2:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_jump_4:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_7
        mov cx, 8
CallbackTsengBank_belowEq_cx_8_7:
        lodsb
        mov ah, al
CallbackTsengBank_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_below_4
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_ne_bp_minus_30h_4
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_below_4:
        or byte ptr es:[di], al
CallbackTsengBank_ne_bp_minus_30h_4:
        inc di
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_7
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_7:
        loop CallbackTsengBank_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_belowEq_cx_8_8
        sub cx, 8
        jmp short CallbackTsengBank_jump_4
CallbackTsengBank_belowEq_cx_8_8:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_8
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_8:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_ne_2
CallbackTsengBank_jump_5:
        test word ptr [bp-30h], 5
        jne short CallbackTsengBank_ne_bp_minus_30h_5
        UFONT_LONGJMP CallbackTsengBank_eq_bp_minus_30h_2
CallbackTsengBank_ne_bp_minus_30h_5:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackTsengBank_eq_bp_minus_30h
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
CallbackTsengBank_loop_5:
        mov byte ptr es:[di], al
        inc di
        jae short CallbackTsengBank_after_HelperTsengBankSwitch_9
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_after_HelperTsengBankSwitch_9:
        loop CallbackTsengBank_loop_5
CallbackTsengBank_eq_bp_minus_30h:
        test word ptr [bp-30h], 1
        je short CallbackTsengBank_eq_bp_minus_30h_2
        mov word ptr [si+0Eh], 20h
        mov ax, word ptr [bp+0Ah]
        push ax
        mov ax, word ptr [bp+8]
        inc ax
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        mov ax, word ptr [bp-30h]
        mov word ptr [si+0Eh], ax
        jmp short CallbackTsengBank_ok
CallbackTsengBank_eq_bp_minus_30h_2:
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
CallbackTsengBank_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 6
SETFONTSCALE:
        UFONT_PROLOGUE 2
        mov ax, word ptr [bp+8]
        mov word ptr [U+410h], ax
        mov bx, word ptr [bp+6]
        mov word ptr [U+412h], bx
        mov word ptr [U+414h], 1
        cmp ax, 1
        jne short SETFONTSCALE_ok
        cmp bx, 1
        jne short SETFONTSCALE_ok
        mov word ptr [U+414h], 0
SETFONTSCALE_ok:
        mov word ptr [bp-2], 0
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 4
DRAWSTRING:
        UFONT_PROLOGUE 92h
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
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short DRAWSTRING_aboveEq_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_aboveEq_ax_0:
        push ax
        UFONT_FARCALL ResolveFontSlot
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
        jne short DRAWSTRING_ne_es_di_plus_0Eh
        mov word ptr [bp-8], 0
DRAWSTRING_ne_es_di_plus_0Eh:
        cmp word ptr [U+414h], 1
        jne short DRAWSTRING_ne_U_plus_414h_1
        mov ax, word ptr [U+410h]
        mul word ptr [bp+8]
        mov word ptr [bp+8], ax
        mov ax, word ptr [U+412h]
        mul word ptr [bp+6]
        mov word ptr [bp+6], ax
DRAWSTRING_ne_U_plus_414h_1:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        UFONT_FARCALL LockBlock
        mov word ptr [bp-4], dx
        mov word ptr [bp-6], bx
        cmp ax, 0
        je short DRAWSTRING_eq_ax_0
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_eq_ax_0:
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
        ja short DRAWSTRING_above_di_0
        mov word ptr [bp-2], 0
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_above_di_0:
        mov word ptr [bp-0Ch], di
        mov word ptr [bp-0Eh], 0
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov cx, word ptr [bp-0Ch]
DRAWSTRING_loop:
        mov al, byte ptr es:[di]
        xor ah, ah
        cmp ax, word ptr [si+24h]
        jb short DRAWSTRING_below_ax_si_plus_24h
        cmp ax, word ptr [si+26h]
        ja short DRAWSTRING_below_ax_si_plus_24h
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short DRAWSTRING_ne_ax_0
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
        je short DRAWSTRING_ne_ax_0
        add ax, word ptr [bp-0Ah]
DRAWSTRING_ne_ax_0:
        add word ptr [bp-0Eh], ax
DRAWSTRING_below_ax_si_plus_24h:
        inc di
        loop DRAWSTRING_loop
        mov bx, word ptr [bp-10h]
        cmp bx, 108h
        je short DRAWSTRING_eq_bx_108h
        cmp bh, 2
        jne short DRAWSTRING_ne_bh_2
        mov ax, word ptr [bp-0Eh]
        shr ax, 1
        sub word ptr [bp+8], ax
        jmp short DRAWSTRING_jump
DRAWSTRING_ne_bh_2:
        cmp bh, 4
        jne short DRAWSTRING_jump
        mov ax, word ptr [bp-0Eh]
        sub word ptr [bp+8], ax
        jmp short DRAWSTRING_jump
DRAWSTRING_jump:
        cmp bl, 1
        jne short DRAWSTRING_ne_bl_1
        mov ax, word ptr [si+52h]
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_eq_bx_108h
DRAWSTRING_ne_bl_1:
        cmp bl, 2
        jne short DRAWSTRING_ne_bl_2
        mov ax, word ptr [si+2Ah]
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_eq_bx_108h
DRAWSTRING_ne_bl_2:
        cmp bl, 4
        jne short DRAWSTRING_eq_bx_108h
        mov ax, word ptr [si+52h]
        shr ax, 1
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_eq_bx_108h
DRAWSTRING_eq_bx_108h:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
DRAWSTRING_ne:
        mov al, byte ptr es:[di]
        xor ah, ah
        cmp ax, word ptr [si+24h]
        jb short DRAWSTRING_below_ax_si_plus_24h_2
        cmp ax, word ptr [si+26h]
        ja short DRAWSTRING_below_ax_si_plus_24h_2
        push ax
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        test word ptr [bp-12h], 8
        je short DRAWSTRING_eq_bp_minus_12h
        mov ax, word ptr [si+52h]
        add word ptr [bp+6], ax
        jmp short DRAWSTRING_below_ax_si_plus_24h_2
DRAWSTRING_eq_bp_minus_12h:
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short DRAWSTRING_ne_ax_0_2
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
DRAWSTRING_ne_ax_0_2:
        add word ptr [bp+8], ax
DRAWSTRING_below_ax_si_plus_24h_2:
        inc di
        dec word ptr [bp-0Ch]
        jne short DRAWSTRING_ne
        mov word ptr [bp-2], 0
DRAWSTRING_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 8

CODE ends
end
