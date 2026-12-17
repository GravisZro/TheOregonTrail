/*
 * UFONT.C -- reconstruction of original image module 0x150C0..0x182DF.
 *
 * The original module is the Genus Microprogramming font (GFT) loader and
 * rasteriser glue used by The Oregon Trail v2.0.  It was compiled with
 * Turbo C 2.01 (Turbo C 2.0 is code-generation-identical for this module) and
 * linked into a Turbo Pascal unit via the Borland C/Pascal (`{$L}`)
 * interface, using the Pascal calling convention and TP-compatible segment
 * names.  It was written as a C/assembly hybrid:
 *   - most entry points use a 16-bit C far-call prologue that saves
 *     DS/ES/SI/DI and sets DS to the game's data segment (0x3241);
 *   - the per-video-mode glyph rasterisers are assembly fragments which
 *     tail-jump from DrawGlyph and share its BP stack frame;
 *   - DOS file services (INT 21h), EMS services (INT 67h), BIOS video and
 *     font services (INT 10h), and direct VGA/EGA/Hercules/CGA port I/O are
 *     used throughout.
 *
 * This file reconstructs every function/block in the original module in
 * original order, including the hidden functions that the recursive
 * disassembler did not follow (they are only reached through the font-mode
 * callback table):
 *
 *   0x0000 unit init wrapper           0x000B Initialize
 *   0x0043 GetCurrentMode              0x0072 SetDisplayMode
 *   0x010A ResolveDriverRecord         0x0162 GetVersionString
 *   0x019D ResolveFontSlot             0x01E8 SetPage
 *   0x0237 InitLibrary                 0x0922 SetMdaCrtcMode
 *   0x0976 SetVideoControl             0x09AB SelectFont
 *   0x09F7 GetActiveFont               0x0A26 CopyFontRecord
 *   0x0A6E FindFreeFontSlot            0x0AAD RegisterFont
 *   0x0B3F CloneFontSlot               0x0BA8 UnregisterFont
 *   0x0BE7 CheckEmsDriver              0x0C44 CalcFontFileSize
 *   0x0D3D GetAvailableMemory          0x0D98 AllocateBlock
 *   0x0E55 FreeBlock                   0x0EA4 LockBlock
 *   0x0F32 LoadFontData                0x1155 LoadFont
 *   0x1226 CreateBuiltinFont           0x13BE UnloadFont
 *   0x1427 SetFontColors               0x1471 SetFontStyle
 *   0x14BB SetFontField0C              0x14FE SetFontFlags
 *   0x1541 SetFontField14              0x1584 SetFontSpacing
 *   0x15C7 SetFontYAdjust              0x160A SetFontRenderMode
 *   0x164D DrawGlyph                   0x174A InstallDrivers
 *   0x191E callback mode 0 (CGA 4col)  0x1CDE callback mode 1 (CGA 2col)
 *   0x1F7C callback EGA/VGA planar     0x224E callback VGA 256 colour
 *   0x2416 callback Hercules mono      0x26FD callback banked 3CDh 256
 *   0x2A10 helper (GC reg 9 bank +5)   0x2A29 callback GC-reg9 banked 256
 *   0x2C87 helper (Tseng bank switch)  0x2CD7 callback Tseng banked 256
 *   0x2FDB SetFontScale                0x301F DrawString
 *
 * Data-segment layout of this unit (original DS offsets):
 *   0x189E u16 current_mode
 *   0x18A0 u16 display_active
 *   0x18A2 u16 current_page
 *   0x18A4 u8  ems_signature[8] ("EMMXXXX0")
 *   0x18AE u8  font_buffer[0x400] (GFT row scratch / header scratch)
 *   0x1CAE u16 scale_x
 *   0x1CB0 u16 scale_y
 *   0x1CB2 u16 aspect_active
 *   0x1CB4 u8  color_table[4] (00 55 AA FF, CGA colour expansion)
 *   0x1CB8 u16 active_font_handle
 *   0x1CBA u8  drivers_installed
 *   0x1CBC TSlotRec font_slots[51] (0x18 bytes each, ends 0x2184)
 *   0x2184 TDriverRec mode_table[22] (0x28 bytes each, ends 0x24F4)
 *   0x24F4 u8  crtc_table_a[12]
 *   0x2500 u8  crtc_table_b[12]
 *
 * Build for Turbo Pascal 5.0 with Turbo C 2.01 and TASM 2.01:
 *
 *   TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB \
 *       -DUFONT_REAL_DOS -c UFONT.C
 *   TPC UFONT.PAS
 *
 * UFONT.PAS supplies the TP unit-init stub and the private data block U;
 * this object has no C data segment, group record, or unresolved Turbo C
 * runtime helpers.  Wrapped functions emit the original ABI wrapper around
 * their C bodies with UFONT_ENTER()/UFONT_LEAVE(): push ds/es/si/di, load
 * DS with seg U, and restore them on return; stack-local pointer/out
 * parameters are far pointers (SS:offset).  By default (without __TURBOC__)
 * the file also builds with a portable host simulation for syntax checking.
 */

#ifdef __TURBOC__
#include <stddef.h>
#include <string.h>
typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef signed short   s16;
typedef unsigned long  u32;
typedef signed long    s32;
#define UFONT_INLINE static
#ifndef offsetof
#define offsetof(type, member) ((size_t)(&(((type *)0)->member)))
#endif
#else
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
#define UFONT_INLINE static inline
#endif

#if defined(__GNUC__) || defined(__clang__)
#define UFONT_PACKED __attribute__((packed))
#else
#define UFONT_PACKED
#endif

#ifdef __TURBOC__
#define UFONT_FAR far
#define UFONT_ENTER() \
    asm db 30; \
    asm db 6; \
    asm db 86; \
    asm db 87; \
    asm mov ax, seg U; \
    asm mov ds, ax
#define UFONT_LEAVE() \
    asm db 95; \
    asm db 94; \
    asm db 7; \
    asm db 31
#else
#define UFONT_FAR
#define UFONT_ENTER() ((void)0)
#define UFONT_LEAVE() ((void)0)
#endif

/* Error codes used by the original module. */
#define UFONT_ERR_INVALID_MODE     (-6)     /* 0xFFFA */
#define UFONT_ERR_INVALID_PAGE     (-8)     /* 0xFFF8 */
#define UFONT_ERR_INVALID_ARG      (-7)     /* 0xFFF9 */
#define UFONT_ERR_NO_EMS_DRIVER    (-21)    /* 0xFFEB */
#define UFONT_ERR_EMS_STATUS       (-22)    /* 0xFFEA */
#define UFONT_ERR_EMS_NO_PAGES     (-23)    /* 0xFFE9 */
#define UFONT_ERR_INVALID_MEM_MODE (-24)    /* 0xFFE8 */
#define UFONT_ERR_FREE_FAILED      (-25)    /* 0xFFE7 */
#define UFONT_ERR_OUT_OF_MEMORY    (-26)    /* 0xFFE6 */
#define UFONT_ERR_FONT_RANGE       (-999)   /* 0xFC19 */
#define UFONT_ERR_BAD_FONT_OBJECT  (-2001)  /* 0xF82F */
#define UFONT_ERR_NO_FONT_SLOT     (-2002)  /* 0xF82E */
#define UFONT_ERR_BAD_CHAR         (-2003)  /* 0xF82D */
#define UFONT_ERR_FILE_READ        (-2000)  /* 0xF830 */
#define UFONT_ERR_READ_ROW         (-3)     /* 0xFFFD */

/* Font object slot at DS:0x1CBC, size 0x18. */
typedef struct UFONT_PACKED {
    u16 slot;        /* +0x00 */
    u16 mem_ofs;     /* +0x02 */
    u16 mem_seg;     /* +0x04 */
    u16 attr06;      /* +0x06 */
    u16 color_fg;    /* +0x08 */
    u16 color_bg;    /* +0x0A */
    u16 field_0c;    /* +0x0C */
    u16 flags;       /* +0x0E */
    u16 style;       /* +0x10 */
    u16 y_adjust;    /* +0x12 */
    u16 field_14;    /* +0x14 */
    u16 spacing;     /* +0x16 */
} TSlotRec;

/* Display mode record at DS:0x2184, size 0x28. */
typedef struct UFONT_PACKED {
    u8  index_byte;          /* +0x00 */
    u8  reserved[0x15];      /* +0x01..+0x15 */
    u8  video_mode;          /* +0x16 */
    u8  field_17;            /* +0x17 */
    u16 width;               /* +0x18 */
    u16 height;              /* +0x1A */
    u8  bits_per_pixel;      /* +0x1C */
    u8  pages;               /* +0x1D */
    u16 video_seg;           /* +0x1E */
    u16 page_size;           /* +0x20 */
    u16 mode_kind;           /* +0x22 */
    u16 callback_ofs;        /* +0x24 */
    u16 callback_seg;        /* +0x26 */
} TDriverRec;

/* Memory-block handle stored as two 16-bit words (offset, segment). */
typedef struct UFONT_PACKED {
    u16 ofs;
    u16 seg;
} TMemHandle;

/* Real-mode far pointer.  Field order matches a 16-bit far pointer
   (offset in the low word, segment in the high word). */
typedef struct UFONT_PACKED {
    u16 off;
    u16 seg;
} FarPtr;

/* Complete private data area of the unit, laid out like DS:0x189E..0x250B. */
typedef struct UFONT_PACKED {
    u16       current_mode;         /* DS:0x189E */
    u16       display_active;       /* DS:0x18A0 */
    u16       current_page;         /* DS:0x18A2 */
    u8        ems_signature[8];     /* DS:0x18A4 */
    u8        pad_18ac[2];          /* DS:0x18AC */
    u8        font_buffer[0x400];   /* DS:0x18AE */
    u16       scale_x;              /* DS:0x1CAE */
    u16       scale_y;              /* DS:0x1CB0 */
    u16       aspect_active;        /* DS:0x1CB2 */
    u8        color_table[4];       /* DS:0x1CB4 */
    u16       active_font_handle;   /* DS:0x1CB8 */
    u8        drivers_installed;    /* DS:0x1CBA */
    u8        pad_1cbb;             /* DS:0x1CBB */
    TSlotRec  font_slots[0x33];     /* DS:0x1CBC (51 * 0x18 = 0x4C8) */
    TDriverRec mode_table[0x16];    /* DS:0x2184 (22 * 0x28 = 0x370) */
    u8        crtc_table_a[12];     /* DS:0x24F4 */
    u8        crtc_table_b[12];     /* DS:0x2500 */
} UFontData;

#ifdef __TURBOC__
/* Storage is declared by the Turbo Pascal UFONT unit stub so TP5 can link
   the object without a C data segment or group record. */
extern UFontData U;
#else
static UFontData U;
#endif

/* Compile-time layout checks (C89-compatible typedef trick). */
typedef char ufont_assert_slot_size[(sizeof(TSlotRec) == 0x18) ? 1 : -1];
typedef char ufont_assert_driver_size[(sizeof(TDriverRec) == 0x28) ? 1 : -1];
typedef char ufont_assert_handle_size[(sizeof(TMemHandle) == 4) ? 1 : -1];
typedef char ufont_assert_farptr_size[(sizeof(FarPtr) == 4) ? 1 : -1];
typedef char ufont_assert_data_size[(sizeof(UFontData) == 0xC6E) ? 1 : -1];
typedef char ufont_assert_offs_slots[(offsetof(UFontData, font_slots) == 0x41E) ? 1 : -1];
typedef char ufont_assert_offs_modes[(offsetof(UFontData, mode_table) == 0x8E6) ? 1 : -1];
typedef char ufont_assert_offs_crtca[(offsetof(UFontData, crtc_table_a) == 0xC56) ? 1 : -1];
typedef char ufont_assert_offs_crtcb[(offsetof(UFontData, crtc_table_b) == 0xC62) ? 1 : -1];

/* Constant bytes emitted as code, not as a C data segment, so TP5 can link
   the object (TPC cannot merge Turbo C data segments/groups). */
static u8 version_byte(u16 i)
{
    switch (i) {
    case 0: return (u8)'1';
    case 1: return (u8)'.';
    case 2: return (u8)'0';
    case 3: return (u8)'1';
    default: return 0;
    }
}

