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



UFONT_MODE_RECORD MACRO index, mode, modeFlags, width, height, bpp, pages, videoSeg, pageSize, modeKind, callbackOfs, callbackSeg
        mov     bx, offset U+8E6h
        mov     ax, 28h
        mov     cx, index
        mul     cx
        add     bx, ax
        mov     byte ptr [bx], index
        mov     byte ptr [bx+16h], mode
        mov     byte ptr [bx+17h], modeFlags
        mov     word ptr [bx+18h], width
        mov     word ptr [bx+1Ah], height
        mov     byte ptr [bx+1Ch], bpp
        mov     byte ptr [bx+1Dh], pages
        mov     word ptr [bx+1Eh], videoSeg
        mov     word ptr [bx+20h], pageSize
        mov     word ptr [bx+22h], modeKind
        mov     word ptr [bx+24h], callbackOfs
        mov     word ptr [bx+26h], callbackSeg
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
        public  SETFONTLAYOUTFLAGS
        public  SETFONTFLAGS
        public  SETFONTFIXEDADVANCE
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
        jae short SETDISPLAYMODE_driver_resolved
        mov word ptr [bp-2], ax
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_driver_resolved:
        mov di, ax
        mov ax, dx
        mov es, ax
        mov bx, word ptr [bp+6]
        cmp bx, 1
        jne short SETDISPLAYMODE_mode_not_1
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short SETDISPLAYMODE_enable_mda_crtc_mode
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
SETDISPLAYMODE_enable_mda_crtc_mode:
        mov ax, 2
        UFONT_FARCALL SetMdaCrtcMode
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_mode_not_1:
        cmp bx, 0
        jne short SETDISPLAYMODE_invalid_argument
        mov word ptr [U+2h], bx
        cmp byte ptr es:[di], 9
        je short SETDISPLAYMODE_enable_mda_text_mode
        mov al, 3
        push bp
        mov ah, 0
        int 10h
        pop bp
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_enable_mda_text_mode:
        mov ax, 20h
        UFONT_FARCALL SetMdaCrtcMode
        jmp short SETDISPLAYMODE_done
SETDISPLAYMODE_invalid_argument:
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
        jbe short ResolveDriverRecord_mode_in_range
ResolveDriverRecord_invalidMode:
        mov word ptr [bp-2], 0FFFAh
        jmp short ResolveDriverRecord_done_2
ResolveDriverRecord_mode_in_range:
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
        jbe short ResolveFontSlot_slot_in_range
ResolveFontSlot_badFontObject:
        mov word ptr [bp-2], 0F82Fh
        jmp short ResolveFontSlot_done
ResolveFontSlot_slot_in_range:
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
        jae short SETPAGE_driver_resolved
        mov word ptr [bp-2], ax
        jmp short SETPAGE_done
SETPAGE_driver_resolved:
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
        UFONT_MODE_RECORD 0, 4, 2, 140h, 0C8h, 1, 1, 0B800h, 0, 1, 0, 0
        UFONT_MODE_RECORD 1, 6, 1, 280h, 0C8h, 1, 1, 0B800h, 0, 2, 0, 0
        UFONT_MODE_RECORD 2, 0Dh, 1, 140h, 0C8h, 4, 8, 0A000h, 2000h, 3, 0, 0
        UFONT_MODE_RECORD 3, 0Eh, 1, 280h, 0C8h, 4, 4, 0A000h, 4000h, 3, 0, 0
        UFONT_MODE_RECORD 4, 0Fh, 1, 280h, 15Eh, 1, 2, 0A000h, 8000h, 0, 0, 0
        UFONT_MODE_RECORD 5, 10h, 1, 280h, 15Eh, 4, 2, 0A000h, 8000h, 3, 0, 0
        UFONT_MODE_RECORD 6, 11h, 1, 280h, 1E0h, 1, 1, 0A000h, 0, 0, 0, 0
        UFONT_MODE_RECORD 7, 12h, 1, 280h, 1E0h, 4, 1, 0A000h, 0, 4, 0, 0
        UFONT_MODE_RECORD 8, 13h, 8, 140h, 0C8h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 9, 0, 1, 2D0h, 15Ch, 1, 2, 0B000h, 8000h, 0, 0, 0
        UFONT_MODE_RECORD 0Ah, 29h, 1, 320h, 258h, 4, 1, 0A000h, 0, 4, 0, 0
        UFONT_MODE_RECORD 0Bh, 2Dh, 8, 280h, 15Eh, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 0Ch, 2Eh, 8, 280h, 1E0h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 0Dh, 30h, 8, 320h, 258h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 0Eh, 58h, 1, 320h, 258h, 4, 1, 0A000h, 0, 4, 0, 0
        UFONT_MODE_RECORD 0Fh, 59h, 1, 320h, 258h, 1, 1, 0A000h, 0, 0, 0, 0
        UFONT_MODE_RECORD 10h, 5Eh, 8, 280h, 190h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 11h, 5Fh, 8, 280h, 1E0h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 12h, 16h, 1, 320h, 258h, 4, 1, 0A000h, 0, 4, 0, 0
        UFONT_MODE_RECORD 13h, 1Ah, 8, 280h, 190h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 14h, 1Bh, 8, 280h, 1E0h, 1, 1, 0A000h, 0, 5, 0, 0
        UFONT_MODE_RECORD 15h, 1Dh, 8, 320h, 258h, 1, 1, 0A000h, 0, 5, 0, 0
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
        je short SetMdaCrtcMode_program_hardware
        mov si, offset U+0C62h
        mov bx, 720h
        push bx
        mov bx, 7D0h
        push bx
        jmp short SetMdaCrtcMode_program_hardware_2
SetMdaCrtcMode_program_hardware:
        mov si, offset U+0C56h
        mov bx, 0
        push bx
        mov bx, 4000h
        push bx
SetMdaCrtcMode_program_hardware_2:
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
        je short SELECTFONT_font_slot_resolved
        mov word ptr [bp-2], ax
        jmp short SELECTFONT_done
SELECTFONT_font_slot_resolved:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short SELECTFONT_font_selected
        mov word ptr [bp-2], 0F82Fh
        jmp short SELECTFONT_done
SELECTFONT_font_selected:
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
        je short GETACTIVEFONT_valid_font
        mov word ptr [bp-2], ax
        jmp short GETACTIVEFONT_done_2
GETACTIVEFONT_valid_font:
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
        jg short RegisterFont_do_resolve_font_slot
        mov word ptr [bp-2], 0F82Eh
        jmp short RegisterFont_done
RegisterFont_do_resolve_font_slot:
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
        je short RegisterFont_store_bp_2
        mov word ptr [bp-2], ax
        jmp short RegisterFont_done
RegisterFont_store_bp_2:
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
        jg short RegisterFont_do_resolve_font_slot_2
        mov word ptr [bp-2], 0F82Eh
        jmp short RegisterFont_done_2
RegisterFont_do_resolve_font_slot_2:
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
        je short RegisterFont_copy_data
        mov word ptr [bp-2], ax
        jmp short RegisterFont_done_2
RegisterFont_copy_data:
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
        jae short CalcFontFileSize_read_file
        mov word ptr [bp-2], 0FFFFh
        mov dx, 0FFFFh
        UFONT_LONGJMP CalcFontFileSize_done
CalcFontFileSize_read_file:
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
        je short CalcFontFileSize_store_bp_6
        mov word ptr [bp-2], 0F830h
        mov dx, 0FFFFh
        jmp short CalcFontFileSize_done_2
CalcFontFileSize_store_bp_6:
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
        je short CalcFontFileSize_adjust_dx
        inc ax
CalcFontFileSize_adjust_dx:
        add dx, ax
        inc si
        inc si
        loop CalcFontFileSize_loop
        mov ax, word ptr [bp-0Ah]
        mul dx
        add ax, 456h
        adc dx, 0
        mov word ptr [bp-2], ax
