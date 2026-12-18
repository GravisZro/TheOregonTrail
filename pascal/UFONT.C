/* UFONT implementations: define UFONT_C for high-level C bodies,
   otherwise use the byte-exact assembly-backed bodies. */
#ifdef UFONT_C
/*
 * UFONT_C branch -- high-level C implementation of original UFONT module.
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
 *   0x14BB SetFontLayoutFlags          0x14FE SetFontFlags
 *   0x1541 SetFontFixedAdvance         0x1584 SetFontSpacing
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
 *   0x189E uint16_t current_mode
 *   0x18A0 uint16_t display_active
 *   0x18A2 uint16_t current_page
 *   0x18A4 uint8_t  ems_signature[8] ("EMMXXXX0")
 *   0x18AE uint8_t  font_buffer[0x400] (GFT row scratch / header scratch)
 *   0x1CAE uint16_t scale_x
 *   0x1CB0 uint16_t scale_y
 *   0x1CB2 uint16_t aspect_active
 *   0x1CB4 uint8_t  color_table[4] (00 55 AA FF, CGA colour expansion)
 *   0x1CB8 uint16_t active_font_handle
 *   0x1CBA uint8_t  drivers_installed
 *   0x1CBC TSlotRec font_slots[51] (0x18 bytes each, ends 0x2184)
 *   0x2184 TDriverRec mode_table[22] (0x28 bytes each, ends 0x24F4)
 *   0x24F4 uint8_t  crtc_table_a[12]
 *   0x2500 uint8_t  crtc_table_b[12]
 *
 * Linked build (Turbo Pascal 5.0 + TASM 2.01):
 *
 *   TASM UFONTASM.ASM
 *   TPC UFONT.PAS
 *
 * UFONTASM.ASM is the complete 0x321E-byte module reconstructed from the
 * original code (all 5144 instructions, 0x000B..0x321D), with only relocated
 * data/code-segment operands.  This UFONT.C file remains as the high-level C
 * semantic reference and can still be compiled with Turbo C 2.01 by itself;
 * it is no longer linked by UFONT.PAS.
 */

#include <stddef.h>
#include <string.h>
#define UFONT_LAYOUT_ASSERT(cond) ((cond) ? 1 : -1)

typedef unsigned char  uint8_t;
typedef signed char    int8_t;
typedef unsigned short uint16_t;
typedef signed short   int16_t;
typedef unsigned long  uint32_t;
typedef signed long    int32_t;
#define UFONT_INLINE static
#define offsetof(type, member) ((size_t)(&(((type *)0)->member)))

#define UFONT_PACKED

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
    uint16_t slot;        /* +0x00 */
    uint16_t mem_ofs;     /* +0x02 */
    uint16_t mem_seg;     /* +0x04 */
    uint16_t alignment_flags;      /* +0x06 */
    uint16_t color_fg;    /* +0x08 */
    uint16_t color_bg;    /* +0x0A */
    uint16_t layout_flags;    /* +0x0C */
    uint16_t flags;       /* +0x0E */
    uint16_t style;       /* +0x10 */
    uint16_t y_adjust;    /* +0x12 */
    uint16_t fixed_advance;    /* +0x14 */
    uint16_t spacing;     /* +0x16 */
} TSlotRec;

/* Display mode record at DS:0x2184, size 0x28. */
typedef struct UFONT_PACKED {
    uint8_t  index_byte;          /* +0x00 */
    uint8_t  reserved[0x15];      /* +0x01..+0x15 */
    uint8_t  video_mode;          /* +0x16 */
    uint8_t  mode_flags;            /* +0x17 */
    uint16_t width;               /* +0x18 */
    uint16_t height;              /* +0x1A */
    uint8_t  bits_per_pixel;      /* +0x1C */
    uint8_t  pages;               /* +0x1D */
    uint16_t video_seg;           /* +0x1E */
    uint16_t page_size;           /* +0x20 */
    uint16_t mode_kind;           /* +0x22 */
    uint16_t callback_ofs;        /* +0x24 */
    uint16_t callback_seg;        /* +0x26 */
} TDriverRec;

/* Memory-block handle stored as two 16-bit words (offset, segment). */
typedef struct UFONT_PACKED {
    uint16_t ofs;
    uint16_t seg;
} TMemHandle;

/* Real-mode far pointer.  Field order matches a 16-bit far pointer
   (offset in the low word, segment in the high word). */
typedef struct UFONT_PACKED {
    uint16_t off;
    uint16_t seg;
} FarPtr;

/* Complete private data area of the unit, laid out like DS:0x189E..0x250B. */
typedef struct UFONT_PACKED {
    uint16_t       current_mode;         /* DS:0x189E */
    uint16_t       display_active;       /* DS:0x18A0 */
    uint16_t       current_page;         /* DS:0x18A2 */
    uint8_t        ems_signature[8];     /* DS:0x18A4 */
    uint8_t        pad_18ac[2];          /* DS:0x18AC */
    uint8_t        font_buffer[0x400];   /* DS:0x18AE */
    uint16_t       scale_x;              /* DS:0x1CAE */
    uint16_t       scale_y;              /* DS:0x1CB0 */
    uint16_t       aspect_active;        /* DS:0x1CB2 */
    uint8_t        color_table[4];       /* DS:0x1CB4 */
    uint16_t       active_font_handle;   /* DS:0x1CB8 */
    uint8_t        drivers_installed;    /* DS:0x1CBA */
    uint8_t        pad_1cbb;             /* DS:0x1CBB */
    TSlotRec  font_slots[0x33];     /* DS:0x1CBC (51 * 0x18 = 0x4C8) */
    TDriverRec mode_table[0x16];    /* DS:0x2184 (22 * 0x28 = 0x370) */
    uint8_t        crtc_table_a[12];     /* DS:0x24F4 */
    uint8_t        crtc_table_b[12];     /* DS:0x2500 */
} UFontData;

/* Storage is declared by the Turbo Pascal UFONT unit stub so TP5 can link
   the object without a C data segment or group record. */
extern UFontData U;

/* Compile-time layout checks (C89-compatible typedef trick). */
typedef char ufont_assert_slot_size[UFONT_LAYOUT_ASSERT((sizeof(TSlotRec) == 0x18))];
typedef char ufont_assert_driver_size[UFONT_LAYOUT_ASSERT((sizeof(TDriverRec) == 0x28))];
typedef char ufont_assert_handle_size[UFONT_LAYOUT_ASSERT((sizeof(TMemHandle) == 4))];
typedef char ufont_assert_farptr_size[UFONT_LAYOUT_ASSERT((sizeof(FarPtr) == 4))];
typedef char ufont_assert_data_size[UFONT_LAYOUT_ASSERT((sizeof(UFontData) == 0xC6E))];
typedef char ufont_assert_offs_slots[UFONT_LAYOUT_ASSERT((offsetof(UFontData, font_slots) == 0x41E))];
typedef char ufont_assert_offs_modes[UFONT_LAYOUT_ASSERT((offsetof(UFontData, mode_table) == 0x8E6))];
typedef char ufont_assert_offs_crtca[UFONT_LAYOUT_ASSERT((offsetof(UFontData, crtc_table_a) == 0xC56))];
typedef char ufont_assert_offs_crtcb[UFONT_LAYOUT_ASSERT((offsetof(UFontData, crtc_table_b) == 0xC62))];

/* Constant bytes emitted as code, not as a C data segment, so TP5 can link
   the object (TPC cannot merge Turbo C data segments/groups). */
static uint8_t version_byte(uint16_t i)
{
    switch (i) {
    case 0: return (uint8_t)'1';
    case 1: return (uint8_t)'.';
    case 2: return (uint8_t)'0';
    case 3: return (uint8_t)'1';
    default: return 0;
    }
}

static uint8_t ems_byte(uint16_t i)
{
    switch (i) {
    case 0: return (uint8_t)'E';
    case 1: return (uint8_t)'M';
    case 2: return (uint8_t)'M';
    case 3: return (uint8_t)'X';
    case 4: return (uint8_t)'X';
    case 5: return (uint8_t)'X';
    case 6: return (uint8_t)'X';
    case 7: return (uint8_t)'0';
    default: return 0;
    }
}

static uint8_t color_init_byte(uint16_t i)
{
    switch (i) {
    case 0: return 0x00;
    case 1: return 0x55;
    case 2: return 0xAA;
    default: return 0xFF;
    }
}

static uint8_t crtc_a_byte(uint16_t i)
{
    switch (i) {
    case 0: return 0x35; case 1: return 0x2D; case 2: return 0x2E;
    case 3: return 0x07; case 4: return 0x5B; case 5: return 0x02;
    case 6: return 0x57; case 7: return 0x57; case 8: return 0x02;
    case 9: return 0x03; case 10: return 0x00; default: return 0x00;
    }
}

static uint8_t crtc_b_byte(uint16_t i)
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
    uint16_t ax, bx, cx, dx;
    uint16_t bp, si, di;
    uint16_t ds, es;
    uint16_t flags;
} X86Regs;

#define REG_AH(r) ((uint8_t)(((r).ax) >> 8))
#define REG_AL(r) ((uint8_t)(((r).ax) & 0xFF))
#define REG_CF(r) ((r).flags & 1)

UFONT_INLINE FarPtr make_far(uint16_t seg, uint16_t off)
{
    FarPtr p;
    p.off = off;
    p.seg = seg;
    return p;
}

/* 32-bit arithmetic helpers built from 16-bit operations so Turbo C does not
   emit unresolved LX*@ runtime-library calls into the Pascal object. */
typedef union {
    uint32_t l;
    struct { uint16_t lo; uint16_t hi; } w;
} UFontU32;

static uint32_t ufont_mul16(uint16_t a, uint16_t b)
{
    UFontU32 r;
    uint16_t al = (uint16_t)(a & 0xFF);
    uint16_t ah = (uint16_t)(a >> 8);
    uint16_t bl = (uint16_t)(b & 0xFF);
    uint16_t bh = (uint16_t)(b >> 8);
    uint16_t p0 = (uint16_t)(al * bl);
    uint16_t p1 = (uint16_t)(al * bh);
    uint16_t p2 = (uint16_t)(ah * bl);
    uint16_t p3 = (uint16_t)(ah * bh);
    uint16_t mid = (uint16_t)((p1 & 0xFF) + (p2 & 0xFF));
    uint16_t lo = (uint16_t)(p0 + (uint16_t)(mid << 8));
    uint16_t carry = (uint16_t)(lo < p0);
    r.w.lo = lo;
    r.w.hi = (uint16_t)((p1 >> 8) + (p2 >> 8) + p3 + (mid >> 8) + carry);
    return r.l;
}

static uint32_t ufont_add32_u16(uint32_t v, uint16_t x)
{
    UFontU32 r;
    uint16_t oldlo;
    r.l = v;
    oldlo = r.w.lo;
    r.w.lo = (uint16_t)(oldlo + x);
    if (r.w.lo < oldlo)
        r.w.hi++;
    return r.l;
}

static uint32_t ufont_shl_u16(uint16_t v, uint16_t n)
{
    UFontU32 r;
    if (n == 0) {
        r.w.lo = v;
        r.w.hi = 0;
    } else {
        r.w.lo = (uint16_t)(v << n);
        r.w.hi = (uint16_t)(v >> (16 - n));
    }
    return r.l;
}

static uint16_t ufont_hi16(uint32_t v)
{
    UFontU32 r;
    r.l = v;
    return r.w.hi;
}

static uint16_t ufont_lo16(uint32_t v)
{
    UFontU32 r;
    r.l = v;
    return r.w.lo;
}

static void ufont_zero(void UFONT_FAR *p, uint16_t n)
{
    uint8_t UFONT_FAR *q = (uint8_t UFONT_FAR *)p;
    while (n != 0) {
        *q++ = 0;
        n--;
    }
}

static void ufont_copy_slot(TSlotRec UFONT_FAR *dst, const TSlotRec UFONT_FAR *src)
{
    uint8_t UFONT_FAR *d = (uint8_t UFONT_FAR *)dst;
    const uint8_t UFONT_FAR *s = (const uint8_t UFONT_FAR *)src;
    uint16_t i;
    for (i = 0; i < 0x18; i++)
        d[i] = s[i];
}


#include <dos.h>
#include <conio.h>

static uint8_t mem_rd8(FarPtr p, uint16_t off)
{
    uint8_t far *q = (uint8_t far *)MK_FP(p.seg, (uint16_t)(p.off + off));
    return *q;
}

static uint16_t mem_rd16(FarPtr p, uint16_t off)
{
    uint16_t far *q = (uint16_t far *)MK_FP(p.seg, (uint16_t)(p.off + off));
    return *q;
}

static void mem_wr8(FarPtr p, uint16_t off, uint8_t v)
{
    uint8_t far *q = (uint8_t far *)MK_FP(p.seg, (uint16_t)(p.off + off));
    *q = v;
}

static void mem_wr16(FarPtr p, uint16_t off, uint16_t v)
{
    uint16_t far *q = (uint16_t far *)MK_FP(p.seg, (uint16_t)(p.off + off));
    *q = v;
}

static uint8_t port_in8(uint16_t port)
{
    _DX = port;
    asm in al, dx;
    return (uint8_t)_AL;
}

static void port_out8(uint16_t port, uint8_t v)
{
    _DX = port;
    _AL = v;
    asm out dx, al;
}

static void port_out16(uint16_t port, uint16_t v)
{
    _DX = port;
    _AX = v;
    asm out dx, ax;
}

/* Real-mode INT wrapper is implemented in UFONTASM.ASM (UFONT_X86_INT):
   Turbo C's _BP pseudo-register assignment clobbers the C frame pointer,
   so the register save/restore and INT instruction live in assembly. */
void ufont_x86_int(uint8_t vec, X86Regs UFONT_FAR *r);

/* Far pointer to a C object in the real-mode program's data/stack segment. */
static FarPtr farptr_of(const void UFONT_FAR *ptr)
{
    return make_far((uint16_t)FP_SEG(ptr), (uint16_t)FP_OFF(ptr));
}


/* Block-relative memory helpers (base is the locked font block). */
static uint8_t block_rd8(FarPtr base, uint16_t off)       { return mem_rd8(base, off); }
static uint16_t block_rd16(FarPtr base, uint16_t off)     { return mem_rd16(base, off); }
static void block_wr8(FarPtr base, uint16_t off, uint8_t v){ mem_wr8(base, off, v); }
static void block_wr16(FarPtr base, uint16_t off, uint16_t v){ mem_wr16(base, off, v); }

/* Copy a Pascal string (length byte + chars) from a far pointer into a
   NUL-terminated local buffer, exactly like the original rep-movsb copies. */
static uint16_t copy_pascal_name(FarPtr src, char UFONT_FAR *dst, uint16_t max_len)
{
    uint16_t len = mem_rd8(src, 0);
    uint16_t i;
    if (len > max_len)
        len = max_len;
    for (i = 0; i < len; i++)
        dst[i] = (char)mem_rd8(src, (uint16_t)(1 + i));
    dst[len] = '\0';
    return len;
}

/* =========================================================================
 * Pixel rasteriser context (the shared BP frame locals of original 0x164D
 * and the mode callbacks).
 * ========================================================================= */
typedef struct {
    uint16_t x;                      /* [bp+8] */
    uint16_t y;                      /* [bp+6] */
    uint16_t ch;                     /* [bp+0xA] */
    uint16_t fg_word;                /* [bp-0x2C] */
    uint16_t bg_word;                /* [bp-0x2E] */
    uint16_t flags;                  /* [bp-0x30] */
    uint16_t style;                  /* [bp-0x2A] */
    uint16_t width_bits;             /* [bp-0x24] */
    uint16_t bitmap_ofs;             /* [bp-0x22] */
    FarPtr bitmap;              /* [bp-0x22] + DS from [bp-0x28] block +0x4E */
    uint16_t height_offset;          /* [bp-0x32] */
    uint16_t slot;                   /* [bp-0x28] */
    uint16_t page;                   /* [bp-0x36] */
    uint16_t dest_di;                /* original DI video offset / reset to X */
    uint16_t row_stride;             /* [bp-0x28]+0x50 */
    uint16_t rows;                   /* [bp-0x28]+0x52 */
    FarPtr font_data;           /* DS:SI block base */
    TSlotRec UFONT_FAR *slot_rec;
    TDriverRec UFONT_FAR *drv;
    uint8_t  page_reg;               /* [bp-0x14] */
    uint16_t xor_mask;               /* [bp-0x08] */
    int last_bank;              /* C cache of current hardware bank */
    int first_bank_valid;
} GlyphContext;

/* Layout contract consumed by UFONTASM.ASM's raw-callback dispatcher. */
typedef char ufont_assert_ctx_size[UFONT_LAYOUT_ASSERT((sizeof(GlyphContext) == 0x35))];
typedef char ufont_assert_ctx_x[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, x) == 0))];
typedef char ufont_assert_ctx_y[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, y) == 2))];
typedef char ufont_assert_ctx_ch[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, ch) == 4))];
typedef char ufont_assert_ctx_fg[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, fg_word) == 6))];
typedef char ufont_assert_ctx_bg[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, bg_word) == 8))];
typedef char ufont_assert_ctx_flags[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, flags) == 10))];
typedef char ufont_assert_ctx_style[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, style) == 12))];
typedef char ufont_assert_ctx_wbits[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, width_bits) == 14))];
typedef char ufont_assert_ctx_bmofs[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, bitmap_ofs) == 16))];
typedef char ufont_assert_ctx_hoff[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, height_offset) == 22))];
typedef char ufont_assert_ctx_slot[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, slot) == 24))];
typedef char ufont_assert_ctx_page[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, page) == 26))];
typedef char ufont_assert_ctx_font[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, font_data) == 34))];
typedef char ufont_assert_ctx_drv[UFONT_LAYOUT_ASSERT((offsetof(GlyphContext, drv) == 42))];

/* =========================================================================
 * Forward declarations (definitions follow in original module order).
 * ========================================================================= */

int  Initialize(uint16_t handle);
int  GetCurrentMode(void);
int  SetDisplayMode(uint16_t mode);
static int ufont_resolve_driver_record(uint16_t index, TDriverRec UFONT_FAR * UFONT_FAR *out);
int  GetVersionString(FarPtr buffer);
static int ufont_resolve_font_slot(uint16_t slot, TSlotRec UFONT_FAR * UFONT_FAR *out);
int  SetPage(uint16_t page);
void InitLibrary(void);
extern void ufont_set_mda_crtc_mode(uint8_t mode);
extern int  ufont_run_callback(uint16_t callback_ofs, GlyphContext UFONT_FAR *ctx);
static int ufont_set_video_control(uint16_t value);
int  SelectFont(uint16_t handle);
int  GetActiveFont(void);
static int ufont_copy_font_record(uint16_t slot, FarPtr dest);
static int ufont_find_free_font_slot(void);
static int ufont_register_font(TMemHandle h);
static int ufont_clone_font_slot(uint16_t source_slot);
static int ufont_unregister_font(uint16_t handle);
static int ufont_check_ems_driver(void);
static int32_t ufont_calc_font_file_size(FarPtr filename);
static int32_t ufont_get_available_memory(uint16_t mode);
static int ufont_allocate_block(uint32_t size, TMemHandle UFONT_FAR *h, uint16_t mode);
static int ufont_free_block(TMemHandle h);
static int ufont_lock_block(TMemHandle h, FarPtr UFONT_FAR *out);
static int ufont_load_font_data(TMemHandle h, FarPtr filename);
int  LoadFont(uint16_t mode, FarPtr filename);
int  CreateBuiltinFont(uint16_t mode, uint16_t font_type);
int  UnloadFont(uint16_t handle);
int  SetFontColors(uint16_t ForegroundColor, uint16_t BackgroundColor);
int  SetFontStyle(uint16_t StyleWord, uint16_t AttributeMask);
int  SetFontLayoutFlags(uint16_t LayoutFlags);
int  SetFontFlags(uint16_t FontFlags);
int  SetFontFixedAdvance(uint16_t FixedAdvance);
int  SetFontSpacing(uint16_t CharSpacing);
int  SetFontYAdjust(uint16_t YAdjust);
int  SetFontRenderMode(uint16_t RenderMode);
int  DrawGlyph(uint16_t ch, uint16_t x, uint16_t y);
void InstallDrivers(void);

