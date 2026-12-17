; UFONTASM.ASM -- raw assembly fragments for UFONT module 0x150C0.
; Assembled by TASM 2.01 and linked by UFONT.PAS ({$L UFONTASM.OBJ}).
; Relocated external references use TASM symbols for the TP5 U block and
; the public C routines instead of the original absolute segment/offsets.

        NOSMART

        extrn   U:word
        extrn   DRAWGLYPH:far

CODE    segment byte public
        assume  cs:CODE

        public  UFONT_SET_MDA_CRTC_MODE
        public  UFONT_RUN_CALLBACK
        public  UFONT_X86_INT

; =========================================================================
; INT wrapper preserving Turbo C's BP frame across arbitrary register loads.
; C-callable signature: void ufont_x86_int(u8 vec, X86Regs far *r).
; =========================================================================
UFONT_X86_INT:
        push    bp
        mov     bp,sp
        push    si
        push    di
        push    ds
        push    es
        sub     sp,12
        mov     ax,word ptr [bp+6]
        mov     word ptr [bp-10],ax      ; r far offset
        mov     ax,word ptr [bp+8]
        mov     word ptr [bp-12],ax      ; r far segment
        mov     ax,word ptr [bp+10]
        mov     word ptr [bp-14],ax      ; interrupt vector
        mov     ax,bp
        mov     word ptr [bp-20],ax      ; original frame bp (H)
        mov     es,word ptr [bp-12]
        mov     bx,word ptr [bp-10]
        mov     ax,es:[bx+8]
        mov     word ptr [bp-16],ax      ; r->bp
        mov     ax,es:[bx+16]
        mov     word ptr [bp-18],ax      ; r->es
        mov     ax,es:[bx+0]
        mov     cx,es:[bx+4]
        mov     dx,es:[bx+6]
        mov     si,es:[bx+10]
        mov     di,es:[bx+12]
        mov     ds,es:[bx+14]
        mov     bx,es:[bx+2]       ; r->bx (after using bx as r pointer)
        cmp     word ptr [bp-14],0010h
        je      short L_XI10
        cmp     word ptr [bp-14],0021h
        je      short L_XI21
        cmp     word ptr [bp-14],0067h
        je      short L_XI67
        jmp     short L_XI_DONE
L_XI10:
        mov     es,word ptr [bp-18]
        mov     bp,word ptr [bp-16]
        int     10h
        jmp     short L_XI_AFTER
L_XI21:
        mov     es,word ptr [bp-18]
        mov     bp,word ptr [bp-16]
        int     21h
        jmp     short L_XI_AFTER
L_XI67:
        mov     es,word ptr [bp-18]
        mov     bp,word ptr [bp-16]
        int     67h
        jmp     short L_XI_AFTER
L_XI_DONE:
        mov     es,word ptr [bp-18]
        mov     bp,word ptr [bp-16]
L_XI_AFTER:
        push    bp
        push    bx
        push    es
        mov     bp,sp
        mov     es,word ptr [bp+14]
        mov     bx,word ptr [bp+16]
        mov     word ptr es:[bx+0],ax
        mov     ax,word ptr [bp+2]
        mov     word ptr es:[bx+2],ax
        mov     word ptr es:[bx+4],cx
        mov     word ptr es:[bx+6],dx
        mov     ax,word ptr [bp+4]
        mov     word ptr es:[bx+8],ax
        mov     word ptr es:[bx+10],si
        mov     word ptr es:[bx+12],di
        mov     word ptr es:[bx+14],ds
        mov     ax,word ptr [bp+0]
        mov     word ptr es:[bx+16],ax
        pushf
        pop     ax
        mov     word ptr es:[bx+18],ax
        mov     bp,word ptr [bp+6]
        mov     sp,bp
        sub     sp,8
        pop     es
        pop     ds
        pop     di
        pop     si
        pop     bp
        retf    6

; =========================================================================
; 0x150C0:0922 -- SetMdaCrtcMode raw assembly (original 0x922..0x975).
; C-callable shim loads AL and DS then calls the unchanged raw routine.
; =========================================================================
UFONT_SET_MDA_CRTC_MODE:
        push    bp
        mov     bp,sp
        push    ds
        push    es
        push    si
        push    di
        mov     ax,word ptr [bp+6]
        mov     dx,seg U
        mov     ds,dx
        call    far ptr UFONT_MDA_CRTC_MODE_RAW
        pop     di
        pop     si
        pop     es
        pop     ds
        pop     bp
        retf    2

UFONT_MDA_CRTC_MODE_RAW:
        push    ax
        cmp     al,02h
        je      short L_0934
        mov     si,offset U+0C62h
        mov     bx,0720h
        push    bx
        mov     bx,07D0h
        push    bx
        jmp     short L_093F