CalcFontFileSize_done_2:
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
        je short GetAvailableMemory_use_ems
        cmp bx, 1
        je short GetAvailableMemory_use_xms
        mov word ptr [bp-2], 0FFE8h
        mov dx, 0FFFFh
        jmp short GetAvailableMemory_done_2
GetAvailableMemory_use_ems:
        mov ah, 42h
        int 67h
        or ah, ah
        je short GetAvailableMemory_ems_present
        mov word ptr [bp-2], 0FFEAh
        mov dx, 0FFFFh
        jmp short GetAvailableMemory_done_2
GetAvailableMemory_ems_present:
        mov ax, 4000h
        mul bx
        jmp short GetAvailableMemory_done
GetAvailableMemory_use_xms:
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
        je short AllocateBlock_load_bx
        cmp bx, 1
        je short AllocateBlock_next_2
        mov word ptr [bp-2], 0FFE8h
        UFONT_LONGJMP AllocateBlock_done
AllocateBlock_load_bx:
        mov bx, 4000h
        div bx
        or dx, dx
        je short AllocateBlock_ems_allocate_pages
        inc ax
AllocateBlock_ems_allocate_pages:
        mov word ptr [bp-4], ax
        mov ah, 42h
        int 67h
        or ah, ah
        je short AllocateBlock_next
        mov word ptr [bp-2], 0FFEAh
        jmp short AllocateBlock_done
AllocateBlock_next:
        cmp word ptr [bp-4], bx
        jbe short AllocateBlock_ems_map_page
        mov word ptr [bp-2], 0FFE9h
        jmp short AllocateBlock_done
AllocateBlock_ems_map_page:
        mov bx, word ptr [bp-4]
        mov ah, 43h
        int 67h
        or ah, ah
        je short AllocateBlock_load_ax
        mov word ptr [bp-2], 0FFEAh
        jmp short AllocateBlock_done
AllocateBlock_load_ax:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
        mov word ptr es:[di], dx
        mov word ptr es:[di+2], 0
        jmp short AllocateBlock_ok
AllocateBlock_next_2:
        cmp dx, 10h
        jb short AllocateBlock_allocate_memory
        mov word ptr [bp-2], 0FFE6h
        jmp short AllocateBlock_done
AllocateBlock_allocate_memory:
        mov bx, 10h
        div bx
        inc ax
        mov bx, ax
        mov ah, 48h
        int 21h
        jae short AllocateBlock_done_2
        mov word ptr [bp-2], 0FFE6h
        jmp short AllocateBlock_done
AllocateBlock_done_2:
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
        je short FreeBlock_handle_freed
        jmp short FreeBlock_free_memory
FreeBlock_handle_freed:
        mov dx, word ptr [bp+6]
        mov ah, 45h
        int 67h
        or ah, ah
        je short FreeBlock_ok
        mov word ptr [bp-2], 0FFEAh
        jmp short FreeBlock_done
FreeBlock_free_memory:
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
        je short LockBlock_block_locked
        jmp short LockBlock_ok
LockBlock_block_locked:
        mov dx, word ptr [bp+6]
        mov word ptr [bp-4], dx
        mov ah, 4Ch
        int 67h
        or ah, ah
        je short LockBlock_store_bp_6
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_store_bp_6:
        mov word ptr [bp-6], bx
        xor ax, ax
        mov word ptr [bp-8], ax
        mov cx, word ptr [bp-6]
        mov ax, 0FFFFh
        cmp cx, 4
        jbe short LockBlock_loop
        mov cx, 4
LockBlock_loop:
        mov dx, word ptr [bp-4]
        mov bx, word ptr [bp-8]
        inc word ptr [bp-8]
        inc ax
        push ax
        mov ah, 44h
        int 67h
        or ah, ah
        pop ax
        loope LockBlock_loop
        je short LockBlock_ems_get_pages
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_ems_get_pages:
        mov ah, 41h
        int 67h
        or ah, ah
        je short LockBlock_load_dx
        mov word ptr [bp-2], 0FFEAh
        jmp short LockBlock_done
LockBlock_load_dx:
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
        jae short LoadFontData_do_lock_block
        mov word ptr [bp-2], 0FFFFh
        UFONT_LONGJMP LoadFontData_done_2
LoadFontData_do_lock_block:
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL LockBlock
        cmp ax, 0
        je short LoadFontData_read_font_header
        mov word ptr [bp-2], ax
        UFONT_LONGJMP LoadFontData_done
LoadFontData_read_font_header:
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
LoadFontData_read_bitmap_row:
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
        jae short LoadFontData_bitmap_row_loaded
        mov word ptr [bp-2], 0FFFDh
        UFONT_LONGJMP LoadFontData_done
LoadFontData_bitmap_row_loaded:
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
        je short LoadFontData_next_glyph
        mov dx, ax
        mov cl, 3
        shr ax, cl
        and dx, 7
        je short LoadFontData_byte_count_rounded
        inc ax
LoadFontData_byte_count_rounded:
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
        je short LoadFontData_next_glyph
        dec dx
        je short LoadFontData_store_last_byte
LoadFontData_loop_4:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        mov byte ptr es:[bx], ah
        inc bx
        dec dx
        jne short LoadFontData_loop_4
LoadFontData_store_last_byte:
        mov ah, byte ptr [si]
        mov al, byte ptr [si+1]
        inc si
        shl ax, cl
        and ah, ch
        mov byte ptr es:[bx], ah
        inc bx
LoadFontData_next_glyph:
        inc di
        inc di
        pop cx
        loop LoadFontData_loop_2
        dec word ptr [bp-0Ch]
        je short LoadFontData_all_rows_loaded
        mov word ptr [bp-16h], bx
        mov di, word ptr [bp-14h]
        UFONT_LONGJMP LoadFontData_read_bitmap_row
LoadFontData_all_rows_loaded:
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
        je short LoadFontData_advance_offset_table
        inc ax
LoadFontData_advance_offset_table:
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
        jg short LOADFONT_do_get_available_memory
        mov word ptr [bp-2], 0F82Eh
        UFONT_LONGJMP LOADFONT_done
LOADFONT_do_get_available_memory:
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
        jne short LOADFONT_next
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_next:
        cmp dx, word ptr [bp-6]
        jb short LOADFONT_load_ax
        ja short LOADFONT_outOfMemory
        cmp bx, word ptr [bp-8]
        jbe short LOADFONT_load_ax
LOADFONT_outOfMemory:
        mov word ptr [bp-2], 0FFE6h
        cmp word ptr [bp+0Ah], 0
        jne short LOADFONT_done_2
        mov word ptr [bp-2], 0FFE9h
LOADFONT_done_2:
        jmp short LOADFONT_done
LOADFONT_load_ax:
        mov ax, word ptr [bp+0Ah]
        push ax
        lea ax, [bp-10h]
        push ss
        push ax
        push di
        push si
        UFONT_FARCALL AllocateBlock
        cmp ax, 0
        je short LOADFONT_load_ax_2
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_load_ax_2:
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
        je short LOADFONT_do_register_font
        mov word ptr [bp-2], ax
        jmp short LOADFONT_done
LOADFONT_do_register_font:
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
        jg short CREATEBUILTINFONT_load_ax
        mov word ptr [bp-2], 0F82Eh
        UFONT_LONGJMP CREATEBUILTINFONT_done
CREATEBUILTINFONT_load_ax:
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
        je short CREATEBUILTINFONT_do_lock_block
        mov word ptr [bp-2], ax
        UFONT_LONGJMP CREATEBUILTINFONT_done
CREATEBUILTINFONT_do_lock_block:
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
        jne short CREATEBUILTINFONT_next
CREATEBUILTINFONT_store_bp_6:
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
        UFONT_LONGJMP CREATEBUILTINFONT_copy_data
