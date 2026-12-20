; UMEM.ASM -- low-level DOS interrupt/path helper object linked by UMEM.PAS.
; Original module at image base 0x1ce10 (0x94 bytes), rebuilt with
; Turbo C-compatible code generation and Pascal callee-cleanup returns.
CODE    segment byte public
        assume  cs:CODE
        public  GETINTERRUPTVECTOR
        public  SETINTERRUPTVECTOR
        public  RESOLVEFILEPATH

GETINTERRUPTVECTOR:
        push    bp
        mov     bp,sp
        mov     al,byte ptr [bp+0Ah]
        mov     ah,35h
        int     21h
        mov     ax,es
        les     di,dword ptr [bp+6]
        cld
        xchg    bx,ax
        stosw
        xchg    bx,ax
        stosw
        pop     bp
        retf    6

SETINTERRUPTVECTOR:
        push    bp
        mov     bp,sp
        push    ds
        lds     dx,dword ptr [bp+6]
        mov     al,byte ptr [bp+0Ah]
        mov     ah,25h
        int     21h
        pop     ds
        pop     bp
        retf    6

RESOLVEFILEPATH:
        push    bp
        mov     bp,sp
        push    ds
        cld
        lds     si,dword ptr [bp+6]
        lodsb
        mov     bl,al
        xor     bh,bh
        add     bx,si
        les     di,dword ptr [bp+0Eh]
        inc     di
RESOLVEFILEPATH_retry:
        push    si
        push    ds
        lds     si,dword ptr [bp+0Ah]
        lodsb
        mov     cl,al
        xor     ch,ch
        rep     movsb
        xor     al,al
        stosb
        dec     di
        mov     ax,4300h
        lds     dx,dword ptr [bp+0Eh]
        inc     dx
        int     21h
        pop     ds
        pop     si
        jb      short RESOLVEFILEPATH_after_attr_fail
        test    cx,18h
        je      short RESOLVEFILEPATH_found
RESOLVEFILEPATH_after_attr_fail:
        les     di,dword ptr [bp+0Eh]
        inc     di
        cmp     si,bx
        je      short RESOLVEFILEPATH_found
        xor     al,al
RESOLVEFILEPATH_copy_loop:
        mov     ah,al
        lodsb
        cmp     al,';'
        je      short RESOLVEFILEPATH_sep
        stosb
        cmp     si,bx
        jne     short RESOLVEFILEPATH_copy_loop
RESOLVEFILEPATH_sep:
        cmp     ah,':'
        je      short RESOLVEFILEPATH_retry
        cmp     ah,'\'
        je      short RESOLVEFILEPATH_retry
        mov     al,'\'
        stosb
        jmp     short RESOLVEFILEPATH_retry
RESOLVEFILEPATH_found:
        mov     ax,di
        les     di,dword ptr [bp+0Eh]
        sub     ax,di
        dec     ax
        stosb
        pop     ds
        pop     bp
        retf    8
CODE    ends
        end