static u8 ems_byte(u16 i)
{
    switch (i) {
    case 0: return (u8)'E';
    case 1: return (u8)'M';
    case 2: return (u8)'M';
    case 3: return (u8)'X';
    case 4: return (u8)'X';
    case 5: return (u8)'X';
    case 6: return (u8)'X';
    case 7: return (u8)'0';
    default: return 0;
    }
}

static u8 color_init_byte(u16 i)
{
    switch (i) {
    case 0: return 0x00;
    case 1: return 0x55;
    case 2: return 0xAA;
    default: return 0xFF;
    }
}

static u8 crtc_a_byte(u16 i)
{
    switch (i) {
    case 0: return 0x35; case 1: return 0x2D; case 2: return 0x2E;
    case 3: return 0x07; case 4: return 0x5B; case 5: return 0x02;
    case 6: return 0x57; case 7: return 0x57; case 8: return 0x02;
    case 9: return 0x03; case 10: return 0x00; default: return 0x00;
    }
}

static u8 crtc_b_byte(u16 i)
{
    switch (i) {
    case 0: return 0x61; case 1: return 0x50; case 2: return 0x52;
    case 3: return 0x0F; case 4: return 0x19; case 5: return 0x06;
    case 6: return 0x19; case 7: return 0x19; case 8: return 0x02;
    case 9: return 0x0D; case 10: return 0x0B; default: return 0x0C;
    }
}

/* =========================================================================
 * 16-bit real-mode hardware / DOS wrappers.
 * ========================================================================= */

typedef struct {
    u16 ax, bx, cx, dx;
    u16 bp, si, di;
    u16 ds, es;
    u16 flags;
} X86Regs;

#define REG_AH(r) ((u8)(((r).ax) >> 8))
#define REG_AL(r) ((u8)(((r).ax) & 0xFF))
#define REG_CF(r) ((r).flags & 1)

UFONT_INLINE FarPtr make_far(u16 seg, u16 off)
{
    FarPtr p;
    p.off = off;
    p.seg = seg;
    return p;
}

/* 32-bit arithmetic helpers built from 16-bit operations so Turbo C does not
   emit unresolved LX*@ runtime-library calls into the Pascal object. */
typedef union {
    u32 l;
    struct { u16 lo; u16 hi; } w;
} UFontU32;

static u32 ufont_mul16(u16 a, u16 b)
{
    UFontU32 r;
    u16 al = (u16)(a & 0xFF);
    u16 ah = (u16)(a >> 8);
    u16 bl = (u16)(b & 0xFF);
    u16 bh = (u16)(b >> 8);
    u16 p0 = (u16)(al * bl);
    u16 p1 = (u16)(al * bh);
    u16 p2 = (u16)(ah * bl);
    u16 p3 = (u16)(ah * bh);
    u16 mid = (u16)((p1 & 0xFF) + (p2 & 0xFF));
    u16 lo = (u16)(p0 + (u16)(mid << 8));
    u16 carry = (u16)(lo < p0);
    r.w.lo = lo;
    r.w.hi = (u16)((p1 >> 8) + (p2 >> 8) + p3 + (mid >> 8) + carry);
    return r.l;
}

static u32 ufont_add32_u16(u32 v, u16 x)
{
    UFontU32 r;
    u16 oldlo;
    r.l = v;
    oldlo = r.w.lo;
    r.w.lo = (u16)(oldlo + x);
    if (r.w.lo < oldlo)
        r.w.hi++;
    return r.l;
}

static u32 ufont_shl_u16(u16 v, u16 n)
{
    UFontU32 r;
    if (n == 0) {
        r.w.lo = v;
        r.w.hi = 0;
    } else {
        r.w.lo = (u16)(v << n);
        r.w.hi = (u16)(v >> (16 - n));
    }
    return r.l;
}

static u16 ufont_hi16(u32 v)
{
    UFontU32 r;
    r.l = v;
    return r.w.hi;
}

static u16 ufont_lo16(u32 v)
{
    UFontU32 r;
    r.l = v;
    return r.w.lo;
}

static void ufont_zero(void UFONT_FAR *p, u16 n)
{
    u8 UFONT_FAR *q = (u8 UFONT_FAR *)p;
    while (n != 0) {
        *q++ = 0;
        n--;
    }
}

static void ufont_copy_slot(TSlotRec UFONT_FAR *dst, const TSlotRec UFONT_FAR *src)
{
    u8 UFONT_FAR *d = (u8 UFONT_FAR *)dst;
    const u8 UFONT_FAR *s = (const u8 UFONT_FAR *)src;
    u16 i;
    for (i = 0; i < 0x18; i++)
        d[i] = s[i];
}

#ifdef UFONT_REAL_DOS

#include <dos.h>
#include <conio.h>

static u8 mem_rd8(FarPtr p, u16 off)
{
    u8 far *q = (u8 far *)MK_FP(p.seg, (u16)(p.off + off));
    return *q;
}

static u16 mem_rd16(FarPtr p, u16 off)
{
    u16 far *q = (u16 far *)MK_FP(p.seg, (u16)(p.off + off));
    return *q;
}

static void mem_wr8(FarPtr p, u16 off, u8 v)
{
    u8 far *q = (u8 far *)MK_FP(p.seg, (u16)(p.off + off));
    *q = v;
}

static void mem_wr16(FarPtr p, u16 off, u16 v)
{
    u16 far *q = (u16 far *)MK_FP(p.seg, (u16)(p.off + off));
    *q = v;
}

static u8 port_in8(u16 port)
{
    _DX = port;
    asm in al, dx;
    return (u8)_AL;
}

static void port_out8(u16 port, u8 v)
{
    _DX = port;
    _AL = v;
    asm out dx, al;
}

static void port_out16(u16 port, u16 v)
{
    _DX = port;
    _AX = v;
    asm out dx, ax;
}

static void x86_int(u8 vec, X86Regs UFONT_FAR *r)
{
    /* Borland / Turbo C pseudoregister interface. */
    _AX = r->ax; _BX = r->bx; _CX = r->cx; _DX = r->dx;
    _SI = r->si; _DI = r->di; _BP = r->bp;
    _DS = r->ds; _ES = r->es;
    geninterrupt(vec);
    r->ax = _AX; r->bx = _BX; r->cx = _CX; r->dx = _DX;
    r->si = _SI; r->di = _DI; r->bp = _BP;
    r->ds = _DS; r->es = _ES;
    r->flags = _FLAGS;
}

/* Far pointer to a C object in the real-mode program's data/stack segment. */
static FarPtr farptr_of(const void UFONT_FAR *ptr)
{
    return make_far((u16)FP_SEG(ptr), (u16)FP_OFF(ptr));
}

#else /* portable host build: simulated flat 1 MiB address space and ports */

static u8 g_sim_memory[0x100000];
static u8 g_sim_ports[0x10000];

static u32 sim_linear(FarPtr p, u16 off)
{
    return ((((u32)p.seg) << 4) + (u32)p.off + (u32)off) & 0xFFFFFUL;
}

static u8 mem_rd8(FarPtr p, u16 off)
{
    return g_sim_memory[sim_linear(p, off)];
}

static u16 mem_rd16(FarPtr p, u16 off)
{
    u32 a = sim_linear(p, off);
    return (u16)((u16)g_sim_memory[a] |
                 ((u16)g_sim_memory[(a + 1) & 0xFFFFFUL] << 8));
}

static void mem_wr8(FarPtr p, u16 off, u8 v)
{
    g_sim_memory[sim_linear(p, off)] = v;
}

static void mem_wr16(FarPtr p, u16 off, u16 v)
{
    u32 a = sim_linear(p, off);
    g_sim_memory[a] = (u8)(v & 0xFF);
    g_sim_memory[(a + 1) & 0xFFFFFUL] = (u8)(v >> 8);
}

static u8 port_in8(u16 port)
{
    return g_sim_ports[port];
}

static void port_out8(u16 port, u8 v)
{
    g_sim_ports[port] = v;
}

static void port_out16(u16 port, u16 v)
{
    g_sim_ports[port] = (u8)(v & 0xFF);
    g_sim_ports[(u16)(port + 1)] = (u8)(v >> 8);
}

static void x86_int(u8 vec, X86Regs UFONT_FAR *r)
{
    /* Host compile-check fallback: do not execute real DOS/BIOS calls.
       Preserve the error-return convention by setting CF for services that
       the reconstruction treats as fallible.  INT 10h mode queries return a
       harmless default mode. */
    if (vec == 0x10) {
        if ((r->ax & 0xFF00) == 0x0F00) {
            r->ax = (u16)((r->ax & 0xFF00) | 0x0003);
        }
        return;
    }
    r->flags |= 1;  /* CF = 1 for unsupported host interrupt */
}

static FarPtr farptr_of(const void UFONT_FAR *ptr)
{
    /* Host stub; file/DOS paths are not executed in the compile-check
       build.  The real-mode branch maps this to FP_SEG:FP_OFF. */
    (void)ptr;
    return make_far(0, 0);
}

#endif /* UFONT_REAL_DOS */

/* Block-relative memory helpers (base is the locked font block). */
static u8 block_rd8(FarPtr base, u16 off)       { return mem_rd8(base, off); }
static u16 block_rd16(FarPtr base, u16 off)     { return mem_rd16(base, off); }
static void block_wr8(FarPtr base, u16 off, u8 v){ mem_wr8(base, off, v); }
static void block_wr16(FarPtr base, u16 off, u16 v){ mem_wr16(base, off, v); }

/* Copy a Pascal string (length byte + chars) from a far pointer into a
   NUL-terminated local buffer, exactly like the original rep-movsb copies. */
static u16 copy_pascal_name(FarPtr src, char UFONT_FAR *dst, u16 max_len)
{
    u16 len = mem_rd8(src, 0);
    u16 i;
    if (len > max_len)
        len = max_len;
    for (i = 0; i < len; i++)
        dst[i] = (char)mem_rd8(src, (u16)(1 + i));
    dst[len] = '\0';
    return len;
}

/* =========================================================================
 * Pixel rasteriser context (the shared BP frame locals of original 0x164D
 * and the mode callbacks).
 * ========================================================================= */
typedef struct {
    u16 x;                      /* [bp+8] */
    u16 y;                      /* [bp+6] */
    u16 ch;                     /* [bp+0xA] */
    u16 fg_word;                /* [bp-0x2C] */
    u16 bg_word;                /* [bp-0x2E] */
    u16 flags;                  /* [bp-0x30] */
    u16 style;                  /* [bp-0x2A] */
    u16 width_bits;             /* [bp-0x24] */
    u16 bitmap_ofs;             /* [bp-0x22] */
    FarPtr bitmap;              /* [bp-0x22] + DS from [bp-0x28] block +0x4E */
    u16 height_offset;          /* [bp-0x32] */
    u16 slot;                   /* [bp-0x28] */
    u16 page;                   /* [bp-0x36] */
    u16 dest_di;                /* original DI video offset / reset to X */
    u16 row_stride;             /* [bp-0x28]+0x50 */
    u16 rows;                   /* [bp-0x28]+0x52 */
    FarPtr font_data;           /* DS:SI block base */
    TSlotRec UFONT_FAR *slot_rec;
    TDriverRec UFONT_FAR *drv;
    u8  page_reg;               /* [bp-0x14] */
    u16 xor_mask;               /* [bp-0x08] */
    int last_bank;              /* C cache of current hardware bank */
    int first_bank_valid;
} GlyphContext;

/* =========================================================================
 * Forward declarations (definitions follow in original module order).
 * ========================================================================= */