int  SetFontScale(uint16_t x_scale, uint16_t y_scale);
int  DrawString(FarPtr str, uint16_t x, uint16_t y);

/* =========================================================================
 * 0x150C0:000B -- Initialize(handle): select mode/font driver record 0..21.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:0043 -- GetCurrentMode().
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:0072 -- SetDisplayMode(mode): 0 = text/disable, 1 = graphics.
 * Uses the selected mode record and INT 10h; mode record 9 uses the special
 * MDA/Hercules CRTC programming helper.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:010A -- Resolve mode index 0..21 to its display-mode record.
 * Original returns pointer in DX:AX with AX < 0 on error; in C we return the
 * status and the record pointer through an output argument.
 * ========================================================================= */
static int ufont_resolve_driver_record(uint16_t index, TDriverRec UFONT_FAR * UFONT_FAR *out)
{
    TDriverRec UFONT_FAR *p;
    UFONT_ENTER();
    if (index > 0x0015)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    p = &U.mode_table[index];
    if (p->index_byte != (uint8_t)index)
        { UFONT_LEAVE(); return UFONT_ERR_FONT_RANGE; }
    *out = p;
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:0162 -- Copy version string "1.01" + NUL to far buffer.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:019D -- Resolve font slot index 0..50 to its slot record.
 * ========================================================================= */
static int ufont_resolve_font_slot(uint16_t slot, TSlotRec UFONT_FAR * UFONT_FAR *out)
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

/* =========================================================================
 * 0x150C0:0237 -- InitLibrary: initialises the font slot template, all 22
 * display-mode records, colour expansion table, EMS signature and the two
 * MDA CRTC tables.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:0922 -- SetMdaCrtcMode raw assembly is in UFONTASM.ASM.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:0976 -- SetVideoControl(value): write value (or 1 for values
 * other than 1/3) to port 3BFh.
 * ========================================================================= */
static int ufont_set_video_control(uint16_t value)
{
    uint16_t v;
    UFONT_ENTER();
    v = value;
    if (v != 3 && v != 1)
        v = 1;
    port_out8(0x03BF, (uint8_t)v);
    { UFONT_LEAVE(); return 0; }
}

/* =========================================================================
 * 0x150C0:09AB -- SelectFont(handle): validate slot and make it active.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:09F7 -- GetActiveFont().
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:0A26 -- CopyFontRecord(slot, far dest): copy 0x18-byte slot.
 * ========================================================================= */
static int ufont_copy_font_record(uint16_t slot, FarPtr dest)
{
    TSlotRec UFONT_FAR *rec;
    const uint8_t *src;
    int err;
    uint16_t i;
    UFONT_ENTER();

    err = ufont_resolve_font_slot(slot, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    src = (const uint8_t *)rec;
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
    dst->slot = (uint16_t)slot;
    dst->mem_seg = h.seg;
    dst->mem_ofs = h.ofs;

    err = ufont_lock_block(h, &base);
    if (err != 0)
        { UFONT_LEAVE(); return err; }

    dst->fixed_advance = block_rd16(base, 0x32);
    dst->y_adjust = 0;
    dst->spacing = 0;
    { UFONT_LEAVE(); return slot; }
}

/* =========================================================================
 * 0x150C0:0B3F -- CloneFontSlot(source_slot): find free slot and copy an
 * existing slot record into it.
 * ========================================================================= */
static int ufont_clone_font_slot(uint16_t source_slot)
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
    dst->slot = (uint16_t)new_slot;
    { UFONT_LEAVE(); return new_slot; }
}

/* =========================================================================
 * 0x150C0:0BA8 -- UnregisterFont(handle): mark slot free (0xFFFF).
 * ========================================================================= */
static int ufont_unregister_font(uint16_t handle)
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
    ufont_x86_int(0x21, &r);

    for (i = 0; i < 8; i++) {
        if (mem_rd8(make_far(r.es, 0x000A), (uint16_t)i) != ems_byte(i))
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
static int32_t ufont_calc_font_file_size(FarPtr filename)
{
    char name_buf[0x8A];
    uint16_t handle;
    uint16_t i;
    uint16_t count;
    uint16_t rows;
    uint16_t row_bytes;
    uint16_t diff;
    uint16_t bytes;
    uint16_t seek_lo, seek_hi;
    int32_t result;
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
    ufont_x86_int(0x21, &r);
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
    ufont_x86_int(0x21, &r);
    if (r.ax != 0x0054) {
        result = UFONT_ERR_FILE_READ;
        goto close_file;
    }

    rows = (uint16_t)((uint16_t)U.font_buffer[0x52] |
                 ((uint16_t)U.font_buffer[0x53] << 8));
    seek_lo = (uint16_t)((uint16_t)U.font_buffer[0x48] |
                    ((uint16_t)U.font_buffer[0x49] << 8));
    seek_hi = (uint16_t)((uint16_t)U.font_buffer[0x4A] |
                    ((uint16_t)U.font_buffer[0x4B] << 8));

    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;                    /* seek to bit-offset table */
    r.bx = handle;
    r.cx = seek_hi;
    r.dx = seek_lo;
    ufont_x86_int(0x21, &r);

    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;                    /* read 0x202-byte table */
    r.bx = handle;
    r.cx = 0x0202;
    {
        FarPtr p = farptr_of(U.font_buffer);
        r.ds = p.seg;
        r.dx = p.off;
    }
    ufont_x86_int(0x21, &r);

    count = (uint16_t)(((uint16_t)U.font_buffer[0x26] |
                   ((uint16_t)U.font_buffer[0x27] << 8)) -
                  ((uint16_t)U.font_buffer[0x24] |
                   ((uint16_t)U.font_buffer[0x25] << 8)) + 1);
    row_bytes = 0;
    for (i = 0; i < count; i++) {
        diff = (uint16_t)(((uint16_t)U.font_buffer[2 + i * 2] |
                      ((uint16_t)U.font_buffer[3 + i * 2] << 8)) -
                     ((uint16_t)U.font_buffer[i * 2] |
                      ((uint16_t)U.font_buffer[1 + i * 2] << 8)));
        bytes = (uint16_t)(diff >> 3);
        if (diff & 7)
            bytes++;
        row_bytes = (uint16_t)(row_bytes + bytes);
    }

    result = (int32_t)ufont_add32_u16(ufont_mul16(rows, row_bytes), 0x0456);

close_file:
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3E00;                    /* close */
    r.bx = handle;
    ufont_x86_int(0x21, &r);
    { UFONT_LEAVE(); return result; }
}

/* =========================================================================
 * 0x150C0:0D3D -- GetAvailableMemory(mode): 0 = EMS total bytes (INT 67h
 * AH=42h), 1 = largest DOS block bytes (INT 21h AH=48h with BX=FFFFh).
 * ========================================================================= */
static int32_t ufont_get_available_memory(uint16_t mode)
{
    X86Regs r;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (mode == 0) {
        r.ax = 0x4200;                /* EMS available pages -> BX */
        ufont_x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        { UFONT_LEAVE(); return (int32_t)ufont_shl_u16(r.bx, 14); }
    } else if (mode == 1) {
        r.bx = 0xFFFF;
        r.ax = 0x4800;                /* DOS allocate probe */
        ufont_x86_int(0x21, &r);
        { UFONT_LEAVE(); return (int32_t)ufont_shl_u16(r.bx, 4); }
    }
    { UFONT_LEAVE(); return UFONT_ERR_INVALID_MEM_MODE; }
}

/* =========================================================================
 * 0x150C0:0D98 -- AllocateBlock(size, handle, mode): allocate EMS pages
 * (mode 0, INT 67h AH=42h/43h) or conventional DOS paragraphs (mode 1,
 * INT 21h AH=48h).  Stores [offset=handle or 0, segment=0 or seg].
 * ========================================================================= */
static int ufont_allocate_block(uint32_t size, TMemHandle UFONT_FAR *h, uint16_t mode)
{
    X86Regs r;
    uint16_t pages;
    uint16_t paras;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (mode == 0) {
        uint16_t sz_hi = ufont_hi16(size);
        uint16_t sz_lo = ufont_lo16(size);
        pages = (uint16_t)((sz_hi << 2) + (sz_lo >> 14));
        if ((sz_lo & 0x3FFF) != 0)
            pages++;

        r.ax = 0x4200;                /* EMS available pages -> BX */
        ufont_x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        if (pages > r.bx)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_NO_PAGES; }

        r.bx = pages;
        r.ax = 0x4300;                /* EMS allocate pages -> DX handle */
        ufont_x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        h->ofs = r.dx;
        h->seg = 0;
        { UFONT_LEAVE(); return 0; }
    } else if (mode == 1) {
        uint16_t sz_hi = ufont_hi16(size);
        uint16_t sz_lo = ufont_lo16(size);
        if (sz_hi >= 0x0010)
            { UFONT_LEAVE(); return UFONT_ERR_OUT_OF_MEMORY; }
        paras = (uint16_t)(((sz_hi << 12) | (sz_lo >> 4)) + 1);
        r.bx = paras;
        r.ax = 0x4800;                /* DOS allocate paragraphs -> AX */
        ufont_x86_int(0x21, &r);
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
        ufont_x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }
        { UFONT_LEAVE(); return 0; }
    } else {
        r.es = h.seg;
        r.ax = 0x4900;                /* DOS free memory */
        ufont_x86_int(0x21, &r);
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
    uint16_t handle;
    uint16_t count;
    uint16_t limit;
    uint16_t i;
    int failed;
    int ems;
    UFONT_ENTER();

    ufont_zero(&r, sizeof(r));
    if (h.seg == 0) {
        handle = h.ofs;
        r.dx = handle;
        r.ax = 0x4C00;                /* EMS get handle page count -> BX */
        ufont_x86_int(0x67, &r);
        if (REG_AH(r) != 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }

        count = r.bx;
        limit = count;
        if (limit > 4)
            limit = 4;

        failed = 0;
        for (i = 0; i < limit; i++) {
            r.ax = (uint16_t)(0x4400 | (i & 0xFF)); /* map logical page i to phys i */
            r.bx = i;
            r.dx = handle;
            ufont_x86_int(0x67, &r);
            if (REG_AH(r) != 0) {
                failed = 1;
                break;
            }
        }
        if (failed)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_STATUS; }

        r.ax = 0x4100;                /* EMS get page frame segment -> BX */
        ufont_x86_int(0x67, &r);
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
    uint16_t handle;
    FarPtr base;
    uint16_t row_read_size;
    uint16_t first_char, last_char, glyph_count;
    uint16_t table_base;
    uint16_t bitmap_ofs;
    uint16_t bit_ofs, width_diff, bit_start;
    uint16_t byte_count, shift_cl, src_cl;
    uint16_t mask_ch;
    uint16_t src_idx;
    uint16_t di, bx, dx, w;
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
    ufont_x86_int(0x21, &r);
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
    ufont_x86_int(0x21, &r);

    row_read_size = block_rd16(base, 0x50);
    block_wr16(base, 0x44, 0x0054);
    block_wr16(base, 0x46, 0x0000);

    /* Seek to and read 0x202-byte bit-offset table. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;
    r.bx = handle;
    r.cx = 0;
    r.dx = block_rd16(base, 0x48);
    ufont_x86_int(0x21, &r);

    block_wr16(base, 0x48, 0x0254);
    bx = 0x0254;
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3F00;
    r.bx = handle;
    r.cx = 0x0202;
    r.ds = base.seg;
    r.dx = (uint16_t)(base.off + bx);
    ufont_x86_int(0x21, &r);

    /* Seek to compressed bitmap stream. */
    ufont_zero(&r, sizeof(r));
    r.ax = 0x4200;
    r.bx = handle;
    r.cx = 0;
    r.dx = block_rd16(base, 0x4C);
    ufont_x86_int(0x21, &r);

    bx = 0x0254 + 0x0202;
    block_wr16(base, 0x4E, base.seg);
    block_wr16(base, 0x4C, bx);

    first_char = block_rd16(base, 0x24);
    last_char = block_rd16(base, 0x26);
    glyph_count = (uint16_t)(last_char - first_char + 1);

    /* Build width table at +0x54 from consecutive bit-offset differences. */
    di = block_rd16(base, 0x44);
    for (glyph_index = 0; glyph_index < glyph_count; glyph_index++) {
        width_diff = (uint16_t)(block_rd16(base, (uint16_t)(0x254 + glyph_index * 2 + 2)) -
                           block_rd16(base, (uint16_t)(0x254 + glyph_index * 2)));
        block_wr16(base, di, width_diff);
        di = (uint16_t)(di + 2);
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
        ufont_x86_int(0x21, &r);
        if (REG_CF(r)) {
            result = UFONT_ERR_READ_ROW;
            goto close_file;
        }

        bx = bitmap_ofs;
        di = table_base;
        for (glyph_index = 0; glyph_index < glyph_count; glyph_index++) {
            bit_ofs = block_rd16(base, di);
            bit_start = (uint16_t)(bit_ofs & 7);
            src_idx = (uint16_t)(bit_ofs >> 3);
            width_diff = (uint16_t)(block_rd16(base, (uint16_t)(di + 2)) - bit_ofs);
            if (width_diff != 0) {
                byte_count = (uint16_t)(width_diff >> 3);
                if (width_diff & 7)
                    byte_count++;
                shift_cl = (uint16_t)(((width_diff & 7) ^ 7));
                shift_cl++;
                shift_cl &= 7;
                mask_ch = (uint16_t)((uint16_t)0x00FF << shift_cl);
                src_cl = bit_start;

                dx = byte_count;
                if (dx != 0) {
                    while (dx > 1) {
                        w = (uint16_t)(((uint16_t)U.font_buffer[src_idx] << 8) |
                                  (uint16_t)U.font_buffer[(uint16_t)(src_idx + 1)]);
                        w = (uint16_t)(w << src_cl);
                        block_wr8(base, bx, (uint8_t)(w >> 8));
                        bx++;
                        src_idx++;
                        dx--;
                    }
                    w = (uint16_t)(((uint16_t)U.font_buffer[src_idx] << 8) |
                              (uint16_t)U.font_buffer[(uint16_t)(src_idx + 1)]);
                    w = (uint16_t)(w << src_cl);
                    block_wr8(base, bx, (uint8_t)((w >> 8) & mask_ch));
                    bx++;
                    src_idx++;
                }
            }
            di = (uint16_t)(di + 2);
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
        w = (uint16_t)(block_rd16(base, (uint16_t)(di + 2)) - bx);
        byte_count = (uint16_t)(w >> 3);
        if (w & 7)
            byte_count++;
        dx = (uint16_t)(dx + byte_count);
        bx = block_rd16(base, (uint16_t)(di + 2));
        block_wr16(base, (uint16_t)(di + 2), dx);
        di = (uint16_t)(di + 2);
    }
    block_wr16(base, 0x50, dx);
    result = 0;

close_file:
    ufont_zero(&r, sizeof(r));
    r.ax = 0x3E00;
    r.bx = handle;
    ufont_x86_int(0x21, &r);
    { UFONT_LEAVE(); return result; }
}

/* =========================================================================
 * 0x150C0:1155 -- LoadFont(filename, mode): find free slot, query memory
 * availability and file decoded size, allocate block, decode data, register
 * font slot.  Frees block only if registration fails.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:1226 -- CreateBuiltinFont(font_type, mode): build font object
 * around BIOS ROM 8x8 (type 3/default at F000:FA6E), 8x14 (type 2, INT 10h
 * AH=11h AL=30h BH=2) or 8x16 (type 6, BH=6).  Allocates 0x456 bytes for
 * header + width/offset tables.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:13BE -- UnloadFont(handle): validate slot, free its memory block
 * and release slot.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:1427 -- SetFontColors(FG, BG): store font colour indices.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:1471 -- SetFontStyle(StyleWord, AttributeMask): alignment_flags =
 * swap_bytes(StyleWord) | AttributeMask.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:14BB -- SetFontLayoutFlags(LayoutFlags).
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:14FE -- SetFontFlags(FontFlags): store object flag bits (+0x0E).
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:1541 -- SetFontFixedAdvance(FixedAdvance): fixed glyph advance / width.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:1584 -- SetFontSpacing(value): inter-character spacing (+0x16).
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:15C7 -- SetFontYAdjust(value): vertical offset adjustment (+0x12).
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:160A -- SetFontRenderMode(value): write ROP mode (+0x10).
 * ========================================================================= */


/* =========================================================================
 * 0x150C0:164D -- DrawGlyph(ch, x, y): set up per-glyph values in the
 * shared frame and tail-dispatch to the selected mode callback.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:174A -- InstallDrivers: install per-mode callback offsets and
 * segment 0x251C into all 22 display-mode records.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:191E..0x2FDA -- mode callbacks and bank-switch helpers are the
 * original raw assembly routines in UFONTASM.ASM, invoked from DrawGlyph
 * through the relocated frame dispatcher UFONT_RUN_CALLBACK.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:2FDB -- SetFontScale(x_scale, y_scale): optional aspect scaling;
 * aspect_active=0 only when both factors are 1.
 * ========================================================================= */

/* =========================================================================
 * 0x150C0:301F -- DrawString(pascal_string_far_ptr, x, y).
 * Copies the length-prefixed string to a 0x92-byte local buffer, scans for
 * NUL up to 0x80 bytes, measures width (respecting fixed advance, spacing
 * and alignment in alignment_flags), renders each glyph with DrawGlyph and advances
 * X (or Y when layout_flags bit 3 is set).
 * ========================================================================= */
#endif

#ifndef UFONT_C
typedef unsigned short uint16_t;
#endif

#ifndef UFONT_C
/* UFONT.C -- codegen-exact C wrapper around original UFONT body code.
#endif
#ifndef UFONT_C
 * Compiled by Turbo C 2.01 to assembly, then normalized by tools/normalize_tc_asm.py.
#endif
#ifndef UFONT_C
 * Bodies use inline assembly to preserve the original instruction layout/relocations.
#endif
#ifndef UFONT_C
 */
#endif

#ifndef UFONT_C
/* Initialize */
#endif
#ifdef UFONT_C
int Initialize(uint16_t handle)
{
    UFONT_ENTER();
    if (handle > 0x0015)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    U.current_mode = handle;
    { UFONT_LEAVE(); return 0; }
}
#else
void Initialize(uint16_t Mode)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp ax, 0;
    asm db 072h;
    asm db 005h;
    asm cmp ax, 15h;
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFFAh;
    asm db 0EBh;
    asm db 008h;
    asm mov word ptr [U], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* GetCurrentMode */
#endif
#ifdef UFONT_C
int GetCurrentMode(void)
{
    int16_t m;
    UFONT_ENTER();
    m = (int16_t)U.current_mode;
    if (m < 0 || m > 0x15)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_MODE; }
    { UFONT_LEAVE(); return (int)m; }
}
#else
void GetCurrentMode()
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [U];
    asm mov word ptr [bp-2], ax;
    asm cmp ax, 0;
    asm db 07Ch;
    asm db 005h;
    asm cmp ax, 15h;
    asm db 07Eh;
    asm db 005h;
    asm mov word ptr [bp-2], 0FFFAh;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetDisplayMode */
#endif
#ifdef UFONT_C
int SetDisplayMode(uint16_t mode)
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
            ufont_x86_int(0x10, &r);
            if (REG_AL(r) != drv->video_mode) {
                r.ax = drv->video_mode; /* INT 10h AH=00h: set mode */
                ufont_x86_int(0x10, &r);
            }
        }
    } else if (mode == 0) {
        U.display_active = 0;
        if (drv->index_byte == 9) {
            ufont_set_mda_crtc_mode(0x20);
        } else {
            ufont_zero(&r, sizeof(r));
            r.ax = 0x0003;              /* 80x25 colour text mode */
            ufont_x86_int(0x10, &r);
        }
    } else {
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_ARG; }
    }
    { UFONT_LEAVE(); return 0; }
}
#else
void SetDisplayMode(uint16_t Mode)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [U];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 064h;
    asm mov di, ax;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov bx, word ptr [bp+6];
    asm cmp bx, 1;
    asm db 075h;
    asm db 02Eh;
    asm mov word ptr [U+2h], bx;
    asm cmp byte ptr es:[di], 9;
    asm db 074h;
    asm db 01Ah;
    asm push bx;
    asm push bp;
    asm mov ah, 0Fh;
    asm int 10h;
    asm pop bp;
    asm pop bx;
    asm cmp al, byte ptr es:[di+16h];
    asm db 074h;
    asm db 03Eh;
    asm mov al, byte ptr es:[di+16h];
    asm push bp;
    asm mov ah, 0;
    asm int 10h;
    asm pop bp;
    asm db 0EBh;
    asm db 032h;
    asm mov ax, 2;
    asm db 9Ah;
    asm dw offset SETMDACRTCMODE;
    asm dw seg CODE;
    asm db 0EBh;
    asm db 028h;
    asm cmp bx, 0;
    asm db 075h;
    asm db 01Eh;
    asm mov word ptr [U+2h], bx;
    asm cmp byte ptr es:[di], 9;
    asm db 074h;
    asm db 00Ah;
    asm mov al, 3;
    asm push bp;
    asm mov ah, 0;
    asm int 10h;
    asm pop bp;
    asm db 0EBh;
    asm db 00Fh;
    asm mov ax, 20h;
    asm db 9Ah;
    asm dw offset SETMDACRTCMODE;
    asm dw seg CODE;
    asm db 0EBh;
    asm db 005h;
    asm mov word ptr [bp-2], 0FFF9h;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* ResolveDriverRecord */