CREATEBUILTINFONT_next:
        cmp ax, 2
        jne short CREATEBUILTINFONT_next_2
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
        jmp short CREATEBUILTINFONT_copy_data
CREATEBUILTINFONT_next_2:
        cmp ax, 6
        jne short CREATEBUILTINFONT_store_bp_6_2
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
        jmp short CREATEBUILTINFONT_copy_data
CREATEBUILTINFONT_store_bp_6_2:
        UFONT_LONGJMP CREATEBUILTINFONT_store_bp_6
CREATEBUILTINFONT_copy_data:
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
        je short UNLOADFONT_load_di
        mov word ptr [bp-2], ax
        jmp short UNLOADFONT_done
UNLOADFONT_load_di:
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        cmp word ptr es:[di], ax
        je short UNLOADFONT_do_free_block
        mov word ptr [bp-2], 0F82Fh
        jmp short UNLOADFONT_done
UNLOADFONT_do_free_block:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        UFONT_FARCALL FreeBlock
        cmp ax, 0
        je short UNLOADFONT_do_unregister_font
        mov word ptr [bp-2], ax
        jmp short UNLOADFONT_done
UNLOADFONT_do_unregister_font:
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
        jae short SETFONTCOLORS_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTCOLORS_done
SETFONTCOLORS_do_resolve_font_slot:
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
        jae short SETFONTSTYLE_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTSTYLE_done
SETFONTSTYLE_do_resolve_font_slot:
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
SETFONTLAYOUTFLAGS:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTLAYOUTFLAGS_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTLAYOUTFLAGS_done
SETFONTLAYOUTFLAGS_do_resolve_font_slot:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+0Ch], ax
        mov word ptr [bp-2], 0
SETFONTLAYOUTFLAGS_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTFLAGS:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTFLAGS_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTFLAGS_done
SETFONTFLAGS_do_resolve_font_slot:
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
SETFONTFIXEDADVANCE:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTFIXEDADVANCE_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTFIXEDADVANCE_done
SETFONTFIXEDADVANCE_do_resolve_font_slot:
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov di, bx
        mov ax, dx
        mov es, ax
        mov ax, word ptr [bp+6]
        mov word ptr es:[di+14h], ax
        mov word ptr [bp-2], 0
SETFONTFIXEDADVANCE_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 2
SETFONTSPACING:
        UFONT_PROLOGUE 2
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        jae short SETFONTSPACING_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTSPACING_done
SETFONTSPACING_do_resolve_font_slot:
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
        jae short SETFONTYADJUST_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTYADJUST_done
SETFONTYADJUST_do_resolve_font_slot:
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
        jae short SETFONTRENDERMODE_do_resolve_font_slot
        mov word ptr [bp-2], ax
        jmp short SETFONTRENDERMODE_done
SETFONTRENDERMODE_do_resolve_font_slot:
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
        je short DRAWGLYPH_do_g_e_t_a_c_t_i_v_e_f_o_n_t
        UFONT_FARCALL INSTALLDRIVERS
DRAWGLYPH_do_g_e_t_a_c_t_i_v_e_f_o_n_t:
        UFONT_FARCALL GETACTIVEFONT
        cmp ax, 0
        ja short DRAWGLYPH_do_resolve_font_slot
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWGLYPH_done
DRAWGLYPH_do_resolve_font_slot:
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
        je short DRAWGLYPH_load_ax
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWGLYPH_done
DRAWGLYPH_load_ax:
        mov ax, dx
        mov ds, ax
        mov si, bx
        mov bx, word ptr [bp+0Ah]
        cmp bx, word ptr [si+24h]
        jb short DRAWGLYPH_badCharacter
        cmp bx, word ptr [si+26h]
        jbe short DRAWGLYPH_reduce_bx
DRAWGLYPH_badCharacter:
        mov word ptr [bp-2], 0F82Dh
        jmp short DRAWGLYPH_done
DRAWGLYPH_reduce_bx:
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
        jg short DRAWGLYPH_reduce_ax
        mov word ptr [bp-2], 0F82Dh
        jmp short DRAWGLYPH_done
DRAWGLYPH_reduce_ax:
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
        jge short DRAWGLYPH_do_resolve_driver_record
        mov word ptr [bp-2], ax
        jmp short DRAWGLYPH_done
DRAWGLYPH_do_resolve_driver_record:
        push ax
        UFONT_FARCALL ResolveDriverRecord
        cmp ax, 0
        jae short DRAWGLYPH_load_di
        mov word ptr [bp-2], 0FC19h
        jmp short DRAWGLYPH_done
DRAWGLYPH_load_di:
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
        je short CallbackCga4_even_scanline
        add dx, bx
        mov bx, 0E050h
CallbackCga4_even_scanline:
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
        je short CallbackCga4_pixel_byte_aligned
        inc word ptr [bp-0Eh]
CallbackCga4_pixel_byte_aligned:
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
        je short CallbackCga4_all_bits_masked
        cmp ax, 3
        jne short CallbackCga4_next
        UFONT_LONGJMP CallbackCga4_render_mode_alpha
CallbackCga4_next:
        cmp ax, 1
        jne short CallbackCga4_render_mode_other
        UFONT_LONGJMP CallbackCga4_render_mode_xor
CallbackCga4_render_mode_other:
        UFONT_LONGJMP CallbackCga4_render_mode_other_2
CallbackCga4_all_bits_masked:
        cmp cx, 0FF00h
        jne short CallbackCga4_mask_all_bits
        mov cx, word ptr [bp-0Eh]
CallbackCga4_loop_3:
        push di
        push cx
CallbackCga4_loop:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_loop_4:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_loop_4
        test word ptr [bp-30h], 20h
        je short CallbackCga4_start_pixel_loop
        mov ax, dx
        not dx
        and word ptr es:[di], dx
        and ax, word ptr [bp-2Ch]
        xchg ah, al
        or word ptr es:[di], ax
        jmp short CallbackCga4_advance_si
CallbackCga4_start_pixel_loop:
        mov ax, dx
        and ax, word ptr [bp-2Ch]
        not dx
        and dx, word ptr [bp-2Eh]
        or ax, dx
        xchg ah, al
        mov word ptr es:[di], ax
CallbackCga4_advance_si:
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
        jne short CallbackCga4_loop_3
        UFONT_LONGJMP CallbackCga4_do_resolve_font_slot
CallbackCga4_mask_all_bits:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_decrement_ah:
        push di
        push bx
CallbackCga4_loop_5:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_loop_6:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_loop_6
        test word ptr [bp-30h], 20h
        je short CallbackCga4_store_masked_pixel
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
        jmp short CallbackCga4_advance_si_2
CallbackCga4_store_masked_pixel:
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
CallbackCga4_advance_si_2:
        inc si
        inc di
        inc di
        dec bx
        jne short CallbackCga4_loop_5
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        je short CallbackCga4_load_ax
        UFONT_LONGJMP CallbackCga4_decrement_ah
CallbackCga4_load_ax:
        UFONT_LONGJMP CallbackCga4_do_resolve_font_slot
CallbackCga4_render_mode_alpha:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_loop_7:
        push di
        push bx
CallbackCga4_loop_8:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_loop_9:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_loop_9
        test word ptr [bp-30h], 20h
        je short CallbackCga4_prepare_next_pixel
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di+1], ax
        jmp short CallbackCga4_advance_di
CallbackCga4_prepare_next_pixel:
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
CallbackCga4_advance_di:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_loop_8
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_loop_7
        UFONT_LONGJMP CallbackCga4_do_resolve_font_slot
CallbackCga4_render_mode_xor:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_loop_10:
        push di
        push bx
CallbackCga4_loop_11:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_loop_12:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_loop_12
        test word ptr [bp-30h], 20h
        je short CallbackCga4_prepare_next_pixel_2
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        and word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        and word ptr es:[di+1], ax
        jmp short CallbackCga4_advance_di_2