int  Initialize(u16 handle);
int  GetCurrentMode(void);
int  SetDisplayMode(u16 mode);
static int ufont_resolve_driver_record(u16 index, TDriverRec UFONT_FAR * UFONT_FAR *out);
int  GetVersionString(FarPtr buffer);
static int ufont_resolve_font_slot(u16 slot, TSlotRec UFONT_FAR * UFONT_FAR *out);
int  SetPage(u16 page);
void InitLibrary(void);
static void ufont_set_mda_crtc_mode(u8 mode);
static int ufont_set_video_control(u16 value);
int  SelectFont(u16 handle);
int  GetActiveFont(void);
static int ufont_copy_font_record(u16 slot, FarPtr dest);
static int ufont_find_free_font_slot(void);
static int ufont_register_font(TMemHandle h);
static int ufont_clone_font_slot(u16 source_slot);
static int ufont_unregister_font(u16 handle);
static int ufont_check_ems_driver(void);
static s32 ufont_calc_font_file_size(FarPtr filename);
static s32 ufont_get_available_memory(u16 mode);
static int ufont_allocate_block(u32 size, TMemHandle UFONT_FAR *h, u16 mode);
static int ufont_free_block(TMemHandle h);
static int ufont_lock_block(TMemHandle h, FarPtr UFONT_FAR *out);
static int ufont_load_font_data(TMemHandle h, FarPtr filename);
int  LoadFont(u16 mode, FarPtr filename);
int  CreateBuiltinFont(u16 mode, u16 font_type);
int  UnloadFont(u16 handle);
int  SetFontColors(u16 fg, u16 bg);
int  SetFontStyle(u16 a, u16 b);
int  SetFontField0C(u16 value);
int  SetFontFlags(u16 value);
int  SetFontField14(u16 value);
int  SetFontSpacing(u16 value);
int  SetFontYAdjust(u16 value);
int  SetFontRenderMode(u16 value);
int  DrawGlyph(u16 ch, u16 x, u16 y);
void InstallDrivers(void);