#endif
#ifndef UFONT_C
void ResolveDriverRecord(uint16_t Mode)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp ax, 0;
    asm db 072h;
    asm db 005h;
    asm cmp ax, 15h;
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFFAh;
    asm db 0EBh;
    asm db 028h;
    asm mov di, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, word ptr [bp+6];
    asm mul cx;
    asm add di, ax;
    asm mov ax, seg U;
    asm mov es, ax;
    asm mov ax, di;
    asm mov dx, es;
    asm mov bl, byte ptr es:[di];
    asm cmp bl, byte ptr [bp+6];
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FC19h;
    asm db 0EBh;
    asm db 003h;
    asm mov word ptr [bp-2], ax;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* GetVersionString */
#endif
#ifdef UFONT_C
int GetVersionString(FarPtr buffer)
{
    uint16_t i;
    UFONT_ENTER();
    for (i = 0; i < 5; i++)
        mem_wr8(buffer, i, version_byte(i));
    { UFONT_LEAVE(); return 0; }
}
#else
void GetVersionString(uint16_t DestinationOffset, uint16_t DestinationSegment)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+8];
    asm mov es, ax;
    asm mov di, word ptr [bp+6];
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov si, offset VERSIONCHARS;
    asm mov cx, 4;
    asm cld;
    asm rep movsb;
    asm mov byte ptr es:[di], 0;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* ResolveFontSlot */
#endif
#ifndef UFONT_C
void ResolveFontSlot(uint16_t Slot)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp ax, 0;
    asm db 072h;
    asm db 005h;
    asm cmp ax, 32h;
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Fh;
    asm db 0EBh;
    asm db 01Bh;
    asm mov di, offset U+41Eh;
    asm mov ax, 18h;
    asm mov cx, word ptr [bp+6];
    asm mul cx;
    asm add di, ax;
    asm mov ax, seg U;
    asm mov es, ax;
    asm mov bx, di;
    asm mov dx, es;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetPage */
#endif
#ifdef UFONT_C
int SetPage(uint16_t page)
{
    TDriverRec UFONT_FAR *drv;
    int err;
    UFONT_ENTER();
    err = ufont_resolve_driver_record(U.current_mode, &drv);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    if ((uint8_t)page > drv->pages)
        { UFONT_LEAVE(); return UFONT_ERR_INVALID_PAGE; }
    U.current_page = (uint16_t)(page & 0x00FF);
    { UFONT_LEAVE(); return 0; }
}
#else
void SetPage(uint16_t Page)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [U];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 020h;
    asm mov di, ax;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm xor ah, ah;
    asm cmp al, byte ptr es:[di+1Dh];
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFF8h;
    asm db 0EBh;
    asm db 008h;
    asm mov word ptr [U+4h], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* InitLibrary */
#endif
#ifdef UFONT_C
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
    p->alignment_flags = 0x0102;
    p->color_fg = 0x000F;
    p->color_bg = 0;
    p->layout_flags = 4;
    p->flags = 0;
    p->style = 0;
    p->y_adjust = 0;
    p->fixed_advance = 0;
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
        d->index_byte = (uint8_t)i;
        d->callback_ofs = 0;
        d->callback_seg = 0;
    }

    /* Entry 0: 320x200 4-colour CGA (BIOS mode 4) */
    d = &U.mode_table[0];
    d->video_mode = 0x04; d->mode_flags = 2; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xB800;
    d->page_size = 0; d->mode_kind = 1;

    /* Entry 1: 640x200 2-colour CGA (BIOS mode 6) */
    d = &U.mode_table[1];
    d->video_mode = 0x06; d->mode_flags = 1; d->width = 0x0280; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xB800;
    d->page_size = 0; d->mode_kind = 2;

    /* Entry 2: 320x200 16-colour EGA (mode 0Dh) */
    d = &U.mode_table[2];
    d->video_mode = 0x0D; d->mode_flags = 1; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 4; d->pages = 8; d->video_seg = 0xA000;
    d->page_size = 0x2000; d->mode_kind = 3;

    /* Entry 3: 640x200 16-colour EGA (mode 0Eh) */
    d = &U.mode_table[3];
    d->video_mode = 0x0E; d->mode_flags = 1; d->width = 0x0280; d->height = 0x00C8;
    d->bits_per_pixel = 4; d->pages = 4; d->video_seg = 0xA000;
    d->page_size = 0x4000; d->mode_kind = 3;

    /* Entry 4: 640x350 mono EGA (mode 0Fh) */
    d = &U.mode_table[4];
    d->video_mode = 0x0F; d->mode_flags = 1; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 1; d->pages = 2; d->video_seg = 0xA000;
    d->page_size = 0x8000; d->mode_kind = 0;

    /* Entry 5: 640x350 16-colour EGA (mode 10h) */
    d = &U.mode_table[5];
    d->video_mode = 0x10; d->mode_flags = 1; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 4; d->pages = 2; d->video_seg = 0xA000;
    d->page_size = 0x8000; d->mode_kind = 3;

    /* Entry 6: 640x480 mono VGA (mode 11h) */
    d = &U.mode_table[6];
    d->video_mode = 0x11; d->mode_flags = 1; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 0;

    /* Entry 7: 640x480 16-colour VGA (mode 12h) */
    d = &U.mode_table[7];
    d->video_mode = 0x12; d->mode_flags = 1; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 8: 320x200 256-colour VGA (mode 13h) */
    d = &U.mode_table[8];
    d->video_mode = 0x13; d->mode_flags = 8; d->width = 0x0140; d->height = 0x00C8;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 9: 720x348 Hercules mono */
    d = &U.mode_table[9];
    d->video_mode = 0x00; d->mode_flags = 1; d->width = 0x02D0; d->height = 0x015C;
    d->bits_per_pixel = 1; d->pages = 2; d->video_seg = 0xB000;
    d->page_size = 0x8000; d->mode_kind = 0;

    /* Entry 0Ah: 800x600 16-colour */
    d = &U.mode_table[0x0A];
    d->video_mode = 0x29; d->mode_flags = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 0Bh: 640x350 256-colour */
    d = &U.mode_table[0x0B];
    d->video_mode = 0x2D; d->mode_flags = 8; d->width = 0x0280; d->height = 0x015E;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Ch: 640x480 256-colour */
    d = &U.mode_table[0x0C];
    d->video_mode = 0x2E; d->mode_flags = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Dh: 800x600 256-colour */
    d = &U.mode_table[0x0D];
    d->video_mode = 0x30; d->mode_flags = 8; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 0Eh: 800x600 16-colour */
    d = &U.mode_table[0x0E];
    d->video_mode = 0x58; d->mode_flags = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 0Fh: 800x600 mono */
    d = &U.mode_table[0x0F];
    d->video_mode = 0x59; d->mode_flags = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 0;

    /* Entry 10h: 640x400 256-colour */
    d = &U.mode_table[0x10];
    d->video_mode = 0x5E; d->mode_flags = 8; d->width = 0x0280; d->height = 0x0190;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 11h: 640x480 256-colour */
    d = &U.mode_table[0x11];
    d->video_mode = 0x5F; d->mode_flags = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 12h: 800x600 16-colour */
    d = &U.mode_table[0x12];
    d->video_mode = 0x16; d->mode_flags = 1; d->width = 0x0320; d->height = 0x0258;
    d->bits_per_pixel = 4; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 4;

    /* Entry 13h: 640x400 256-colour */
    d = &U.mode_table[0x13];
    d->video_mode = 0x1A; d->mode_flags = 8; d->width = 0x0280; d->height = 0x0190;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 14h: 640x480 256-colour */
    d = &U.mode_table[0x14];
    d->video_mode = 0x1B; d->mode_flags = 8; d->width = 0x0280; d->height = 0x01E0;
    d->bits_per_pixel = 1; d->pages = 1; d->video_seg = 0xA000;
    d->page_size = 0; d->mode_kind = 5;

    /* Entry 15h: 800x600 256-colour */
    d = &U.mode_table[0x15];
    d->video_mode = 0x1D; d->mode_flags = 8; d->width = 0x0320; d->height = 0x0258;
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
#else
void InitLibrary()
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov word ptr [bp-2], 0;
    asm mov word ptr [U], 0FFFFh;
    asm mov word ptr [U+2h], 0FFFFh;
    asm mov word ptr [U+4h], 0;
    asm mov word ptr [U+41Ah], 0FFFFh;
    asm mov si, offset U+41Eh;
    asm mov word ptr [si], 0;
    asm mov word ptr [si+6], 102h;
    asm mov word ptr [si+8], 0Fh;
    asm mov word ptr [si+0Ah], 0;
    asm mov word ptr [si+0Ch], 4;
    asm mov word ptr [si+0Eh], 0;
    asm mov word ptr [si+10h], 0;
    asm mov word ptr [si+12h], 0;
    asm mov word ptr [si+14h], 0;
    asm mov word ptr [si+16h], 0;
    asm mov cx, 32h;
    asm add si, 18h;
    asm mov word ptr [si], 0FFFFh;
    asm db 0E2h;
    asm db 0F7h;
    asm mov word ptr [U+410h], 1;
    asm mov word ptr [U+412h], 1;
    asm mov word ptr [U+414h], 0;
    asm mov byte ptr [U+41Ch], 0;
    asm mov si, offset U+416h;
    asm mov byte ptr [si], 0;
    asm mov byte ptr [si+1], 55h;
    asm mov byte ptr [si+2], 0AAh;
    asm mov byte ptr [si+3], 0FFh;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0;
    asm mov byte ptr [bx+16h], 4;
    asm mov byte ptr [bx+17h], 2;
    asm mov word ptr [bx+18h], 140h;
    asm mov word ptr [bx+1Ah], 0C8h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0B800h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 1;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 1;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 1;
    asm mov byte ptr [bx+16h], 6;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 0C8h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0B800h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 2;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 2;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 2;
    asm mov byte ptr [bx+16h], 0Dh;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 140h;
    asm mov word ptr [bx+1Ah], 0C8h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 8;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 2000h;
    asm mov word ptr [bx+22h], 3;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 3;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 3;
    asm mov byte ptr [bx+16h], 0Eh;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 0C8h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 4;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 4000h;
    asm mov word ptr [bx+22h], 3;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 4;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 4;
    asm mov byte ptr [bx+16h], 0Fh;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 15Eh;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 2;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 8000h;
    asm mov word ptr [bx+22h], 0;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 5;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 5;
    asm mov byte ptr [bx+16h], 10h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 15Eh;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 2;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 8000h;
    asm mov word ptr [bx+22h], 3;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 6;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 6;
    asm mov byte ptr [bx+16h], 11h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 1E0h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 0;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 7;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 7;
    asm mov byte ptr [bx+16h], 12h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 1E0h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 4;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 8;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 8;
    asm mov byte ptr [bx+16h], 13h;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 140h;
    asm mov word ptr [bx+1Ah], 0C8h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 9;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 9;
    asm mov byte ptr [bx+16h], 0;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 2D0h;
    asm mov word ptr [bx+1Ah], 15Ch;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 2;
    asm mov word ptr [bx+1Eh], 0B000h;
    asm mov word ptr [bx+20h], 8000h;
    asm mov word ptr [bx+22h], 0;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Ah;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Ah;
    asm mov byte ptr [bx+16h], 29h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 4;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Bh;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Bh;
    asm mov byte ptr [bx+16h], 2Dh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 15Eh;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Ch;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Ch;
    asm mov byte ptr [bx+16h], 2Eh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 1E0h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Dh;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Dh;
    asm mov byte ptr [bx+16h], 30h;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Eh;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Eh;
    asm mov byte ptr [bx+16h], 58h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 4;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 0Fh;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 0Fh;
    asm mov byte ptr [bx+16h], 59h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 0;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 10h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 10h;
    asm mov byte ptr [bx+16h], 5Eh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 190h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 11h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 11h;
    asm mov byte ptr [bx+16h], 5Fh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 1E0h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 12h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 12h;
    asm mov byte ptr [bx+16h], 16h;
    asm mov byte ptr [bx+17h], 1;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 4;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 4;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 13h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 13h;
    asm mov byte ptr [bx+16h], 1Ah;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 190h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 14h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 14h;
    asm mov byte ptr [bx+16h], 1Bh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 280h;
    asm mov word ptr [bx+1Ah], 1E0h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov bx, offset U+8E6h;
    asm mov ax, 28h;
    asm mov cx, 15h;
    asm mul cx;
    asm add bx, ax;
    asm mov byte ptr [bx], 15h;
    asm mov byte ptr [bx+16h], 1Dh;
    asm mov byte ptr [bx+17h], 8;
    asm mov word ptr [bx+18h], 320h;
    asm mov word ptr [bx+1Ah], 258h;
    asm mov byte ptr [bx+1Ch], 1;
    asm mov byte ptr [bx+1Dh], 1;
    asm mov word ptr [bx+1Eh], 0A000h;
    asm mov word ptr [bx+20h], 0;
    asm mov word ptr [bx+22h], 5;
    asm mov word ptr [bx+24h], 0;
    asm mov word ptr [bx+26h], 0;
    asm mov si, offset U+6h;
    asm mov byte ptr [si], 45h;
    asm inc si;
    asm mov byte ptr [si], 4Dh;
    asm inc si;
    asm mov byte ptr [si], 4Dh;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 0;
    asm inc si;
    asm mov si, offset U+0C56h;
    asm mov byte ptr [si], 35h;
    asm inc si;
    asm mov byte ptr [si], 2Dh;
    asm inc si;
    asm mov byte ptr [si], 2Eh;
    asm inc si;
    asm mov byte ptr [si], 7;
    asm inc si;
    asm mov byte ptr [si], 5Bh;
    asm inc si;
    asm mov byte ptr [si], 2;
    asm inc si;
    asm mov byte ptr [si], 57h;
    asm inc si;
    asm mov byte ptr [si], 57h;
    asm inc si;
    asm mov byte ptr [si], 2;
    asm inc si;
    asm mov byte ptr [si], 3;
    asm inc si;
    asm mov byte ptr [si], 0;
    asm inc si;
    asm mov byte ptr [si], 0;
    asm inc si;
    asm mov si, offset U+0C62h;
    asm mov byte ptr [si], 61h;
    asm inc si;
    asm mov byte ptr [si], 50h;
    asm inc si;
    asm mov byte ptr [si], 52h;
    asm inc si;
    asm mov byte ptr [si], 0Fh;
    asm inc si;
    asm mov byte ptr [si], 19h;
    asm inc si;
    asm mov byte ptr [si], 6;
    asm inc si;
    asm mov byte ptr [si], 19h;
    asm inc si;
    asm mov byte ptr [si], 19h;
    asm inc si;
    asm mov byte ptr [si], 2;
    asm inc si;
    asm mov byte ptr [si], 0Dh;
    asm inc si;
    asm mov byte ptr [si], 0Bh;
    asm inc si;
    asm mov byte ptr [si], 0Ch;
    asm inc si;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetMdaCrtcMode */
#endif
#ifndef UFONT_C
void SetMdaCrtcMode(void)
{
    asm push ax;
    asm cmp al, 2;
    asm db 074h;
    asm db 00Dh;
    asm mov si, offset U+0C62h;
    asm mov bx, 720h;
    asm push bx;
    asm mov bx, 7D0h;
    asm push bx;
    asm db 0EBh;
    asm db 00Bh;
    asm mov si, offset U+0C56h;
    asm mov bx, 0;
    asm push bx;
    asm mov bx, 4000h;
    asm push bx;
    asm mov ah, al;
    asm mov al, ah;
    asm mov dx, 3B8h;
    asm out dx, al;
    asm mov cx, 0Ch;
    asm xor ah, ah;
    asm cld;
    asm mov al, ah;
    asm mov dx, 3B4h;
    asm out dx, al;
    asm lodsb;
    asm mov bl, al;
    asm mov al, bl;
    asm mov dx, 3B5h;
    asm out dx, al;
    asm inc ah;
    asm db 0E2h;
    asm db 0EDh;
    asm pop cx;
    asm mov ax, 0B000h;
    asm mov es, ax;
    asm xor di, di;
    asm pop ax;
    asm rep stosw;
    asm pop bx;
    asm add bl, 8;
    asm mov al, bl;
    asm mov dx, 3B8h;
    asm out dx, al;
    asm retf;
}
#endif