CallbackCga4_prepare_next_pixel_2:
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
CallbackCga4_advance_di_2:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_loop_11
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_loop_10
        jmp short CallbackCga4_do_resolve_font_slot
CallbackCga4_render_mode_other_2:
        mov bx, word ptr [bp-0Eh]
CallbackCga4_loop_13:
        push di
        push bx
CallbackCga4_loop_14:
        mov al, byte ptr [si]
        xor dx, dx
        mov ah, 8
CallbackCga4_loop_15:
        shr al, 1
        rcr dx, 1
        sar dx, 1
        dec ah
        jne short CallbackCga4_loop_15
        test word ptr [bp-30h], 20h
        je short CallbackCga4_prepare_next_pixel_3
        and dx, word ptr [bp-2Ch]
        mov al, dh
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        mov al, dl
        xor ah, ah
        ror ax, cl
        or word ptr es:[di+1], ax
        jmp short CallbackCga4_advance_di_3
CallbackCga4_prepare_next_pixel_3:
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
CallbackCga4_advance_di_3:
        inc di
        inc di
        dec bx
        jne short CallbackCga4_loop_14
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga4_loop_13
        test word ptr [bp-30h], 5
        jne short CallbackCga4_do_resolve_font_slot
        UFONT_LONGJMP CallbackCga4_ok
CallbackCga4_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackCga4_test_final_pixel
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
        je short CallbackCga4_prepare_glyph_end
        add dx, 2000h
CallbackCga4_prepare_glyph_end:
        mov di, dx
        cmp cx, 0FF00h
        jne short CallbackCga4_finish_glyph
        mov cx, word ptr [bp-0Eh]
CallbackCga4_loop_2:
        mov ax, 0FFFFh
        and ax, word ptr [bp-2Ch]
        mov word ptr es:[di], ax
        inc di
        inc di
        loop CallbackCga4_loop_2
        jmp short CallbackCga4_test_final_pixel
CallbackCga4_finish_glyph:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga4_loop_16:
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
        jne short CallbackCga4_loop_16
CallbackCga4_test_final_pixel:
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
        je short CallbackCga2_setup_font_buffer
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
CallbackCga2_setup_font_buffer:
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
        je short CallbackCga2_store_color_bit
        add dx, bx
        mov bx, 0E050h
CallbackCga2_store_color_bit:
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
        je short CallbackCga2_prepare_scanline
        inc word ptr [bp-0Eh]
CallbackCga2_prepare_scanline:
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
        je short CallbackCga2_prepare_glyph_end
        cmp ax, 3
        jne short CallbackCga2_render_mode_xor
        UFONT_LONGJMP CallbackCga2_render_mode_alpha
CallbackCga2_render_mode_xor:
        cmp ax, 1
        jne short CallbackCga2_render_mode_other
        UFONT_LONGJMP CallbackCga2_decrement_bx
CallbackCga2_render_mode_other:
        UFONT_LONGJMP CallbackCga2_render_mode_other_2
CallbackCga2_prepare_glyph_end:
        cmp cx, 0FF00h
        jne short CallbackCga2_all_bits_masked
        mov cx, word ptr [bp-0Eh]
CallbackCga2_loop_3:
        push di
        push cx
CallbackCga2_loop:
        test word ptr [bp-30h], 20h
        je short CallbackCga2_store_byte_pair
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short CallbackCga2_advance_si
CallbackCga2_store_byte_pair:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
CallbackCga2_advance_si:
        inc si
        inc di
        loop CallbackCga2_loop
        pop cx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_loop_3
        UFONT_LONGJMP CallbackCga2_do_resolve_font_slot
CallbackCga2_all_bits_masked:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga2_loop_4:
        push di
        push bx
CallbackCga2_loop_5:
        test word ptr [bp-30h], 20h
        je short CallbackCga2_advance_si_2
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
        jmp short CallbackCga2_advance_si_3
CallbackCga2_advance_si_2:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
CallbackCga2_advance_si_3:
        inc si
        inc di
        dec bx
        jne short CallbackCga2_loop_5
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        add si, word ptr [bp-1Ch]
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_loop_4
        UFONT_LONGJMP CallbackCga2_do_resolve_font_slot
CallbackCga2_render_mode_alpha:
        mov bx, word ptr [bp-0Eh]
CallbackCga2_loop_6:
        push di
        push bx
CallbackCga2_loop_7:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_loop_7
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_loop_6
        jmp short CallbackCga2_do_resolve_font_slot
CallbackCga2_decrement_bx:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
CallbackCga2_loop_8:
        push di
        test bx, bx
        je short CallbackCga2_load_glyph_data
        push bx
CallbackCga2_loop_9:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_loop_9
        pop bx
CallbackCga2_load_glyph_data:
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
        jne short CallbackCga2_loop_8
        jmp short CallbackCga2_do_resolve_font_slot
CallbackCga2_render_mode_other_2:
        mov bx, word ptr [bp-0Eh]
CallbackCga2_loop_10:
        push di
        push bx
CallbackCga2_loop_11:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackCga2_loop_11
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, word ptr [bp-4]
        xor word ptr [bp-4], 0C050h
        dec word ptr [bp-0Ch]
        jne short CallbackCga2_loop_10
        test word ptr [bp-30h], 5
        jne short CallbackCga2_do_resolve_font_slot
        UFONT_LONGJMP CallbackCga2_ok
CallbackCga2_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackCga2_test_final_pixel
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
        je short CallbackCga2_prepare_next_pixel
        add dx, 2000h
CallbackCga2_prepare_next_pixel:
        mov di, dx
        cmp cx, 0FF00h
        jne short CallbackCga2_finish_glyph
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
        jmp short CallbackCga2_test_final_pixel
CallbackCga2_finish_glyph:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackCga2_loop_12:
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
        jne short CallbackCga2_loop_12
CallbackCga2_test_final_pixel:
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
        je short CallbackEgaPlanar_adjust_dx
        cmp word ptr [bp-10h], 64h
        je short CallbackEgaPlanar_adjust_dx_2
        mov cl, 3
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short CallbackEgaPlanar_advance_cl
CallbackEgaPlanar_adjust_dx:
        mov cl, 4
        shl ax, cl
        add dx, ax
        shl ax, 1
        shl ax, 1
        add dx, ax
        jmp short CallbackEgaPlanar_advance_cl
CallbackEgaPlanar_adjust_dx_2:
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        shl ax, 1
        shl ax, 1
        add dx, ax
        shl ax, 1
        add dx, ax
CallbackEgaPlanar_advance_cl:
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
        je short CallbackEgaPlanar_reduce_ax
        inc word ptr [bp-0Eh]
CallbackEgaPlanar_reduce_ax:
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
        je short CallbackEgaPlanar_program_hardware
        jmp short CallbackEgaPlanar_load_bx
CallbackEgaPlanar_program_hardware:
        mov cx, word ptr [bp-0Eh]
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        mov dx, 3CEh
        mov al, 8
CallbackEgaPlanar_loop_4:
        push di
        push cx
CallbackEgaPlanar_loop:
        mov ah, byte ptr [si]
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_advance_si
        not ah
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_advance_si:
        inc si
        inc di
        loop CallbackEgaPlanar_loop
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, word ptr [bp-10h]
        dec word ptr [bp-0Ch]
        jne short CallbackEgaPlanar_loop_4
        UFONT_LONGJMP CallbackEgaPlanar_compute_value
CallbackEgaPlanar_load_bx:
        mov bx, 0FFh
        mov al, ch
        cbw
        cmp word ptr [bp-0Eh], 1
        jne short CallbackEgaPlanar_store_bp_1eh
        mov bl, ch
        mov ah, ch
        xor al, al