L_0934:
        mov     si,offset U+0C56h
        mov     bx,0
        push    bx
        mov     bx,4000h
        push    bx
L_093F:
        mov     ah,al
        mov     al,ah
        mov     dx,03B8h
        out     dx,al
        mov     cx,000Ch
        xor     ah,ah
        cld
L_094D:
        mov     al,ah
        mov     dx,03B4h
        out     dx,al
        lodsb
        mov     bl,al
        mov     al,bl
        mov     dx,03B5h
        out     dx,al
        inc     ah
        loop    L_094D
        pop     cx
        mov     ax,0B000h
        mov     es,ax
        xor     di,di
        pop     ax
        rep     stosw
        pop     bx
        add     bl,08h
        mov     al,bl
        mov     dx,03B8h
        out     dx,al
        retf

; =========================================================================
; Callback/frame dispatcher for the original raw rasteriser entry points.
; =========================================================================
UFONT_RUN_CALLBACK:
        push    bp
        mov     bp,sp
        sub     sp,4Ah
        sub     bp,0Ch
        ; preserved app registers go in the original DrawGlyph save slots
        mov     word ptr [bp-3Eh],di
        mov     word ptr [bp-3Ch],si
        mov     word ptr [bp-3Ah],es
        mov     word ptr [bp-38h],ds
        ; callback return frame: [bp]=old bp, [bp+2]/[bp+4]=trampoline
        mov     word ptr [bp],bp
        mov     ax,cs
        mov     word ptr [bp+2],offset UFONT_CALLBACK_TRAMPOLINE
        mov     word ptr [bp+4],ax
        ; ctx far pointer at fakebp+12h/14h; cb_ofs at fakebp+16h
        ; (helper bp was fakebp+0Ch, so C args are at +12h/+14h/+16h)
        mov     es,word ptr [bp+14h]
        mov     bx,word ptr [bp+12h]
        mov     ax,es:[bx+2]
        mov     word ptr [bp+6],ax
        mov     ax,es:[bx]
        mov     word ptr [bp+8],ax
        mov     ax,es:[bx+4]
        mov     word ptr [bp+0Ah],ax
        mov     ax,es:[bx+26]
        mov     word ptr [bp-36h],ax
        mov     ax,es:[bx+22]
        mov     word ptr [bp-32h],ax
        mov     ax,es:[bx+10]
        mov     word ptr [bp-30h],ax
        mov     ax,es:[bx+8]
        mov     word ptr [bp-2Eh],ax
        mov     ax,es:[bx+6]
        mov     word ptr [bp-2Ch],ax
        mov     ax,es:[bx+12]
        mov     word ptr [bp-2Ah],ax
        mov     ax,es:[bx+24]
        mov     word ptr [bp-28h],ax
        mov     ax,es:[bx+14]
        mov     word ptr [bp-24h],ax
        mov     ax,es:[bx+16]
        mov     word ptr [bp-22h],ax
        mov     word ptr [bp-2],0
        mov     si,es:[bx+34]
        mov     di,es:[bx+42]
        mov     dx,es:[bx+44]
        mov     ax,es:[bx+36]
        mov     cx,word ptr [bp+16h]
        mov     ds,ax
        mov     es,dx
        mov     ax,dx
        cmp     cx,191Eh
        jne     short L_CB_TRY2
        jmp     near ptr UFONT_CB_191E
L_CB_TRY2:
        cmp     cx,1CDEh
        jne     short L_CB_TRY3
        jmp     near ptr UFONT_CB_1CDE
L_CB_TRY3:
        cmp     cx,1F7Ch
        jne     short L_CB_TRY4
        jmp     near ptr UFONT_CB_1F7C
L_CB_TRY4:
        cmp     cx,224Eh
        jne     short L_CB_TRY5
        jmp     near ptr UFONT_CB_224E
L_CB_TRY5:
        cmp     cx,2416h
        jne     short L_CB_TRY6
        jmp     near ptr UFONT_CB_2416
L_CB_TRY6:
        cmp     cx,26FDh
        jne     short L_CB_TRY7
        jmp     near ptr UFONT_CB_26FD
L_CB_TRY7:
        cmp     cx,2A29h
        jne     short L_CB_TRY8
        jmp     near ptr UFONT_CB_2A29
L_CB_TRY8:
        cmp     cx,2CD7h
        jne     short L_CB_UNKNOWN
        jmp     near ptr UFONT_CB_2CD7
L_CB_UNKNOWN:
        ; unknown callback: restore and return 0
        mov     word ptr [bp-2],0
        jmp     near ptr UFONT_CALLBACK_TRAMPOLINE