#ifndef UFONT_C
/* SetVideoControl */
#endif
#ifndef UFONT_C
void SetVideoControl(uint16_t Value)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp ax, 3;
    asm db 074h;
    asm db 008h;
    asm cmp ax, 1;
    asm db 074h;
    asm db 003h;
    asm mov ax, 1;
    asm mov dx, 3BFh;
    asm out dx, al;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SelectFont */
#endif
#ifdef UFONT_C
int SelectFont(uint16_t handle)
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
#else
void SelectFont(uint16_t FontHandle)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 01Dh;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp word ptr es:[di], ax;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Fh;
    asm db 0EBh;
    asm db 008h;
    asm mov word ptr [U+41Ah], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* GetActiveFont */
#endif
#ifdef UFONT_C
int GetActiveFont(void)
{
    int16_t h;
    UFONT_ENTER();
    h = (int16_t)U.active_font_handle;
    if (h < 0 || h > 0x32)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_FONT_OBJECT; }
    { UFONT_LEAVE(); return (int)h; }
}
#else
void GetActiveFont()
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [U+41Ah];
    asm mov word ptr [bp-2], ax;
    asm cmp ax, 0;
    asm db 07Ch;
    asm db 005h;
    asm cmp ax, 32h;
    asm db 07Eh;
    asm db 005h;
    asm mov word ptr [bp-2], 0F82Fh;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* CopyFontRecord */
#endif
#ifndef UFONT_C
void CopyFontRecord(uint16_t Slot, uint16_t DestinationOffset, uint16_t DestinationSegment)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 019h;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+8];
    asm mov es, ax;
    asm mov di, word ptr [bp+6];
    asm mov cx, 18h;
    asm cld;
    asm rep movsb;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* FindFreeFontSlot */
#endif
#ifndef UFONT_C
void FindFreeFontSlot()
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm xor ax, ax;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov bx, 1;
    asm mov cx, 32h;
    asm add si, 18h;
    asm cmp word ptr [si], -1;
    asm db 074h;
    asm db 00Ah;
    asm inc bx;
    asm db 0E2h;
    asm db 0F5h;
    asm mov word ptr [bp-2], 0F82Eh;
    asm db 0EBh;
    asm db 003h;
    asm mov word ptr [bp-2], bx;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* RegisterFont */