CallbackEgaPlanar_store_bp_1eh:
        shl ax, cl
        shl bx, cl
        mov byte ptr [bp-1Eh], ah
        mov byte ptr [bp-20h], al
        mov byte ptr [bp-0Ah], bh
        mov bx, word ptr [bp-0Eh]
        mov dx, 3CEh
        mov al, 8
CallbackEgaPlanar_load_glyph_data:
        push di
        push si
        push bx
        lodsw
        dec si
        test cl, cl
        jne short CallbackEgaPlanar_program_hardware_2
        dec bx
        jne short CallbackEgaPlanar_decrement_bx
        jmp short CallbackEgaPlanar_program_hardware_3
CallbackEgaPlanar_program_hardware_2:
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
        jne short CallbackEgaPlanar_advance_di
        not ah
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_advance_di:
        pop ax
        pop bx
        inc di
        dec bx
CallbackEgaPlanar_decrement_bx:
        dec bx
        jle short CallbackEgaPlanar_program_hardware_3
CallbackEgaPlanar_loop_5:
        push bx
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        xchg ah, al
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_load_glyph_data_2
        not ah
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_load_glyph_data_2:
        pop bx
        inc di
        lodsw
        dec si
        rol ax, cl
        dec bx
        jne short CallbackEgaPlanar_loop_5
CallbackEgaPlanar_program_hardware_3:
        mov bh, byte ptr [bp-2Ch]
        mov bl, byte ptr [bp-2Eh]
        push ax
        xchg ah, al
        and ah, byte ptr [bp-1Eh]
        mov al, 8
        out dx, ax
        and byte ptr es:[di], bh
        test word ptr [bp-30h], 20h
        jne short CallbackEgaPlanar_program_hardware_4
        not ah
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bl
CallbackEgaPlanar_program_hardware_4:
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
        je short CallbackEgaPlanar_compute_value
        UFONT_LONGJMP CallbackEgaPlanar_load_glyph_data
CallbackEgaPlanar_compute_value:
        test word ptr [bp-30h], 5
        jne short CallbackEgaPlanar_do_resolve_font_slot
        UFONT_LONGJMP CallbackEgaPlanar_program_hardware_8
CallbackEgaPlanar_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackEgaPlanar_compute_value_2
        mov ax, word ptr [bp-32h]
        mul word ptr [bp-10h]
        mov di, word ptr [bp-34h]
        add di, ax
        cmp word ptr [bp-0Ah], 0FF00h
        je short CallbackEgaPlanar_program_hardware_5
        jmp short CallbackEgaPlanar_load_cx
CallbackEgaPlanar_program_hardware_5:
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
        jmp short CallbackEgaPlanar_compute_value_2
CallbackEgaPlanar_load_cx:
        mov cx, word ptr [bp-0Eh]
        mov bx, word ptr [bp-0Ah]
        mov bh, byte ptr [bp-2Ch]
        mov dx, 3CEh
        mov al, 8
        mov ah, 0FFh
        test bl, bl
        jne short CallbackEgaPlanar_program_hardware_6
        dec cx
        jne short CallbackEgaPlanar_decrement_cx
        jmp short CallbackEgaPlanar_program_hardware_7
CallbackEgaPlanar_program_hardware_6:
        push ax
        and ah, byte ptr [bp-0Ah]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        inc di
        dec cx
CallbackEgaPlanar_decrement_cx:
        dec cx
        jle short CallbackEgaPlanar_program_hardware_7
CallbackEgaPlanar_loop_3:
        out dx, ax
        and byte ptr es:[di], bh
        inc di
        loop CallbackEgaPlanar_loop_3
CallbackEgaPlanar_program_hardware_7:
        push ax
        and ah, byte ptr [bp-1Eh]
        out dx, ax
        and byte ptr es:[di], bh
        pop ax
        and ah, byte ptr [bp-20h]
        out dx, ax
        and byte ptr es:[di+1], bh
CallbackEgaPlanar_compute_value_2:
        test word ptr [bp-30h], 1
        je short CallbackEgaPlanar_program_hardware_8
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
CallbackEgaPlanar_program_hardware_8:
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
        je short CallbackVga256_reduce_bx
        inc word ptr [bp-0Eh]
CallbackVga256_reduce_bx:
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
        je short CallbackVga256_loop_6
        cmp ax, 3
        je short CallbackVga256_loop_8
        cmp ax, 1
        je short CallbackVga256_loop_10
        UFONT_LONGJMP CallbackVga256_loop_12
CallbackVga256_loop_6:
        mov cx, word ptr [bp-24h]
CallbackVga256_loop_7:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_load_glyph_data
        mov cx, 8
CallbackVga256_load_glyph_data:
        lodsb
        mov ah, al
CallbackVga256_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_advance_di
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_advance_di_2
        mov al, byte ptr [bp-2Eh]
CallbackVga256_advance_di:
        mov byte ptr es:[di], al
CallbackVga256_advance_di_2:
        inc di
        loop CallbackVga256_loop
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_adjust_si
        sub cx, 8
        jmp short CallbackVga256_loop_7
CallbackVga256_adjust_si:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_loop_6
        UFONT_LONGJMP CallbackVga256_compute_value
CallbackVga256_loop_8:
        mov cx, word ptr [bp-24h]
CallbackVga256_loop_9:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_load_glyph_data_2
        mov cx, 8
CallbackVga256_load_glyph_data_2:
        lodsb
        mov ah, al
CallbackVga256_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_advance_di_3
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_advance_di_4
        mov al, byte ptr [bp-2Eh]
CallbackVga256_advance_di_3:
        xor byte ptr es:[di], al
CallbackVga256_advance_di_4:
        inc di
        loop CallbackVga256_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_adjust_si_2
        sub cx, 8
        jmp short CallbackVga256_loop_9
CallbackVga256_adjust_si_2:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_loop_8
        jmp short CallbackVga256_compute_value
CallbackVga256_loop_10:
        mov cx, word ptr [bp-24h]
CallbackVga256_loop_11:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_load_glyph_data_3
        mov cx, 8
CallbackVga256_load_glyph_data_3:
        lodsb
        mov ah, al
CallbackVga256_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_advance_di_5
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_advance_di_6
        mov al, byte ptr [bp-2Eh]
CallbackVga256_advance_di_5:
        and byte ptr es:[di], al
CallbackVga256_advance_di_6:
        inc di
        loop CallbackVga256_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_adjust_si_3
        sub cx, 8
        jmp short CallbackVga256_loop_11
CallbackVga256_adjust_si_3:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_loop_10
        jmp short CallbackVga256_compute_value
CallbackVga256_loop_12:
        mov cx, word ptr [bp-24h]
CallbackVga256_loop_13:
        push cx
        cmp cx, 8
        jbe short CallbackVga256_load_glyph_data_4
        mov cx, 8
CallbackVga256_load_glyph_data_4:
        lodsb
        mov ah, al
CallbackVga256_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackVga256_advance_di_7
        test word ptr [bp-30h], 20h
        jne short CallbackVga256_advance_di_8
        mov al, byte ptr [bp-2Eh]
CallbackVga256_advance_di_7:
        or byte ptr es:[di], al
CallbackVga256_advance_di_8:
        inc di
        loop CallbackVga256_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackVga256_adjust_si_4
        sub cx, 8
        jmp short CallbackVga256_loop_13
CallbackVga256_adjust_si_4:
        add si, dx
        add di, bx
        dec word ptr [bp-0Ch]
        jne short CallbackVga256_loop_12
CallbackVga256_compute_value:
        test word ptr [bp-30h], 5
        jne short CallbackVga256_do_resolve_font_slot
        jmp short CallbackVga256_ok
CallbackVga256_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackVga256_compute_value_2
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
CallbackVga256_compute_value_2:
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
        je short CallbackHercules_reduce_byte
        mov word ptr [bp-8], 0
        mov word ptr [bp-2Ch], 0FFFFh