; =========================================================================
; 0x150C0:019D -- ResolveFontSlot ABI used by the raw callbacks.
; Returns AX=status, DX:BX=far pointer to slot record.
; =========================================================================
UFONT_RESOLVE_FONT_SLOT_ABI:
        push    bp
        mov     bp,sp
        mov     ax,word ptr [bp+6]
        cmp     ax,0032h
        ja      short L_RS_BAD
        mov     cx,ax
        shl     ax,1
        add     ax,cx
        shl     ax,1
        shl     ax,1
        shl     ax,1
        mov     bx,ax
        add     bx,offset U+41Eh
        mov     dx,seg U
        xor     ax,ax
        pop     bp
        retf    2
L_RS_BAD:
        mov     ax,0F82Fh
        pop     bp
        retf    2

UFONT_CALLBACK_TRAMPOLINE:
        pop     bp
        retf    6

; =========================================================================
; Original raw rasteriser callbacks (0x191E..0x2FDA), byte-for-byte
; instruction sequences with relocated branches/data/calls.
; =========================================================================
UFONT_CB_191E:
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
        jmp near ptr L_1AD6
L_19D9:
        cmp ax, 1
        jne short L_19E1
        jmp near ptr L_1B43
L_19E1:
        jmp near ptr L_1BAF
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
        jmp near ptr L_1C23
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
        jmp near ptr L_1A45
L_1AD3:
        jmp near ptr L_1C23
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
        jmp near ptr L_1C23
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
        jmp near ptr L_1CCC
L_1C23:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_CB_1CDE:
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
        jmp near ptr L_1E31
L_1D8B:
        cmp ax, 1
        jne short L_1D93
        jmp near ptr L_1E59
L_1D93:
        jmp near ptr L_1E95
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
        jmp near ptr L_1EC5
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
        jmp near ptr L_1EC5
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
        jmp near ptr L_1F6A
L_1EC5:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_CB_1F7C:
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
        jmp near ptr L_2170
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
        jmp near ptr L_20C4
L_2170:
        test word ptr [bp-30h], 5
        jne short L_217A
        jmp near ptr L_221D
L_217A:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_CB_224E:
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
        jmp near ptr L_2369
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
        jmp near ptr L_23A3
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
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_CB_2416:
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
        jmp near ptr L_2584
L_24CC:
        cmp ax, 1
        jne short L_24D4
        jmp near ptr L_25B5
L_24D4:
        jmp near ptr L_25FA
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
        jmp near ptr L_2633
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
        jmp near ptr L_2633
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
        jmp near ptr L_26EB
L_2633:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_CB_26FD:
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
        jmp near ptr L_27F6
L_2776:
        cmp ax, 1
        jne short L_277E
        jmp near ptr L_286B
L_277E:
        jmp near ptr L_28DF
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
        jmp near ptr L_2951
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
        jmp near ptr L_2951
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
        jmp near ptr L_29EA
L_295B:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_HELPER_2A10:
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
UFONT_CB_2A29:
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
        jmp near ptr L_2B52
L_2ABD:
        jmp near ptr L_2B9B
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
        call far ptr UFONT_HELPER_2A10
L_2B00:
        dec word ptr [bp-0Ch]
        jne short L_2AC0
        jmp near ptr L_2BE2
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
        call far ptr UFONT_HELPER_2A10
L_2B4A:
        dec word ptr [bp-0Ch]
        jne short L_2B08
        jmp near ptr L_2BE2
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
        call far ptr UFONT_HELPER_2A10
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
        call far ptr UFONT_HELPER_2A10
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
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr DRAWGLYPH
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
UFONT_HELPER_2C87:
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
UFONT_CB_2CD7:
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
        jmp near ptr L_2E2B
L_2D92:
        jmp near ptr L_2E75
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr UFONT_HELPER_2C87
L_2DD8:
        dec word ptr [bp-0Ch]
        jne short L_2D95
        jmp near ptr L_2EBD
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr UFONT_HELPER_2C87
L_2E23:
        dec word ptr [bp-0Ch]
        jne short L_2DE0
        jmp near ptr L_2EBD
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr UFONT_HELPER_2C87
L_2EB8:
        dec word ptr [bp-0Ch]
        jne short L_2E75
L_2EBD:
        test word ptr [bp-30h], 5
        jne short L_2EC7
        jmp near ptr L_2F78
L_2EC7:
        mov ax, word ptr [bp-28h]
        push ax
        call far ptr UFONT_RESOLVE_FONT_SLOT_ABI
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
        call far ptr UFONT_HELPER_2C87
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
        call far ptr DRAWGLYPH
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

CODE ends
end