static void ufont_cb_191e(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_1cde(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_1f7c(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_224e(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_2416(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_26fd(GlyphContext UFONT_FAR *ctx);
static void ufont_helper_2a10(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_2a29(GlyphContext UFONT_FAR *ctx);
static void ufont_helper_2c87(GlyphContext UFONT_FAR *ctx);
static void ufont_cb_2cd7(GlyphContext UFONT_FAR *ctx);
int  SetFontScale(u16 x_scale, u16 y_scale);
int  DrawString(FarPtr str, u16 x, u16 y);

/* =========================================================================
 * 0x150C0:000B -- Initialize(handle): select mode/font driver record 0..21.
 * ========================================================================= */
int Initialize(u16 handle)
{
    UFONT_ENTER();
    if (handle > 0x0015)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    U.current_mode = handle;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0043 -- GetCurrentMode().
 * ========================================================================= */
int GetCurrentMode(void)
{
    s16 m;
    UFONT_ENTER();
    m = (s16)U.current_mode;
    if (m < 0 || m > 0x15)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    { UFONT_LEAVE(); return (int)m; }
}

/* =========================================================================
 * 0x150C0:0072 -- SetDisplayMode(mode): 0 = text/disable, 1 = graphics.
 * Uses the selected mode record and INT 10h; mode record 9 uses the special
 * MDA/Hercules CRTC programming helper.
 * ========================================================================= */
int SetDisplayMode(u16 mode)
{
    TDriverRec UFONT_FAR *drv;
    int err;
    X86Regs r;
    UFONT_ENTER();

    err = ufont_resolve_driver_record(U.current_mode, &drv);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    if (mode == 1) {
        U.display_active = 1;
        if (drv->index_byte == 9) {
            ufont_set_mda_crtc_mode(2);
        } else {
            ufont_zero(&r, sizeof(r));
            r.ax = 0x0F00;              /* INT 10h AH=0Fh: get mode */
            x86_int(0x10, &r);
            if (REG_AL(r) != drv->video_mode) {
                r.ax = drv->video_mode; /* INT 10h AH=00h: set mode */
                x86_int(0x10, &r);
            }
        }
    } else if (mode == 0) {
        U.display_active = 0;
        if (drv->index_byte == 9) {
            ufont_set_mda_crtc_mode(0x20);
        } else {
            ufont_zero(&r, sizeof(r));
            r.ax = 0x0003;              /* 80x25 colour text mode */
            x86_int(0x10, &r);
        }
    } else {
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_ARG; }
    }
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:010A -- Resolve mode index 0..21 to its display-mode record.
 * Original returns pointer in DX:AX with AX < 0 on error; in C we return the
 * status and the record pointer through an output argument.
 * ========================================================================= */
static int ufont_resolve_driver_record(u16 index, TDriverRec UFONT_FAR * UFONT_FAR *out)
{
    TDriverRec UFONT_FAR *p;
    UFONT_ENTER();
    if (index > 0x0015)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    p = &U.mode_table[index];
    if (p->index_byte != (u8)index)
        { UFONT_LEAVE(); return UFONT_ERR_FONT_RANGE; }
    *out = p;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0162 -- Copy version string "1.01" + NUL to far buffer.
 * ========================================================================= */
int GetVersionString(FarPtr buffer)
{
    u16 i;
    UFONT_ENTER();
    for (i = 0; i < 5; i++)
        mem_wr8(buffer, i, version_byte(i));
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:019D -- Resolve font slot index 0..50 to its slot record.
 * ========================================================================= */
static int ufont_resolve_font_slot(u16 slot, TSlotRec UFONT_FAR * UFONT_FAR *out)
{
    UFONT_ENTER();
    if (slot > 0x0032)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_FONT_OBJECT; }
    *out = &U.font_slots[slot];
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:01E8 -- SetPage(page): select video page within current mode.
 * ========================================================================= */
int SetPage(u16 page)
{
    TDriverRec UFONT_FAR *drv;
    int err;
    UFONT_ENTER();
    err = ufont_resolve_driver_record(U.current_mode, &drv);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    if ((u8)page > drv->pages)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_PAGE; }
    U.current_page = (u16)(page & 0x00FF);
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0237 -- InitLibrary: initialises the font slot template, all 22
 * display-mode records, colour expansion table, EMS signature and the two
 * MDA CRTC tables.
 * ========================================================================= */
void InitLibrary(void)
{
    int i;
    TSlotRec UFONT_FAR *p;
    TDriverRec UFONT_FAR *d;
    UFONT_ENTER();

    U.current_mode = 0xFFFF;
    U.display_active = 0xFFFF;
    U.current_page = 0;
    U.active_font_handle = 0xFFFF;
    U.drivers_installed = 0;

    /* Font slot 0 is the template object; slots 1..50 start free. */
    p = &U.font_slots[0];
    p->slot = 0;
    p->mem_ofs = 0;
    p->mem_seg = 0;
    p->attr06 = 0x0102;
    p->color_fg = 0x000F;
    p->color_bg = 0;
    p->field_0c = 4;
    p->flags = 0;
    p->style = 0;
    p->y_adjust = 0;
    p->field_14 = 0;
    p->spacing = 0;
    for (i = 1; i <= 0x32; i++)
        U.font_slots[i].slot = 0xFFFF;

    U.scale_x = 1;
    U.scale_y = 1;
    U.aspect_active = 0;

    U.color_table[0] = color_init_byte(0);
    U.color_table[1] = color_init_byte(1);
    U.color_table[2] = color_init_byte(2);
    U.color_table[3] = color_init_byte(3);

    /* Clear callback fields and identify each of the 22 mode records. */
    for (i = 0; i <= 0x15; i++) {
        d = &U.mode_table[i];
        d->index_byte = (u8)i;
        d->callback_ofs = 0;
        d->callback_seg = 0;
    }

    /* Entry 0: 320x200 4-colour CGA (BIOS mode 4) */
    d = &U.mode_table[0];
    d->video_mode = 0x04; d->field_17 = 2; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xB800;
    d->page_size = 0; d->mode_kind = 1;

    /* Entry 1: 640x200 2-colour CGA (BIOS mode 6) */
    d = &U.mode_table[1];
    d->video_mode = 0x06; d->field_17 = 1; d->width = 0x0280; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xB800;
    d->page_size = 0; d->mode_kind = 2;

    /* Entry 2: 320x200 16-colour EGA (mode 0Dh) */
    d = &U.mode_table[2];
    d->video_mode = 0x0D; d->field_17 = 1; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 4; d->pages = 8; d->video_seg = 0xA000;
    d->page_size = 0x2000; d->mode_kind = 3;

    /* Entry 3: 640x200 16-colour EGA (mode 0Eh) */
    d = &U.mode_table[3];
    d->video_mode = 0x0E; d->field_17 = 1; d->width = 0x0280; d->height = 0x00C8;
    d->bits_per_pixel = 4; d->pages = 4; d->video_seg = 0xA000;
    d->page_size = 0x4000; d->mode_kind = 3;

    /* Entry 4: 640x350 mono EGA (mode 0Fh) */
    d = &U.mode_table[4];
    d->video_mode = 0x0F; d->field_17 = 1; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 1; d->pages = 2; d->video_seg = 0xA000;
    d->page_size = 0x8000; d->mode_kind = 0;

    /* Entry 5: 640x350 16-colour EGA (mode 10h) */
    d = &U.mode_table[5];
    d->video_mode = 0x10; d->field_17 = 1; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 4; d->pages = 2; d->video_seg = 0xA000;
    d->page_size = 0x8000; d->mode_kind = 3;

    /* Entry 6: 640x480 mono VGA (mode 11h) */
    d = &U.mode_table[6];
    d->video_mode = 0x11; d->field_17 = 1; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 0;

    /* Entry 7: 640x480 16-colour VGA (mode 12h) */
    d = &U.mode_table[7];
    d->video_mode = 0x12; d->field_17 = 1; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 8: 320x200 256-colour VGA (mode 13h) */
    d = &U.mode_table[8];
    d->video_mode = 0x13; d->field_17 = 8; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 9: 720x348 Hercules mono */
    d = &U.mode_table[9];
    d->video_mode = 0x00; d->field_17 = 1; d->width = 0x02D0; d->height = 0x015C;
    d->bits_per_pixel = 1; d->pages = 2; d->video_seg = 0xB000;
    d->page_size = 0x8000; d->mode_kind = 0;

    /* Entry 0Ah: 800x600 16-colour */
    d = &U.mode_table[0x0A];
    d->video_mode = 0x29; d->field_17 = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 0Bh: 640x350 256-colour */
    d = &U.mode_table[0x0B];
    d->video_mode = 0x2D; d->field_17 = 8; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Ch: 640x480 256-colour */
    d = &U.mode_table[0x0C];
    d->video_mode = 0x2E; d->field_17 = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Dh: 800x600 256-colour */
    d = &U.mode_table[0x0D];
    d->video_mode = 0x30; d->field_17 = 8; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Eh: 800x600 16-colour */
    d = &U.mode_table[0x0E];
    d->video_mode = 0x58; d->field_17 = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 0Fh: 800x600 mono */
    d = &U.mode_table[0x0F];
    d->video_mode = 0x59; d->field_17 = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 0;

    /* Entry 10h: 640x400 256-colour */
    d = &U.mode_table[0x10];
    d->video_mode = 0x5E; d->field_17 = 8; d->width = 0x0280; d->height = 0x0190;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 11h: 640x480 256-colour */
    d = &U.mode_table[0x11];
    d->video_mode = 0x5F; d->field_17 = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 12h: 800x600 16-colour */
    d = &U.mode_table[0x12];
    d->video_mode = 0x16; d->field_17 = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 13h: 640x400 256-colour */
    d = &U.mode_table[0x13];
    d->video_mode = 0x1A; d->field_17 = 8; d->width = 0x0280; d->height = 0x0190;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 14h: 640x480 256-colour */
    d = &U.mode_table[0x14];
    d->video_mode = 0x1B; d->field_17 = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 15h: 800x600 256-colour */
    d = &U.mode_table[0x15];
    d->video_mode = 0x1D; d->field_17 = 8; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* EMS driver device signature at DS:0x18A4. */
    for (i = 0; i < 8; i++)
        U.ems_signature[i] = ems_byte(i);

    /* CRTC tables written to DS:0x24F4 and DS:0x2500. */
    for (i = 0; i < 12; i++) {
        U.crtc_table_a[i] = crtc_a_byte(i);
        U.crtc_table_b[i] = crtc_b_byte(i);
    }
    UFONT_LEAVE();
}

/* =========================================================================
 * 0x150C0:0922 -- Program MDA/Hercules CRTC and clear/fill B000 VRAM.
 * Entry convention in the original: AL = 2 (clear 0x8000 bytes of zero) or
 * 0x20 (fill 0x0FA0 bytes with 0x0720).  This helper has no frame.
 * ========================================================================= */
static void ufont_set_mda_crtc_mode(u8 mode)
{
    u16 i;
    u16 cnt;
    u16 fill_value;
    int table_a;

    if (mode == 2) {
        cnt = 0x4000;
        fill_value = 0x0000;
        table_a = 1;
    } else {
        cnt = 0x07D0;
        fill_value = 0x0720;
        table_a = 0;
    }

    port_out8(0x03B8, mode);
    for (i = 0; i < 12; i++) {
        port_out8(0x03B4, (u8)i);
        port_out8(0x03B5, table_a ? crtc_a_byte(i) : crtc_b_byte(i));
    }

    for (i = 0; i < cnt; i++)
        mem_wr16(make_far(0xB000, 0), (u16)(i * 2), fill_value);

    port_out8(0x03B8, (u8)(mode + 8));
}

/* =========================================================================
 * 0x150C0:0976 -- SetVideoControl(value): write value (or 1 for values
 * other than 1/3) to port 3BFh.
 * ========================================================================= */
static int ufont_set_video_control(u16 value)
{
    u16 v;
    UFONT_ENTER();
    v = value;
    if (v != 3 && v != 1)
        v = 1;
    port_out8(0x03BF, (u8)v);
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:09AB -- SelectFont(handle): validate slot and make it active.
 * ========================================================================= */
int SelectFont(u16 handle)
{
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();
    err = ufont_resolve_font_slot(handle, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    if (rec->slot != handle)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_FONT_OBJECT; }
    U.active_font_handle = handle;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:09F7 -- GetActiveFont().
 * ========================================================================= */
int GetActiveFont(void)
{
    s16 h;
    UFONT_ENTER();
    h = (s16)U.active_font_handle;
    if (h < 0 || h > 0x32)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_FONT_OBJECT; }
    { UFONT_LEAVE(); return (int)h; }
}

/* =========================================================================
 * 0x150C0:0A26 -- CopyFontRecord(slot, far dest): copy 0x18-byte slot.
 * ========================================================================= */
static int ufont_copy_font_record(u16 slot, FarPtr dest)
{
    TSlotRec UFONT_FAR *rec;
    const u8 *src;
    int err;
    u16 i;
    UFONT_ENTER();

    err = ufont_resolve_font_slot(slot, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    src = (const u8 *)rec;
    for (i = 0; i < 0x18; i++)
        mem_wr8(dest, i, src[i]);
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0A6E -- Find first free font slot (1..50).
 * ========================================================================= */
static int ufont_find_free_font_slot(void)
{
    int i;
    UFONT_ENTER();
    for (i = 1; i <= 0x32; i++) {
        if (U.font_slots[i].slot == 0xFFFF)
            { UFONT_LEAVE(); return i; }
    }
    { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }
}

/* =========================================================================
 * 0x150C0:0AAD -- RegisterFont(handle): copy slot template, bind memory
 * block and header field +0x32 into slot field +0x14.
 * ========================================================================= */
static int ufont_register_font(TMemHandle h)
{
    int slot;
    TSlotRec UFONT_FAR *dst;
    FarPtr base;
    int err;
    UFONT_ENTER();

    slot = ufont_find_free_font_slot();
    if (slot <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }

    dst = &U.font_slots[slot];
    ufont_copy_slot(dst, &U.font_slots[0]); /* rep movsb: 0x18-byte template copy */
    dst->slot = (u16)slot;
    dst->mem_seg = h.seg;
    dst->mem_ofs = h.ofs;

    err = ufont_lock_block(h, &base);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    dst->field_14 = block_rd16(base, 0x32);
    dst->y_adjust = 0;
    dst->spacing = 0;
    { UFONT_LEAVE(); return slot; }
}

/* =========================================================================
 * 0x150C0:0B3F -- CloneFontSlot(source_slot): find free slot and copy an
 * existing slot record into it.
 * ========================================================================= */
static int ufont_clone_font_slot(u16 source_slot)
{
    int new_slot;
    TSlotRec UFONT_FAR *dst;
    TSlotRec UFONT_FAR *src;
    int err;
    UFONT_ENTER();

    new_slot = ufont_find_free_font_slot();
    if (new_slot <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }

    dst = &U.font_slots[new_slot];
    err = ufont_resolve_font_slot(source_slot, &src);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    ufont_copy_slot(dst, src);
    dst->slot = (u16)new_slot;
    { UFONT_LEAVE(); return new_slot; }
}

/* =========================================================================
 * 0x150C0:0BA8 -- UnregisterFont(handle): mark slot free (0xFFFF).
 * ========================================================================= */
static int ufont_unregister_font(u16 handle)
{
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();
    err = ufont_resolve_font_slot(handle, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->slot = 0xFFFF;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0BE7 -- CheckEmsDriver(): get INT 67h vector and compare the
 * device-driver name at ES:000Ah with "EMMXXXX0".
 * ========================================================================= */
static int ufont_check_ems_driver(void)
{
    X86Regs r;
    int i;
    int same;
    UFONT_ENTER();
    same = 1;

    for (i = 0; i < 8; i++)
        U.ems_signature[i] = ems_byte(i);

    ufont_zero(&r, sizeof(r));
    r.ax = 0x3567;                    /* DOS get interrupt vector 67h */
    x86_int(0x21, &r);

    for (i = 0; i < 8; i++) {
        if (mem_rd8(make_far(r.es, 0x000A), (u16)i) != ems_byte(i))
            same = 0;
    }
    { UFONT_LEAVE(); return same ? 0 : UFONT_ERR_NO_EMS_DRIVER; }
}

/* =========================================================================
 * 0x150C0:0C44 -- CalcFontFileSize(filename): open GFT file, read 0x54-byte
 * header and 0x202-byte bit-offset table, compute decoded byte size:
 *   0x456 + row_count * sum(ceil((offset[i+1]-offset[i]) / 8)).
 * Returns -1 for open failure, -2000 for header read failure.
 * ========================================================================= */
static s32 ufont_calc_font_file_size(FarPtr filename)
{
    char name_buf[0x8A];
    u16 handle;
    u16 i;
    u16 count;
    u16 rows;
    u16 row_bytes;
    u16 diff;
    u16 bytes;
    u16 seek_lo, seek_hi;
    s32 result;
    X86Regs r;
    UFONT_ENTER();

    copy_pascal_name(filename, name_buf, 0x89);

    ufont_zero(&r, sizeof(r));
    r.ax = 0x3D00;                    /* open read-only */
    {
        FarPtr p = farptr_of(name_buf);
        r.ds = p.seg;
        r.dx = p.off;
    }
    x86_int(0x21, &r);
    handle = r.ax;
    if (REG_CF(r))
        { UFONT_LEAVE(); return -1; }

    /* Read 0x54-byte GFT header into the shared scratch buffer. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;
    r.bx = handle;
    r.cx = 0x0054;
    {
        FarPtr p = farptr_of(U.font_buffer);
        r.ds = p.seg;
        r.dx = p.off;
    }
    x86_int(0x21, &r);
    if (r.ax != 0x0054) {
        result = UFONT_ERR_FILE_READ;
        goto close_file;
    }

    rows = (u16)((u16)U.font_buffer[0x52] |
                 ((u16)U.font_buffer[0x53] << 8));
    seek_lo = (u16)((u16)U.font_buffer[0x48] |
                    ((u16)U.font_buffer[0x49] << 8));
    seek_hi = (u16)((u16)U.font_buffer[0x4A] |
                    ((u16)U.font_buffer[0x4B] << 8));

    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;                    /* seek to bit-offset table */
    r.bx = handle;
    r.cx = seek_hi;
    r.dx = seek_lo;
    x86_int(0x21, &r);

    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;                    /* read 0x202-byte table */
    r.bx = handle;
    r.cx = 0x0202;
    {
        FarPtr p = farptr_of(U.font_buffer);
        r.ds = p.seg;
        r.dx = p.off;
    }
    x86_int(0x21, &r);

    count = (u16)(((u16)U.font_buffer[0x26] |
                   ((u16)U.font_buffer[0x27] << 8)) -
                  ((u16)U.font_buffer[0x24] |
                   ((u16)U.font_buffer[0x25] << 8)) + 1);
    row_bytes = 0;
    for (i = 0; i < count; i++) {
        diff = (u16)(((u16)U.font_buffer[2 + i * 2] |
                      ((u16)U.font_buffer[3 + i * 2] << 8)) -
                     ((u16)U.font_buffer[i * 2] |
                      ((u16)U.font_buffer[1 + i * 2] << 8)));
        bytes = (u16)(diff >> 3);
        if (diff & 7)
            bytes++;
        row_bytes = (u16)(row_bytes + bytes);
    }

    result = (s32)ufont_add32_u16(ufont_mul16(rows, row_bytes), 0x0456);

close_file:
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3E00;                    /* close */
    r.bx = handle;
    x86_int(0x21, &r);
    { UFONT_LEAVE(); return result; }
}

/* =========================================================================
 * 0x150C0:0D3D -- GetAvailableMemory(mode): 0 = EMS total bytes (INT 67h
 * AH=42h), 1 = largest DOS block bytes (INT 21h AH=48h with BX=FFFFh).
 * ========================================================================= */
static s32 ufont_get_available_memory(u16 mode)
{
    X86Regs r;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (mode == 0) {
        r.ax = 0x4200;                /* EMS available pages -> BX */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        { UFONT_LEAVE(); return (s32)ufont_shl_u16(r.bx, 14); }
    } else if (mode == 1) {
        r.bx = 0xFFFF;
        r.ax = 0x4800;                /* DOS allocate probe */
        x86_int(0x21, &r);
        { UFONT_LEAVE(); return (s32)ufont_shl_u16(r.bx, 4); }
    }
    { UFONT_LEAVE(); return UFONT_ERR_INVALID_MEM_MODE; }
}

/* =========================================================================
 * 0x150C0:0D98 -- AllocateBlock(size, handle, mode): allocate EMS pages
 * (mode 0, INT 67h AH=42h/43h) or conventional DOS paragraphs (mode 1,
 * INT 21h AH=48h).  Stores [offset=handle or 0, segment=0 or seg].
 * ========================================================================= */
static int ufont_allocate_block(u32 size, TMemHandle UFONT_FAR *h, u16 mode)
{
    X86Regs r;
    u16 pages;
    u16 paras;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (mode == 0) {
        u16 sz_hi = ufont_hi16(size);
        u16 sz_lo = ufont_lo16(size);
        pages = (u16)((sz_hi << 2) + (sz_lo >> 14));
        if ((sz_lo & 0x3FFF) != 0)
            pages++;

        r.ax = 0x4200;                /* EMS available pages -> BX */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        if (pages > r.bx)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_NO_PAGES; }

        r.bx = pages;
        r.ax = 0x4300;                /* EMS allocate pages -> DX handle */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        h->ofs = r.dx;
        h->seg = 0;
        { UFONT_LEAVE(); return 0; }
    } else if (mode == 1) {
        u16 sz_hi = ufont_hi16(size);
        u16 sz_lo = ufont_lo16(size);
        if (sz_hi >= 0x0010)
            { UFONT_LEAVE(); return UFONT_ERR_OUT_OF_MEMORY; }
        paras = (u16)(((sz_hi << 12) | (sz_lo >> 4)) + 1);
        r.bx = paras;
        r.ax = 0x4800;                /* DOS allocate paragraphs -> AX */
        x86_int(0x21, &r);
        if (REG_CF(r))
            { UFONT_LEAVE(); return UFONT_ERR_OUT_OF_MEMORY; }
        h->ofs = 0;
        h->seg = r.ax;
        { UFONT_LEAVE(); return 0; }
    }
    { UFONT_LEAVE(); return UFONT_ERR_INVALID_MEM_MODE; }
}

/* =========================================================================
 * 0x150C0:0E55 -- FreeBlock(handle): EMS release (INT 67h AH=45h when
 * segment == 0) or DOS free (INT 21h AH=49h with ES=segment).
 * ========================================================================= */
static int ufont_free_block(TMemHandle h)
{
    X86Regs r;
    UFONT_ENTER();
    ufont_zero(&r, sizeof(r));
    if (h.seg == 0) {
        r.dx = h.ofs;
        r.ax = 0x4500;                /* EMS release handle */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        { UFONT_LEAVE(); return 0; }
    } else {
        r.es = h.seg;
        r.ax = 0x4900;                /* DOS free memory */
        x86_int(0x21, &r);
        if (REG_CF(r))
            { UFONT_LEAVE(); return UFONT_ERR_FREE_FAILED; }
        { UFONT_LEAVE(); return 0; }
    }
}

/* =========================================================================
 * 0x150C0:0EA4 -- LockBlock(handle): for EMS, query handle pages (INT 67h
 * AH=4Ch), map up to four logical pages to physical pages (AH=44h), get
 * page-frame segment (AH=41h); for DOS just return segment:offset.
 * Original returns real pointer in DX:BX; here FarPtr contains it.
 * ========================================================================= */
static int ufont_lock_block(TMemHandle h, FarPtr UFONT_FAR *out)
{
    X86Regs r;
    u16 handle;
    u16 count;
    u16 limit;
    u16 i;
    int failed;
    int ems;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (h.seg == 0) {
        handle = h.ofs;
        r.dx = handle;
        r.ax = 0x4C00;                /* EMS get handle page count -> BX */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }

        count = r.bx;
        limit = count;
        if (limit > 4)
            limit = 4;

        failed = 0;
        for (i = 0; i < limit; i++) {
            r.ax = (u16)(0x4400 | (i & 0xFF)); /* map logical page i to phys i */
            r.bx = i;
            r.dx = handle;
            x86_int(0x67, &r);
            if (REG_AH(r) != 0) {
                failed = 1;
                break;
            }
        }
        if (failed)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }

        r.ax = 0x4100;                /* EMS get page frame segment -> BX */
        x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        out->off = 0;
        out->seg = r.bx;
        ems = 1;
        (void)ems;
        { UFONT_LEAVE(); return 0; }
    } else {
        out->off = h.ofs;
        out->seg = h.seg;
        { UFONT_LEAVE(); return 0; }
    }
}

/* =========================================================================
 * 0x150C0:0F32 -- LoadFontData(handle, filename): open GFT, read header,
 * read bit-offset table, decompress each row pass of packed glyph rows into
 * the allocated block, then convert the offset table to cumulative byte
 * offsets and store row stride in header field +0x50.
 * ========================================================================= */
static int ufont_load_font_data(TMemHandle h, FarPtr filename)
{
    char name_buf[0x96];
    u16 handle;
    FarPtr base;
    u16 row_read_size;
    u16 first_char, last_char, glyph_count;
    u16 table_base;
    u16 bitmap_ofs;
    u16 bit_ofs, width_diff, bit_start;
    u16 byte_count, shift_cl, src_cl;
    u16 mask_ch;
    u16 src_idx;
    u16 di, bx, dx, w;
    int row_count;
    int glyph_index;
    int result;
    int lock_err;
    X86Regs r;
    UFONT_ENTER();

    copy_pascal_name(filename, name_buf, 0x95);

    ufont_zero(&r, sizeof(r));
    r.ax = 0x3D00;
    {
        FarPtr p = farptr_of(name_buf);
        r.ds = p.seg;
        r.dx = p.off;
    }
    x86_int(0x21, &r);
    handle = r.ax;
    if (REG_CF(r))
        { UFONT_LEAVE(); return -1; }

    result = 0;
    lock_err = ufont_lock_block(h, &base);
    if (lock_err != 0) {
        result = lock_err;
        goto close_file;
    }

    /* Read 0x54-byte header directly into the block. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;
    r.bx = handle;
    r.cx = 0x0054;
    r.ds = base.seg;
    r.dx = base.off;
    x86_int(0x21, &r);

    row_read_size = block_rd16(base, 0x50);
    block_wr16(base, 0x44, 0x0054);
    block_wr16(base, 0x46, 0x0000);

    /* Seek to and read 0x202-byte bit-offset table. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;
    r.bx = handle;
    r.cx = 0;
    r.dx = block_rd16(base, 0x48);
    x86_int(0x21, &r);

    block_wr16(base, 0x48, 0x0254);
    bx = 0x0254;
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;
    r.bx = handle;
    r.cx = 0x0202;
    r.ds = base.seg;
    r.dx = (u16)(base.off + bx);
    x86_int(0x21, &r);

    /* Seek to compressed bitmap stream. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;
    r.bx = handle;
    r.cx = 0;
    r.dx = block_rd16(base, 0x4C);
    x86_int(0x21, &r);

    bx = 0x0254 + 0x0202;
    block_wr16(base, 0x4E, base.seg);
    block_wr16(base, 0x4C, bx);

    first_char = block_rd16(base, 0x24);
    last_char = block_rd16(base, 0x26);
    glyph_count = (u16)(last_char - first_char + 1);

    /* Build width table at +0x54 from consecutive bit-offset differences. */
    di = block_rd16(base, 0x44);
    for (glyph_index = 0; glyph_index < glyph_count; glyph_index++) {
        width_diff = (u16)(block_rd16(base, (u16)(0x254 + glyph_index * 2 + 2)) -
                           block_rd16(base, (u16)(0x254 + glyph_index * 2)));
        block_wr16(base, di, width_diff);
        di = (u16)(di + 2);
    }

    bitmap_ofs = block_rd16(base, 0x4C);
    row_count = (int)block_rd16(base, 0x52);
    table_base = block_rd16(base, 0x48);

    while (row_count > 0) {
        ufont_zero(&r, sizeof(r));
        r.ax = 0x3F00;
        r.bx = handle;
        r.cx = row_read_size;
        {
            FarPtr p = farptr_of(U.font_buffer);
            r.ds = p.seg;
            r.dx = p.off;
        }
        x86_int(0x21, &r);
        if (REG_CF(r)) {
            result = UFONT_ERR_READ_ROW;
            goto close_file;
        }

        bx = bitmap_ofs;
        di = table_base;
        for (glyph_index = 0; glyph_index < glyph_count; glyph_index++) {
            bit_ofs = block_rd16(base, di);
            bit_start = (u16)(bit_ofs & 7);
            src_idx = (u16)(bit_ofs >> 3);
            width_diff = (u16)(block_rd16(base, (u16)(di + 2)) - bit_ofs);
            if (width_diff != 0) {
                byte_count = (u16)(width_diff >> 3);
                if (width_diff & 7)
                    byte_count++;
                shift_cl = (u16)(((width_diff & 7) ^ 7));
                shift_cl++;
                shift_cl &= 7;
                mask_ch = (u16)((u16)0x00FF << shift_cl);
                src_cl = bit_start;

                dx = byte_count;
                if (dx != 0) {
                    while (dx > 1) {
                        w = (u16)(((u16)U.font_buffer[src_idx] << 8) |
                                  (u16)U.font_buffer[(u16)(src_idx + 1)]);
                        w = (u16)(w << src_cl);
                        block_wr8(base, bx, (u8)(w >> 8));
                        bx++;
                        src_idx++;
                        dx--;
                    }
                    w = (u16)(((u16)U.font_buffer[src_idx] << 8) |
                              (u16)U.font_buffer[(u16)(src_idx + 1)]);
                    w = (u16)(w << src_cl);
                    block_wr8(base, bx, (u8)((w >> 8) & mask_ch));
                    bx++;
                    src_idx++;
                }
            }
            di = (u16)(di + 2);
        }

        row_count--;
        if (row_count > 0) {
            bitmap_ofs = bx;
            table_base = block_rd16(base, 0x48);
        }
    }

    /* Convert offset table (+0x254) to cumulative byte offsets; store row
       stride in header field +0x50. */
    block_wr16(base, 0x50, 0);
    di = block_rd16(base, 0x48);
    dx = 0;
    bx = block_rd16(base, di);
    for (glyph_index = 0; glyph_index < glyph_count; glyph_index++) {
        w = (u16)(block_rd16(base, (u16)(di + 2)) - bx);
        byte_count = (u16)(w >> 3);
        if (w & 7)
            byte_count++;
        dx = (u16)(dx + byte_count);
        bx = block_rd16(base, (u16)(di + 2));
        block_wr16(base, (u16)(di + 2), dx);
        di = (u16)(di + 2);
    }
    block_wr16(base, 0x50, dx);
    result = 0;

close_file:
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3E00;
    r.bx = handle;
    x86_int(0x21, &r);
    { UFONT_LEAVE(); return result; }
}

/* =========================================================================
 * 0x150C0:1155 -- LoadFont(filename, mode): find free slot, query memory
 * availability and file decoded size, allocate block, decode data, register
 * font slot.  Frees block only if registration fails.
 * ========================================================================= */
int LoadFont(u16 mode, FarPtr filename)
{
    int slot;
    int err;
    s32 avail;
    s32 size;
    TMemHandle h;
    UFONT_ENTER();

    slot = ufont_find_free_font_slot();
    if (slot <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }

    avail = ufont_get_available_memory(mode);
    size = ufont_calc_font_file_size(filename);
    if (size < 0)
        { UFONT_LEAVE(); return (int)size; }

    if ((u32)size > (u32)avail) {
        if (mode == 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_NO_PAGES; }
        { UFONT_LEAVE(); return UFONT_ERR_OUT_OF_MEMORY; }
    }

    err = ufont_allocate_block((u32)size, &h, mode);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    err = ufont_load_font_data(h, filename);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    slot = ufont_register_font(h);
    if (slot < 0)
        ufont_free_block(h);
    { UFONT_LEAVE(); return slot; }
}

/* =========================================================================
 * 0x150C0:1226 -- CreateBuiltinFont(font_type, mode): build font object
 * around BIOS ROM 8x8 (type 3/default at F000:FA6E), 8x14 (type 2, INT 10h
 * AH=11h AL=30h BH=2) or 8x16 (type 6, BH=6).  Allocates 0x456 bytes for
 * header + width/offset tables.
 * ========================================================================= */
int CreateBuiltinFont(u16 mode, u16 font_type)
{
    int slot;
    int err;
    TMemHandle h;
    FarPtr base;
    u16 width_val;
    u16 offset_step;
    int i;
    u16 new_ax;
    X86Regs r;
    UFONT_ENTER();

    slot = ufont_find_free_font_slot();
    if (slot <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }

    err = ufont_allocate_block(0x0456UL, &h, mode);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    err = ufont_lock_block(h, &base);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    block_wr16(base, 0x46, 0);
    block_wr16(base, 0x44, 0x0054);
    block_wr16(base, 0x4A, 0);
    block_wr16(base, 0x48, 0x0254);

    if (font_type == 3) {
        width_val = 8;
        offset_step = 8;
        block_wr16(base, 0x24, 0);
        block_wr16(base, 0x26, 0x007F);
        block_wr16(base, 0x2A, 6);
        block_wr16(base, 0x2E, 2);
        block_wr16(base, 0x32, 8);
        block_wr16(base, 0x34, 8);
        block_wr16(base, 0x50, 1);
        block_wr16(base, 0x52, 8);
        block_wr16(base, 0x4E, 0xF000);
        block_wr16(base, 0x4C, 0xFA6E);
    } else if (font_type == 2) {
        width_val = 8;
        offset_step = 0x0E;
        block_wr16(base, 0x24, 0);
        block_wr16(base, 0x26, 0x00FF);
        block_wr16(base, 0x2A, 0x000A);
        block_wr16(base, 0x2E, 4);
        block_wr16(base, 0x32, 8);
        block_wr16(base, 0x34, 8);
        block_wr16(base, 0x50, 1);
        block_wr16(base, 0x52, 0x000E);
        ufont_zero(&r, sizeof(r));
        r.ax = 0x1130;
        r.bx = 0x0200;                /* BH=2: 8x14 BIOS font pointer */
        x86_int(0x10, &r);
        block_wr16(base, 0x4E, r.es);
        block_wr16(base, 0x4C, r.bp);
    } else if (font_type == 6) {
        width_val = 8;
        offset_step = 0x10;
        block_wr16(base, 0x24, 0);
        block_wr16(base, 0x26, 0x00FF);
        block_wr16(base, 0x2A, 0x000C);
        block_wr16(base, 0x2E, 4);
        block_wr16(base, 0x32, 8);
        block_wr16(base, 0x34, 8);
        block_wr16(base, 0x50, 1);
        block_wr16(base, 0x52, 0x0010);
        ufont_zero(&r, sizeof(r));
        r.ax = 0x1130;
        r.bx = 0x0600;                /* BH=6: 8x16 BIOS font pointer */
        x86_int(0x10, &r);
        block_wr16(base, 0x4E, r.es);
        block_wr16(base, 0x4C, r.bp);
    } else {
        /* Original falls through to the 8x8 default branch. */
        width_val = 8;
        offset_step = 8;
        block_wr16(base, 0x24, 0);
        block_wr16(base, 0x26, 0x007F);
        block_wr16(base, 0x2A, 6);
        block_wr16(base, 0x2E, 2);
        block_wr16(base, 0x32, 8);
        block_wr16(base, 0x34, 8);
        block_wr16(base, 0x50, 1);
        block_wr16(base, 0x52, 8);
        block_wr16(base, 0x4E, 0xF000);
        block_wr16(base, 0x4C, 0xFA6E);
    }

    /* +0x54: 256 default width words (all 8). */
    for (i = 0; i < 0x100; i++)
        block_wr16(base, (u16)(0x54 + i * 2), width_val);

    /* +0x254: glyph offset table stepping by font height in bytes. */
    new_ax = 0;
    for (i = 0; i < 0x100; i++) {
        block_wr16(base, (u16)(0x254 + i * 2), new_ax);
        new_ax = (u16)(new_ax + offset_step);
    }

    slot = ufont_register_font(h);
    if (slot < 0)
        ufont_free_block(h);
    { UFONT_LEAVE(); return slot; }
}

/* =========================================================================
 * 0x150C0:13BE -- UnloadFont(handle): validate slot, free its memory block
 * and release slot.
 * ========================================================================= */
int UnloadFont(u16 handle)
{
    TSlotRec UFONT_FAR *rec;
    TMemHandle h;
    int err;
    UFONT_ENTER();

    err = ufont_resolve_font_slot(handle, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    if (rec->slot != handle)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_FONT_OBJECT; }

    h.ofs = rec->mem_ofs;
    h.seg = rec->mem_seg;
    err = ufont_free_block(h);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    { UFONT_LEAVE(); return ufont_unregister_font(handle); }
}

/* =========================================================================
 * 0x150C0:1427 -- SetFontColors(FG, BG): store font colour indices.
 * ========================================================================= */
int SetFontColors(u16 fg, u16 bg)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->color_fg = fg;
    rec->color_bg = bg;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:1471 -- SetFontStyle(A, B): attr06 = swap_bytes(A) | B.
 * ========================================================================= */
int SetFontStyle(u16 a, u16 b)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->attr06 = (u16)((((a << 8) | (a >> 8)) & 0xFFFF) | b);
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:14BB -- SetFontField0C(value).
 * ========================================================================= */
int SetFontField0C(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->field_0c = value;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:14FE -- SetFontFlags(value): store object flag bits (+0x0E).
 * ========================================================================= */
int SetFontFlags(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->flags = value;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:1541 -- SetFontField14(value): fixed glyph advance / width.
 * ========================================================================= */
int SetFontField14(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->field_14 = value;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:1584 -- SetFontSpacing(value): inter-character spacing (+0x16).
 * ========================================================================= */
int SetFontSpacing(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->spacing = value;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:15C7 -- SetFontYAdjust(value): vertical offset adjustment (+0x12).
 * ========================================================================= */
int SetFontYAdjust(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->y_adjust = value;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:160A -- SetFontRenderMode(value): write ROP mode (+0x10).
 * ========================================================================= */
int SetFontRenderMode(u16 value)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->style = value;
    { UFONT_LEAVE(); return 0; }
}


/* =========================================================================
 * 0x150C0:164D -- DrawGlyph(ch, x, y): set up per-glyph values in the
 * shared frame and tail-dispatch to the selected mode callback.
 * ========================================================================= */
int DrawGlyph(u16 ch, u16 x, u16 y)
{
    int slot;
    int err;
    TSlotRec UFONT_FAR *rec;
    TDriverRec UFONT_FAR *drv;
    TMemHandle h;
    FarPtr base;
    u16 first_char, last_char;
    u16 width_table_ofs, offset_table_ofs, glyph_offs;
    u16 glyph_width;
    u16 bitmap_ofs;
    GlyphContext ctx;
    UFONT_ENTER();

    if (U.drivers_installed != 1)
        InstallDrivers();

    slot = GetActiveFont();
    if (slot <= 0)
        { UFONT_LEAVE(); return slot; }

    err = ufont_resolve_font_slot((u16)slot, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    h.ofs = rec->mem_ofs;
    h.seg = rec->mem_seg;
    err = ufont_lock_block(h, &base);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    first_char = block_rd16(base, 0x24);
    last_char = block_rd16(base, 0x26);
    if (ch < first_char || ch > last_char)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_CHAR; }

    width_table_ofs = block_rd16(base, 0x44);
    offset_table_ofs = block_rd16(base, 0x48);
    glyph_offs = (u16)((ch - first_char) * 2);
    glyph_width = block_rd16(base, (u16)(width_table_ofs + glyph_offs));
    glyph_offs = block_rd16(base, (u16)(offset_table_ofs + glyph_offs));
    bitmap_ofs = (u16)(block_rd16(base, 0x4C) + glyph_offs);
    if ((s16)glyph_width <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_CHAR; }

    err = GetCurrentMode();
    if (err < 0)
        { UFONT_LEAVE(); return err; }
    if (ufont_resolve_driver_record((u16)err, &drv) != 0)
        { UFONT_LEAVE(); return UFONT_ERR_FONT_RANGE; }

    ufont_zero(&ctx, sizeof(ctx));
    ctx.x = x;
    ctx.y = y;
    ctx.ch = ch;
    ctx.fg_word = rec->color_fg;
    ctx.bg_word = rec->color_bg;
    ctx.flags = rec->flags;
    ctx.style = rec->style;
    ctx.width_bits = glyph_width;
    ctx.bitmap_ofs = bitmap_ofs;
    ctx.bitmap = make_far(block_rd16(base, 0x4E), bitmap_ofs);
    ctx.height_offset = (u16)((u16)(block_rd16(base, 0x52) -
                                    block_rd16(base, 0x2E) +
                                    rec->y_adjust));
    ctx.slot = (u16)slot;
    ctx.page = U.current_page;
    ctx.row_stride = block_rd16(base, 0x50);
    ctx.rows = block_rd16(base, 0x52);
    ctx.font_data = base;
    ctx.slot_rec = rec;
    ctx.drv = drv;
    ctx.last_bank = -1;
    ctx.first_bank_valid = 0;

    switch (drv->callback_ofs) {
    case 0x191E: ufont_cb_191e(&ctx); break;
    case 0x1CDE: ufont_cb_1cde(&ctx); break;
    case 0x1F7C: ufont_cb_1f7c(&ctx); break;
    case 0x224E: ufont_cb_224e(&ctx); break;
    case 0x2416: ufont_cb_2416(&ctx); break;
    case 0x26FD: ufont_cb_26fd(&ctx); break;
    case 0x2A29: ufont_cb_2a29(&ctx); break;
    case 0x2CD7: ufont_cb_2cd7(&ctx); break;
    default: break;
    }
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:174A -- InstallDrivers: install per-mode callback offsets and
 * segment 0x251C into all 22 display-mode records.
 * ========================================================================= */
void InstallDrivers(void)
{
    UFONT_ENTER();
    U.mode_table[0].callback_ofs = 0x191E;  U.mode_table[0].callback_seg = 0x251C;
    U.mode_table[1].callback_ofs = 0x1CDE;  U.mode_table[1].callback_seg = 0x251C;
    U.mode_table[2].callback_ofs = 0x1F7C;  U.mode_table[2].callback_seg = 0x251C;
    U.mode_table[3].callback_ofs = 0x1F7C;  U.mode_table[3].callback_seg = 0x251C;
    U.mode_table[4].callback_ofs = 0x1F7C;  U.mode_table[4].callback_seg = 0x251C;
    U.mode_table[5].callback_ofs = 0x1F7C;  U.mode_table[5].callback_seg = 0x251C;
    U.mode_table[6].callback_ofs = 0x1F7C;  U.mode_table[6].callback_seg = 0x251C;
    U.mode_table[7].callback_ofs = 0x1F7C;  U.mode_table[7].callback_seg = 0x251C;
    U.mode_table[8].callback_ofs = 0x224E;  U.mode_table[8].callback_seg = 0x251C;
    U.mode_table[9].callback_ofs = 0x2416;  U.mode_table[9].callback_seg = 0x251C;
    U.mode_table[0x0A].callback_ofs = 0x1F7C; U.mode_table[0x0A].callback_seg = 0x251C;
    U.mode_table[0x0B].callback_ofs = 0x26FD; U.mode_table[0x0B].callback_seg = 0x251C;
    U.mode_table[0x0C].callback_ofs = 0x26FD; U.mode_table[0x0C].callback_seg = 0x251C;
    U.mode_table[0x0D].callback_ofs = 0x26FD; U.mode_table[0x0D].callback_seg = 0x251C;
    U.mode_table[0x0E].callback_ofs = 0x1F7C; U.mode_table[0x0E].callback_seg = 0x251C;
    U.mode_table[0x0F].callback_ofs = 0x1F7C; U.mode_table[0x0F].callback_seg = 0x251C;
    U.mode_table[0x10].callback_ofs = 0x2A29; U.mode_table[0x10].callback_seg = 0x251C;
    U.mode_table[0x11].callback_ofs = 0x2A29; U.mode_table[0x11].callback_seg = 0x251C;
    U.mode_table[0x12].callback_ofs = 0x1F7C; U.mode_table[0x12].callback_seg = 0x251C;
    U.mode_table[0x13].callback_ofs = 0x2CD7; U.mode_table[0x13].callback_seg = 0x251C;
    U.mode_table[0x14].callback_ofs = 0x2CD7; U.mode_table[0x14].callback_seg = 0x251C;
    U.mode_table[0x15].callback_ofs = 0x2CD7; U.mode_table[0x15].callback_seg = 0x251C;
    U.drivers_installed = 1;
    UFONT_LEAVE();
}

/* =========================================================================
 * Shared C rasteriser primitives extracted from the original mode-specific
 * assembly callbacks (0x191E..0x2FD8).  The callbacks below keep the exact
 * entry order, mode setup/teardown, hardware port programming, colour
 * expansion, transparent/ROP/underline/bold semantics and recursion.
 * ========================================================================= */

typedef enum {
    UFONT_PIX_CGA2 = 0,       /* 0x191E: 320x200 4-colour interleaved CGA */
    UFONT_PIX_CGA1 = 1,       /* 0x1CDE: 640x200 2-colour interleaved CGA */
    UFONT_PIX_PLANAR = 2,     /* 0x1F7C: EGA/VGA 4-plane modes */
    UFONT_PIX_LINEAR320 = 3,  /* 0x224E: mode 13h 320x200x256 */
    UFONT_PIX_HERCULES = 4,   /* 0x2416: 720x348 Hercules mono */
    UFONT_PIX_BANK3CD = 5,    /* 0x26FD: port 3CDh banked 256-colour */
    UFONT_PIX_BANKGC9 = 6,    /* 0x2A29: GC reg 9 banked 640-wide 256 */
    UFONT_PIX_TSENG = 8       /* 0x2CD7: Tseng F9/F6 banked 256-colour */
} UFontPixelKind;

static u8 ufont_get_glyph_bit(const GlyphContext UFONT_FAR *ctx, u16 row, u16 col)
{
    u16 row_start = (u16)(ctx->bitmap_ofs +
                          (u16)(row * ctx->row_stride) +
                          (u16)(col >> 3));
    u8 b = mem_rd8(make_far(ctx->bitmap.seg, row_start), 0);
    return (u8)((b >> (7 - (col & 7))) & 1);
}

static u16 ufont_get_pixel(int kind, GlyphContext UFONT_FAR *ctx, u16 x, u16 y)
{
    u16 off, bit, color;
    u8 b;
    int plane;

    color = 0;
    switch (kind) {
    case UFONT_PIX_CGA2:
        off = (u16)((y >> 1) * 0x50 + (x >> 2));
        if (y & 1)
            off = (u16)(off + 0x2000);
        b = mem_rd8(make_far(0xB800, off), 0);
        color = (u16)((b >> (6 - ((x & 3) * 2))) & 3);
        break;
    case UFONT_PIX_CGA1:
        off = (u16)((y >> 1) * 0x50 + (x >> 3));
        if (y & 1)
            off = (u16)(off + 0x2000);
        b = mem_rd8(make_far(0xB800, off), 0);
        bit = (u16)(0x80 >> (x & 7));
        if (b & bit)
            color = 1;
        break;
    case UFONT_PIX_PLANAR:
        off = (u16)((ctx->drv->page_size * ctx->page) +
                    (u16)(y * (ctx->drv->width >> 3)) + (x >> 3));
        bit = (u16)(0x80 >> (x & 7));
        for (plane = 0; plane < ctx->drv->bits_per_pixel; plane++) {
            port_out8(0x03CE, 4);
            port_out8(0x03CF, (u8)plane);
            b = mem_rd8(make_far(ctx->drv->video_seg, off), 0);
            if (b & bit)
                color |= (u16)(1u << plane);
        }
        break;
    case UFONT_PIX_LINEAR320:
        off = (u16)(y * 320 + x);
        color = mem_rd8(make_far(0xA000, off), 0);
        break;
    case UFONT_PIX_HERCULES:
        off = (u16)((ctx->page * 0x8000) + (y >> 2) * 0x5A +
                    (y & 3) * 0x2000 + (x >> 3));
        b = mem_rd8(make_far(0xB000, off), 0);
        bit = (u16)(0x80 >> (x & 7));
        if (b & bit)
            color = 1;
        break;
    case UFONT_PIX_BANK3CD:
        off = (u16)((u16)y * ctx->drv->width + x);
        color = mem_rd8(make_far(0xA000, off), 0);
        break;
    case UFONT_PIX_BANKGC9:
        off = (u16)(((y & 31) * 640) + x);
        color = mem_rd8(make_far(0xA000, off), 0);
        break;
    case UFONT_PIX_TSENG:
        off = (u16)((u16)y * ctx->drv->width + x);
        color = mem_rd8(make_far(0xA000, off), 0);
        break;
    default:
        break;
    }
    return color;
}

static void ufont_put_pixel(int kind, GlyphContext UFONT_FAR *ctx, u16 x, u16 y, u16 color)
{
    u16 off, bit, mask, v, plane, bank, regval;
    u8 b;

    switch (kind) {
    case UFONT_PIX_CGA2:
        off = (u16)((y >> 1) * 0x50 + (x >> 2));
        if (y & 1)
            off = (u16)(off + 0x2000);
        bit = (u16)(6 - ((x & 3) * 2));
        mask = (u16)(3u << bit);
        b = mem_rd8(make_far(0xB800, off), 0);
        b = (u8)((b & (u8)~mask) | (u8)((color & 3u) << bit));
        mem_wr8(make_far(0xB800, off), 0, b);
        break;
    case UFONT_PIX_CGA1:
        off = (u16)((y >> 1) * 0x50 + (x >> 3));
        if (y & 1)
            off = (u16)(off + 0x2000);
        bit = (u16)(0x80 >> (x & 7));
        b = mem_rd8(make_far(0xB800, off), 0);
        if (color & 1)
            b |= (u8)bit;
        else
            b &= (u8)~bit;
        mem_wr8(make_far(0xB800, off), 0, b);
        break;
    case UFONT_PIX_PLANAR:
        off = (u16)((ctx->drv->page_size * ctx->page) +
                    (u16)(y * (ctx->drv->width >> 3)) + (x >> 3));
        bit = (u16)(0x80 >> (x & 7));
        for (plane = 0; plane < ctx->drv->bits_per_pixel; plane++) {
            port_out8(0x03CE, 4);
            port_out8(0x03CF, (u8)plane);
            b = mem_rd8(make_far(ctx->drv->video_seg, off), 0);
            if (color & (1u << plane))
                b |= (u8)bit;
            else
                b &= (u8)~bit;
            /* Program EGA/VGA for a single-plane byte write (mode 0). */
            port_out8(0x03C4, 2);
            port_out8(0x03C5, (u8)(1u << plane));
            port_out8(0x03CE, 0); port_out8(0x03CF, 0);
            port_out8(0x03CE, 1); port_out8(0x03CF, 0);
            port_out8(0x03CE, 5); port_out8(0x03CF, 0);
            port_out8(0x03CE, 8); port_out8(0x03CF, 0xFF);
            mem_wr8(make_far(ctx->drv->video_seg, off), 0, b);
        }
        break;
    case UFONT_PIX_LINEAR320:
        off = (u16)(y * 320 + x);
        mem_wr8(make_far(0xA000, off), 0, (u8)(color & 0xFF));
        break;
    case UFONT_PIX_HERCULES:
        off = (u16)((ctx->page * 0x8000) + (y >> 2) * 0x5A +
                    (y & 3) * 0x2000 + (x >> 3));
        bit = (u16)(0x80 >> (x & 7));
        b = mem_rd8(make_far(0xB000, off), 0);
        if (color & 1)
            b |= (u8)bit;
        else
            b &= (u8)~bit;
        mem_wr8(make_far(0xB000, off), 0, b);
        break;
    case UFONT_PIX_BANK3CD:
        {
            u32 prod = ufont_mul16(y, ctx->drv->width);
            u32 addr = ufont_add32_u16(prod, x);
            off = ufont_lo16(addr);
            bank = (u16)(ufont_hi16(addr) & 0xFF);
        }
        if (ctx->last_bank != (int)bank) {
            ctx->last_bank = (int)bank;
            port_out8(0x03CD, (u8)(((bank * 9u) | 0x0040u) & 0xFFu));
        }
        mem_wr8(make_far(0xA000, off), 0, (u8)(color & 0xFF));
        break;
    case UFONT_PIX_BANKGC9:
        bank = (u16)(y >> 5);
        regval = (u16)((bank * 5u) & 0xFFu);
        if (ctx->last_bank != (int)bank) {
            if (ctx->last_bank >= 0 && (int)bank == ctx->last_bank + 1)
                ufont_helper_2a10(ctx);
            else {
                ctx->page_reg = (u8)regval;
                port_out16(0x03CE, (u16)(((u16)ctx->page_reg << 8) | 0x0009));
            }
            ctx->last_bank = (int)bank;
        }
        off = (u16)(((y & 31) * 640) + x);
        mem_wr8(make_far(0xA000, off), 0, (u8)(color & 0xFF));
        break;
    case UFONT_PIX_TSENG:
        {
            u32 prod = ufont_mul16(y, ctx->drv->width);
            u32 addr = ufont_add32_u16(prod, x);
            off = ufont_lo16(addr);
            bank = (u16)(ufont_hi16(addr) & 0xFF);
        }
        if (ctx->last_bank != (int)bank) {
            if (ctx->last_bank >= 0 && (int)bank == ctx->last_bank + 1) {
                ufont_helper_2c87(ctx);
            } else {
                ctx->page_reg = (u8)bank;
                {
                    u8 bh = (u8)bank;
                    u8 bl;
                    u8 al;
                    port_out16(0x03C4, (u16)(((u16)(bh & 1) << 8) | 0x00F9));
                    bl = (u8)((bh & 2) << 4);
                    al = port_in8(0x03CC);
                    al = (u8)((al & 0xDF) | bl);
                    port_out8(0x03C2, al);
                    port_out8(0x03C4, 0xF6);
                    al = port_in8(0x03C5);
                    bl = (u8)((bh >> 2) + 7);
                    bl = (u8)((~bl) & 5);
                    al = (u8)((al & 0xF0) | bl);
                    port_out8(0x03C5, al);
                }
            }
            ctx->last_bank = (int)bank;
        }
        mem_wr8(make_far(0xA000, off), 0, (u8)(color & 0xFF));
        break;
    default:
        (void)v;
        break;
    }
}

static void ufont_render_generic(GlyphContext UFONT_FAR *ctx, int kind)
{
    u16 row, col;
    u8 glyph_bit;
    u16 fg_val, bg_val;
    u16 old_val, pattern, new_val;
    int transparent;
    int style;
    int ignore_transparent_rop;
    int skip_bg;

    if (kind == UFONT_PIX_CGA1 || kind == UFONT_PIX_HERCULES) {
        if (ctx->xor_mask == 0) {
            fg_val = 1;
            bg_val = 0;
        } else {
            fg_val = 0;
            bg_val = 1;
        }
    } else if (kind == UFONT_PIX_CGA2) {
        fg_val = (u16)(ctx->fg_word & 3);
        bg_val = (u16)(ctx->bg_word & 3);
    } else if (kind == UFONT_PIX_PLANAR) {
        fg_val = (u16)(ctx->fg_word & 0x0F);
        bg_val = (u16)(ctx->bg_word & 0x0F);
    } else {
        fg_val = (u16)(ctx->fg_word & 0xFF);
        bg_val = (u16)(ctx->bg_word & 0xFF);
    }

    transparent = (ctx->flags & 0x20) != 0;
    /* The original callbacks treat unknown style values as OR (0x191e,
       0x1cde, 0x224e, 0x2416 and the banked callbacks all branch
       0/3/1/default). */
    style = (int)ctx->style;
    if (style != 0 && style != 1 && style != 3)
        style = 2;
    /* CGA 2-colour and Hercules callbacks only test the transparent flag in
       the style-0 path; for AND/OR/XOR they ignore it. */
    ignore_transparent_rop =
        (kind == UFONT_PIX_CGA1 || kind == UFONT_PIX_HERCULES);
    skip_bg = 0;

    for (row = 0; row < ctx->rows; row++) {
        for (col = 0; col < ctx->width_bits; col++) {
            glyph_bit = ufont_get_glyph_bit(ctx, row, col);
            skip_bg = 0;
            if (glyph_bit == 0 && transparent) {
                if (ignore_transparent_rop && style != 0) {
                    /* Keep the opaque background pattern. */
                } else if (kind == UFONT_PIX_CGA2) {
                    if (style == 0)
                        skip_bg = 1;
                    /* CGA2 AND/OR/XOR transparent uses a zero glyph mask. */
                } else {
                    /* Linear/planar/banked rasterizers skip transparent
                       background pixels for every ROP style. */
                    skip_bg = 1;
                }
            }
            if (skip_bg)
                continue;
            if (glyph_bit != 0)
                pattern = fg_val;
            else if (transparent && !(ignore_transparent_rop && style != 0))
                pattern = 0;
            else
                pattern = bg_val;
            if (style == 0) {
                ufont_put_pixel(kind, ctx, (u16)(ctx->x + col),
                                (u16)(ctx->y + row), pattern);
                continue;
            }
            old_val = ufont_get_pixel(kind, ctx, (u16)(ctx->x + col),
                                      (u16)(ctx->y + row));
            if (style == 1)
                new_val = (u16)(old_val & pattern);
            else if (style == 2)
                new_val = (u16)(old_val | pattern);
            else
                new_val = (u16)(old_val ^ pattern);
            ufont_put_pixel(kind, ctx, (u16)(ctx->x + col),
                            (u16)(ctx->y + row), new_val);
        }
    }

    /* Underline flag (bit 2): horizontal line WidthBits at Y+height_offset. */
    if (ctx->flags & 4) {
        for (col = 0; col < ctx->width_bits; col++)
            ufont_put_pixel(kind, ctx, (u16)(ctx->x + col),
                            (u16)(ctx->y + ctx->height_offset), fg_val);
    }

    /* Bold flag (bit 0): redraw at X+1 with transparent flag set. */
    if (ctx->flags & 1) {
        u16 saved_flags = ctx->slot_rec->flags;
        ctx->slot_rec->flags = 0x0020;
        DrawGlyph(ctx->ch, (u16)(ctx->x + 1), ctx->y);
        ctx->slot_rec->flags = saved_flags;
    }
}

/* =========================================================================
 * 0x150C0:191E -- callback mode 0 (320x200 4-colour CGA).
 * Expands FG/BG indices through DS:0x1CB4 colour table, then runs the
 * interleaved CGA raster path.
 * ========================================================================= */
static void ufont_cb_191e(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    u8 al = (u8)ctx->fg_word;
    u8 fpat = U.color_table[al & 3];
    ctx->fg_word = (u16)(((u16)fpat << 8) | fpat);
    al = (u8)ctx->bg_word;
    fpat = U.color_table[al & 3];
    ctx->bg_word = (u16)(((u16)fpat << 8) | fpat);
    ufont_render_generic(ctx, UFONT_PIX_CGA2);
}

/* =========================================================================
 * 0x150C0:1CDE -- callback mode 1 (640x200 2-colour CGA).
 * Sets xor_mask/inverted foreground based on FG==0 and runs interleaved
 * CGA 1-bit path.
 * ========================================================================= */
static void ufont_cb_1cde(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    ctx->xor_mask = 0xFFFF;
    if (ctx->fg_word != 0) {
        ctx->xor_mask = 0;
        ctx->fg_word = 0xFFFF;
    }
    ufont_render_generic(ctx, UFONT_PIX_CGA1);
}

/* =========================================================================
 * 0x150C0:1F7C -- callback EGA/VGA planar modes (2..7,10,14,15,18).
 * ========================================================================= */
static void ufont_cb_1f7c(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    port_out16(0x03C4, 0x0F02);       /* sequencer map mask = all planes */
    port_out16(0x03CE, (u16)(((ctx->style & 0xFF) << 11) | 0x0003));
    port_out16(0x03CE, 0x0A05);       /* GC mode */
    port_out16(0x03CE, 0x0007);
    ufont_render_generic(ctx, UFONT_PIX_PLANAR);
    /* Restore the EGA/VGA graphics-controller defaults exactly as the
       original callback epilogue at 0x150C0:221D..0x223B does. */
    port_out16(0x03C4, 0x0F02);
    port_out16(0x03CE, 0xFF08);
    port_out16(0x03CE, 0x0003);
    port_out16(0x03CE, 0x0005);
    port_out16(0x03CE, 0x0F07);
}

/* =========================================================================
 * 0x150C0:224E -- callback VGA 320x200 256-colour (mode 13h).
 * ========================================================================= */
static void ufont_cb_224e(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    ufont_render_generic(ctx, UFONT_PIX_LINEAR320);
}

/* =========================================================================
 * 0x150C0:2416 -- callback Hercules 720x348 mono.
 * ========================================================================= */
static void ufont_cb_2416(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    ctx->xor_mask = 0xFFFF;
    if (ctx->fg_word != 0) {
        ctx->xor_mask = 0;
        ctx->fg_word = 0xFFFF;
    }
    ufont_render_generic(ctx, UFONT_PIX_HERCULES);
}

/* =========================================================================
 * 0x150C0:26FD -- callback banked 256-colour modes (11..13) using port 3CDh
 * for bank selection (bank register value = (bank*9)|0x40).
 * ========================================================================= */
static void ufont_cb_26fd(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    ufont_render_generic(ctx, UFONT_PIX_BANK3CD);
}

/* =========================================================================
 * 0x150C0:2A10 -- helper inside callback 6: advance GC register-9 bank value
 * by 5 and reset destination offset DI to original X coordinate.
 * Original entry uses BP frame locals [bp-0x14] and [bp+8].
 * ========================================================================= */
static void ufont_helper_2a10(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    u8 bh = (u8)(ctx->page_reg + 5);
    ctx->page_reg = bh;
    port_out16(0x03CE, (u16)(((u16)bh << 8) | 0x0009));
    ctx->dest_di = ctx->x;    /* original DI := [bp+8] (destination X) */
}

/* =========================================================================
 * 0x150C0:2A29 -- callback GC-register-9 banked 640-wide 256-colour modes
 * (16/17; 32 scanlines per 0x5000-byte window).
 * ========================================================================= */
static void ufont_cb_2a29(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    u8 bh;
    port_out16(0x03CE, 0x050F);
    bh = (u8)(ctx->y >> 5);
    ctx->page_reg = (u8)(bh * 5);
    port_out16(0x03CE, (u16)(((u16)ctx->page_reg << 8) | 0x0009));
    ctx->last_bank = (int)bh;
    ufont_render_generic(ctx, UFONT_PIX_BANKGC9);
    port_out16(0x03CE, 0x0009);
    port_out16(0x03CE, 0x000F);
}

/* =========================================================================
 * 0x150C0:2C87 -- helper: increment bank byte [bp-0x14] and switch Tseng
 * bank through sequencer registers F9h/F6h, clock select 3CCh/3C2h and
 * sequencer data 3C5h.
 * ========================================================================= */
static void ufont_helper_2c87(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    u8 bh;
    u8 bl;
    u8 al;

    bh = (u8)(ctx->page_reg + 1);
    ctx->page_reg = bh;

    bl = (u8)(bh & 1);
    port_out16(0x03C4, (u16)(((u16)bl << 8) | 0x00F9));

    bl = (u8)(bh & 2);
    bl = (u8)(bl << 4);
    al = port_in8(0x03CC);
    al = (u8)((al & 0xDF) | bl);
    port_out8(0x03C2, al);

    port_out8(0x03C4, 0xF6);
    al = port_in8(0x03C5);
    bl = (u8)((bh >> 2) + 7);
    bl = (u8)((~bl) & 5);
    al = (u8)((al & 0xF0) | bl);
    port_out8(0x03C5, al);
}

/* =========================================================================
 * 0x150C0:2CD7 -- callback Tseng-banked 256-colour modes (19..21).
 * Original sets sequencer reg 6=EAh, computes initial 32-bit address bank,
 * inlines bank selection, renders, then writes sequencer reg 6=AEh.
 * ========================================================================= */
static void ufont_cb_2cd7(GlyphContext UFONT_FAR *vctx)
{
    GlyphContext UFONT_FAR *ctx = vctx;
    u32 addr;
    u8 bh;
    u8 bl;
    u8 al;

    port_out16(0x03C4, 0xEA06);

    addr = ufont_add32_u16(ufont_mul16(ctx->y, ctx->drv->width), ctx->x);
    bh = (u8)(ufont_hi16(addr) & 0xFF);
    ctx->page_reg = bh;
    ctx->last_bank = (int)bh;

    /* Inline bank-select sequence (same body as helper 0x2C87 without inc). */
    bl = (u8)(bh & 1);
    port_out16(0x03C4, (u16)(((u16)bl << 8) | 0x00F9));
    bl = (u8)(bh & 2);
    bl = (u8)(bl << 4);
    al = port_in8(0x03CC);
    al = (u8)((al & 0xDF) | bl);
    port_out8(0x03C2, al);
    port_out8(0x03C4, 0xF6);
    al = port_in8(0x03C5);
    bl = (u8)((bh >> 2) + 7);
    bl = (u8)((~bl) & 5);
    al = (u8)((al & 0xF0) | bl);
    port_out8(0x03C5, al);

    ufont_render_generic(ctx, UFONT_PIX_TSENG);

    port_out16(0x03C4, 0xAE06);
}

/* =========================================================================
 * 0x150C0:2FDB -- SetFontScale(x_scale, y_scale): optional aspect scaling;
 * aspect_active=0 only when both factors are 1.
 * ========================================================================= */
int SetFontScale(u16 x_scale, u16 y_scale)
{
    UFONT_ENTER();
    U.scale_x = x_scale;
    U.scale_y = y_scale;
    U.aspect_active = 1;
    if (x_scale == 1 && y_scale == 1)
        U.aspect_active = 0;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:301F -- DrawString(pascal_string_far_ptr, x, y).
 * Copies the length-prefixed string to a 0x92-byte local buffer, scans for
 * NUL up to 0x80 bytes, measures width (respecting fixed advance, spacing
 * and alignment in attr06), renders each glyph with DrawGlyph and advances
 * X (or Y when field_0c bit 3 is set).
 * ========================================================================= */
int DrawString(FarPtr str, u16 x, u16 y)
{
    char buf[0x92];
    u16 len;
    u16 scan;
    int h;
    TSlotRec UFONT_FAR *rec;
    TMemHandle mem_handle;
    FarPtr base;
    int err;
    u16 first_char, last_char;
    u16 width_table_ofs;
    u16 attr06, field0c;
    u16 fixed_advance, spacing;
    u16 total_width, adv;
    u16 ch;
    u16 height_rows, ascent_rows;
    int i;
    UFONT_ENTER();

    len = mem_rd8(str, 0);
    if (len > 0x91)
        len = 0x91;
    for (i = 0; i < (int)len; i++)
        buf[i] = (char)mem_rd8(str, (u16)(1 + i));
    buf[len] = '\0';

    /* Original scans for the terminator over at most 0x80 bytes. */
    scan = 0;
    while (scan < 0x80 && buf[scan] != '\0')
        scan++;
    if (scan == 0)
        { UFONT_LEAVE(); return 0; }
    len = scan;

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }

    err = ufont_resolve_font_slot((u16)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    mem_handle.ofs = rec->mem_ofs;
    mem_handle.seg = rec->mem_seg;
    err = ufont_lock_block(mem_handle, &base);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    first_char = block_rd16(base, 0x24);
    last_char = block_rd16(base, 0x26);
    height_rows = block_rd16(base, 0x52);
    ascent_rows = block_rd16(base, 0x2A);

    attr06 = rec->attr06;
    field0c = rec->field_0c;
    if ((rec->flags & 0x10) == 0)
        fixed_advance = 0;
    else
        fixed_advance = rec->field_14;
    spacing = rec->spacing;

    if (U.aspect_active != 0) {
        x = (u16)(x * U.scale_x);
        y = (u16)(y * U.scale_y);
    }

    /* Copy 0x200-byte glyph width table from block+width_table_ofs to the
       shared scratch buffer (DS:0x18AE in original). */
    width_table_ofs = block_rd16(base, 0x44);
    for (i = 0; i < 0x200; i++)
        U.font_buffer[i] = block_rd8(base, (u16)(width_table_ofs + (u16)i));

    /* First pass: measure total width. */
    total_width = 0;
    for (i = 0; i < (int)len; i++) {
        ch = (u16)(u8)buf[i];
        if (ch >= first_char && ch <= last_char) {
            if (fixed_advance != 0) {
                adv = fixed_advance;
            } else {
                adv = (u16)((u16)U.font_buffer[(ch - first_char) * 2] |
                            ((u16)U.font_buffer[(ch - first_char) * 2 + 1] << 8));
                if (i < (int)len - 1)
                    adv = (u16)(adv + spacing);
            }
            total_width = (u16)(total_width + adv);
        }
    }

    /* Apply alignment encoded in attr06: high byte = X alignment (2 centre,
       4 right), low byte = Y alignment (1 bottom, 2 baseline, 4 middle). */
    if (attr06 != 0x0108) {
        if ((u8)(attr06 >> 8) == 2)
            x = (u16)(x - (total_width >> 1));
        else if ((u8)(attr06 >> 8) == 4)
            x = (u16)(x - total_width);

        if ((u8)(attr06 & 0xFF) == 1)
            y = (u16)(y - height_rows);
        else if ((u8)(attr06 & 0xFF) == 2)
            y = (u16)(y - ascent_rows);
        else if ((u8)(attr06 & 0xFF) == 4)
            y = (u16)(y - (height_rows >> 1));
    }

    /* Second pass: draw glyphs and advance cursor. */
    for (i = 0; i < (int)len; i++) {
        ch = (u16)(u8)buf[i];
        if (ch >= first_char && ch <= last_char) {
            (void)DrawGlyph(ch, x, y);
            if (field0c & 8) {
                y = (u16)(y + height_rows);
            } else {
                if (fixed_advance != 0)
                    adv = fixed_advance;
                else
                    adv = (u16)((u16)U.font_buffer[(ch - first_char) * 2] |
                                ((u16)U.font_buffer[(ch - first_char) * 2 + 1] << 8));
                if (fixed_advance == 0)
                    adv = (u16)(adv + spacing);
                x = (u16)(x + adv);
            }
        }
    }
    { UFONT_LEAVE(); return 0; }
}