CallbackHercules_reduce_byte:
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
        je short CallbackHercules_store_bp_0ch
        inc word ptr [bp-0Eh]
CallbackHercules_store_bp_0ch:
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
        je short CallbackHercules_next_2
        cmp ax, 3
        jne short CallbackHercules_next
        UFONT_LONGJMP CallbackHercules_load_glyph_data_2
CallbackHercules_next:
        cmp ax, 1
        jne short CallbackHercules_load_glyph_data
        UFONT_LONGJMP CallbackHercules_decrement_bx
CallbackHercules_load_glyph_data:
        UFONT_LONGJMP CallbackHercules_load_glyph_data_4
CallbackHercules_next_2:
        cmp cx, 0FF00h
        jne short CallbackHercules_load_bx
        mov cx, word ptr [bp-0Eh]
CallbackHercules_loop_3:
        push di
        push cx
CallbackHercules_loop:
        test word ptr [bp-30h], 20h
        je short CallbackHercules_advance_si
        mov al, byte ptr [si]
        mov ah, al
        not ah
        and byte ptr es:[di], ah
        xor al, byte ptr [bp-8]
        and al, byte ptr [si]
        or byte ptr es:[di], al
        jmp short CallbackHercules_advance_si_2
CallbackHercules_advance_si:
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        mov byte ptr es:[di], al
CallbackHercules_advance_si_2:
        inc si
        inc di
        loop CallbackHercules_loop
        pop cx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_decrement_word
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_decrement_word:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_loop_3
        UFONT_LONGJMP CallbackHercules_do_resolve_font_slot
CallbackHercules_load_bx:
        mov bx, word ptr [bp-0Eh]
        mov dx, 0FF00h
        ror dx, cl
CallbackHercules_loop_4:
        push di
        push bx
CallbackHercules_loop_5:
        test word ptr [bp-30h], 20h
        je short CallbackHercules_advance_si_3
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
        jmp short CallbackHercules_advance_si_4
CallbackHercules_advance_si_3:
        and word ptr es:[di], dx
        mov al, byte ptr [si]
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
CallbackHercules_advance_si_4:
        inc si
        inc di
        dec bx
        jne short CallbackHercules_loop_5
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_decrement_word_2
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_decrement_word_2:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_loop_4
        UFONT_LONGJMP CallbackHercules_do_resolve_font_slot
CallbackHercules_load_glyph_data_2:
        mov bx, word ptr [bp-0Eh]
CallbackHercules_loop_6:
        push di
        push bx
CallbackHercules_loop_7:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        xor word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_loop_7
        pop bx
        pop di
        add si, word ptr [bp-1Ch]
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_decrement_word_3
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_decrement_word_3:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_loop_6
        jmp short CallbackHercules_do_resolve_font_slot
CallbackHercules_decrement_bx:
        not ch
        mov bx, word ptr [bp-0Eh]
        dec bx
CallbackHercules_loop_8:
        push di
        test bx, bx
        je short CallbackHercules_load_glyph_data_3
        push bx
CallbackHercules_loop_9:
        lodsb
        xor al, byte ptr [bp-8]
        mov ah, 0FFh
        ror ax, cl
        and word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_loop_9
        pop bx
CallbackHercules_load_glyph_data_3:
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
        jne short CallbackHercules_decrement_word_4
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_decrement_word_4:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_loop_8
        jmp short CallbackHercules_do_resolve_font_slot
CallbackHercules_load_glyph_data_4:
        mov bx, word ptr [bp-0Eh]
CallbackHercules_loop_10:
        push di
        push bx
CallbackHercules_loop_11:
        lodsb
        xor al, byte ptr [bp-8]
        xor ah, ah
        ror ax, cl
        or word ptr es:[di], ax
        inc di
        dec bx
        jne short CallbackHercules_loop_11
        add si, word ptr [bp-1Ch]
        pop bx
        pop di
        add di, 2000h
        dec byte ptr [bp-6]
        jne short CallbackHercules_decrement_word_5
        sub di, 7FA6h
        mov byte ptr [bp-6], 4
CallbackHercules_decrement_word_5:
        dec word ptr [bp-0Ch]
        jne short CallbackHercules_loop_10
        test word ptr [bp-30h], 5
        jne short CallbackHercules_do_resolve_font_slot
        UFONT_LONGJMP CallbackHercules_ok
CallbackHercules_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackHercules_compute_value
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
        jne short CallbackHercules_load_bx_2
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
        jmp short CallbackHercules_compute_value
CallbackHercules_load_bx_2:
        mov bx, word ptr [bp-0Eh]
        mov cx, word ptr [bp-0Ah]
        mov dx, 0FF00h
        ror dx, cl
CallbackHercules_loop_12:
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
        jne short CallbackHercules_loop_12
CallbackHercules_compute_value:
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
        je short CallbackBanked3Cd_store_bp_0ch
        inc word ptr [bp-0Eh]
CallbackBanked3Cd_store_bp_0ch:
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
        je short CallbackBanked3Cd_loop_6
        cmp ax, 3
        jne short CallbackBanked3Cd_next
        UFONT_LONGJMP CallbackBanked3Cd_loop_8
CallbackBanked3Cd_next:
        cmp ax, 1
        jne short CallbackBanked3Cd_load_cx
        UFONT_LONGJMP CallbackBanked3Cd_loop_10
CallbackBanked3Cd_load_cx:
        UFONT_LONGJMP CallbackBanked3Cd_loop_12
CallbackBanked3Cd_loop_6:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_loop_7:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_load_glyph_data
        mov cx, 8
CallbackBanked3Cd_load_glyph_data:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_advance_di
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_advance_di_2
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_advance_di:
        mov byte ptr es:[di], al
CallbackBanked3Cd_advance_di_2:
        inc di
        jne short CallbackBanked3Cd_next_2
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
CallbackBanked3Cd_next_2:
        loop CallbackBanked3Cd_loop
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_adjust_si
        sub cx, 8
        jmp short CallbackBanked3Cd_loop_7
CallbackBanked3Cd_adjust_si:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_decrement_word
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
CallbackBanked3Cd_decrement_word:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_loop_6
        UFONT_LONGJMP CallbackBanked3Cd_compute_value
CallbackBanked3Cd_loop_8:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_loop_9:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_load_glyph_data_2
        mov cx, 8
CallbackBanked3Cd_load_glyph_data_2:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_advance_di_3
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_advance_di_4
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_advance_di_3:
        xor byte ptr es:[di], al
CallbackBanked3Cd_advance_di_4:
        inc di
        jne short CallbackBanked3Cd_next_3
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
CallbackBanked3Cd_next_3:
        loop CallbackBanked3Cd_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_adjust_si_2
        sub cx, 8
        jmp short CallbackBanked3Cd_loop_9
CallbackBanked3Cd_adjust_si_2:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_decrement_word_2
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
CallbackBanked3Cd_decrement_word_2:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_loop_8
        UFONT_LONGJMP CallbackBanked3Cd_compute_value
CallbackBanked3Cd_loop_10:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_loop_11:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_load_glyph_data_3
        mov cx, 8
CallbackBanked3Cd_load_glyph_data_3:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_advance_di_5
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_advance_di_6
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_advance_di_5:
        and byte ptr es:[di], al
CallbackBanked3Cd_advance_di_6:
        inc di
        jne short CallbackBanked3Cd_next_4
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
CallbackBanked3Cd_next_4:
        loop CallbackBanked3Cd_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_adjust_si_3
        sub cx, 8
        jmp short CallbackBanked3Cd_loop_11
CallbackBanked3Cd_adjust_si_3:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_decrement_word_3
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
CallbackBanked3Cd_decrement_word_3:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_loop_10
        jmp short CallbackBanked3Cd_compute_value