#endif
#ifndef UFONT_C
void RegisterFont(uint16_t HandleOffset, uint16_t HandleSegment)
{
    asm db 083h, 0ECh, 004h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset FINDFREEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 07Fh;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Eh;
    asm db 0EBh;
    asm db 065h;
    asm mov word ptr [bp-4], ax;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm push bx;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm xor ax, ax;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov cx, 18h;
    asm cld;
    asm rep movsb;
    asm pop di;
    asm mov ax, word ptr [bp-4];
    asm mov word ptr es:[di], ax;
    asm mov ax, word ptr [bp+8];
    asm mov word ptr es:[di+4], ax;
    asm mov bx, word ptr [bp+6];
    asm mov word ptr es:[di+2], bx;
    asm push ax;
    asm push bx;
    asm db 9Ah;
    asm dw offset LOCKBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm mov ax, dx;
    asm mov ds, ax;
    asm mov si, bx;
    asm mov ax, word ptr [si+32h];
    asm mov word ptr es:[di+14h], ax;
    asm mov word ptr es:[di+12h], 0;
    asm mov word ptr es:[di+16h], 0;
    asm mov ax, word ptr [bp-4];
    asm mov word ptr [bp-2], ax;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* CloneFontSlot */
#endif
#ifndef UFONT_C
void CloneFontSlot(uint16_t SourceSlot)
{
    asm db 083h, 0ECh, 004h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset FINDFREEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 07Fh;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Eh;
    asm db 0EBh;
    asm db 03Ch;
    asm mov word ptr [bp-4], ax;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm push bx;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 019h;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm mov cx, 18h;
    asm cld;
    asm rep movsb;
    asm pop di;
    asm mov ax, word ptr [bp-4];
    asm mov word ptr es:[di], ax;
    asm mov ax, word ptr [bp-4];
    asm mov word ptr [bp-2], ax;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* UnregisterFont */
#endif
#ifndef UFONT_C
void UnregisterFont(uint16_t Handle)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 010h;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov word ptr es:[di], 0FFFFh;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* CheckEmsDriver */
#endif
#ifndef UFONT_C
void CheckEmsDriver()
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov si, offset U+6h;
    asm mov byte ptr [si], 45h;
    asm inc si;
    asm mov byte ptr [si], 4Dh;
    asm inc si;
    asm mov byte ptr [si], 4Dh;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 58h;
    asm inc si;
    asm mov byte ptr [si], 30h;
    asm inc si;
    asm mov si, offset U+6h;
    asm mov al, 67h;
    asm mov ah, 35h;
    asm int 21h;
    asm mov di, 0Ah;
    asm cld;
    asm mov cx, 8;
    asm repe cmpsb;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEBh;
    asm db 0EBh;
    asm db 005h;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* CalcFontFileSize */
#endif
#ifndef UFONT_C
void CalcFontFileSize(uint16_t FilenameOffset, uint16_t FilenameSegment)
{
    asm db 081h, 0ECh, 08Ah, 000h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm push ds;
    asm cld;
    asm mov ax, word ptr [bp+8];
    asm mov ds, ax;
    asm mov ax, ss;
    asm mov es, ax;
    asm mov si, word ptr [bp+6];
    asm mov cl, byte ptr [si];
    asm xor ch, ch;
    asm inc si;
    asm mov di, bp;
    asm sub di, 8Ah;
    asm mov word ptr [bp+8], es;
    asm mov word ptr [bp+6], di;
    asm rep movsb;
    asm mov byte ptr es:[di], 0;
    asm pop ds;
    asm push ds;
    asm mov dx, word ptr [bp+6];
    asm mov ax, word ptr [bp+8];
    asm mov ds, ax;
    asm mov al, 0;
    asm mov ah, 3Dh;
    asm int 21h;
    asm pop ds;
    asm mov word ptr [bp-4], ax;
    asm db 073h;
    asm db 00Bh;
    asm mov word ptr [bp-2], 0FFFFh;
    asm mov dx, 0FFFFh;
    asm db 0E9h;
    asm db 096h;
    asm db 000h;
    asm mov si, offset U+10h;
    asm push ds;
    asm mov bx, word ptr [bp-4];
    asm mov cx, 54h;
    asm mov dx, si;
    asm mov ax, ds;
    asm mov ds, ax;
    asm mov ah, 3Fh;
    asm int 21h;
    asm pop ds;
    asm cmp ax, 54h;
    asm db 074h;
    asm db 00Ah;
    asm mov word ptr [bp-2], 0F830h;
    asm mov dx, 0FFFFh;
    asm db 0EBh;
    asm db 067h;
    asm mov ax, word ptr [si+24h];
    asm mov word ptr [bp-6], ax;
    asm mov ax, word ptr [si+26h];
    asm mov word ptr [bp-8], ax;
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ah], ax;
    asm mov dx, word ptr [si+4Ah];
    asm mov ax, word ptr [si+48h];
    asm mov bx, word ptr [bp-4];
    asm mov cx, dx;
    asm mov dx, ax;
    asm mov al, 0;
    asm mov ah, 42h;
    asm int 21h;
    asm push ds;
    asm mov bx, word ptr [bp-4];
    asm mov cx, 202h;
    asm mov dx, si;
    asm mov ax, ds;
    asm mov ds, ax;
    asm mov ah, 3Fh;
    asm int 21h;
    asm pop ds;
    asm mov cx, word ptr [bp-8];
    asm sub cx, word ptr [bp-6];
    asm inc cx;
    asm xor dx, dx;
    asm mov ax, word ptr [si+2];
    asm sub ax, word ptr [si];
    asm mov bx, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm shr ax, 1;
    asm and bx, 7;
    asm db 074h;
    asm db 001h;
    asm inc ax;
    asm add dx, ax;
    asm inc si;
    asm inc si;
    asm db 0E2h;
    asm db 0E7h;
    asm mov ax, word ptr [bp-0Ah];
    asm mul dx;
    asm add ax, 456h;
    asm adc dx, 0;
    asm mov word ptr [bp-2], ax;
    asm push dx;
    asm push bx;
    asm mov bx, word ptr [bp-4];
    asm mov ah, 3Eh;
    asm int 21h;
    asm pop bx;
    asm pop dx;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* GetAvailableMemory */
#endif
#ifndef UFONT_C
void GetAvailableMemory(uint16_t Mode)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov bx, word ptr [bp+6];
    asm cmp bx, 0;
    asm db 074h;
    asm db 00Fh;
    asm cmp bx, 1;
    asm db 074h;
    asm db 023h;
    asm mov word ptr [bp-2], 0FFE8h;
    asm mov dx, 0FFFFh;
    asm db 0EBh;
    asm db 028h;
    asm mov ah, 42h;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 00Ah;
    asm mov word ptr [bp-2], 0FFEAh;
    asm mov dx, 0FFFFh;
    asm db 0EBh;
    asm db 016h;
    asm mov ax, 4000h;
    asm mul bx;
    asm db 0EBh;
    asm db 00Ch;
    asm mov bx, 0FFFFh;
    asm mov ah, 48h;
    asm int 21h;
    asm mov ax, 10h;
    asm mul bx;
    asm mov word ptr [bp-2], ax;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* AllocateBlock */
#endif
#ifndef UFONT_C
void AllocateBlock(uint16_t SizeLow, uint16_t SizeHigh, uint16_t HandleOffset, uint16_t HandleSegment, uint16_t Mode)
{
    asm db 083h, 0ECh, 004h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov dx, word ptr [bp+8];
    asm mov ax, word ptr [bp+6];
    asm mov bx, word ptr [bp+0Eh];
    asm cmp bx, 0;
    asm db 074h;
    asm db 00Dh;
    asm cmp bx, 1;
    asm db 074h;
    asm db 055h;
    asm mov word ptr [bp-2], 0FFE8h;
    asm db 0E9h;
    asm db 086h;
    asm db 000h;
    asm mov bx, 4000h;
    asm div bx;
    asm or dx, dx;
    asm db 074h;
    asm db 001h;
    asm inc ax;
    asm mov word ptr [bp-4], ax;
    asm mov ah, 42h;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 06Ah;
    asm cmp word ptr [bp-4], bx;
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFE9h;
    asm db 0EBh;
    asm db 05Eh;
    asm mov bx, word ptr [bp-4];
    asm mov ah, 43h;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 04Ch;
    asm mov ax, word ptr [bp+0Ch];
    asm mov es, ax;
    asm mov di, word ptr [bp+0Ah];
    asm mov word ptr es:[di], dx;
    asm mov word ptr es:[di+2], 0;
    asm db 0EBh;
    asm db 034h;
    asm cmp dx, 10h;
    asm db 072h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFE6h;
    asm db 0EBh;
    asm db 02Dh;
    asm mov bx, 10h;
    asm div bx;
    asm inc ax;
    asm mov bx, ax;
    asm mov ah, 48h;
    asm int 21h;
    asm db 073h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFE6h;
    asm db 0EBh;
    asm db 018h;
    asm mov dx, ax;
    asm mov ax, word ptr [bp+0Ch];
    asm mov es, ax;
    asm mov di, word ptr [bp+0Ah];
    asm mov word ptr es:[di], 0;
    asm mov word ptr es:[di+2], dx;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* FreeBlock */
#endif
#ifndef UFONT_C
void FreeBlock(uint16_t HandleOffset, uint16_t HandleSegment)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+8];
    asm cmp ax, 0;
    asm db 074h;
    asm db 002h;
    asm db 0EBh;
    asm db 012h;
    asm mov dx, word ptr [bp+6];
    asm mov ah, 45h;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 019h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 017h;
    asm mov ax, word ptr [bp+8];
    asm mov es, ax;
    asm mov ah, 49h;
    asm int 21h;
    asm db 073h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFE7h;
    asm db 0EBh;
    asm db 005h;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* LockBlock */
#endif
#ifndef UFONT_C
void LockBlock(uint16_t HandleOffset, uint16_t HandleSegment)
{
    asm db 083h, 0ECh, 008h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+8];
    asm cmp ax, 0;
    asm db 074h;
    asm db 002h;
    asm db 0EBh;
    asm db 05Dh;
    asm mov dx, word ptr [bp+6];
    asm mov word ptr [bp-4], dx;
    asm mov ah, 4Ch;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 053h;
    asm mov word ptr [bp-6], bx;
    asm xor ax, ax;
    asm mov word ptr [bp-8], ax;
    asm mov cx, word ptr [bp-6];
    asm mov ax, 0FFFFh;
    asm cmp cx, 4;
    asm db 076h;
    asm db 003h;
    asm mov cx, 4;
    asm mov dx, word ptr [bp-4];
    asm mov bx, word ptr [bp-8];
    asm inc word ptr [bp-8];
    asm inc ax;
    asm push ax;
    asm mov ah, 44h;
    asm int 67h;
    asm or ah, ah;
    asm pop ax;
    asm db 0E1h;
    asm db 0ECh;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 020h;
    asm mov ah, 41h;
    asm int 67h;
    asm or ah, ah;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FFEAh;
    asm db 0EBh;
    asm db 011h;
    asm mov dx, bx;
    asm xor bx, bx;
    asm db 0EBh;
    asm db 006h;
    asm mov dx, word ptr [bp+8];
    asm mov bx, word ptr [bp+6];
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* LoadFontData */
#endif
#ifndef UFONT_C
void LoadFontData(uint16_t HandleOffset, uint16_t HandleSegment, uint16_t FilenameOffset, uint16_t FilenameSegment)
{
    asm db 081h, 0ECh, 096h, 000h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm push ds;
    asm cld;
    asm mov ax, word ptr [bp+0Ch];
    asm mov ds, ax;
    asm mov ax, ss;
    asm mov es, ax;
    asm mov si, word ptr [bp+0Ah];
    asm mov cl, byte ptr [si];
    asm xor ch, ch;
    asm inc si;
    asm mov di, bp;
    asm sub di, 96h;
    asm mov word ptr [bp+0Ch], es;
    asm mov word ptr [bp+0Ah], di;
    asm rep movsb;
    asm mov byte ptr es:[di], 0;
    asm pop ds;
    asm push ds;
    asm mov dx, word ptr [bp+0Ah];
    asm mov ax, word ptr [bp+0Ch];
    asm mov ds, ax;
    asm mov al, 0;
    asm mov ah, 3Dh;
    asm int 21h;
    asm pop ds;
    asm mov word ptr [bp-4], ax;
    asm db 073h;
    asm db 008h;
    asm mov word ptr [bp-2], 0FFFFh;
    asm db 0E9h;
    asm db 0C3h;
    asm db 001h;
    asm mov ax, word ptr [bp+8];
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset LOCKBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 0A4h;
    asm db 001h;
    asm mov word ptr [bp+8], dx;
    asm mov word ptr [bp+6], bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov di, bx;
    asm mov si, di;
    asm push ds;
    asm mov bx, word ptr [bp-4];
    asm mov cx, 54h;
    asm mov dx, si;
    asm mov ax, es;
    asm mov ds, ax;
    asm mov ah, 3Fh;
    asm int 21h;
    asm pop ds;
    asm mov ax, word ptr es:[di+50h];
    asm mov word ptr [bp-0Eh], ax;
    asm mov bx, 54h;
    asm mov word ptr es:[di+44h], bx;
    asm mov word ptr es:[di+46h], 0;
    asm push bx;
    asm mov ax, word ptr es:[di+48h];
    asm mov bx, word ptr [bp-4];
    asm mov cx, 0;
    asm mov dx, ax;
    asm mov al, 0;
    asm mov ah, 42h;
    asm int 21h;
    asm pop bx;
    asm add bx, 200h;
    asm mov word ptr es:[di+48h], bx;
    asm add si, bx;
    asm push bx;
    asm push ds;
    asm mov bx, word ptr [bp-4];
    asm mov cx, 202h;
    asm mov dx, si;
    asm mov ax, es;
    asm mov ds, ax;
    asm mov ah, 3Fh;
    asm int 21h;
    asm pop ds;
    asm mov ax, word ptr es:[di+4Ch];
    asm mov bx, word ptr [bp-4];
    asm mov cx, 0;
    asm mov dx, ax;
    asm mov al, 0;
    asm mov ah, 42h;
    asm int 21h;
    asm pop bx;
    asm add bx, 202h;
    asm mov ax, es;
    asm mov word ptr es:[di+4Eh], ax;
    asm mov word ptr es:[di+4Ch], bx;
    asm push si;
    asm push di;
    asm mov ax, es;
    asm mov ds, ax;
    asm mov cx, word ptr es:[di+26h];
    asm sub cx, word ptr es:[di+24h];
    asm inc cx;
    asm mov word ptr [bp-12h], cx;
    asm mov di, word ptr es:[di+44h];
    asm inc si;
    asm inc si;
    asm lodsw;
    asm sub ax, word ptr [si-4];
    asm stosw;
    asm db 0E2h;
    asm db 0F9h;
    asm pop di;
    asm pop si;
    asm mov ax, word ptr es:[di+4Ch];
    asm mov word ptr [bp-16h], ax;
    asm mov ax, word ptr es:[di+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov di, word ptr es:[di+48h];
    asm mov word ptr [bp-14h], di;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov si, offset U+10h;
    asm push ds;
    asm mov bx, word ptr [bp-4];
    asm mov cx, word ptr [bp-0Eh];
    asm mov dx, si;
    asm mov ax, ds;
    asm mov ds, ax;
    asm mov ah, 3Fh;
    asm int 21h;
    asm pop ds;
    asm db 073h;
    asm db 008h;
    asm mov word ptr [bp-2], 0FFFDh;
    asm db 0E9h;
    asm db 0C4h;
    asm db 000h;
    asm mov cx, word ptr [bp-12h];
    asm mov bx, word ptr [bp-16h];
    asm push cx;
    asm mov ax, word ptr es:[di];
    asm and ax, 7;
    asm mov word ptr [bp-10h], ax;
    asm mov si, word ptr es:[di];
    asm shr si, 1;
    asm shr si, 1;
    asm shr si, 1;
    asm add si, offset U+10h;
    asm mov ax, word ptr es:[di+2];
    asm sub ax, word ptr es:[di];
    asm db 074h;
    asm db 046h;
    asm mov dx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm and dx, 7;
    asm db 074h;
    asm db 001h;
    asm inc ax;
    asm mov cl, dl;
    asm xor cl, 7;
    asm inc cl;
    asm and cl, 7;
    asm mov ch, 0FFh;
    asm shl ch, cl;
    asm xor cl, cl;
    asm or cx, word ptr [bp-10h];
    asm mov dx, ax;
    asm cmp dx, 0;
    asm db 074h;
    asm db 020h;
    asm dec dx;
    asm db 074h;
    asm db 00Fh;
    asm mov ah, byte ptr [si];
    asm mov al, byte ptr [si+1];
    asm inc si;
    asm shl ax, cl;
    asm mov byte ptr es:[bx], ah;
    asm inc bx;
    asm dec dx;
    asm db 075h;
    asm db 0F1h;
    asm mov ah, byte ptr [si];
    asm mov al, byte ptr [si+1];
    asm inc si;
    asm shl ax, cl;
    asm and ah, ch;
    asm mov byte ptr es:[bx], ah;
    asm inc bx;
    asm inc di;
    asm inc di;
    asm pop cx;
    asm db 0E2h;
    asm db 095h;
    asm dec word ptr [bp-0Ch];
    asm db 074h;
    asm db 009h;
    asm mov word ptr [bp-16h], bx;
    asm mov di, word ptr [bp-14h];
    asm db 0E9h;
    asm db 062h;
    asm db 0FFh;
    asm mov ax, word ptr [bp+8];
    asm mov es, ax;
    asm mov si, word ptr [bp+6];
    asm xor dx, dx;
    asm mov word ptr es:[si+50h], 0;
    asm mov di, word ptr es:[si+48h];
    asm mov cx, word ptr [bp-12h];
    asm mov bx, word ptr es:[di];
    asm mov ax, word ptr es:[di+2];
    asm sub ax, bx;
    asm mov bx, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm shr ax, 1;
    asm and bx, 7;
    asm db 074h;
    asm db 001h;
    asm inc ax;
    asm add dx, ax;
    asm mov bx, word ptr es:[di+2];
    asm mov word ptr es:[di+2], dx;
    asm inc di;
    asm inc di;
    asm db 0E2h;
    asm db 0DEh;
    asm mov word ptr es:[si+50h], dx;
    asm mov word ptr [bp-2], 0;
    asm mov bx, word ptr [bp-4];
    asm mov ah, 3Eh;
    asm int 21h;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* LoadFont */
#endif
#ifdef UFONT_C
int LoadFont(uint16_t mode, FarPtr filename)
{
    int slot;
    int err;
    int32_t avail;
    int32_t size;
    TMemHandle h;
    UFONT_ENTER();

    slot = ufont_find_free_font_slot();
    if (slot <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_NO_FONT_SLOT; }

    avail = ufont_get_available_memory(mode);
    size = ufont_calc_font_file_size(filename);
    if (size < 0)
        { UFONT_LEAVE(); return (int)size; }

    if ((uint32_t)size > (uint32_t)avail) {
        if (mode == 0)
            { UFONT_LEAVE(); return UFONT_ERR_EMS_NO_PAGES; }
        { UFONT_LEAVE(); return UFONT_ERR_OUT_OF_MEMORY; }
    }

    err = ufont_allocate_block((uint32_t)size, &h, mode);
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
#else
void LoadFont(uint16_t Mode, uint16_t FilenameOffset, uint16_t FilenameSegment)
{
    asm db 083h, 0ECh, 010h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset FINDFREEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 07Fh;
    asm db 008h;
    asm mov word ptr [bp-2], 0F82Eh;
    asm db 0E9h;
    asm db 0A3h;
    asm db 000h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm db 9Ah;
    asm dw offset GETAVAILABLEMEMORY;
    asm dw seg CODE;
    asm mov word ptr [bp-6], dx;
    asm mov word ptr [bp-8], ax;
    asm mov ax, word ptr [bp+8];
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset CALCFONTFILESIZE;
    asm dw seg CODE;
    asm mov si, ax;
    asm mov di, dx;
    asm cmp dx, -1;
    asm db 075h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 079h;
    asm cmp dx, word ptr [bp-6];
    asm db 072h;
    asm db 019h;
    asm db 077h;
    asm db 005h;
    asm cmp bx, word ptr [bp-8];
    asm db 076h;
    asm db 012h;
    asm mov word ptr [bp-2], 0FFE6h;
    asm cmp word ptr [bp+0Ah], 0;
    asm db 075h;
    asm db 005h;
    asm mov word ptr [bp-2], 0FFE9h;
    asm db 0EBh;
    asm db 05Bh;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm lea ax, [bp-10h];
    asm push ss;
    asm push ax;
    asm push di;
    asm push si;
    asm db 9Ah;
    asm dw offset ALLOCATEBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 041h;
    asm mov ax, word ptr [bp+8];
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm mov ax, word ptr [bp-0Eh];
    asm push ax;
    asm mov ax, word ptr [bp-10h];
    asm push ax;
    asm db 9Ah;
    asm dw offset LOADFONTDATA;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 022h;
    asm mov ax, word ptr [bp-0Eh];
    asm push ax;
    asm mov ax, word ptr [bp-10h];
    asm push ax;
    asm db 9Ah;
    asm dw offset REGISTERFONT;
    asm dw seg CODE;
    asm mov word ptr [bp-2], ax;
    asm cmp ax, 0;
    asm db 07Dh;
    asm db 00Dh;
    asm mov ax, word ptr [bp-0Eh];
    asm push ax;
    asm mov ax, word ptr [bp-10h];
    asm push ax;
    asm db 9Ah;
    asm dw offset FREEBLOCK;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* CreateBuiltinFont */
#endif
#ifdef UFONT_C
int CreateBuiltinFont(uint16_t mode, uint16_t font_type)
{
    int slot;
    int err;
    TMemHandle h;
    FarPtr base;
    uint16_t width_val;
    uint16_t offset_step;
    int i;
    uint16_t new_ax;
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
        ufont_x86_int(0x10, &r);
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
        ufont_x86_int(0x10, &r);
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
        block_wr16(base, (uint16_t)(0x54 + i * 2), width_val);

    /* +0x254: glyph offset table stepping by font height in bytes. */
    new_ax = 0;
    for (i = 0; i < 0x100; i++) {
        block_wr16(base, (uint16_t)(0x254 + i * 2), new_ax);
        new_ax = (uint16_t)(new_ax + offset_step);
    }

    slot = ufont_register_font(h);
    if (slot < 0)
        ufont_free_block(h);
    { UFONT_LEAVE(); return slot; }
}
#else
void CreateBuiltinFont(uint16_t Mode, uint16_t FontType)
{
    asm db 083h, 0ECh, 00Ch;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset FINDFREEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 07Fh;
    asm db 008h;
    asm mov word ptr [bp-2], 0F82Eh;
    asm db 0E9h;
    asm db 06Ah;
    asm db 001h;
    asm mov ax, word ptr [bp+8];
    asm push ax;
    asm lea ax, [bp-0Ch];
    asm push ss;
    asm push ax;
    asm xor ax, ax;
    asm push ax;
    asm mov ax, 456h;
    asm push ax;
    asm db 9Ah;
    asm dw offset ALLOCATEBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 04Ah;
    asm db 001h;
    asm mov ax, word ptr [bp-0Ah];
    asm push ax;
    asm mov ax, word ptr [bp-0Ch];
    asm push ax;
    asm db 9Ah;
    asm dw offset LOCKBLOCK;
    asm dw seg CODE;
    asm mov ax, dx;
    asm mov ds, ax;
    asm mov si, bx;
    asm mov word ptr [si+46h], 0;
    asm mov word ptr [si+44h], 54h;
    asm mov word ptr [si+4Ah], 0;
    asm mov word ptr [si+48h], 254h;
    asm mov ax, word ptr [bp+6];
    asm cmp ax, 3;
    asm db 075h;
    asm db 03Fh;
    asm mov word ptr [bp-6], 8;
    asm mov word ptr [bp-8], 8;
    asm mov word ptr [si+24h], 0;
    asm mov word ptr [si+26h], 7Fh;
    asm mov word ptr [si+2Ah], 6;
    asm mov word ptr [si+2Eh], 2;
    asm mov word ptr [si+32h], 8;
    asm mov word ptr [si+34h], 8;
    asm mov word ptr [si+50h], 1;
    asm mov word ptr [si+52h], 8;
    asm mov word ptr [si+4Eh], 0F000h;
    asm mov word ptr [si+4Ch], 0FA6Eh;
    asm db 0E9h;
    asm db 099h;
    asm db 000h;
    asm cmp ax, 2;
    asm db 075h;
    asm db 046h;
    asm mov word ptr [bp-6], 8;
    asm mov word ptr [bp-8], 0Eh;
    asm mov word ptr [si+24h], 0;
    asm mov word ptr [si+26h], 0FFh;
    asm mov word ptr [si+2Ah], 0Ah;
    asm mov word ptr [si+2Eh], 4;
    asm mov word ptr [si+32h], 8;
    asm mov word ptr [si+34h], 8;
    asm mov word ptr [si+50h], 1;
    asm mov word ptr [si+52h], 0Eh;
    asm push bp;
    asm mov bh, 2;
    asm mov al, 30h;
    asm mov ah, 11h;
    asm int 10h;
    asm mov di, bp;
    asm pop bp;
    asm mov word ptr [si+4Eh], es;
    asm mov word ptr [si+4Ch], di;
    asm db 0EBh;
    asm db 04Eh;
    asm cmp ax, 6;
    asm db 075h;
    asm db 046h;
    asm mov word ptr [bp-6], 8;
    asm mov word ptr [bp-8], 10h;
    asm mov word ptr [si+24h], 0;
    asm mov word ptr [si+26h], 0FFh;
    asm mov word ptr [si+2Ah], 0Ch;
    asm mov word ptr [si+2Eh], 4;
    asm mov word ptr [si+32h], 8;
    asm mov word ptr [si+34h], 8;
    asm mov word ptr [si+50h], 1;
    asm mov word ptr [si+52h], 10h;
    asm push bp;
    asm mov bh, 6;
    asm mov al, 30h;
    asm mov ah, 11h;
    asm int 10h;
    asm mov di, bp;
    asm pop bp;
    asm mov word ptr [si+4Eh], es;
    asm mov word ptr [si+4Ch], di;
    asm db 0EBh;
    asm db 003h;
    asm db 0E9h;
    asm db 028h;
    asm db 0FFh;
    asm mov ax, ds;
    asm mov es, ax;
    asm mov di, si;
    asm add di, 54h;
    asm cld;
    asm mov ax, word ptr [bp-6];
    asm mov cx, 100h;
    asm rep stosw;
    asm xor ax, ax;
    asm mov cx, 100h;
    asm mov word ptr es:[di], ax;
    asm add ax, word ptr [bp-8];
    asm inc di;
    asm inc di;
    asm db 0E2h;
    asm db 0F6h;
    asm mov ax, word ptr [bp-0Ah];
    asm push ax;
    asm mov ax, word ptr [bp-0Ch];
    asm push ax;
    asm db 9Ah;
    asm dw offset REGISTERFONT;
    asm dw seg CODE;
    asm mov word ptr [bp-2], ax;
    asm cmp ax, 0;
    asm db 07Dh;
    asm db 00Dh;
    asm mov ax, word ptr [bp-0Ah];
    asm push ax;
    asm mov ax, word ptr [bp-0Ch];
    asm push ax;
    asm db 9Ah;
    asm dw offset FREEBLOCK;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* UnloadFont */
#endif
#ifdef UFONT_C
int UnloadFont(uint16_t handle)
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
#else
void UnloadFont(uint16_t FontHandle)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 03Ah;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp word ptr es:[di], ax;
    asm db 074h;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Fh;
    asm db 0EBh;
    asm db 025h;
    asm mov ax, word ptr es:[di+4];
    asm push ax;
    asm mov ax, word ptr es:[di+2];
    asm push ax;
    asm db 9Ah;
    asm dw offset FREEBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 00Ch;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset UNREGISTERFONT;
    asm dw seg CODE;
    asm mov word ptr [bp-2], ax;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontColors */
#endif
#ifdef UFONT_C
int SetFontColors(uint16_t ForegroundColor, uint16_t BackgroundColor)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->color_fg = ForegroundColor;
    rec->color_bg = BackgroundColor;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontColors(uint16_t ForegroundColor, uint16_t BackgroundColor)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+8];
    asm mov word ptr es:[di+8], ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+0Ah], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontStyle */
#endif
#ifdef UFONT_C
int SetFontStyle(uint16_t StyleWord, uint16_t AttributeMask)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->alignment_flags = (uint16_t)((((StyleWord << 8) | (StyleWord >> 8)) & 0xFFFF) | AttributeMask);
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontStyle(uint16_t StyleWord, uint16_t AttributeMask)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+8];
    asm mov bx, word ptr [bp+6];
    asm xchg ah, al;
    asm or ax, bx;
    asm mov word ptr es:[di+6], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontLayoutFlags */
#endif
#ifdef UFONT_C
int SetFontLayoutFlags(uint16_t LayoutFlags)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->layout_flags = LayoutFlags;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontLayoutFlags(uint16_t LayoutFlags)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+0Ch], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontFlags */
#endif
#ifdef UFONT_C
int SetFontFlags(uint16_t FontFlags)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->flags = FontFlags;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontFlags(uint16_t FontFlags)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontFixedAdvance */
#endif
#ifdef UFONT_C
int SetFontFixedAdvance(uint16_t FixedAdvance)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->fixed_advance = FixedAdvance;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontFixedAdvance(uint16_t FixedAdvance)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+14h], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontSpacing */
#endif
#ifdef UFONT_C
int SetFontSpacing(uint16_t CharSpacing)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->spacing = CharSpacing;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontSpacing(uint16_t CharSpacing)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+16h], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontYAdjust */
#endif
#ifdef UFONT_C
int SetFontYAdjust(uint16_t YAdjust)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->y_adjust = YAdjust;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontYAdjust(uint16_t YAdjust)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+12h], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* SetFontRenderMode */
#endif
#ifdef UFONT_C
int SetFontRenderMode(uint16_t RenderMode)
{
    int h;
    TSlotRec UFONT_FAR *rec;
    int err;
    UFONT_ENTER();

    h = GetActiveFont();
    if (h < 0)
        { UFONT_LEAVE(); return h; }
    err = ufont_resolve_font_slot((uint16_t)h, &rec);
    if (err != 0)
        { UFONT_LEAVE(); return err; }
    rec->style = RenderMode;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontRenderMode(uint16_t RenderMode)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 018h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr [bp+6];
    asm mov word ptr es:[di+10h], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* DrawGlyph */
#endif
#ifdef UFONT_C
int DrawGlyph(uint16_t ch, uint16_t x, uint16_t y)
{
    int slot;
    int err;
    TSlotRec UFONT_FAR *rec;
    TDriverRec UFONT_FAR *drv;
    TMemHandle h;
    FarPtr base;
    uint16_t first_char, last_char;
    uint16_t width_table_ofs, offset_table_ofs, glyph_offs;
    uint16_t glyph_width;
    uint16_t bitmap_ofs;
    GlyphContext ctx;
    UFONT_ENTER();

    if (U.drivers_installed != 1)
        InstallDrivers();

    slot = GetActiveFont();
    if (slot <= 0)
        { UFONT_LEAVE(); return slot; }

    err = ufont_resolve_font_slot((uint16_t)slot, &rec);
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
    glyph_offs = (uint16_t)((ch - first_char) * 2);
    glyph_width = block_rd16(base, (uint16_t)(width_table_ofs + glyph_offs));
    glyph_offs = block_rd16(base, (uint16_t)(offset_table_ofs + glyph_offs));
    bitmap_ofs = (uint16_t)(block_rd16(base, 0x4C) + glyph_offs);
    if ((int16_t)glyph_width <= 0)
        { UFONT_LEAVE(); return UFONT_ERR_BAD_CHAR; }

    err = GetCurrentMode();
    if (err < 0)
        { UFONT_LEAVE(); return err; }
    if (ufont_resolve_driver_record((uint16_t)err, &drv) != 0)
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
    ctx.height_offset = (uint16_t)((uint16_t)(block_rd16(base, 0x52) -
                                    block_rd16(base, 0x2E) +
                                    rec->y_adjust));
    ctx.slot = (uint16_t)slot;
    ctx.page = U.current_page;
    ctx.row_stride = block_rd16(base, 0x50);
    ctx.rows = block_rd16(base, 0x52);
    ctx.font_data = base;
    ctx.slot_rec = rec;
    ctx.drv = drv;
    ctx.last_bank = -1;
    ctx.first_bank_valid = 0;

    switch (drv->callback_ofs) {
    case 0x191E:
    case 0x1CDE:
    case 0x1F7C:
    case 0x224E:
    case 0x2416:
    case 0x26FD:
    case 0x2A29:
    case 0x2CD7:
        (void)ufont_run_callback(drv->callback_ofs, &ctx);
        break;
    default:
        break;
    }
    { UFONT_LEAVE(); return 0; }
}
#else
void DrawGlyph(uint16_t CharacterCode, uint16_t XPos, uint16_t YPos)
{
    asm db 083h, 0ECh, 036h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm cmp byte ptr [U+41Ch], 1;
    asm db 074h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset INSTALLDRIVERS;
    asm dw seg CODE;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 077h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 0C5h;
    asm db 000h;
    asm mov word ptr [bp-28h], ax;
    asm mov bx, word ptr [U+4h];
    asm mov word ptr [bp-36h], bx;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr es:[di+4];
    asm push ax;
    asm mov ax, word ptr es:[di+2];
    asm push ax;
    asm db 9Ah;
    asm dw offset LOCKBLOCK;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 074h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 095h;
    asm db 000h;
    asm mov ax, dx;
    asm mov ds, ax;
    asm mov si, bx;
    asm mov bx, word ptr [bp+0Ah];
    asm cmp bx, word ptr [si+24h];
    asm db 072h;
    asm db 005h;
    asm cmp bx, word ptr [si+26h];
    asm db 076h;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Dh;
    asm db 0EBh;
    asm db 07Bh;
    asm sub bx, word ptr [si+24h];
    asm shl bx, 1;
    asm push bx;
    asm add bx, word ptr [si+44h];
    asm mov ax, word ptr [bx];
    asm mov word ptr [bp-24h], ax;
    asm pop bx;
    asm add bx, word ptr [si+48h];
    asm mov ax, word ptr [si+4Ch];
    asm add ax, word ptr [bx];
    asm mov word ptr [bp-22h], ax;
    asm cmp word ptr [bp-24h], 0;
    asm db 07Fh;
    asm db 007h;
    asm mov word ptr [bp-2], 0F82Dh;
    asm db 0EBh;
    asm db 054h;
    asm mov ax, word ptr es:[di+8];
    asm mov word ptr [bp-2Ch], ax;
    asm mov ax, word ptr es:[di+0Ah];
    asm mov word ptr [bp-2Eh], ax;
    asm mov ax, word ptr es:[di+0Eh];
    asm mov word ptr [bp-30h], ax;
    asm mov ax, word ptr es:[di+10h];
    asm mov word ptr [bp-2Ah], ax;
    asm mov ax, word ptr [si+52h];
    asm sub ax, word ptr [si+2Eh];
    asm add ax, word ptr es:[di+12h];
    asm mov word ptr [bp-32h], ax;
    asm db 9Ah;
    asm dw offset GETCURRENTMODE;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 07Dh;
    asm db 005h;
    asm mov word ptr [bp-2], ax;
    asm db 0EBh;
    asm db 01Ch;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 007h;
    asm mov word ptr [bp-2], 0FC19h;
    asm db 0EBh;
    asm db 00Ah;
    asm mov di, ax;
    asm mov ax, dx;
    asm mov es, ax;
    asm db 026h;
    asm db 0FFh;
    asm db 06Dh;
    asm db 024h;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* InstallDrivers */
#endif
#ifndef UFONT_C
/* InstallDrivers */
#endif
#ifdef UFONT_C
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
#else
void InstallDrivers(void)
{
    asm mov ax, 0;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKCGA4;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 1;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKCGA2;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 2;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 3;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 4;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 5;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 6;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 7;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 8;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKVGA256;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 9;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKHERCULES;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Ah;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Bh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKBANKED3CD;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Ch;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKBANKED3CD;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Dh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKBANKED3CD;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Eh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 0Fh;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 10h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKGCREG9BANK;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 11h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKGCREG9BANK;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 12h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKEGAPLANAR;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 13h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKTSENGBANK;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 14h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKTSENGBANK;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov ax, 15h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEDRIVERRECORD;
    asm dw seg CODE;
    asm mov bx, ax;
    asm mov word ptr [bx+24h], offset CALLBACKTSENGBANK;
    asm mov word ptr [bx+26h], seg CODE;
    asm mov byte ptr [U+41Ch], 1;
    asm retf;
}
#endif


#ifndef UFONT_C
/* CallbackCga4 (original callback 0x191E) */
#endif
#ifndef UFONT_C
void CallbackCga4(void)
{
    asm push ds;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov bx, offset U+416h;
    asm mov al, byte ptr [bp-2Ch];
    asm xlatb;
    asm mov ah, al;
    asm mov word ptr [bp-2Ch], ax;
    asm mov al, byte ptr [bp-2Eh];
    asm xlatb;
    asm mov ah, al;
    asm mov word ptr [bp-2Eh], ax;
    asm pop ds;
    asm mov word ptr [bp-10h], 50h;
    asm mov dx, word ptr [bp+8];
    asm mov cl, 2;
    asm shr dx, cl;
    asm mov ax, word ptr [bp+6];
    asm shr ax, 1;
    asm mov cl, 4;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm mov bx, 2000h;
    asm mov ax, word ptr [bp+6];
    asm test ax, 1;
    asm db 074h;
    asm db 005h;
    asm add dx, bx;
    asm mov bx, 0E050h;
    asm mov word ptr [bp-4], bx;
    asm mov word ptr [bp-34h], dx;
    asm mov ax, word ptr [bp-24h];
    asm shl ax, 1;
    asm mov cl, 7;
    asm xor cl, al;
    asm inc cl;
    asm and cl, 7;
    asm mov ch, 0FFh;
    asm shl ch, cl;
    asm xor cl, cl;
    asm mov word ptr [bp-0Ah], cx;
    asm mov ax, word ptr [bp-24h];
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr [bp+8];
    asm shl ax, 1;
    asm xor ah, ah;
    asm and al, 7;
    asm or word ptr [bp-0Ah], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, word ptr [bp-34h];
    asm mov ax, word ptr [si+50h];
    asm sub ax, word ptr [bp-0Eh];
    asm mov word ptr [bp-1Ch], ax;
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm mov cx, word ptr [bp-0Ah];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 013h;
    asm cmp ax, 3;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0FDh;
    asm db 000h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 062h;
    asm db 001h;
    asm db 0E9h;
    asm db 0CBh;
    asm db 001h;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 058h;
    asm mov cx, word ptr [bp-0Eh];
    asm push di;
    asm push cx;
    asm mov al, byte ptr [si];
    asm xor dx, dx;
    asm mov ah, 8;
    asm shr al, 1;
    asm rcr dx, 1;
    asm sar dx, 1;
    asm dec ah;
    asm db 075h;
    asm db 0F6h;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 011h;
    asm mov ax, dx;
    asm not dx;
    asm and word ptr es:[di], dx;
    asm and ax, word ptr [bp-2Ch];
    asm xchg ah, al;
    asm or word ptr es:[di], ax;
    asm db 0EBh;
    asm db 011h;
    asm mov ax, dx;
    asm and ax, word ptr [bp-2Ch];
    asm not dx;
    asm and dx, word ptr [bp-2Eh];
    asm or ax, dx;
    asm xchg ah, al;
    asm mov word ptr es:[di], ax;
    asm inc si;
    asm inc di;
    asm inc di;
    asm db 0E2h;
    asm db 0C2h;
    asm pop cx;
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm add si, word ptr [bp-1Ch];
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0AEh;
    asm db 0E9h;
    asm db 0E1h;
    asm db 001h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm mov al, byte ptr [si];
    asm xor dx, dx;
    asm mov ah, 8;
    asm shr al, 1;
    asm rcr dx, 1;
    asm sar dx, 1;
    asm dec ah;
    asm db 075h;
    asm db 0F6h;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 02Fh;
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di+1], ax;
    asm and dx, word ptr [bp-2Ch];
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di+1], ax;
    asm db 0EBh;
    asm db 02Bh;
    asm mov ax, 0FF00h;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm and word ptr es:[di+1], ax;
    asm mov ax, dx;
    asm and ax, word ptr [bp-2Ch];
    asm not dx;
    asm and dx, word ptr [bp-2Eh];
    asm or dx, ax;
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di+1], ax;
    asm inc si;
    asm inc di;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 089h;
    asm pop bx;
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm add si, word ptr [bp-1Ch];
    asm dec word ptr [bp-0Ch];
    asm db 074h;
    asm db 003h;
    asm db 0E9h;
    asm db 072h;
    asm db 0FFh;
    asm db 0E9h;
    asm db 04Dh;
    asm db 001h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm mov al, byte ptr [si];
    asm xor dx, dx;
    asm mov ah, 8;
    asm shr al, 1;
    asm rcr dx, 1;
    asm sar dx, 1;
    asm dec ah;
    asm db 075h;
    asm db 0F6h;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 018h;
    asm and dx, word ptr [bp-2Ch];
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di+1], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm mov ax, dx;
    asm and ax, word ptr [bp-2Ch];
    asm not dx;
    asm and dx, word ptr [bp-2Eh];
    asm or dx, ax;
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di+1], ax;
    asm inc di;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0ADh;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 099h;
    asm db 0E9h;
    asm db 0E0h;
    asm db 000h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm mov al, byte ptr [si];
    asm xor dx, dx;
    asm mov ah, 8;
    asm shr al, 1;
    asm rcr dx, 1;
    asm sar dx, 1;
    asm dec ah;
    asm db 075h;
    asm db 0F6h;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 018h;
    asm and dx, word ptr [bp-2Ch];
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm and word ptr es:[di+1], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm mov ax, dx;
    asm and ax, word ptr [bp-2Ch];
    asm not dx;
    asm and dx, word ptr [bp-2Eh];
    asm or dx, ax;
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm and word ptr es:[di+1], ax;
    asm inc di;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0ADh;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 099h;
    asm db 0EBh;
    asm db 074h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm mov al, byte ptr [si];
    asm xor dx, dx;
    asm mov ah, 8;
    asm shr al, 1;
    asm rcr dx, 1;
    asm sar dx, 1;
    asm dec ah;
    asm db 075h;
    asm db 0F6h;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 018h;
    asm and dx, word ptr [bp-2Ch];
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di+1], ax;
    asm db 0EBh;
    asm db 01Fh;
    asm mov ax, dx;
    asm and ax, word ptr [bp-2Ch];
    asm not dx;
    asm and dx, word ptr [bp-2Eh];
    asm or dx, ax;
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm mov al, dl;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di+1], ax;
    asm inc di;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0ADh;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 099h;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0A9h;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 06Fh;
    asm mov dx, word ptr [bp+8];
    asm mov cl, 2;
    asm shr dx, cl;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm push ax;
    asm shr ax, 1;
    asm mov cl, 4;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm pop ax;
    asm test ax, 1;
    asm db 074h;
    asm db 004h;
    asm add dx, 2000h;
    asm mov di, dx;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 012h;
    asm mov cx, word ptr [bp-0Eh];
    asm mov ax, 0FFFFh;
    asm and ax, word ptr [bp-2Ch];
    asm mov word ptr es:[di], ax;
    asm inc di;
    asm inc di;
    asm db 0E2h;
    asm db 0F3h;
    asm db 0EBh;
    asm db 02Fh;
    asm mov bx, word ptr [bp-0Eh];
    asm mov cx, word ptr [bp-0Ah];
    asm mov dx, 0FF00h;
    asm ror dx, cl;
    asm mov ax, 0FF00h;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm and word ptr es:[di+1], ax;
    asm mov dx, 0FFFFh;
    asm and dx, word ptr [bp-2Ch];
    asm mov al, dh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm or word ptr es:[di+1], ax;
    asm inc di;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0DCh;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif


#ifndef UFONT_C
/* CallbackCga2 (original callback 0x1CDE) */
#endif
#ifndef UFONT_C
void CallbackCga2(void)
{
    asm mov word ptr [bp-8], 0FFFFh;
    asm cmp word ptr [bp-2Ch], 0;
    asm db 074h;
    asm db 00Ah;
    asm mov word ptr [bp-8], 0;
    asm mov word ptr [bp-2Ch], 0FFFFh;
    asm mov word ptr [bp-10h], 50h;
    asm mov dx, word ptr [bp+8];
    asm mov cl, 3;
    asm shr dx, cl;
    asm mov ax, word ptr [bp+6];
    asm shr ax, 1;
    asm mov cl, 4;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm mov bx, 2000h;
    asm mov ax, word ptr [bp+6];
    asm test ax, 1;
    asm db 074h;
    asm db 005h;
    asm add dx, bx;
    asm mov bx, 0E050h;
    asm mov word ptr [bp-4], bx;
    asm mov word ptr [bp-34h], dx;
    asm mov ax, word ptr [bp-24h];
    asm mov cl, 7;
    asm xor cl, al;
    asm inc cl;
    asm and cl, 7;
    asm mov ch, 0FFh;
    asm shl ch, cl;
    asm xor cl, cl;
    asm mov word ptr [bp-0Ah], cx;
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr [bp+8];
    asm xor ah, ah;
    asm and al, 7;
    asm or word ptr [bp-0Ah], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, word ptr [bp-34h];
    asm mov ax, word ptr [si+50h];
    asm sub ax, word ptr [bp-0Eh];
    asm mov word ptr [bp-1Ch], ax;
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm mov cx, word ptr [bp-0Ah];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 013h;
    asm cmp ax, 3;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0A6h;
    asm db 000h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0C6h;
    asm db 000h;
    asm db 0E9h;
    asm db 0FFh;
    asm db 000h;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 040h;
    asm mov cx, word ptr [bp-0Eh];
    asm push di;
    asm push cx;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 013h;
    asm mov al, byte ptr [si];
    asm mov ah, al;
    asm not ah;
    asm and byte ptr es:[di], ah;
    asm xor al, byte ptr [bp-8];
    asm and al, byte ptr [si];
    asm or byte ptr es:[di], al;
    asm db 0EBh;
    asm db 008h;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm mov byte ptr es:[di], al;
    asm inc si;
    asm inc di;
    asm db 0E2h;
    asm db 0DAh;
    asm pop cx;
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm add si, word ptr [bp-1Ch];
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C6h;
    asm db 0E9h;
    asm db 0E9h;
    asm db 000h;
    asm mov bx, word ptr [bp-0Eh];
    asm mov dx, 0FF00h;
    asm ror dx, cl;
    asm push di;
    asm push bx;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 01Bh;
    asm mov al, byte ptr [si];
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di], ax;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm and al, byte ptr [si];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm db 0EBh;
    asm db 00Fh;
    asm and word ptr es:[di], dx;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc si;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0CAh;
    asm pop bx;
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm add si, word ptr [bp-1Ch];
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B6h;
    asm db 0E9h;
    asm db 094h;
    asm db 000h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0DDh;
    asm db 0EBh;
    asm db 06Ch;
    asm not ch;
    asm mov bx, word ptr [bp-0Eh];
    asm dec bx;
    asm push di;
    asm test bx, bx;
    asm db 074h;
    asm db 011h;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm mov ah, 0FFh;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm pop bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm and al, ch;
    asm mov ah, 0FFh;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm add si, word ptr [bp-1Ch];
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0CCh;
    asm db 0EBh;
    asm db 030h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm add si, word ptr [bp-1Ch];
    asm pop bx;
    asm pop di;
    asm add di, word ptr [bp-4];
    asm xor word ptr [bp-4], 0C050h;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0DDh;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0A5h;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 06Bh;
    asm mov dx, word ptr [bp+8];
    asm mov cl, 3;
    asm shr dx, cl;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm push ax;
    asm shr ax, 1;
    asm mov cl, 4;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm pop ax;
    asm test ax, 1;
    asm db 074h;
    asm db 004h;
    asm add dx, 2000h;
    asm mov di, dx;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 017h;
    asm mov cx, word ptr [bp-0Eh];
    asm mov al, 0FFh;
    asm mov ah, al;
    asm not ah;
    asm and byte ptr es:[di], ah;
    asm xor al, byte ptr [bp-8];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0EEh;
    asm db 0EBh;
    asm db 026h;
    asm mov bx, word ptr [bp-0Eh];
    asm mov cx, word ptr [bp-0Ah];
    asm mov dx, 0FF00h;
    asm ror dx, cl;
    asm mov al, 0FFh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di], ax;
    asm mov al, 0FFh;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0E5h;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif


#ifndef UFONT_C
/* CallbackEgaPlanar (original callback 0x1F7C) */
#endif
#ifndef UFONT_C
void CallbackEgaPlanar(void)
{
    asm mov ax, word ptr es:[di+18h];
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-10h], ax;
    asm mov al, 2;
    asm mov ah, 0Fh;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov ax, word ptr es:[di+20h];
    asm mov bx, word ptr [bp-36h];
    asm mul bx;
    asm mov dx, ax;
    asm mov ax, word ptr [bp+8];
    asm mov cl, 3;
    asm shr ax, cl;
    asm add dx, ax;
    asm mov ax, word ptr [bp+6];
    asm cmp word ptr [bp-10h], 50h;
    asm db 074h;
    asm db 014h;
    asm cmp word ptr [bp-10h], 64h;
    asm db 074h;
    asm db 01Ch;
    asm mov cl, 3;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm db 0EBh;
    asm db 020h;
    asm mov cl, 4;
    asm shl ax, cl;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm db 0EBh;
    asm db 012h;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm shl ax, 1;
    asm shl ax, 1;
    asm shl ax, 1;
    asm add dx, ax;
    asm shl ax, 1;
    asm add dx, ax;
    asm mov word ptr [bp-34h], dx;
    asm mov ax, word ptr [bp-24h];
    asm mov cl, 7;
    asm xor cl, al;
    asm inc cl;
    asm and cl, 7;
    asm mov ch, 0FFh;
    asm shl ch, cl;
    asm xor cl, cl;
    asm mov word ptr [bp-0Ah], cx;
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+50h];
    asm mov word ptr [bp-12h], ax;
    asm sub ax, word ptr [bp-0Eh];
    asm mov word ptr [bp-1Ch], ax;
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr [bp+8];
    asm xor ah, ah;
    asm xor al, 7;
    asm inc al;
    asm and al, 7;
    asm or word ptr [bp-0Ah], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, word ptr [bp-34h];
    asm mov bx, word ptr [bp-2Ah];
    asm mov cl, 3;
    asm shl bx, cl;
    asm mov al, 3;
    asm mov ah, bl;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov al, 5;
    asm mov ah, 0Ah;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov al, 7;
    asm mov ah, 0;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm mov cx, word ptr [bp-0Ah];
    asm cld;
    asm cmp cx, 0FF00h;
    asm db 074h;
    asm db 002h;
    asm db 0EBh;
    asm db 037h;
    asm mov cx, word ptr [bp-0Eh];
    asm mov bh, byte ptr [bp-2Ch];
    asm mov bl, byte ptr [bp-2Eh];
    asm mov dx, 3CEh;
    asm mov al, 8;
    asm push di;
    asm push cx;
    asm mov ah, byte ptr [si];
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm not ah;
    asm out dx, ax;
    asm and byte ptr es:[di], bl;
    asm inc si;
    asm inc di;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, word ptr [bp-10h];
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0DAh;
    asm db 0E9h;
    asm db 0D3h;
    asm db 000h;
    asm mov bx, 0FFh;
    asm mov al, ch;
    asm cbw;
    asm cmp word ptr [bp-0Eh], 1;
    asm db 075h;
    asm db 006h;
    asm mov bl, ch;
    asm mov ah, ch;
    asm xor al, al;
    asm shl ax, cl;
    asm shl bx, cl;
    asm mov byte ptr [bp-1Eh], ah;
    asm mov byte ptr [bp-20h], al;
    asm mov byte ptr [bp-0Ah], bh;
    asm mov bx, word ptr [bp-0Eh];
    asm mov dx, 3CEh;
    asm mov al, 8;
    asm push di;
    asm push si;
    asm push bx;
    asm lodsw;
    asm dec si;
    asm test cl, cl;
    asm db 075h;
    asm db 005h;
    asm dec bx;
    asm db 075h;
    asm db 029h;
    asm db 0EBh;
    asm db 04Fh;
    asm rol ax, cl;
    asm push bx;
    asm mov bh, byte ptr [bp-2Ch];
    asm mov bl, byte ptr [bp-2Eh];
    asm push ax;
    asm mov al, 8;
    asm and ah, byte ptr [bp-0Ah];
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 009h;
    asm not ah;
    asm and ah, byte ptr [bp-0Ah];
    asm out dx, ax;
    asm and byte ptr es:[di], bl;
    asm pop ax;
    asm pop bx;
    asm inc di;
    asm dec bx;
    asm dec bx;
    asm db 07Eh;
    asm db 025h;
    asm push bx;
    asm mov bh, byte ptr [bp-2Ch];
    asm mov bl, byte ptr [bp-2Eh];
    asm xchg ah, al;
    asm mov al, 8;
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm not ah;
    asm out dx, ax;
    asm and byte ptr es:[di], bl;
    asm pop bx;
    asm inc di;
    asm lodsw;
    asm dec si;
    asm rol ax, cl;
    asm dec bx;
    asm db 075h;
    asm db 0DBh;
    asm mov bh, byte ptr [bp-2Ch];
    asm mov bl, byte ptr [bp-2Eh];
    asm push ax;
    asm xchg ah, al;
    asm and ah, byte ptr [bp-1Eh];
    asm mov al, 8;
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 009h;
    asm not ah;
    asm and ah, byte ptr [bp-1Eh];
    asm out dx, ax;
    asm and byte ptr es:[di], bl;
    asm pop ax;
    asm and ah, byte ptr [bp-20h];
    asm mov al, 8;
    asm out dx, ax;
    asm and byte ptr es:[di+1], bh;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 00Ah;
    asm not ah;
    asm and ah, byte ptr [bp-20h];
    asm out dx, ax;
    asm and byte ptr es:[di+1], bl;
    asm pop bx;
    asm pop si;
    asm pop di;
    asm add si, word ptr [bp-12h];
    asm add di, word ptr [bp-10h];
    asm dec word ptr [bp-0Ch];
    asm db 074h;
    asm db 003h;
    asm db 0E9h;
    asm db 054h;
    asm db 0FFh;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0A3h;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 069h;
    asm mov ax, word ptr [bp-32h];
    asm mul word ptr [bp-10h];
    asm mov di, word ptr [bp-34h];
    asm add di, ax;
    asm cmp word ptr [bp-0Ah], 0FF00h;
    asm db 074h;
    asm db 002h;
    asm db 0EBh;
    asm db 016h;
    asm mov cx, word ptr [bp-0Eh];
    asm mov bh, byte ptr [bp-2Ch];
    asm mov al, 8;
    asm mov ah, 0FFh;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm inc di;
    asm db 0E2h;
    asm db 0FAh;
    asm db 0EBh;
    asm db 03Fh;
    asm mov cx, word ptr [bp-0Eh];
    asm mov bx, word ptr [bp-0Ah];
    asm mov bh, byte ptr [bp-2Ch];
    asm mov dx, 3CEh;
    asm mov al, 8;
    asm mov ah, 0FFh;
    asm test bl, bl;
    asm db 075h;
    asm db 005h;
    asm dec cx;
    asm db 075h;
    asm db 00Dh;
    asm db 0EBh;
    asm db 015h;
    asm push ax;
    asm and ah, byte ptr [bp-0Ah];
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm pop ax;
    asm inc di;
    asm dec cx;
    asm dec cx;
    asm db 07Eh;
    asm db 007h;
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm inc di;
    asm db 0E2h;
    asm db 0F9h;
    asm push ax;
    asm and ah, byte ptr [bp-1Eh];
    asm out dx, ax;
    asm and byte ptr es:[di], bh;
    asm pop ax;
    asm and ah, byte ptr [bp-20h];
    asm out dx, ax;
    asm and byte ptr es:[di+1], bh;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov al, 2;
    asm mov ah, 0Fh;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov dx, 3CEh;
    asm mov al, 8;
    asm mov ah, 0FFh;
    asm out dx, ax;
    asm mov al, 3;
    asm mov ah, 0;
    asm out dx, ax;
    asm mov al, 5;
    asm mov ah, 0;
    asm out dx, ax;
    asm mov al, 7;
    asm mov ah, 0Fh;
    asm out dx, ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif


#ifndef UFONT_C
/* CallbackVga256 (original callback 0x224E) */
#endif
#ifndef UFONT_C
void CallbackVga256(void)
{
    asm mov ax, word ptr es:[di+18h];
    asm mov word ptr [bp-10h], ax;
    asm mov ax, word ptr [bp+6];
    asm xchg ah, al;
    asm mov dx, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm add dx, ax;
    asm mov ax, word ptr [bp+8];
    asm add dx, ax;
    asm mov ax, word ptr [bp-24h];
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, dx;
    asm mov bx, word ptr [bp-10h];
    asm sub bx, word ptr [bp-24h];
    asm mov dx, word ptr [si+50h];
    asm sub dx, word ptr [bp-0Eh];
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 00Dh;
    asm cmp ax, 3;
    asm db 074h;
    asm db 045h;
    asm cmp ax, 1;
    asm db 074h;
    asm db 07Ch;
    asm db 0E9h;
    asm db 0B5h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm mov byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D2h;
    asm add si, dx;
    asm add di, bx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C6h;
    asm db 0E9h;
    asm db 0B2h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm xor byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D2h;
    asm add si, dx;
    asm add di, bx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C6h;
    asm db 0EBh;
    asm db 076h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm and byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D2h;
    asm add si, dx;
    asm add di, bx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C6h;
    asm db 0EBh;
    asm db 03Ah;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D2h;
    asm add si, dx;
    asm add di, bx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C6h;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 002h;
    asm db 0EBh;
    asm db 058h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 01Eh;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm xchg ah, al;
    asm mov di, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm add di, ax;
    asm mov ax, word ptr [bp+8];
    asm add di, ax;
    asm mov cx, word ptr [bp-24h];
    asm mov al, byte ptr [bp-2Ch];
    asm stosb;
    asm db 0E2h;
    asm db 0FDh;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif


#ifndef UFONT_C
/* CallbackHercules (original callback 0x2416) */
#endif
#ifndef UFONT_C
void CallbackHercules(void)
{
    asm mov word ptr [bp-8], 0FFFFh;
    asm cmp word ptr [bp-2Ch], 0;
    asm db 074h;
    asm db 00Ah;
    asm mov word ptr [bp-8], 0;
    asm mov word ptr [bp-2Ch], 0FFFFh;
    asm mov word ptr [bp-10h], 5Ah;
    asm mov ax, word ptr [bp+6];
    asm xor ah, ah;
    asm and al, 3;
    asm mov byte ptr [bp-6], 4;
    asm sub byte ptr [bp-6], al;
    asm mov ax, word ptr es:[di+20h];
    asm mov bx, word ptr [bp-36h];
    asm mul bx;
    asm mov cx, ax;
    asm mov ax, word ptr [bp+6];
    asm mov bx, word ptr [bp+8];
    asm shr ax, 1;
    asm rcr bx, 1;
    asm shr ax, 1;
    asm rcr bx, 1;
    asm shr bx, 1;
    asm mov ah, 5Ah;
    asm mul ah;
    asm add bx, ax;
    asm add cx, bx;
    asm mov dx, cx;
    asm mov word ptr [bp-34h], dx;
    asm mov ax, word ptr [bp-24h];
    asm mov cl, al;
    asm xor cl, 7;
    asm inc cl;
    asm and cl, 7;
    asm mov ch, 0FFh;
    asm shl ch, cl;
    asm xor cl, cl;
    asm mov word ptr [bp-0Ah], cx;
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr [bp+8];
    asm xor ah, ah;
    asm and al, 7;
    asm or word ptr [bp-0Ah], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, word ptr [bp-34h];
    asm mov ax, word ptr [si+50h];
    asm sub ax, word ptr [bp-0Eh];
    asm mov word ptr [bp-1Ch], ax;
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm mov cx, word ptr [bp-0Ah];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 013h;
    asm cmp ax, 3;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0B8h;
    asm db 000h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0E1h;
    asm db 000h;
    asm db 0E9h;
    asm db 023h;
    asm db 001h;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 049h;
    asm mov cx, word ptr [bp-0Eh];
    asm push di;
    asm push cx;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 013h;
    asm mov al, byte ptr [si];
    asm mov ah, al;
    asm not ah;
    asm and byte ptr es:[di], ah;
    asm xor al, byte ptr [bp-8];
    asm and al, byte ptr [si];
    asm or byte ptr es:[di], al;
    asm db 0EBh;
    asm db 008h;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm mov byte ptr es:[di], al;
    asm inc si;
    asm inc di;
    asm db 0E2h;
    asm db 0DAh;
    asm pop cx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, 2000h;
    asm dec byte ptr [bp-6];
    asm db 075h;
    asm db 008h;
    asm sub di, 7FA6h;
    asm mov byte ptr [bp-6], 4;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0BDh;
    asm db 0E9h;
    asm db 00Dh;
    asm db 001h;
    asm mov bx, word ptr [bp-0Eh];
    asm mov dx, 0FF00h;
    asm ror dx, cl;
    asm push di;
    asm push bx;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 01Bh;
    asm mov al, byte ptr [si];
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di], ax;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm and al, byte ptr [si];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm db 0EBh;
    asm db 00Fh;
    asm and word ptr es:[di], dx;
    asm mov al, byte ptr [si];
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc si;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0CAh;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, 2000h;
    asm dec byte ptr [bp-6];
    asm db 075h;
    asm db 008h;
    asm sub di, 7FA6h;
    asm mov byte ptr [bp-6], 4;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0ADh;
    asm db 0E9h;
    asm db 0AFh;
    asm db 000h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm xor word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm pop bx;
    asm pop di;
    asm add si, word ptr [bp-1Ch];
    asm add di, 2000h;
    asm dec byte ptr [bp-6];
    asm db 075h;
    asm db 008h;
    asm sub di, 7FA6h;
    asm mov byte ptr [bp-6], 4;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0D4h;
    asm db 0EBh;
    asm db 07Eh;
    asm not ch;
    asm mov bx, word ptr [bp-0Eh];
    asm dec bx;
    asm push di;
    asm test bx, bx;
    asm db 074h;
    asm db 011h;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm mov ah, 0FFh;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm pop bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm and al, ch;
    asm mov ah, 0FFh;
    asm ror ax, cl;
    asm and word ptr es:[di], ax;
    asm add si, word ptr [bp-1Ch];
    asm pop di;
    asm add di, 2000h;
    asm dec byte ptr [bp-6];
    asm db 075h;
    asm db 008h;
    asm sub di, 7FA6h;
    asm mov byte ptr [bp-6], 4;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0C3h;
    asm db 0EBh;
    asm db 039h;
    asm mov bx, word ptr [bp-0Eh];
    asm push di;
    asm push bx;
    asm lodsb;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0F1h;
    asm add si, word ptr [bp-1Ch];
    asm pop bx;
    asm pop di;
    asm add di, 2000h;
    asm dec byte ptr [bp-6];
    asm db 075h;
    asm db 008h;
    asm sub di, 7FA6h;
    asm mov byte ptr [bp-6], 4;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0D4h;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0B8h;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 07Eh;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm xor ah, ah;
    asm and al, 3;
    asm mov byte ptr [bp-6], 4;
    asm sub byte ptr [bp-6], al;
    asm mov ax, word ptr es:[di+20h];
    asm mov bx, word ptr [bp-36h];
    asm mul bx;
    asm mov cx, ax;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm mov bx, word ptr [bp+8];
    asm shr ax, 1;
    asm rcr bx, 1;
    asm shr ax, 1;
    asm rcr bx, 1;
    asm shr bx, 1;
    asm mov ah, 5Ah;
    asm mul ah;
    asm add bx, ax;
    asm add cx, bx;
    asm mov dx, cx;
    asm mov di, dx;
    asm cmp cx, 0FF00h;
    asm db 075h;
    asm db 017h;
    asm mov cx, word ptr [bp-0Eh];
    asm mov al, 0FFh;
    asm mov ah, al;
    asm not ah;
    asm and byte ptr es:[di], ah;
    asm xor al, byte ptr [bp-8];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0EEh;
    asm db 0EBh;
    asm db 026h;
    asm mov bx, word ptr [bp-0Eh];
    asm mov cx, word ptr [bp-0Ah];
    asm mov dx, 0FF00h;
    asm ror dx, cl;
    asm mov al, 0FFh;
    asm xor ah, ah;
    asm ror ax, cl;
    asm not ax;
    asm and word ptr es:[di], ax;
    asm mov al, 0FFh;
    asm xor al, byte ptr [bp-8];
    asm xor ah, ah;
    asm ror ax, cl;
    asm or word ptr es:[di], ax;
    asm inc di;
    asm dec bx;
    asm db 075h;
    asm db 0E5h;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif


#ifndef UFONT_C
/* CallbackBanked3Cd (original callback 0x26FD) */
#endif
#ifndef UFONT_C
void CallbackBanked3Cd(void)
{
    asm mov ax, word ptr es:[di+18h];
    asm mov word ptr [bp-10h], ax;
    asm mov ax, word ptr [bp-10h];
    asm mov bx, word ptr [bp+6];
    asm mul bx;
    asm mov bx, word ptr [bp+8];
    asm add ax, bx;
    asm adc dx, 0;
    asm mov byte ptr [bp-14h], dl;
    asm mov dx, ax;
    asm mov ax, word ptr [bp-24h];
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm mov bx, word ptr [bp-10h];
    asm sub bx, word ptr [bp-24h];
    asm mov dx, word ptr [si+50h];
    asm sub dx, word ptr [bp-0Eh];
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 013h;
    asm cmp ax, 3;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 080h;
    asm db 000h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0EDh;
    asm db 000h;
    asm db 0E9h;
    asm db 05Eh;
    asm db 001h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm mov byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm db 0E2h;
    asm db 0CDh;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0B6h;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 08Eh;
    asm db 0E9h;
    asm db 05Bh;
    asm db 001h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm xor byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm db 0E2h;
    asm db 0CDh;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0B6h;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 08Eh;
    asm db 0E9h;
    asm db 0E6h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm and byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm db 0E2h;
    asm db 0CDh;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0B6h;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 08Eh;
    asm db 0EBh;
    asm db 072h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm db 0E2h;
    asm db 0CDh;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0B6h;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 08Eh;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 08Fh;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 055h;
    asm mov ax, word ptr [bp-10h];
    asm mov bx, word ptr [bp+6];
    asm add bx, word ptr [bp-32h];
    asm mul bx;
    asm mov bx, word ptr [bp+8];
    asm add ax, bx;
    asm adc dx, 0;
    asm mov byte ptr [bp-14h], dl;
    asm mov di, ax;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm mov cx, word ptr [bp-24h];
    asm mov al, byte ptr [bp-2Ch];
    asm mov byte ptr es:[di], al;
    asm inc di;
    asm db 073h;
    asm db 01Ah;
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm pop dx;
    asm db 0E2h;
    asm db 0DEh;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm push ax;
    asm mov al, 0;
    asm mov ah, al;
    asm shl ah, 1;
    asm shl ah, 1;
    asm shl ah, 1;
    asm or al, ah;
    asm or al, 40h;
    asm mov dx, 3CDh;
    asm out dx, al;
    asm pop ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif



#ifndef UFONT_C
/* L_2A10 */
#endif
#ifndef UFONT_C
/* HelperGcReg9Bank (original helper 0x2A10) */
#endif
#ifndef UFONT_C
void HelperGcReg9Bank(void)
{
    asm push bx;
    asm push dx;
    asm mov bh, byte ptr [bp-14h];
    asm add bh, 5;
    asm mov byte ptr [bp-14h], bh;
    asm mov al, 9;
    asm mov ah, bh;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm pop dx;
    asm pop bx;
    asm mov di, word ptr [bp+8];
    asm retf;
}
#endif


#ifndef UFONT_C
/* CallbackGcReg9Bank (original callback 0x2A29) */
#endif
#ifndef UFONT_C
void CallbackGcReg9Bank(void)
{
    asm mov ax, word ptr es:[di+18h];
    asm mov word ptr [bp-10h], ax;
    asm mov ax, word ptr [bp+6];
    asm mov bx, ax;
    asm mov cl, 5;
    asm shr bx, cl;
    asm mov byte ptr [bp-14h], bl;
    asm shl bx, cl;
    asm sub ax, bx;
    asm xchg ah, al;
    asm shl ax, 1;
    asm mov dx, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm add dx, ax;
    asm mov ax, word ptr [bp+8];
    asm add dx, ax;
    asm mov ax, word ptr [bp-24h];
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, dx;
    asm mov al, 0Fh;
    asm mov ah, 5;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov al, byte ptr [bp-14h];
    asm mov ah, al;
    asm shl al, 1;
    asm shl al, 1;
    asm add al, ah;
    asm mov byte ptr [bp-14h], al;
    asm mov al, 9;
    asm mov ah, byte ptr [bp-14h];
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov bx, word ptr [bp-10h];
    asm sub bx, word ptr [bp-24h];
    asm mov dx, word ptr [si+50h];
    asm sub dx, word ptr [bp-0Eh];
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 010h;
    asm cmp ax, 3;
    asm db 074h;
    asm db 053h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 095h;
    asm db 000h;
    asm db 0E9h;
    asm db 0DBh;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Dh;
    asm test word ptr [bp-30h], 20h;
    asm db 074h;
    asm db 003h;
    asm inc di;
    asm db 0EBh;
    asm db 004h;
    asm mov al, byte ptr [bp-2Eh];
    asm stosb;
    asm db 0E2h;
    asm db 0E9h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D2h;
    asm add si, dx;
    asm add di, bx;
    asm cmp di, 5000h;
    asm db 072h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERGCREG9BANK;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0BBh;
    asm db 0E9h;
    asm db 0DAh;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ch;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 002h;
    asm db 0EBh;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm xor byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E7h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D0h;
    asm add si, dx;
    asm add di, bx;
    asm cmp di, 5000h;
    asm db 072h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERGCREG9BANK;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B9h;
    asm db 0E9h;
    asm db 090h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ch;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 002h;
    asm db 0EBh;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm and byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E7h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D0h;
    asm add si, dx;
    asm add di, bx;
    asm cmp di, 5000h;
    asm db 072h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERGCREG9BANK;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B9h;
    asm db 0EBh;
    asm db 047h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ch;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 002h;
    asm db 0EBh;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 0E2h;
    asm db 0E7h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0D0h;
    asm add si, dx;
    asm add di, bx;
    asm cmp di, 5000h;
    asm db 072h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERGCREG9BANK;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B9h;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 002h;
    asm db 0EBh;
    asm db 07Ah;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 040h;
    asm mov ax, word ptr [bp+6];
    asm add ax, word ptr [bp-32h];
    asm mov bx, ax;
    asm mov cl, 5;
    asm shr bx, cl;
    asm push bx;
    asm mov bh, bl;
    asm shl bl, 1;
    asm shl bl, 1;
    asm add bl, bh;
    asm mov byte ptr [bp-14h], bl;
    asm pop bx;
    asm shl bx, cl;
    asm sub ax, bx;
    asm xchg ah, al;
    asm shl ax, 1;
    asm mov di, ax;
    asm shr ax, 1;
    asm shr ax, 1;
    asm add di, ax;
    asm mov ax, word ptr [bp+8];
    asm add di, ax;
    asm mov al, 9;
    asm mov ah, byte ptr [bp-14h];
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov cx, word ptr [bp-24h];
    asm mov al, byte ptr [bp-2Ch];
    asm stosb;
    asm db 0E2h;
    asm db 0FDh;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Dh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm mov word ptr [bp-2], 0;
    asm mov al, 9;
    asm mov ah, 0;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov al, 0Fh;
    asm mov ah, 0;
    asm mov dx, 3CEh;
    asm out dx, ax;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif



#ifndef UFONT_C
/* L_2C87 */
#endif
#ifndef UFONT_C
/* HelperTsengBankSwitch (original helper 0x2C87) */
#endif
#ifndef UFONT_C
void HelperTsengBankSwitch(void)
{
    asm inc byte ptr [bp-14h];
    asm push dx;
    asm push ax;
    asm push bx;
    asm mov bh, byte ptr [bp-14h];
    asm mov bl, bh;
    asm and bl, 1;
    asm mov al, 0F9h;
    asm mov ah, bl;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov bl, bh;
    asm and bl, 2;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm mov dx, 3CCh;
    asm in al, dx;
    asm and al, 0DFh;
    asm or bl, al;
    asm mov al, bl;
    asm mov dx, 3C2h;
    asm out dx, al;
    asm mov al, 0F6h;
    asm mov dx, 3C4h;
    asm out dx, al;
    asm inc dx;
    asm in al, dx;
    asm mov bl, bh;
    asm shr bl, 1;
    asm shr bl, 1;
    asm add bl, 7;
    asm not bl;
    asm and bl, 5;
    asm and al, 0F0h;
    asm or al, bl;
    asm out dx, al;
    asm pop bx;
    asm pop ax;
    asm pop dx;
    asm retf;
}
#endif


#ifndef UFONT_C
/* CallbackTsengBank (original callback 0x2CD7) */
#endif
#ifndef UFONT_C
void CallbackTsengBank(void)
{
    asm mov ax, word ptr es:[di+18h];
    asm mov word ptr [bp-10h], ax;
    asm mov ax, word ptr [bp-10h];
    asm mov bx, word ptr [bp+6];
    asm mul bx;
    asm mov bx, word ptr [bp+8];
    asm add ax, bx;
    asm adc dx, 0;
    asm mov byte ptr [bp-14h], dl;
    asm mov dx, ax;
    asm mov ax, word ptr [bp-24h];
    asm mov bx, ax;
    asm mov cl, 3;
    asm shr ax, cl;
    asm mov word ptr [bp-0Eh], ax;
    asm shl ax, cl;
    asm cmp ax, bx;
    asm db 074h;
    asm db 003h;
    asm inc word ptr [bp-0Eh];
    asm mov ax, word ptr [si+52h];
    asm mov word ptr [bp-0Ch], ax;
    asm mov ax, word ptr es:[di+1Eh];
    asm mov es, ax;
    asm mov di, dx;
    asm mov al, 6;
    asm mov ah, 0EAh;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm push ax;
    asm push bx;
    asm mov bh, byte ptr [bp-14h];
    asm mov bl, bh;
    asm and bl, 1;
    asm mov al, 0F9h;
    asm mov ah, bl;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov bl, bh;
    asm and bl, 2;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm mov dx, 3CCh;
    asm in al, dx;
    asm and al, 0DFh;
    asm or bl, al;
    asm mov al, bl;
    asm mov dx, 3C2h;
    asm out dx, al;
    asm mov al, 0F6h;
    asm mov dx, 3C4h;
    asm out dx, al;
    asm inc dx;
    asm in al, dx;
    asm mov bl, bh;
    asm shr bl, 1;
    asm shr bl, 1;
    asm add bl, 7;
    asm not bl;
    asm and bl, 5;
    asm and al, 0F0h;
    asm or al, bl;
    asm out dx, al;
    asm pop bx;
    asm pop ax;
    asm mov bx, word ptr [bp-10h];
    asm sub bx, word ptr [bp-24h];
    asm mov dx, word ptr [si+50h];
    asm sub dx, word ptr [bp-0Eh];
    asm mov ax, word ptr [si+4Eh];
    asm mov ds, ax;
    asm mov si, word ptr [bp-22h];
    asm cld;
    asm mov ax, word ptr [bp-2Ah];
    asm cmp ax, 0;
    asm db 074h;
    asm db 010h;
    asm cmp ax, 3;
    asm db 074h;
    asm db 056h;
    asm cmp ax, 1;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 099h;
    asm db 000h;
    asm db 0E9h;
    asm db 0E0h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm mov byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm db 0E2h;
    asm db 0E2h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0CBh;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B8h;
    asm db 0E9h;
    asm db 0DDh;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm xor byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm db 0E2h;
    asm db 0E2h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0CBh;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B8h;
    asm db 0E9h;
    asm db 092h;
    asm db 000h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm and byte ptr es:[di], al;
    asm inc di;
    asm db 075h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm db 0E2h;
    asm db 0E2h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0CBh;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B8h;
    asm db 0EBh;
    asm db 048h;
    asm mov cx, word ptr [bp-24h];
    asm push cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 003h;
    asm mov cx, 8;
    asm lodsb;
    asm mov ah, al;
    asm mov al, byte ptr [bp-2Ch];
    asm shl ah, 1;
    asm db 072h;
    asm db 00Ah;
    asm test word ptr [bp-30h], 20h;
    asm db 075h;
    asm db 006h;
    asm mov al, byte ptr [bp-2Eh];
    asm or byte ptr es:[di], al;
    asm inc di;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm db 0E2h;
    asm db 0E2h;
    asm pop cx;
    asm cmp cx, 8;
    asm db 076h;
    asm db 005h;
    asm sub cx, 8;
    asm db 0EBh;
    asm db 0CBh;
    asm add si, dx;
    asm add di, bx;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0B8h;
    asm test word ptr [bp-30h], 5;
    asm db 075h;
    asm db 003h;
    asm db 0E9h;
    asm db 0B1h;
    asm db 000h;
    asm mov ax, word ptr [bp-28h];
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov si, bx;
    asm mov ax, dx;
    asm mov ds, ax;
    asm test word ptr [bp-30h], 4;
    asm db 074h;
    asm db 075h;
    asm mov ax, word ptr [bp-10h];
    asm mov bx, word ptr [bp+6];
    asm add bx, word ptr [bp-32h];
    asm mul bx;
    asm mov bx, word ptr [bp+8];
    asm add ax, bx;
    asm adc dx, 0;
    asm mov byte ptr [bp-14h], dl;
    asm mov di, ax;
    asm push ax;
    asm push bx;
    asm mov bh, byte ptr [bp-14h];
    asm mov bl, bh;
    asm and bl, 1;
    asm mov al, 0F9h;
    asm mov ah, bl;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov bl, bh;
    asm and bl, 2;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm mov dx, 3CCh;
    asm in al, dx;
    asm and al, 0DFh;
    asm or bl, al;
    asm mov al, bl;
    asm mov dx, 3C2h;
    asm out dx, al;
    asm mov al, 0F6h;
    asm mov dx, 3C4h;
    asm out dx, al;
    asm inc dx;
    asm in al, dx;
    asm mov bl, bh;
    asm shr bl, 1;
    asm shr bl, 1;
    asm add bl, 7;
    asm not bl;
    asm and bl, 5;
    asm and al, 0F0h;
    asm or al, bl;
    asm out dx, al;
    asm pop bx;
    asm pop ax;
    asm mov cx, word ptr [bp-24h];
    asm mov al, byte ptr [bp-2Ch];
    asm mov byte ptr es:[di], al;
    asm inc di;
    asm db 073h;
    asm db 005h;
    asm db 9Ah;
    asm dw offset HELPERTSENGBANKSWITCH;
    asm dw seg CODE;
    asm db 0E2h;
    asm db 0F3h;
    asm test word ptr [bp-30h], 1;
    asm db 074h;
    asm db 01Fh;
    asm mov word ptr [si+0Eh], 20h;
    asm mov ax, word ptr [bp+0Ah];
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm inc ax;
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm mov ax, word ptr [bp-30h];
    asm mov word ptr [si+0Eh], ax;
    asm db 0EBh;
    asm db 051h;
    asm push ax;
    asm push bx;
    asm mov bh, 0;
    asm mov bl, bh;
    asm and bl, 1;
    asm mov al, 0F9h;
    asm mov ah, bl;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov bl, bh;
    asm and bl, 2;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm shl bl, 1;
    asm mov dx, 3CCh;
    asm in al, dx;
    asm and al, 0DFh;
    asm or bl, al;
    asm mov al, bl;
    asm mov dx, 3C2h;
    asm out dx, al;
    asm mov al, 0F6h;
    asm mov dx, 3C4h;
    asm out dx, al;
    asm inc dx;
    asm in al, dx;
    asm mov bl, bh;
    asm shr bl, 1;
    asm shr bl, 1;
    asm add bl, 7;
    asm not bl;
    asm and bl, 5;
    asm and al, 0F0h;
    asm or al, bl;
    asm out dx, al;
    asm pop bx;
    asm pop ax;
    asm mov al, 6;
    asm mov ah, 0AEh;
    asm mov dx, 3C4h;
    asm out dx, ax;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm pop di;
    asm pop si;
    asm pop es;
    asm pop ds;
    asm mov sp, bp;
    asm pop bp;
    asm retf 6;
}
#endif



#ifndef UFONT_C
/* SetFontScale */
#endif
#ifdef UFONT_C
int SetFontScale(uint16_t x_scale, uint16_t y_scale)
{
    UFONT_ENTER();
    U.scale_x = x_scale;
    U.scale_y = y_scale;
    U.aspect_active = 1;
    if (x_scale == 1 && y_scale == 1)
        U.aspect_active = 0;
    { UFONT_LEAVE(); return 0; }
}
#else
void SetFontScale(uint16_t HorizontalScale, uint16_t VerticalScale)
{
    asm db 083h, 0ECh, 002h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm mov ax, word ptr [bp+8];
    asm mov word ptr [U+410h], ax;
    asm mov bx, word ptr [bp+6];
    asm mov word ptr [U+412h], bx;
    asm mov word ptr [U+414h], 1;
    asm cmp ax, 1;
    asm db 075h;
    asm db 00Bh;
    asm cmp bx, 1;
    asm db 075h;
    asm db 006h;
    asm mov word ptr [U+414h], 0;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif


#ifndef UFONT_C
/* DrawString */
#endif
#ifdef UFONT_C
int DrawString(FarPtr str, uint16_t x, uint16_t y)
{
    char buf[0x92];
    uint16_t len;
    uint16_t scan;
    int h;
    TSlotRec UFONT_FAR *rec;
    TMemHandle mem_handle;
    FarPtr base;
    int err;
    uint16_t first_char, last_char;
    uint16_t width_table_ofs;
    uint16_t alignment_flags, layout_flags;
    uint16_t fixed_advance, spacing;
    uint16_t total_width, adv;
    uint16_t ch;
    uint16_t height_rows, ascent_rows;
    int i;
    UFONT_ENTER();

    len = mem_rd8(str, 0);
    if (len > 0x91)
        len = 0x91;
    for (i = 0; i < (int)len; i++)
        buf[i] = (char)mem_rd8(str, (uint16_t)(1 + i));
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

    err = ufont_resolve_font_slot((uint16_t)h, &rec);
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

    alignment_flags = rec->alignment_flags;
    layout_flags = rec->layout_flags;
    if ((rec->flags & 0x10) == 0)
        fixed_advance = 0;
    else
        fixed_advance = rec->fixed_advance;
    spacing = rec->spacing;

    if (U.aspect_active != 0) {
        x = (uint16_t)(x * U.scale_x);
        y = (uint16_t)(y * U.scale_y);
    }

    /* Copy 0x200-byte glyph width table from block+width_table_ofs to the
       shared scratch buffer (DS:0x18AE in original). */
    width_table_ofs = block_rd16(base, 0x44);
    for (i = 0; i < 0x200; i++)
        U.font_buffer[i] = block_rd8(base, (uint16_t)(width_table_ofs + (uint16_t)i));

    /* First pass: measure total width. */
    total_width = 0;
    for (i = 0; i < (int)len; i++) {
        ch = (uint16_t)(uint8_t)buf[i];
        if (ch >= first_char && ch <= last_char) {
            if (fixed_advance != 0) {
                adv = fixed_advance;
            } else {
                adv = (uint16_t)((uint16_t)U.font_buffer[(ch - first_char) * 2] |
                            ((uint16_t)U.font_buffer[(ch - first_char) * 2 + 1] << 8));
                if (i < (int)len - 1)
                    adv = (uint16_t)(adv + spacing);
            }
            total_width = (uint16_t)(total_width + adv);
        }
    }

    /* Apply alignment encoded in alignment_flags: high byte = X alignment (2 centre,
       4 right), low byte = Y alignment (1 bottom, 2 baseline, 4 middle). */
    if (alignment_flags != 0x0108) {
        if ((uint8_t)(alignment_flags >> 8) == 2)
            x = (uint16_t)(x - (total_width >> 1));
        else if ((uint8_t)(alignment_flags >> 8) == 4)
            x = (uint16_t)(x - total_width);

        if ((uint8_t)(alignment_flags & 0xFF) == 1)
            y = (uint16_t)(y - height_rows);
        else if ((uint8_t)(alignment_flags & 0xFF) == 2)
            y = (uint16_t)(y - ascent_rows);
        else if ((uint8_t)(alignment_flags & 0xFF) == 4)
            y = (uint16_t)(y - (height_rows >> 1));
    }

    /* Second pass: draw glyphs and advance cursor. */
    for (i = 0; i < (int)len; i++) {
        ch = (uint16_t)(uint8_t)buf[i];
        if (ch >= first_char && ch <= last_char) {
            (void)DrawGlyph(ch, x, y);
            if (layout_flags & 8) {
                y = (uint16_t)(y + height_rows);
            } else {
                if (fixed_advance != 0)
                    adv = fixed_advance;
                else
                    adv = (uint16_t)((uint16_t)U.font_buffer[(ch - first_char) * 2] |
                                ((uint16_t)U.font_buffer[(ch - first_char) * 2 + 1] << 8));
                if (fixed_advance == 0)
                    adv = (uint16_t)(adv + spacing);
                x = (uint16_t)(x + adv);
            }
        }
    }
    { UFONT_LEAVE(); return 0; }
}
#else
void DrawString(uint16_t TextOffset, uint16_t TextSegment, uint16_t XPos, uint16_t YPos)
{
    asm db 081h, 0ECh, 092h, 000h;
    asm db 01Eh, 006h, 056h, 057h;
    asm mov ax, seg U;
    asm mov ds, ax;
    asm push ds;
    asm cld;
    asm mov ax, word ptr [bp+0Ch];
    asm mov ds, ax;
    asm mov ax, ss;
    asm mov es, ax;
    asm mov si, word ptr [bp+0Ah];
    asm mov cl, byte ptr [si];
    asm xor ch, ch;
    asm inc si;
    asm mov di, bp;
    asm sub di, 92h;
    asm mov word ptr [bp+0Ch], es;
    asm mov word ptr [bp+0Ah], di;
    asm rep movsb;
    asm mov byte ptr es:[di], 0;
    asm pop ds;
    asm db 9Ah;
    asm dw offset GETACTIVEFONT;
    asm dw seg CODE;
    asm cmp ax, 0;
    asm db 073h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 0ACh;
    asm db 001h;
    asm push ax;
    asm db 9Ah;
    asm dw offset RESOLVEFONTSLOT;
    asm dw seg CODE;
    asm mov di, bx;
    asm mov ax, dx;
    asm mov es, ax;
    asm mov ax, word ptr es:[di+6];
    asm mov word ptr [bp-10h], ax;
    asm mov ax, word ptr es:[di+0Ch];
    asm mov word ptr [bp-12h], ax;
    asm mov ax, word ptr es:[di+14h];
    asm mov word ptr [bp-8], ax;
    asm mov ax, word ptr es:[di+16h];
    asm mov word ptr [bp-0Ah], ax;
    asm test word ptr es:[di+0Eh], 10h;
    asm db 075h;
    asm db 005h;
    asm mov word ptr [bp-8], 0;
    asm cmp word ptr [U+414h], 1;
    asm db 075h;
    asm db 012h;
    asm mov ax, word ptr [U+410h];
    asm mul word ptr [bp+8];
    asm mov word ptr [bp+8], ax;
    asm mov ax, word ptr [U+412h];
    asm mul word ptr [bp+6];
    asm mov word ptr [bp+6], ax;
    asm mov ax, word ptr es:[di+4];
    asm push ax;
    asm mov ax, word ptr es:[di+2];
    asm push ax;
    asm db 9Ah;
    asm dw offset LOCKBLOCK;
    asm dw seg CODE;
    asm mov word ptr [bp-4], dx;
    asm mov word ptr [bp-6], bx;
    asm cmp ax, 0;
    asm db 074h;
    asm db 006h;
    asm mov word ptr [bp-2], ax;
    asm db 0E9h;
    asm db 03Eh;
    asm db 001h;
    asm mov ax, word ptr [bp-4];
    asm mov ds, ax;
    asm mov si, word ptr [bp-6];
    asm push si;
    asm mov si, word ptr [si+44h];
    asm mov ax, seg U;
    asm mov es, ax;
    asm mov di, offset U+10h;
    asm mov cx, 200h;
    asm rep movsb;
    asm pop si;
    asm mov ax, word ptr [bp+0Ch];
    asm mov es, ax;
    asm mov di, word ptr [bp+0Ah];
    asm cld;
    asm mov al, 0;
    asm mov cx, 80h;
    asm repne scasb;
    asm sub di, word ptr [bp+0Ah];
    asm dec di;
    asm cmp di, 0;
    asm db 077h;
    asm db 008h;
    asm mov word ptr [bp-2], 0;
    asm db 0E9h;
    asm db 003h;
    asm db 001h;
    asm mov word ptr [bp-0Ch], di;
    asm mov word ptr [bp-0Eh], 0;
    asm mov ax, word ptr [bp+0Ch];
    asm mov es, ax;
    asm mov di, word ptr [bp+0Ah];
    asm mov cx, word ptr [bp-0Ch];
    asm mov al, byte ptr es:[di];
    asm xor ah, ah;
    asm cmp ax, word ptr [si+24h];
    asm db 072h;
    asm db 030h;
    asm cmp ax, word ptr [si+26h];
    asm db 077h;
    asm db 02Bh;
    asm mov ax, word ptr [bp-8];
    asm cmp ax, 0;
    asm db 075h;
    asm db 020h;
    asm mov bl, byte ptr es:[di];
    asm xor bh, bh;
    asm sub bx, word ptr [si+24h];
    asm shl bx, 1;
    asm add bx, offset U+10h;
    asm push es;
    asm mov ax, seg U;
    asm mov es, ax;
    asm mov ax, word ptr es:[bx];
    asm pop es;
    asm cmp cx, 1;
    asm db 074h;
    asm db 003h;
    asm add ax, word ptr [bp-0Ah];
    asm add word ptr [bp-0Eh], ax;
    asm inc di;
    asm db 0E2h;
    asm db 0C3h;
    asm mov bx, word ptr [bp-10h];
    asm cmp bx, 108h;
    asm db 074h;
    asm db 045h;
    asm cmp bh, 2;
    asm db 075h;
    asm db 00Ah;
    asm mov ax, word ptr [bp-0Eh];
    asm shr ax, 1;
    asm sub word ptr [bp+8], ax;
    asm db 0EBh;
    asm db 00Dh;
    asm cmp bh, 4;
    asm db 075h;
    asm db 008h;
    asm mov ax, word ptr [bp-0Eh];
    asm sub word ptr [bp+8], ax;
    asm db 0EBh;
    asm db 000h;
    asm cmp bl, 1;
    asm db 075h;
    asm db 008h;
    asm mov ax, word ptr [si+52h];
    asm sub word ptr [bp+6], ax;
    asm db 0EBh;
    asm db 01Ch;
    asm cmp bl, 2;
    asm db 075h;
    asm db 008h;
    asm mov ax, word ptr [si+2Ah];
    asm sub word ptr [bp+6], ax;
    asm db 0EBh;
    asm db 00Fh;
    asm cmp bl, 4;
    asm db 075h;
    asm db 00Ah;
    asm mov ax, word ptr [si+52h];
    asm shr ax, 1;
    asm sub word ptr [bp+6], ax;
    asm db 0EBh;
    asm db 000h;
    asm mov ax, word ptr [bp+0Ch];
    asm mov es, ax;
    asm mov di, word ptr [bp+0Ah];
    asm mov al, byte ptr es:[di];
    asm xor ah, ah;
    asm cmp ax, word ptr [si+24h];
    asm db 072h;
    asm db 048h;
    asm cmp ax, word ptr [si+26h];
    asm db 077h;
    asm db 043h;
    asm push ax;
    asm mov ax, word ptr [bp+8];
    asm push ax;
    asm mov ax, word ptr [bp+6];
    asm push ax;
    asm db 9Ah;
    asm dw offset DRAWGLYPH;
    asm dw seg CODE;
    asm test word ptr [bp-12h], 8;
    asm db 074h;
    asm db 008h;
    asm mov ax, word ptr [si+52h];
    asm add word ptr [bp+6], ax;
    asm db 0EBh;
    asm db 026h;
    asm mov ax, word ptr [bp-8];
    asm cmp ax, 0;
    asm db 075h;
    asm db 01Bh;
    asm mov bl, byte ptr es:[di];
    asm xor bh, bh;
    asm sub bx, word ptr [si+24h];
    asm shl bx, 1;
    asm add bx, offset U+10h;
    asm push es;
    asm mov ax, seg U;
    asm mov es, ax;
    asm mov ax, word ptr es:[bx];
    asm pop es;
    asm add ax, word ptr [bp-0Ah];
    asm add word ptr [bp+8], ax;
    asm inc di;
    asm dec word ptr [bp-0Ch];
    asm db 075h;
    asm db 0A8h;
    asm mov word ptr [bp-2], 0;
    asm mov ax, word ptr [bp-2];
    asm db 05Fh, 05Eh, 007h, 01Fh;
    asm db 08Bh, 0E5h;
}
#endif