CallbackBanked3Cd_loop_12:
        mov cx, word ptr [bp-24h]
CallbackBanked3Cd_loop_13:
        push cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_load_glyph_data_4
        mov cx, 8
CallbackBanked3Cd_load_glyph_data_4:
        lodsb
        mov ah, al
CallbackBanked3Cd_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackBanked3Cd_advance_di_7
        test word ptr [bp-30h], 20h
        jne short CallbackBanked3Cd_advance_di_8
        mov al, byte ptr [bp-2Eh]
CallbackBanked3Cd_advance_di_7:
        or byte ptr es:[di], al
CallbackBanked3Cd_advance_di_8:
        inc di
        jae short CallbackBanked3Cd_next_5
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
CallbackBanked3Cd_next_5:
        loop CallbackBanked3Cd_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackBanked3Cd_adjust_si_4
        sub cx, 8
        jmp short CallbackBanked3Cd_loop_13
CallbackBanked3Cd_adjust_si_4:
        add si, dx
        add di, bx
        jae short CallbackBanked3Cd_decrement_word_4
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
CallbackBanked3Cd_decrement_word_4:
        dec word ptr [bp-0Ch]
        jne short CallbackBanked3Cd_loop_12
CallbackBanked3Cd_compute_value:
        test word ptr [bp-30h], 5
        jne short CallbackBanked3Cd_do_resolve_font_slot
        UFONT_LONGJMP CallbackBanked3Cd_program_hardware
CallbackBanked3Cd_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackBanked3Cd_compute_value_2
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
        jae short CallbackBanked3Cd_next_6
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
CallbackBanked3Cd_next_6:
        loop CallbackBanked3Cd_loop_5
CallbackBanked3Cd_compute_value_2:
        test word ptr [bp-30h], 1
        je short CallbackBanked3Cd_program_hardware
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
CallbackBanked3Cd_program_hardware:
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
        je short CallbackGcReg9Bank_program_hardware
        inc word ptr [bp-0Eh]
CallbackGcReg9Bank_program_hardware:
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
        je short CallbackGcReg9Bank_loop_6
        cmp ax, 3
        je short CallbackGcReg9Bank_loop_8
        cmp ax, 1
        jne short CallbackGcReg9Bank_load_cx
        UFONT_LONGJMP CallbackGcReg9Bank_loop_10
CallbackGcReg9Bank_load_cx:
        UFONT_LONGJMP CallbackGcReg9Bank_loop_12
CallbackGcReg9Bank_loop_6:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_loop_7:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_load_glyph_data
        mov cx, 8
CallbackGcReg9Bank_load_glyph_data:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_copy_data_2
        test word ptr [bp-30h], 20h
        je short CallbackGcReg9Bank_copy_data
        inc di
        jmp short CallbackGcReg9Bank_next
CallbackGcReg9Bank_copy_data:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_copy_data_2:
        stosb
CallbackGcReg9Bank_next:
        loop CallbackGcReg9Bank_loop
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_adjust_si
        sub cx, 8
        jmp short CallbackGcReg9Bank_loop_7
CallbackGcReg9Bank_adjust_si:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_decrement_word
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_decrement_word:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_loop_6
        UFONT_LONGJMP CallbackGcReg9Bank_compute_value
CallbackGcReg9Bank_loop_8:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_loop_9:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_load_glyph_data_2
        mov cx, 8
CallbackGcReg9Bank_load_glyph_data_2:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_advance_di_2
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_advance_di
        jmp short CallbackGcReg9Bank_advance_di_3
CallbackGcReg9Bank_advance_di:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_advance_di_2:
        xor byte ptr es:[di], al
CallbackGcReg9Bank_advance_di_3:
        inc di
        loop CallbackGcReg9Bank_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_adjust_si_2
        sub cx, 8
        jmp short CallbackGcReg9Bank_loop_9
CallbackGcReg9Bank_adjust_si_2:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_decrement_word_2
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_decrement_word_2:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_loop_8
        UFONT_LONGJMP CallbackGcReg9Bank_compute_value
CallbackGcReg9Bank_loop_10:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_loop_11:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_load_glyph_data_3
        mov cx, 8
CallbackGcReg9Bank_load_glyph_data_3:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_advance_di_5
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_advance_di_4
        jmp short CallbackGcReg9Bank_advance_di_6
CallbackGcReg9Bank_advance_di_4:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_advance_di_5:
        and byte ptr es:[di], al
CallbackGcReg9Bank_advance_di_6:
        inc di
        loop CallbackGcReg9Bank_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_adjust_si_3
        sub cx, 8
        jmp short CallbackGcReg9Bank_loop_11
CallbackGcReg9Bank_adjust_si_3:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_decrement_word_3
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_decrement_word_3:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_loop_10
        jmp short CallbackGcReg9Bank_compute_value
CallbackGcReg9Bank_loop_12:
        mov cx, word ptr [bp-24h]
CallbackGcReg9Bank_loop_13:
        push cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_load_glyph_data_4
        mov cx, 8
CallbackGcReg9Bank_load_glyph_data_4:
        lodsb
        mov ah, al
CallbackGcReg9Bank_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackGcReg9Bank_advance_di_8
        test word ptr [bp-30h], 20h
        jne short CallbackGcReg9Bank_advance_di_7
        jmp short CallbackGcReg9Bank_advance_di_9
CallbackGcReg9Bank_advance_di_7:
        mov al, byte ptr [bp-2Eh]
CallbackGcReg9Bank_advance_di_8:
        or byte ptr es:[di], al
CallbackGcReg9Bank_advance_di_9:
        inc di
        loop CallbackGcReg9Bank_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackGcReg9Bank_adjust_si_4
        sub cx, 8
        jmp short CallbackGcReg9Bank_loop_13
CallbackGcReg9Bank_adjust_si_4:
        add si, dx
        add di, bx
        cmp di, 5000h
        jb short CallbackGcReg9Bank_decrement_word_4
        UFONT_FARCALL HelperGcReg9Bank
CallbackGcReg9Bank_decrement_word_4:
        dec word ptr [bp-0Ch]
        jne short CallbackGcReg9Bank_loop_12
CallbackGcReg9Bank_compute_value:
        test word ptr [bp-30h], 5
        jne short CallbackGcReg9Bank_do_resolve_font_slot
        jmp short CallbackGcReg9Bank_ok
CallbackGcReg9Bank_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackGcReg9Bank_compute_value_2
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
CallbackGcReg9Bank_compute_value_2:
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
        je short CallbackTsengBank_program_hardware
        inc word ptr [bp-0Eh]
CallbackTsengBank_program_hardware:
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
        je short CallbackTsengBank_loop_6
        cmp ax, 3
        je short CallbackTsengBank_loop_8
        cmp ax, 1
        jne short CallbackTsengBank_load_cx
        UFONT_LONGJMP CallbackTsengBank_loop_10
CallbackTsengBank_load_cx:
        UFONT_LONGJMP CallbackTsengBank_loop_12
CallbackTsengBank_loop_6:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_loop_7:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_load_glyph_data
        mov cx, 8
CallbackTsengBank_load_glyph_data:
        lodsb
        mov ah, al
CallbackTsengBank_loop:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_advance_di
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_advance_di_2
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_advance_di:
        mov byte ptr es:[di], al
CallbackTsengBank_advance_di_2:
        inc di
        jne short CallbackTsengBank_next
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_next:
        loop CallbackTsengBank_loop
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_adjust_si
        sub cx, 8
        jmp short CallbackTsengBank_loop_7
CallbackTsengBank_adjust_si:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_decrement_word
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_decrement_word:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_loop_6
        UFONT_LONGJMP CallbackTsengBank_compute_value
CallbackTsengBank_loop_8:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_loop_9:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_load_glyph_data_2
        mov cx, 8
CallbackTsengBank_load_glyph_data_2:
        lodsb
        mov ah, al
CallbackTsengBank_loop_2:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_advance_di_3
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_advance_di_4
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_advance_di_3:
        xor byte ptr es:[di], al
CallbackTsengBank_advance_di_4:
        inc di
        jne short CallbackTsengBank_next_2
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_next_2:
        loop CallbackTsengBank_loop_2
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_adjust_si_2
        sub cx, 8
        jmp short CallbackTsengBank_loop_9
CallbackTsengBank_adjust_si_2:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_decrement_word_2
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_decrement_word_2:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_loop_8
        UFONT_LONGJMP CallbackTsengBank_compute_value
CallbackTsengBank_loop_10:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_loop_11:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_load_glyph_data_3
        mov cx, 8
CallbackTsengBank_load_glyph_data_3:
        lodsb
        mov ah, al
CallbackTsengBank_loop_3:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_advance_di_5
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_advance_di_6
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_advance_di_5:
        and byte ptr es:[di], al
CallbackTsengBank_advance_di_6:
        inc di
        jne short CallbackTsengBank_next_3
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_next_3:
        loop CallbackTsengBank_loop_3
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_adjust_si_3
        sub cx, 8
        jmp short CallbackTsengBank_loop_11
CallbackTsengBank_adjust_si_3:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_decrement_word_3
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_decrement_word_3:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_loop_10
        jmp short CallbackTsengBank_compute_value
CallbackTsengBank_loop_12:
        mov cx, word ptr [bp-24h]
CallbackTsengBank_loop_13:
        push cx
        cmp cx, 8
        jbe short CallbackTsengBank_load_glyph_data_4
        mov cx, 8
CallbackTsengBank_load_glyph_data_4:
        lodsb
        mov ah, al
CallbackTsengBank_loop_4:
        mov al, byte ptr [bp-2Ch]
        shl ah, 1
        jb short CallbackTsengBank_advance_di_7
        test word ptr [bp-30h], 20h
        jne short CallbackTsengBank_advance_di_8
        mov al, byte ptr [bp-2Eh]
CallbackTsengBank_advance_di_7:
        or byte ptr es:[di], al
CallbackTsengBank_advance_di_8:
        inc di
        jae short CallbackTsengBank_next_4
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_next_4:
        loop CallbackTsengBank_loop_4
        pop cx
        cmp cx, 8
        jbe short CallbackTsengBank_adjust_si_4
        sub cx, 8
        jmp short CallbackTsengBank_loop_13
CallbackTsengBank_adjust_si_4:
        add si, dx
        add di, bx
        jae short CallbackTsengBank_decrement_word_4
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_decrement_word_4:
        dec word ptr [bp-0Ch]
        jne short CallbackTsengBank_loop_12
CallbackTsengBank_compute_value:
        test word ptr [bp-30h], 5
        jne short CallbackTsengBank_do_resolve_font_slot
        UFONT_LONGJMP CallbackTsengBank_program_hardware_2
CallbackTsengBank_do_resolve_font_slot:
        mov ax, word ptr [bp-28h]
        push ax
        UFONT_FARCALL ResolveFontSlot
        mov si, bx
        mov ax, dx
        mov ds, ax
        test word ptr [bp-30h], 4
        je short CallbackTsengBank_compute_value_2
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
        jae short CallbackTsengBank_next_5
        UFONT_FARCALL HelperTsengBankSwitch
CallbackTsengBank_next_5:
        loop CallbackTsengBank_loop_5
CallbackTsengBank_compute_value_2:
        test word ptr [bp-30h], 1
        je short CallbackTsengBank_program_hardware_2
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
CallbackTsengBank_program_hardware_2:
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
        jae short DRAWSTRING_do_resolve_font_slot
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_do_resolve_font_slot:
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
        jne short DRAWSTRING_next
        mov word ptr [bp-8], 0
DRAWSTRING_next:
        cmp word ptr [U+414h], 1
        jne short DRAWSTRING_do_lock_block
        mov ax, word ptr [U+410h]
        mul word ptr [bp+8]
        mov word ptr [bp+8], ax
        mov ax, word ptr [U+412h]
        mul word ptr [bp+6]
        mov word ptr [bp+6], ax
DRAWSTRING_do_lock_block:
        mov ax, word ptr es:[di+4]
        push ax
        mov ax, word ptr es:[di+2]
        push ax
        UFONT_FARCALL LockBlock
        mov word ptr [bp-4], dx
        mov word ptr [bp-6], bx
        cmp ax, 0
        je short DRAWSTRING_copy_data
        mov word ptr [bp-2], ax
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_copy_data:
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
        ja short DRAWSTRING_store_bp_0ch
        mov word ptr [bp-2], 0
        UFONT_LONGJMP DRAWSTRING_done
DRAWSTRING_store_bp_0ch:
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
        jb short DRAWSTRING_advance_di
        cmp ax, word ptr [si+26h]
        ja short DRAWSTRING_advance_di
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short DRAWSTRING_adjust_word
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
        je short DRAWSTRING_adjust_word
        add ax, word ptr [bp-0Ah]
DRAWSTRING_adjust_word:
        add word ptr [bp-0Eh], ax
DRAWSTRING_advance_di:
        inc di
        loop DRAWSTRING_loop
        mov bx, word ptr [bp-10h]
        cmp bx, 108h
        je short DRAWSTRING_load_ax
        cmp bh, 2
        jne short DRAWSTRING_next_2
        mov ax, word ptr [bp-0Eh]
        shr ax, 1
        sub word ptr [bp+8], ax
        jmp short DRAWSTRING_next_3
DRAWSTRING_next_2:
        cmp bh, 4
        jne short DRAWSTRING_next_3
        mov ax, word ptr [bp-0Eh]
        sub word ptr [bp+8], ax
        jmp short DRAWSTRING_next_3
DRAWSTRING_next_3:
        cmp bl, 1
        jne short DRAWSTRING_next_4
        mov ax, word ptr [si+52h]
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_load_ax
DRAWSTRING_next_4:
        cmp bl, 2
        jne short DRAWSTRING_next_5
        mov ax, word ptr [si+2Ah]
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_load_ax
DRAWSTRING_next_5:
        cmp bl, 4
        jne short DRAWSTRING_load_ax
        mov ax, word ptr [si+52h]
        shr ax, 1
        sub word ptr [bp+6], ax
        jmp short DRAWSTRING_load_ax
DRAWSTRING_load_ax:
        mov ax, word ptr [bp+0Ch]
        mov es, ax
        mov di, word ptr [bp+0Ah]
DRAWSTRING_loop_2:
        mov al, byte ptr es:[di]
        xor ah, ah
        cmp ax, word ptr [si+24h]
        jb short DRAWSTRING_advance_di_2
        cmp ax, word ptr [si+26h]
        ja short DRAWSTRING_advance_di_2
        push ax
        mov ax, word ptr [bp+8]
        push ax
        mov ax, word ptr [bp+6]
        push ax
        UFONT_FARCALL DRAWGLYPH
        test word ptr [bp-12h], 8
        je short DRAWSTRING_load_ax_2
        mov ax, word ptr [si+52h]
        add word ptr [bp+6], ax
        jmp short DRAWSTRING_advance_di_2
DRAWSTRING_load_ax_2:
        mov ax, word ptr [bp-8]
        cmp ax, 0
        jne short DRAWSTRING_adjust_word_2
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
DRAWSTRING_adjust_word_2:
        add word ptr [bp+8], ax
DRAWSTRING_advance_di_2:
        inc di
        dec word ptr [bp-0Ch]
        jne short DRAWSTRING_loop_2
        mov word ptr [bp-2], 0
DRAWSTRING_done:
        mov ax, word ptr [bp-2]
        UFONT_EPILOGUE 8

CODE ends
end
