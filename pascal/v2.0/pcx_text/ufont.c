/*
 * ufont.c -- high-level C implementation of original UFONT module.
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
 *   TCC ... -c ufont.c
 *   TPC UFONT.PAS
 *
 * This file is the plain C implementation and can be compiled with Turbo C
 * 2.01.  The byte-exact macro-based assembly reconstruction is in ufont.asm.
 */

#include <stddef.h>
#include <string.h>
#include <dos.h>
#include <conio.h>

#define LAYOUT_ASSERT(cond) ((cond) ? 1 : -1)

typedef unsigned char uint8_t;
typedef signed char int8_t;
typedef unsigned short uint16_t;
typedef signed short int16_t;
typedef unsigned long uint32_t;
typedef signed long int32_t;
#define UFONT_INLINE static
#ifndef offsetof
#  define offsetof(type, member) ((size_t)(&(((type*)0)->member)))
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define UFONT_PACKED __attribute__((packed))
#else
#  define UFONT_PACKED
#endif

#ifdef __TURBOC__
#  define UFONT_FAR far
#else
#  define UFONT_FAR
#endif

/* Font-object words are stored in little-endian order in memory.  The target
   x86 build and the usual 32-bit host are little-endian, so this is a no-op
   there; swap on a big-endian host.  The swap is its own inverse, so the same
   macro converts in both directions. */
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__)
#  define UFONT_HOST_BIG_ENDIAN (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#else
#  define UFONT_HOST_BIG_ENDIAN 0
#endif
#if UFONT_HOST_BIG_ENDIAN
#  define FROM_LE16(v) ((uint16_t)((((uint16_t)(v)) << 8) | (((uint16_t)(v)) >> 8)))
#else
#  define FROM_LE16(v) ((uint16_t)(v))
#endif

/* Error codes used by the original module. */
#define UFONT_ERR_INVALID_MODE (-6)       /* 0xFFFA */
#define UFONT_ERR_INVALID_PAGE (-8)       /* 0xFFF8 */
#define UFONT_ERR_INVALID_ARG (-7)        /* 0xFFF9 */
#define UFONT_ERR_NO_EMS_DRIVER (-21)     /* 0xFFEB */
#define UFONT_ERR_EMS_STATUS (-22)        /* 0xFFEA */
#define UFONT_ERR_EMS_NO_PAGES (-23)      /* 0xFFE9 */
#define UFONT_ERR_INVALID_MEM_MODE (-24)  /* 0xFFE8 */
#define UFONT_ERR_FREE_FAILED (-25)       /* 0xFFE7 */
#define UFONT_ERR_OUT_OF_MEMORY (-26)     /* 0xFFE6 */
#define UFONT_ERR_FONT_RANGE (-999)       /* 0xFC19 */
#define UFONT_ERR_BAD_FONT_OBJECT (-2001) /* 0xF82F */
#define UFONT_ERR_NO_FONT_SLOT (-2002)    /* 0xF82E */
#define UFONT_ERR_BAD_CHAR (-2003)        /* 0xF82D */
#define UFONT_ERR_FILE_READ (-2000)       /* 0xF830 */
#define UFONT_ERR_READ_ROW (-3)           /* 0xFFFD */

/* Font object slot at DS:0x1CBC, size 0x18. */
typedef struct UFONT_PACKED
{
  uint16_t slot;            /* +0x00 */
  uint16_t mem_ofs;         /* +0x02 */
  uint16_t mem_seg;         /* +0x04 */
  uint16_t alignment_flags; /* +0x06 */
  uint16_t color_fg;        /* +0x08 */
  uint16_t color_bg;        /* +0x0A */
  uint16_t layout_flags;    /* +0x0C */
  uint16_t flags;           /* +0x0E */
  uint16_t style;           /* +0x10 */
  uint16_t y_adjust;        /* +0x12 */
  uint16_t fixed_advance;   /* +0x14 */
  uint16_t spacing;         /* +0x16 */
} TSlotRec;

/* Display mode record at DS:0x2184, size 0x28. */
typedef struct UFONT_PACKED
{
  uint8_t index_byte;     /* +0x00 */
  uint8_t reserved[0x15]; /* +0x01..+0x15 */
  uint8_t video_mode;     /* +0x16 */
  uint8_t mode_flags;     /* +0x17 */
  uint16_t width;         /* +0x18 */
  uint16_t height;        /* +0x1A */
  uint8_t bits_per_pixel; /* +0x1C */
  uint8_t pages;          /* +0x1D */
  uint16_t video_seg;     /* +0x1E */
  uint16_t page_size;     /* +0x20 */
  uint16_t mode_kind;     /* +0x22 */
  uint16_t callback_ofs;  /* +0x24 */
  uint16_t callback_seg;  /* +0x26 */
} TDriverRec;

/* Memory-block handle stored as two 16-bit words (offset, segment). */
typedef struct UFONT_PACKED
{
  uint16_t ofs;
  uint16_t seg;
} TMemHandle;

/* Real-mode far pointer.  Field order matches a 16-bit far pointer
   (offset in the low word, segment in the high word). */
typedef struct UFONT_PACKED
{
  uint16_t off;
  uint16_t seg;
} FarPtr;

/* GFT font header (first 0x54 bytes of the decoded font object). */
typedef struct UFONT_PACKED
{
  uint8_t signature_area[0x24]; /* +0x00..+0x23 */
  uint16_t first_char;          /* +0x24 */
  uint16_t last_char;           /* +0x26 */
  uint16_t reserved_28;         /* +0x28 */
  uint16_t ascent;              /* +0x2A */
  uint16_t reserved_2c;         /* +0x2C */
  uint16_t descent;             /* +0x2E */
  uint16_t reserved_30;         /* +0x30 */
  uint16_t fixed_advance;       /* +0x32 */
  uint16_t glyph_width;         /* +0x34 */
  uint16_t reserved_36[7];      /* +0x36..+0x43 */
  uint16_t widths_table_ofs;    /* +0x44 */
  uint16_t widths_table_seg;    /* +0x46 */
  uint16_t offsets_table_ofs;   /* +0x48 */
  uint16_t offsets_table_seg;   /* +0x4A */
  uint16_t bitmap_ofs;          /* +0x4C */
  uint16_t bitmap_seg;          /* +0x4E */
  uint16_t row_stride;          /* +0x50 */
  uint16_t row_count;           /* +0x52 */
} TFontHeader;

/* Decoded font object header plus width and bit-offset tables (0x456 bytes).
   The compressed/bitmap data allocated after it is variable-length. */
typedef struct UFONT_PACKED
{
  TFontHeader header;      /* +0x000 */
  uint16_t widths[0x100];  /* +0x054 (256 width words) */
  uint16_t offsets[0x101]; /* +0x254 (257 bit-offset words) */
} TFontObject;

/* Complete private data area of the unit, laid out like DS:0x189E..0x250B. */
typedef struct UFONT_PACKED
{
  uint16_t current_mode;       /* DS:0x189E */
  uint16_t display_active;     /* DS:0x18A0 */
  uint16_t current_page;       /* DS:0x18A2 */
  uint8_t ems_signature[8];    /* DS:0x18A4 */
  uint8_t pad_18ac[2];         /* DS:0x18AC */
  uint8_t font_buffer[0x400];  /* DS:0x18AE */
  uint16_t scale_x;            /* DS:0x1CAE */
  uint16_t scale_y;            /* DS:0x1CB0 */
  uint16_t aspect_active;      /* DS:0x1CB2 */
  uint8_t color_table[4];      /* DS:0x1CB4 */
  uint16_t active_font_handle; /* DS:0x1CB8 */
  uint8_t drivers_installed;   /* DS:0x1CBA */
  uint8_t pad_1cbb;            /* DS:0x1CBB */
  TSlotRec font_slots[0x33];   /* DS:0x1CBC (51 * 0x18 = 0x4C8) */
  TDriverRec mode_table[0x16]; /* DS:0x2184 (22 * 0x28 = 0x370) */
  uint8_t crtc_table_a[12];    /* DS:0x24F4 */
  uint8_t crtc_table_b[12];    /* DS:0x2500 */
} UFontData;

/* Storage is declared by the Turbo Pascal UFONT unit stub so TP5 can link
   the object without a C data segment or group record. */
extern UFontData U;

/* Compile-time layout checks (C89-compatible typedef trick). */
typedef char ufont_assert_slot_size[LAYOUT_ASSERT((sizeof(TSlotRec) == 0x18))];
typedef char ufont_assert_driver_size[LAYOUT_ASSERT((sizeof(TDriverRec) == 0x28))];
typedef char ufont_assert_handle_size[LAYOUT_ASSERT((sizeof(TMemHandle) == 4))];
typedef char ufont_assert_farptr_size[LAYOUT_ASSERT((sizeof(FarPtr) == 4))];
typedef char ufont_assert_font_header_size[LAYOUT_ASSERT((sizeof(TFontHeader) == 0x54))];
typedef char ufont_assert_font_object_size[LAYOUT_ASSERT((sizeof(TFontObject) == 0x456))];
typedef char ufont_assert_font_first[LAYOUT_ASSERT((offsetof(TFontHeader, first_char) == 0x24))];
typedef char ufont_assert_font_last[LAYOUT_ASSERT((offsetof(TFontHeader, last_char) == 0x26))];
typedef char ufont_assert_font_ascent[LAYOUT_ASSERT((offsetof(TFontHeader, ascent) == 0x2A))];
typedef char ufont_assert_font_descent[LAYOUT_ASSERT((offsetof(TFontHeader, descent) == 0x2E))];
typedef char ufont_assert_font_fixed[LAYOUT_ASSERT((offsetof(TFontHeader, fixed_advance) == 0x32))];
typedef char ufont_assert_font_gwidth[LAYOUT_ASSERT((offsetof(TFontHeader, glyph_width) == 0x34))];
typedef char ufont_assert_font_widths_ofs[LAYOUT_ASSERT((offsetof(TFontHeader, widths_table_ofs) == 0x44))];
typedef char ufont_assert_font_offsets_ofs[LAYOUT_ASSERT((offsetof(TFontHeader, offsets_table_ofs) == 0x48))];
typedef char ufont_assert_font_bitmap_ofs[LAYOUT_ASSERT((offsetof(TFontHeader, bitmap_ofs) == 0x4C))];
typedef char ufont_assert_font_bitmap_seg[LAYOUT_ASSERT((offsetof(TFontHeader, bitmap_seg) == 0x4E))];
typedef char ufont_assert_font_stride[LAYOUT_ASSERT((offsetof(TFontHeader, row_stride) == 0x50))];
typedef char ufont_assert_font_rows[LAYOUT_ASSERT((offsetof(TFontHeader, row_count) == 0x52))];
typedef char ufont_assert_font_widths[LAYOUT_ASSERT((offsetof(TFontObject, widths) == 0x54))];
typedef char ufont_assert_font_offsets[LAYOUT_ASSERT((offsetof(TFontObject, offsets) == 0x254))];
typedef char ufont_assert_data_size[LAYOUT_ASSERT((sizeof(UFontData) == 0xC6E))];
typedef char ufont_assert_offs_slots[LAYOUT_ASSERT((offsetof(UFontData, font_slots) == 0x41E))];
typedef char ufont_assert_offs_modes[LAYOUT_ASSERT((offsetof(UFontData, mode_table) == 0x8E6))];
typedef char ufont_assert_offs_crtca[LAYOUT_ASSERT((offsetof(UFontData, crtc_table_a) == 0xC56))];
typedef char ufont_assert_offs_crtcb[LAYOUT_ASSERT((offsetof(UFontData, crtc_table_b) == 0xC62))];

/* Constant bytes emitted as code, not as a C data segment, so TP5 can link
   the object (TPC cannot merge Turbo C data segments/groups). */
static uint8_t version_byte(uint16_t i)
{
  switch (i)
  {
    case 0:
      return (uint8_t)'1';
    case 1:
      return (uint8_t)'.';
    case 2:
      return (uint8_t)'0';
    case 3:
      return (uint8_t)'1';
    default:
      return 0;
  }
}

static uint8_t ems_byte(uint16_t i)
{
  switch (i)
  {
    case 0:
      return (uint8_t)'E';
    case 1:
      return (uint8_t)'M';
    case 2:
      return (uint8_t)'M';
    case 3:
      return (uint8_t)'X';
    case 4:
      return (uint8_t)'X';
    case 5:
      return (uint8_t)'X';
    case 6:
      return (uint8_t)'X';
    case 7:
      return (uint8_t)'0';
    default:
      return 0;
  }
}

static uint8_t color_init_byte(uint16_t i)
{
  switch (i)
  {
    case 0:
      return 0x00;
    case 1:
      return 0x55;
    case 2:
      return 0xAA;
    default:
      return 0xFF;
  }
}

static uint8_t crtc_a_byte(uint16_t i)
{
  switch (i)
  {
    case 0:
      return 0x35;
    case 1:
      return 0x2D;
    case 2:
      return 0x2E;
    case 3:
      return 0x07;
    case 4:
      return 0x5B;
    case 5:
      return 0x02;
    case 6:
      return 0x57;
    case 7:
      return 0x57;
    case 8:
      return 0x02;
    case 9:
      return 0x03;
    case 10:
      return 0x00;
    default:
      return 0x00;
  }
}

static uint8_t crtc_b_byte(uint16_t i)
{
  switch (i)
  {
    case 0:
      return 0x61;
    case 1:
      return 0x50;
    case 2:
      return 0x52;
    case 3:
      return 0x0F;
    case 4:
      return 0x19;
    case 5:
      return 0x06;
    case 6:
      return 0x19;
    case 7:
      return 0x19;
    case 8:
      return 0x02;
    case 9:
      return 0x0D;
    case 10:
      return 0x0B;
    default:
      return 0x0C;
  }
}

/* =========================================================================
 * 16-bit real-mode hardware / DOS wrappers.
 * ========================================================================= */

typedef struct
{
  uint16_t ax, bx, cx, dx;
  uint16_t bp, si, di;
  uint16_t ds, es;
  uint16_t flags;
} X86Regs;

typedef char ufont_assert_x86regs_size[LAYOUT_ASSERT((sizeof(X86Regs) == 20))];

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
typedef union
{
  uint32_t l;
  struct
  {
    uint16_t lo;
    uint16_t hi;
  } w;
} UFontU32;

typedef char ufont_assert_u32_size[LAYOUT_ASSERT((sizeof(UFontU32) == 4))];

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
  if (n == 0)
  {
    r.w.lo = v;
    r.w.hi = 0;
  }
  else
  {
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

static void ufont_zero(void UFONT_FAR* p, uint16_t n)
{
  uint8_t UFONT_FAR* q = (uint8_t UFONT_FAR*)p;
  while (n != 0)
  {
    *q++ = 0;
    n--;
  }
}

static void ufont_copy_slot(TSlotRec UFONT_FAR* dst, const TSlotRec UFONT_FAR* src)
{
  uint8_t UFONT_FAR* d = (uint8_t UFONT_FAR*)dst;
  const uint8_t UFONT_FAR* s = (const uint8_t UFONT_FAR*)src;
  uint16_t i;
  for (i = 0; i < 0x18; i++)
    d[i] = s[i];
}

static uint8_t mem_rd8(FarPtr p, uint16_t off)
{
  uint8_t far* q = (uint8_t far*)MK_FP(p.seg, (uint16_t)(p.off + off));
  return *q;
}

static uint16_t mem_rd16(FarPtr p, uint16_t off)
{
  uint16_t far* q = (uint16_t far*)MK_FP(p.seg, (uint16_t)(p.off + off));
  return *q;
}

static void mem_wr8(FarPtr p, uint16_t off, uint8_t v)
{
  uint8_t far* q = (uint8_t far*)MK_FP(p.seg, (uint16_t)(p.off + off));
  *q = v;
}

static void mem_wr16(FarPtr p, uint16_t off, uint16_t v)
{
  uint16_t far* q = (uint16_t far*)MK_FP(p.seg, (uint16_t)(p.off + off));
  *q = v;
}

/* Real-mode software-interrupt wrapper.  Turbo C's pseudo-register aliases
   load the saved X86Regs into the CPU registers and geninterrupt() with a
   constant vector emits the single INT instruction.  SI stages BX because the
   far-pointer accesses use ES:BX, and DI preserves the C frame pointer while
   the interrupt may replace BP (notably INT 10h AH=11h, which returns the BIOS
   font pointer in ES:BP).  The frame pointer is restored before the result
   fields and flags are stored. */
#ifdef __TURBOC__
#  define UFONT_LOAD_INT_REGS(r)                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
      _AX = (r)->ax;                                                                                                   \
      _CX = (r)->cx;                                                                                                   \
      _DX = (r)->dx;                                                                                                   \
      _SI = (r)->bx;                                                                                                   \
      _DS = (r)->ds;                                                                                                   \
      _ES = (r)->es;                                                                                                   \
      _BX = _SI;                                                                                                       \
    }                                                                                                                  \
    while (0)

static void ufont_x86_int(uint8_t vec, X86Regs UFONT_FAR* r)
{
  uint16_t save_ds, save_es;
  uint16_t out_ax, out_bx, out_flags;

  save_ds = _DS;
  save_es = _ES;
  _DI = _BP;
  switch (vec)
  {
    case 0x10:
      UFONT_LOAD_INT_REGS(r);
      geninterrupt(0x10);
      break;
    case 0x21:
      UFONT_LOAD_INT_REGS(r);
      geninterrupt(0x21);
      break;
    case 0x67:
      UFONT_LOAD_INT_REGS(r);
      geninterrupt(0x67);
      break;
    default:
      UFONT_LOAD_INT_REGS(r);
      break;
  }
  _SI = _BP;
  _BP = _DI;
  _DI = _ES;
  out_ax = _AX;
  out_bx = _BX;
  out_flags = _FLAGS;
  r->ax = out_ax;
  r->bx = out_bx;
  r->cx = _CX;
  r->dx = _DX;
  if (vec == 0x10)
    r->bp = _SI;
  r->ds = _DS;
  r->es = _DI;
  r->flags = out_flags;
  _DS = save_ds;
  _ES = save_es;
}
#  undef UFONT_LOAD_INT_REGS
#else
void ufont_x86_int(uint8_t vec, X86Regs UFONT_FAR* r);
#endif

/* Far pointer to a C object in the real-mode program's data/stack segment. */
static FarPtr farptr_of(const void UFONT_FAR* ptr)
{
  return make_far((uint16_t)FP_SEG(ptr), (uint16_t)FP_OFF(ptr));
}

/* Typed view of the locked font block. */
static TFontObject UFONT_FAR* font_object_at(FarPtr base)
{
  return (TFontObject UFONT_FAR*)MK_FP(base.seg, base.off);
}

/* Copy a Pascal string (length byte + chars) from a far pointer into a
   NUL-terminated local buffer, exactly like the original rep-movsb copies. */
static uint16_t copy_pascal_name(FarPtr src, char UFONT_FAR* dst, uint16_t max_len)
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
typedef struct UFONT_PACKED
{
  uint16_t x;             /* [bp+8] */
  uint16_t y;             /* [bp+6] */
  uint16_t ch;            /* [bp+0xA] */
  uint16_t fg_word;       /* [bp-0x2C] */
  uint16_t bg_word;       /* [bp-0x2E] */
  uint16_t flags;         /* [bp-0x30] */
  uint16_t style;         /* [bp-0x2A] */
  uint16_t width_bits;    /* [bp-0x24] */
  uint16_t bitmap_ofs;    /* [bp-0x22] */
  FarPtr bitmap;          /* [bp-0x22] + DS from [bp-0x28] block +0x4E */
  uint16_t height_offset; /* [bp-0x32] */
  uint16_t slot;          /* [bp-0x28] */
  uint16_t page;          /* [bp-0x36] */
  uint16_t dest_di;       /* original DI video offset / reset to X */
  uint16_t row_stride;    /* [bp-0x28]+0x50 */
  uint16_t rows;          /* [bp-0x28]+0x52 */
  FarPtr font_data;       /* DS:SI block base */
  TSlotRec UFONT_FAR* slot_rec;
  TDriverRec UFONT_FAR* drv;
  uint8_t page_reg;  /* [bp-0x14] */
  uint16_t xor_mask; /* [bp-0x08] */
  int16_t last_bank; /* C cache of current hardware bank */
  int16_t first_bank_valid;
} GlyphContext;

/* Packed layout used by the rasterizer callbacks and GlyphContext ABI. */
typedef char ufont_assert_ctx_size[LAYOUT_ASSERT((sizeof(GlyphContext) == 0x35))];
typedef char ufont_assert_ctx_x[LAYOUT_ASSERT((offsetof(GlyphContext, x) == 0))];
typedef char ufont_assert_ctx_y[LAYOUT_ASSERT((offsetof(GlyphContext, y) == 2))];
typedef char ufont_assert_ctx_ch[LAYOUT_ASSERT((offsetof(GlyphContext, ch) == 4))];
typedef char ufont_assert_ctx_fg[LAYOUT_ASSERT((offsetof(GlyphContext, fg_word) == 6))];
typedef char ufont_assert_ctx_bg[LAYOUT_ASSERT((offsetof(GlyphContext, bg_word) == 8))];
typedef char ufont_assert_ctx_flags[LAYOUT_ASSERT((offsetof(GlyphContext, flags) == 10))];
typedef char ufont_assert_ctx_style[LAYOUT_ASSERT((offsetof(GlyphContext, style) == 12))];
typedef char ufont_assert_ctx_wbits[LAYOUT_ASSERT((offsetof(GlyphContext, width_bits) == 14))];
typedef char ufont_assert_ctx_bmofs[LAYOUT_ASSERT((offsetof(GlyphContext, bitmap_ofs) == 16))];
typedef char ufont_assert_ctx_hoff[LAYOUT_ASSERT((offsetof(GlyphContext, height_offset) == 22))];
typedef char ufont_assert_ctx_slot[LAYOUT_ASSERT((offsetof(GlyphContext, slot) == 24))];
typedef char ufont_assert_ctx_page[LAYOUT_ASSERT((offsetof(GlyphContext, page) == 26))];
typedef char ufont_assert_ctx_font[LAYOUT_ASSERT((offsetof(GlyphContext, font_data) == 34))];
typedef char ufont_assert_ctx_drv[LAYOUT_ASSERT((offsetof(GlyphContext, drv) == 42))];

/* =========================================================================
 * Forward declarations (definitions follow in original module order).
 * ========================================================================= */

int Initialize(uint16_t handle);
int GetCurrentMode(void);
int SetDisplayMode(uint16_t mode);
static int ufont_resolve_driver_record(uint16_t index, TDriverRec UFONT_FAR* UFONT_FAR* out);
int GetVersionString(FarPtr buffer);
static int ufont_resolve_font_slot(uint16_t slot, TSlotRec UFONT_FAR* UFONT_FAR* out);
int SetPage(uint16_t page);
void InitLibrary(void);

/* Hardware helpers and rasterizer callbacks (ported from raw assembly). */
static void ufont_set_mda_crtc_mode(uint8_t mode);
static int ufont_run_callback(uint16_t callback_ofs, GlyphContext UFONT_FAR* ctx);
static int ufont_set_video_control(uint16_t value);
int SelectFont(uint16_t handle);
int GetActiveFont(void);
static int ufont_copy_font_record(uint16_t slot, FarPtr dest);
static int ufont_find_free_font_slot(void);
static int ufont_register_font(TMemHandle h);
static int ufont_clone_font_slot(uint16_t source_slot);
static int ufont_unregister_font(uint16_t handle);
static int ufont_check_ems_driver(void);
static int32_t ufont_calc_font_file_size(FarPtr filename);
static int32_t ufont_get_available_memory(uint16_t mode);
static int ufont_allocate_block(uint32_t size, TMemHandle UFONT_FAR* h, uint16_t mode);
static int ufont_free_block(TMemHandle h);
static int ufont_lock_block(TMemHandle h, FarPtr UFONT_FAR* out);
static int ufont_load_font_data(TMemHandle h, FarPtr filename);
int LoadFont(uint16_t mode, FarPtr filename);
int CreateBuiltinFont(uint16_t mode, uint16_t font_type);
int UnloadFont(uint16_t handle);
int SetFontColors(uint16_t ForegroundColor, uint16_t BackgroundColor);
int SetFontStyle(uint16_t StyleWord, uint16_t AttributeMask);
int SetFontLayoutFlags(uint16_t LayoutFlags);
int SetFontFlags(uint16_t FontFlags);
int SetFontFixedAdvance(uint16_t FixedAdvance);
int SetFontSpacing(uint16_t CharSpacing);
int SetFontYAdjust(uint16_t YAdjust);
int SetFontRenderMode(uint16_t RenderMode);
int DrawGlyph(uint16_t ch, uint16_t x, uint16_t y);
void InstallDrivers(void);

int SetFontScale(uint16_t x_scale, uint16_t y_scale);
int DrawString(FarPtr str, uint16_t x, uint16_t y);

/* Video-card-specific helpers and rasterizer callbacks. */
#include "video/vcommon.c"
#include "video/cga.c"
#include "video/ega.c"
#include "video/vga.c"
#include "video/hercules.c"
#include "video/trident.c"
#include "video/gcreg9.c"
#include "video/tseng.c"

static int ufont_run_callback(uint16_t callback_ofs, GlyphContext UFONT_FAR* ctx)
{
  switch (callback_ofs)
  {
    case 0x191E:
      ufont_cb_cga4(ctx);
      break;
    case 0x1CDE:
      ufont_cb_cga2(ctx);
      break;
    case 0x1F7C:
      ufont_cb_ega_planar(ctx);
      break;
    case 0x224E:
      ufont_cb_vga256(ctx);
      break;
    case 0x2416:
      ufont_cb_hercules(ctx);
      break;
    case 0x26FD:
      ufont_cb_banked_3cd(ctx);
      break;
    case 0x2A29:
      ufont_cb_gc_reg9(ctx);
      break;
    case 0x2CD7:
      ufont_cb_tseng(ctx);
      break;
    default:
      break;
  }
  return 0;
}

/* =========================================================================
 * 0x150C0:010A -- Resolve mode index 0..21 to its display-mode record.
 * Original returns pointer in DX:AX with AX < 0 on error; in C we return the
 * status and the record pointer through an output argument.
 * ========================================================================= */
static int ufont_resolve_driver_record(uint16_t index, TDriverRec UFONT_FAR* UFONT_FAR* out)
{
  TDriverRec UFONT_FAR* p;
  if (index > 0x0015)
    return UFONT_ERR_INVALID_MODE;
  p = &U.mode_table[index];
  if (p->index_byte != (uint8_t)index)
    return UFONT_ERR_FONT_RANGE;
  *out = p;
  return 0;
}

/* =========================================================================
 * 0x150C0:019D -- Resolve font slot index 0..50 to its slot record.
 * ========================================================================= */
static int ufont_resolve_font_slot(uint16_t slot, TSlotRec UFONT_FAR* UFONT_FAR* out)
{
  if (slot > 0x0032)
    return UFONT_ERR_BAD_FONT_OBJECT;
  *out = &U.font_slots[slot];
  return 0;
}

/* =========================================================================
 * 0x150C0:0976 -- SetVideoControl(value): write value (or 1 for values
 * other than 1/3) to port 3BFh.
 * ========================================================================= */
static int ufont_set_video_control(uint16_t value)
{
  uint16_t v;
  v = value;
  if (v != 3 && v != 1)
    v = 1;
  outportb(0x03BF, (uint8_t)v);
  return 0;
}

/* =========================================================================
 * 0x150C0:0A26 -- CopyFontRecord(slot, far dest): copy 0x18-byte slot.
 * ========================================================================= */
static int ufont_copy_font_record(uint16_t slot, FarPtr dest)
{
  TSlotRec UFONT_FAR* rec;
  const uint8_t* src;
  int err;
  uint16_t i;

  err = ufont_resolve_font_slot(slot, &rec);
  if (err != 0)
    return err;
  src = (const uint8_t*)rec;
  for (i = 0; i < 0x18; i++)
    mem_wr8(dest, i, src[i]);
  return 0;
}

/* =========================================================================
 * 0x150C0:0A6E -- Find first free font slot (1..50).
 * ========================================================================= */
static int ufont_find_free_font_slot(void)
{
  int i;
  for (i = 1; i <= 0x32; i++)
  {
    if (U.font_slots[i].slot == 0xFFFF)
      return i;
  }
  return UFONT_ERR_NO_FONT_SLOT;
}

/* =========================================================================
 * 0x150C0:0AAD -- RegisterFont(handle): copy slot template, bind memory
 * block and header field +0x32 into slot field +0x14.
 * ========================================================================= */
static int ufont_register_font(TMemHandle h)
{
  int slot;
  TSlotRec UFONT_FAR* dst;
  FarPtr base;
  TFontObject UFONT_FAR* font;
  int err;

  slot = ufont_find_free_font_slot();
  if (slot <= 0)
    return UFONT_ERR_NO_FONT_SLOT;

  dst = &U.font_slots[slot];
  ufont_copy_slot(dst, &U.font_slots[0]); /* rep movsb: 0x18-byte template copy */
  dst->slot = (uint16_t)slot;
  dst->mem_seg = h.seg;
  dst->mem_ofs = h.ofs;

  err = ufont_lock_block(h, &base);
  if (err != 0)
    return err;

  font = font_object_at(base);
  dst->fixed_advance = FROM_LE16(font->header.fixed_advance);
  dst->y_adjust = 0;
  dst->spacing = 0;
  return slot;
}

/* =========================================================================
 * 0x150C0:0B3F -- CloneFontSlot(source_slot): find free slot and copy an
 * existing slot record into it.
 * ========================================================================= */
static int ufont_clone_font_slot(uint16_t source_slot)
{
  int new_slot;
  TSlotRec UFONT_FAR* dst;
  TSlotRec UFONT_FAR* src;
  int err;

  new_slot = ufont_find_free_font_slot();
  if (new_slot <= 0)
    return UFONT_ERR_NO_FONT_SLOT;

  dst = &U.font_slots[new_slot];
  err = ufont_resolve_font_slot(source_slot, &src);
  if (err != 0)
    return err;

  ufont_copy_slot(dst, src);
  dst->slot = (uint16_t)new_slot;
  return new_slot;
}

/* =========================================================================
 * 0x150C0:0BA8 -- UnregisterFont(handle): mark slot free (0xFFFF).
 * ========================================================================= */
static int ufont_unregister_font(uint16_t handle)
{
  TSlotRec UFONT_FAR* rec;
  int err;
  err = ufont_resolve_font_slot(handle, &rec);
  if (err != 0)
    return err;
  rec->slot = 0xFFFF;
  return 0;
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
  same = 1;

  for (i = 0; i < 8; i++)
    U.ems_signature[i] = ems_byte(i);

  ufont_zero(&r, sizeof(r));
  r.ax = 0x3567; /* DOS get interrupt vector 67h */
  ufont_x86_int(0x21, &r);

  for (i = 0; i < 8; i++)
  {
    if (mem_rd8(make_far(r.es, 0x000A), (uint16_t)i) != ems_byte(i))
      same = 0;
  }
  return same ? 0 : UFONT_ERR_NO_EMS_DRIVER;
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
  TFontHeader* header;

  copy_pascal_name(filename, name_buf, 0x89);

  ufont_zero(&r, sizeof(r));
  r.ax = 0x3D00; /* open read-only */
  {
    FarPtr p = farptr_of(name_buf);
    r.ds = p.seg;
    r.dx = p.off;
  }
  ufont_x86_int(0x21, &r);
  handle = r.ax;
  if (REG_CF(r))
    return -1;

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
  if (r.ax != 0x0054)
  {
    result = UFONT_ERR_FILE_READ;
    goto close_file;
  }

  header = (TFontHeader*)U.font_buffer;
  rows = FROM_LE16(header->row_count);
  seek_lo = FROM_LE16(header->offsets_table_ofs);
  seek_hi = FROM_LE16(header->offsets_table_seg);

  ufont_zero(&r, sizeof(r));
  r.ax = 0x4200; /* seek to bit-offset table */
  r.bx = handle;
  r.cx = seek_hi;
  r.dx = seek_lo;
  ufont_x86_int(0x21, &r);

  ufont_zero(&r, sizeof(r));
  r.ax = 0x3F00; /* read 0x202-byte table */
  r.bx = handle;
  r.cx = 0x0202;
  {
    FarPtr p = farptr_of(U.font_buffer);
    r.ds = p.seg;
    r.dx = p.off;
  }
  ufont_x86_int(0x21, &r);

  count = (uint16_t)(FROM_LE16(header->last_char) - FROM_LE16(header->first_char) + 1);
  row_bytes = 0;
  for (i = 0; i < count; i++)
  {
    diff = (uint16_t)(((uint16_t)U.font_buffer[2 + i * 2] | ((uint16_t)U.font_buffer[3 + i * 2] << 8)) -
                      ((uint16_t)U.font_buffer[i * 2] | ((uint16_t)U.font_buffer[1 + i * 2] << 8)));
    bytes = (uint16_t)(diff >> 3);
    if (diff & 7)
      bytes++;
    row_bytes = (uint16_t)(row_bytes + bytes);
  }

  result = (int32_t)ufont_add32_u16(ufont_mul16(rows, row_bytes), 0x0456);

close_file:
  ufont_zero(&r, sizeof(r));
  r.ax = 0x3E00; /* close */
  r.bx = handle;
  ufont_x86_int(0x21, &r);
  return result;
}

/* =========================================================================
 * 0x150C0:0D3D -- GetAvailableMemory(mode): 0 = EMS total bytes (INT 67h
 * AH=42h), 1 = largest DOS block bytes (INT 21h AH=48h with BX=FFFFh).
 * ========================================================================= */
static int32_t ufont_get_available_memory(uint16_t mode)
{
  X86Regs r;

  ufont_zero(&r, sizeof(r));
  if (mode == 0)
  {
    r.ax = 0x4200; /* EMS available pages -> BX */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;
    return (int32_t)ufont_shl_u16(r.bx, 14);
  }
  else if (mode == 1)
  {
    r.bx = 0xFFFF;
    r.ax = 0x4800; /* DOS allocate probe */
    ufont_x86_int(0x21, &r);
    return (int32_t)ufont_shl_u16(r.bx, 4);
  }
  return UFONT_ERR_INVALID_MEM_MODE;
}

/* =========================================================================
 * 0x150C0:0D98 -- AllocateBlock(size, handle, mode): allocate EMS pages
 * (mode 0, INT 67h AH=42h/43h) or conventional DOS paragraphs (mode 1,
 * INT 21h AH=48h).  Stores [offset=handle or 0, segment=0 or seg].
 * ========================================================================= */
static int ufont_allocate_block(uint32_t size, TMemHandle UFONT_FAR* h, uint16_t mode)
{
  X86Regs r;
  uint16_t pages;
  uint16_t paras;

  ufont_zero(&r, sizeof(r));
  if (mode == 0)
  {
    uint16_t sz_hi = ufont_hi16(size);
    uint16_t sz_lo = ufont_lo16(size);
    pages = (uint16_t)((sz_hi << 2) + (sz_lo >> 14));
    if ((sz_lo & 0x3FFF) != 0)
      pages++;

    r.ax = 0x4200; /* EMS available pages -> BX */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;
    if (pages > r.bx)
      return UFONT_ERR_EMS_NO_PAGES;

    r.bx = pages;
    r.ax = 0x4300; /* EMS allocate pages -> DX handle */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;
    h->ofs = r.dx;
    h->seg = 0;
    return 0;
  }
  else if (mode == 1)
  {
    uint16_t sz_hi = ufont_hi16(size);
    uint16_t sz_lo = ufont_lo16(size);
    if (sz_hi >= 0x0010)
      return UFONT_ERR_OUT_OF_MEMORY;
    paras = (uint16_t)(((sz_hi << 12) | (sz_lo >> 4)) + 1);
    r.bx = paras;
    r.ax = 0x4800; /* DOS allocate paragraphs -> AX */
    ufont_x86_int(0x21, &r);
    if (REG_CF(r))
      return UFONT_ERR_OUT_OF_MEMORY;
    h->ofs = 0;
    h->seg = r.ax;
    return 0;
  }
  return UFONT_ERR_INVALID_MEM_MODE;
}

/* =========================================================================
 * 0x150C0:0E55 -- FreeBlock(handle): EMS release (INT 67h AH=45h when
 * segment == 0) or DOS free (INT 21h AH=49h with ES=segment).
 * ========================================================================= */
static int ufont_free_block(TMemHandle h)
{
  X86Regs r;
  ufont_zero(&r, sizeof(r));
  if (h.seg == 0)
  {
    r.dx = h.ofs;
    r.ax = 0x4500; /* EMS release handle */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;
    return 0;
  }
  else
  {
    r.es = h.seg;
    r.ax = 0x4900; /* DOS free memory */
    ufont_x86_int(0x21, &r);
    if (REG_CF(r))
      return UFONT_ERR_FREE_FAILED;
    return 0;
  }
}

/* =========================================================================
 * 0x150C0:0EA4 -- LockBlock(handle): for EMS, query handle pages (INT 67h
 * AH=4Ch), map up to four logical pages to physical pages (AH=44h), get
 * page-frame segment (AH=41h); for DOS just return segment:offset.
 * Original returns real pointer in DX:BX; here FarPtr contains it.
 * ========================================================================= */
static int ufont_lock_block(TMemHandle h, FarPtr UFONT_FAR* out)
{
  X86Regs r;
  uint16_t handle;
  uint16_t count;
  uint16_t limit;
  uint16_t i;
  int failed;
  int ems;

  ufont_zero(&r, sizeof(r));
  if (h.seg == 0)
  {
    handle = h.ofs;
    r.dx = handle;
    r.ax = 0x4C00; /* EMS get handle page count -> BX */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;

    count = r.bx;
    limit = count;
    if (limit > 4)
      limit = 4;

    failed = 0;
    for (i = 0; i < limit; i++)
    {
      r.ax = (uint16_t)(0x4400 | (i & 0xFF)); /* map logical page i to phys i */
      r.bx = i;
      r.dx = handle;
      ufont_x86_int(0x67, &r);
      if (REG_AH(r) != 0)
      {
        failed = 1;
        break;
      }
    }
    if (failed)
      return UFONT_ERR_EMS_STATUS;

    r.ax = 0x4100; /* EMS get page frame segment -> BX */
    ufont_x86_int(0x67, &r);
    if (REG_AH(r) != 0)
      return UFONT_ERR_EMS_STATUS;
    out->off = 0;
    out->seg = r.bx;
    ems = 1;
    (void)ems;
    return 0;
  }
  else
  {
    out->off = h.ofs;
    out->seg = h.seg;
    return 0;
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
  uint16_t bitmap_ofs;
  uint16_t bit_ofs, width_diff, bit_start;
  uint16_t byte_count, shift_cl, src_cl;
  uint16_t mask_ch;
  uint16_t src_idx;
  uint16_t bx, dx, w;
  TFontObject UFONT_FAR* font;
  int row_count;
  int glyph_index;
  int result;
  int lock_err;
  X86Regs r;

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
    return -1;

  result = 0;
  lock_err = ufont_lock_block(h, &base);
  if (lock_err != 0)
  {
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

  font = font_object_at(base);
  row_read_size = FROM_LE16(font->header.row_stride);
  font->header.widths_table_ofs = FROM_LE16(0x0054);
  font->header.widths_table_seg = FROM_LE16(0x0000);

  /* Seek to and read 0x202-byte bit-offset table. */
  ufont_zero(&r, sizeof(r));
  r.ax = 0x4200;
  r.bx = handle;
  r.cx = 0;
  r.dx = FROM_LE16(font->header.offsets_table_ofs);
  ufont_x86_int(0x21, &r);

  font->header.offsets_table_ofs = FROM_LE16(0x0254);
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
  r.dx = FROM_LE16(font->header.bitmap_ofs);
  ufont_x86_int(0x21, &r);

  bx = 0x0254 + 0x0202;
  font->header.bitmap_seg = FROM_LE16(base.seg);
  font->header.bitmap_ofs = FROM_LE16(bx);

  first_char = FROM_LE16(font->header.first_char);
  last_char = FROM_LE16(font->header.last_char);
  glyph_count = (uint16_t)(last_char - first_char + 1);

  /* Build width table at +0x54 from consecutive bit-offset differences. */
  for (glyph_index = 0; glyph_index < glyph_count; glyph_index++)
  {
    width_diff = (uint16_t)(FROM_LE16(font->offsets[glyph_index + 1]) - FROM_LE16(font->offsets[glyph_index]));
    font->widths[glyph_index] = FROM_LE16(width_diff);
  }

  bitmap_ofs = FROM_LE16(font->header.bitmap_ofs);
  row_count = (int)FROM_LE16(font->header.row_count);

  while (row_count > 0)
  {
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
    if (REG_CF(r))
    {
      result = UFONT_ERR_READ_ROW;
      goto close_file;
    }

    bx = bitmap_ofs;
    for (glyph_index = 0; glyph_index < glyph_count; glyph_index++)
    {
      bit_ofs = FROM_LE16(font->offsets[glyph_index]);
      bit_start = (uint16_t)(bit_ofs & 7);
      src_idx = (uint16_t)(bit_ofs >> 3);
      width_diff = (uint16_t)(FROM_LE16(font->offsets[glyph_index + 1]) - bit_ofs);
      if (width_diff != 0)
      {
        byte_count = (uint16_t)(width_diff >> 3);
        if (width_diff & 7)
          byte_count++;
        shift_cl = (uint16_t)(((width_diff & 7) ^ 7));
        shift_cl++;
        shift_cl &= 7;
        mask_ch = (uint16_t)((uint16_t)0x00FF << shift_cl);
        src_cl = bit_start;

        dx = byte_count;
        if (dx != 0)
        {
          while (dx > 1)
          {
            w = (uint16_t)(((uint16_t)U.font_buffer[src_idx] << 8) | (uint16_t)U.font_buffer[(uint16_t)(src_idx + 1)]);
            w = (uint16_t)(w << src_cl);
            mem_wr8(base, bx, (uint8_t)(w >> 8));
            bx++;
            src_idx++;
            dx--;
          }
          w = (uint16_t)(((uint16_t)U.font_buffer[src_idx] << 8) | (uint16_t)U.font_buffer[(uint16_t)(src_idx + 1)]);
          w = (uint16_t)(w << src_cl);
          mem_wr8(base, bx, (uint8_t)((w >> 8) & mask_ch));
          bx++;
          src_idx++;
        }
      }
    }

    row_count--;
    if (row_count > 0)
      bitmap_ofs = bx;
  }

  /* Convert offset table (+0x254) to cumulative byte offsets; store row
       stride in header field +0x50. */
  font->header.row_stride = FROM_LE16(0);
  dx = 0;
  bx = FROM_LE16(font->offsets[0]);
  for (glyph_index = 0; glyph_index < glyph_count; glyph_index++)
  {
    w = FROM_LE16(font->offsets[glyph_index + 1]);
    width_diff = (uint16_t)(w - bx);
    byte_count = (uint16_t)(width_diff >> 3);
    if (width_diff & 7)
      byte_count++;
    dx = (uint16_t)(dx + byte_count);
    bx = w;
    font->offsets[glyph_index + 1] = FROM_LE16(dx);
  }
  font->header.row_stride = FROM_LE16(dx);
  result = 0;

close_file:
  ufont_zero(&r, sizeof(r));
  r.ax = 0x3E00;
  r.bx = handle;
  ufont_x86_int(0x21, &r);
  return result;
}

/* =========================================================================
 * 0x150C0:000B -- Initialize(handle): select mode/font driver record 0..21.
 * ========================================================================= */
int Initialize(uint16_t handle)
{
  if (handle > 0x0015)
    return UFONT_ERR_INVALID_MODE;
  U.current_mode = handle;
  return 0;
}

/* =========================================================================
 * 0x150C0:0043 -- GetCurrentMode().
 * ========================================================================= */
int GetCurrentMode(void)
{
  int16_t m;
  m = (int16_t)U.current_mode;
  if (m < 0 || m > 0x15)
    return UFONT_ERR_INVALID_MODE;
  return (int)m;
}

/* =========================================================================
 * 0x150C0:0072 -- SetDisplayMode(mode): 0 = text/disable, 1 = graphics.
 * Uses the selected mode record and INT 10h; mode record 9 uses the special
 * MDA/Hercules CRTC programming helper.
 * ========================================================================= */
int SetDisplayMode(uint16_t mode)
{
  TDriverRec UFONT_FAR* drv;
  int err;
  X86Regs r;

  err = ufont_resolve_driver_record(U.current_mode, &drv);
  if (err != 0)
    return err;

  if (mode == 1)
  {
    U.display_active = 1;
    if (drv->index_byte == 9)
    {
      ufont_set_mda_crtc_mode(2);
    }
    else
    {
      ufont_zero(&r, sizeof(r));
      r.ax = 0x0F00; /* INT 10h AH=0Fh: get mode */
      ufont_x86_int(0x10, &r);
      if (REG_AL(r) != drv->video_mode)
      {
        r.ax = drv->video_mode; /* INT 10h AH=00h: set mode */
        ufont_x86_int(0x10, &r);
      }
    }
  }
  else if (mode == 0)
  {
    U.display_active = 0;
    if (drv->index_byte == 9)
    {
      ufont_set_mda_crtc_mode(0x20);
    }
    else
    {
      ufont_zero(&r, sizeof(r));
      r.ax = 0x0003; /* 80x25 colour text mode */
      ufont_x86_int(0x10, &r);
    }
  }
  else
  {
    return UFONT_ERR_INVALID_ARG;
  }
  return 0;
}

/* =========================================================================
 * 0x150C0:0162 -- Copy version string "1.01" + NUL to far buffer.
 * ========================================================================= */
int GetVersionString(FarPtr buffer)
{
  uint16_t i;
  for (i = 0; i < 5; i++)
    mem_wr8(buffer, i, version_byte(i));
  return 0;
}

/* =========================================================================
 * 0x150C0:01E8 -- SetPage(page): select video page within current mode.
 * ========================================================================= */
int SetPage(uint16_t page)
{
  TDriverRec UFONT_FAR* drv;
  int err;
  err = ufont_resolve_driver_record(U.current_mode, &drv);
  if (err != 0)
    return err;
  if ((uint8_t)page > drv->pages)
    return UFONT_ERR_INVALID_PAGE;
  U.current_page = (uint16_t)(page & 0x00FF);
  return 0;
}

/* =========================================================================
 * 0x150C0:0237 -- InitLibrary: initialises the font slot template, all 22
 * display-mode records, colour expansion table, EMS signature and the two
 * MDA CRTC tables.
 * ========================================================================= */
void InitLibrary(void)
{
  int i;
  TSlotRec UFONT_FAR* p;
  TDriverRec UFONT_FAR* d;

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
  for (i = 0; i <= 0x15; i++)
  {
    d = &U.mode_table[i];
    d->index_byte = (uint8_t)i;
    d->callback_ofs = 0;
    d->callback_seg = 0;
  }

  /* Entry 0: 320x200 4-colour CGA (BIOS mode 4) */
  d = &U.mode_table[0];
  d->video_mode = 0x04;
  d->mode_flags = 2;
  d->width = 320;
  d->height = 200;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xB800;
  d->page_size = 0;
  d->mode_kind = 1;

  /* Entry 1: 640x200 2-colour CGA (BIOS mode 6) */
  d = &U.mode_table[1];
  d->video_mode = 0x06;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 200;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xB800;
  d->page_size = 0;
  d->mode_kind = 2;

  /* Entry 2: 320x200 16-colour EGA (mode 0Dh) */
  d = &U.mode_table[2];
  d->video_mode = 0x0D;
  d->mode_flags = 1;
  d->width = 320;
  d->height = 200;
  d->bits_per_pixel = 4;
  d->pages = 8;
  d->video_seg = 0xA000;
  d->page_size = 0x2000;
  d->mode_kind = 3;

  /* Entry 3: 640x200 16-colour EGA (mode 0Eh) */
  d = &U.mode_table[3];
  d->video_mode = 0x0E;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 200;
  d->bits_per_pixel = 4;
  d->pages = 4;
  d->video_seg = 0xA000;
  d->page_size = 0x4000;
  d->mode_kind = 3;

  /* Entry 4: 640x350 mono EGA (mode 0Fh) */
  d = &U.mode_table[4];
  d->video_mode = 0x0F;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 350;
  d->bits_per_pixel = 1;
  d->pages = 2;
  d->video_seg = 0xA000;
  d->page_size = 0x8000;
  d->mode_kind = 0;

  /* Entry 5: 640x350 16-colour EGA (mode 10h) */
  d = &U.mode_table[5];
  d->video_mode = 0x10;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 350;
  d->bits_per_pixel = 4;
  d->pages = 2;
  d->video_seg = 0xA000;
  d->page_size = 0x8000;
  d->mode_kind = 3;

  /* Entry 6: 640x480 mono VGA (mode 11h) */
  d = &U.mode_table[6];
  d->video_mode = 0x11;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 480;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 0;

  /* Entry 7: 640x480 16-colour VGA (mode 12h) */
  d = &U.mode_table[7];
  d->video_mode = 0x12;
  d->mode_flags = 1;
  d->width = 640;
  d->height = 480;
  d->bits_per_pixel = 4;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 4;

  /* Entry 8: 320x200 256-colour VGA (mode 13h) */
  d = &U.mode_table[8];
  d->video_mode = 0x13;
  d->mode_flags = 8;
  d->width = 320;
  d->height = 200;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 9: 720x348 Hercules mono */
  d = &U.mode_table[9];
  d->video_mode = 0x00;
  d->mode_flags = 1;
  d->width = 720;
  d->height = 348;
  d->bits_per_pixel = 1;
  d->pages = 2;
  d->video_seg = 0xB000;
  d->page_size = 0x8000;
  d->mode_kind = 0;

  /* Entry 0Ah: 800x600 16-colour */
  d = &U.mode_table[0x0A];
  d->video_mode = 0x29;
  d->mode_flags = 1;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 4;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 4;

  /* Entry 0Bh: 640x350 256-colour */
  d = &U.mode_table[0x0B];
  d->video_mode = 0x2D;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 350;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 0Ch: 640x480 256-colour */
  d = &U.mode_table[0x0C];
  d->video_mode = 0x2E;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 480;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 0Dh: 800x600 256-colour */
  d = &U.mode_table[0x0D];
  d->video_mode = 0x30;
  d->mode_flags = 8;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 0Eh: 800x600 16-colour */
  d = &U.mode_table[0x0E];
  d->video_mode = 0x58;
  d->mode_flags = 1;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 4;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 4;

  /* Entry 0Fh: 800x600 mono */
  d = &U.mode_table[0x0F];
  d->video_mode = 0x59;
  d->mode_flags = 1;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 0;

  /* Entry 10h: 640x400 256-colour */
  d = &U.mode_table[0x10];
  d->video_mode = 0x5E;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 400;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 11h: 640x480 256-colour */
  d = &U.mode_table[0x11];
  d->video_mode = 0x5F;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 480;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 12h: 800x600 16-colour */
  d = &U.mode_table[0x12];
  d->video_mode = 0x16;
  d->mode_flags = 1;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 4;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 4;

  /* Entry 13h: 640x400 256-colour */
  d = &U.mode_table[0x13];
  d->video_mode = 0x1A;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 400;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 14h: 640x480 256-colour */
  d = &U.mode_table[0x14];
  d->video_mode = 0x1B;
  d->mode_flags = 8;
  d->width = 640;
  d->height = 480;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* Entry 15h: 800x600 256-colour */
  d = &U.mode_table[0x15];
  d->video_mode = 0x1D;
  d->mode_flags = 8;
  d->width = 800;
  d->height = 600;
  d->bits_per_pixel = 1;
  d->pages = 1;
  d->video_seg = 0xA000;
  d->page_size = 0;
  d->mode_kind = 5;

  /* EMS driver device signature at DS:0x18A4. */
  for (i = 0; i < 8; i++)
    U.ems_signature[i] = ems_byte(i);

  /* CRTC tables written to DS:0x24F4 and DS:0x2500. */
  for (i = 0; i < 12; i++)
  {
    U.crtc_table_a[i] = crtc_a_byte(i);
    U.crtc_table_b[i] = crtc_b_byte(i);
  }
}
/* =========================================================================
 * 0x150C0:09AB -- SelectFont(handle): validate slot and make it active.
 * ========================================================================= */
int SelectFont(uint16_t handle)
{
  TSlotRec UFONT_FAR* rec;
  int err;
  err = ufont_resolve_font_slot(handle, &rec);
  if (err != 0)
    return err;
  if (rec->slot != handle)
    return UFONT_ERR_BAD_FONT_OBJECT;
  U.active_font_handle = handle;
  return 0;
}

/* =========================================================================
 * 0x150C0:09F7 -- GetActiveFont().
 * ========================================================================= */
int GetActiveFont(void)
{
  int16_t h;
  h = (int16_t)U.active_font_handle;
  if (h < 0 || h > 0x32)
    return UFONT_ERR_BAD_FONT_OBJECT;
  return (int)h;
}

/* =========================================================================
 * 0x150C0:1155 -- LoadFont(filename, mode): find free slot, query memory
 * availability and file decoded size, allocate block, decode data, register
 * font slot.  Frees block only if registration fails.
 * ========================================================================= */
int LoadFont(uint16_t mode, FarPtr filename)
{
  int slot;
  int err;
  int32_t avail;
  int32_t size;
  TMemHandle h;

  slot = ufont_find_free_font_slot();
  if (slot <= 0)
    return UFONT_ERR_NO_FONT_SLOT;

  avail = ufont_get_available_memory(mode);
  size = ufont_calc_font_file_size(filename);
  if (size < 0)
    return (int)size;

  if ((uint32_t)size > (uint32_t)avail)
  {
    if (mode == 0)
      return UFONT_ERR_EMS_NO_PAGES;
    return UFONT_ERR_OUT_OF_MEMORY;
  }

  err = ufont_allocate_block((uint32_t)size, &h, mode);
  if (err != 0)
    return err;

  err = ufont_load_font_data(h, filename);
  if (err != 0)
    return err;

  slot = ufont_register_font(h);
  if (slot < 0)
    ufont_free_block(h);
  return slot;
}

/* =========================================================================
 * 0x150C0:1226 -- CreateBuiltinFont(font_type, mode): build font object
 * around BIOS ROM 8x8 (type 3/default at F000:FA6E), 8x14 (type 2, INT 10h
 * AH=11h AL=30h BH=2) or 8x16 (type 6, BH=6).  Allocates 0x456 bytes for
 * header + width/offset tables.
 * ========================================================================= */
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
  TFontObject UFONT_FAR* font;

  slot = ufont_find_free_font_slot();
  if (slot <= 0)
    return UFONT_ERR_NO_FONT_SLOT;

  err = ufont_allocate_block(0x0456UL, &h, mode);
  if (err != 0)
    return err;

  err = ufont_lock_block(h, &base);
  if (err != 0)
    return err;

  font = font_object_at(base);
  font->header.widths_table_seg = FROM_LE16(0x0000);
  font->header.widths_table_ofs = FROM_LE16(0x0054);
  font->header.offsets_table_seg = FROM_LE16(0x0000);
  font->header.offsets_table_ofs = FROM_LE16(0x0254);

  if (font_type == 3)
  {
    width_val = 8;
    offset_step = 8;
    font->header.first_char = FROM_LE16(0x0000);
    font->header.last_char = FROM_LE16(0x007F);
    font->header.ascent = FROM_LE16(6);
    font->header.descent = FROM_LE16(2);
    font->header.fixed_advance = FROM_LE16(8);
    font->header.glyph_width = FROM_LE16(8);
    font->header.row_stride = FROM_LE16(1);
    font->header.row_count = FROM_LE16(8);
    font->header.bitmap_seg = FROM_LE16(0xF000);
    font->header.bitmap_ofs = FROM_LE16(0xFA6E);
  }
  else if (font_type == 2)
  {
    width_val = 8;
    offset_step = 0x0E;
    font->header.first_char = FROM_LE16(0x0000);
    font->header.last_char = FROM_LE16(0x00FF);
    font->header.ascent = FROM_LE16(0x000A);
    font->header.descent = FROM_LE16(4);
    font->header.fixed_advance = FROM_LE16(8);
    font->header.glyph_width = FROM_LE16(8);
    font->header.row_stride = FROM_LE16(1);
    font->header.row_count = FROM_LE16(0x000E);
    ufont_zero(&r, sizeof(r));
    r.ax = 0x1130;
    r.bx = 0x0200; /* BH=2: 8x14 BIOS font pointer */
    ufont_x86_int(0x10, &r);
    font->header.bitmap_seg = FROM_LE16(r.es);
    font->header.bitmap_ofs = FROM_LE16(r.bp);
  }
  else if (font_type == 6)
  {
    width_val = 8;
    offset_step = 0x10;
    font->header.first_char = FROM_LE16(0x0000);
    font->header.last_char = FROM_LE16(0x00FF);
    font->header.ascent = FROM_LE16(0x000C);
    font->header.descent = FROM_LE16(4);
    font->header.fixed_advance = FROM_LE16(8);
    font->header.glyph_width = FROM_LE16(8);
    font->header.row_stride = FROM_LE16(1);
    font->header.row_count = FROM_LE16(0x0010);
    ufont_zero(&r, sizeof(r));
    r.ax = 0x1130;
    r.bx = 0x0600; /* BH=6: 8x16 BIOS font pointer */
    ufont_x86_int(0x10, &r);
    font->header.bitmap_seg = FROM_LE16(r.es);
    font->header.bitmap_ofs = FROM_LE16(r.bp);
  }
  else
  {
    /* Original falls through to the 8x8 default branch. */
    width_val = 8;
    offset_step = 8;
    font->header.first_char = FROM_LE16(0x0000);
    font->header.last_char = FROM_LE16(0x007F);
    font->header.ascent = FROM_LE16(6);
    font->header.descent = FROM_LE16(2);
    font->header.fixed_advance = FROM_LE16(8);
    font->header.glyph_width = FROM_LE16(8);
    font->header.row_stride = FROM_LE16(1);
    font->header.row_count = FROM_LE16(8);
    font->header.bitmap_seg = FROM_LE16(0xF000);
    font->header.bitmap_ofs = FROM_LE16(0xFA6E);
  }

  /* +0x54: 256 default width words (all 8). */
  for (i = 0; i < 0x100; i++)
    font->widths[i] = FROM_LE16(width_val);

  /* +0x254: glyph offset table stepping by font height in bytes. */
  new_ax = 0;
  for (i = 0; i < 0x100; i++)
  {
    font->offsets[i] = FROM_LE16(new_ax);
    new_ax = (uint16_t)(new_ax + offset_step);
  }

  slot = ufont_register_font(h);
  if (slot < 0)
    ufont_free_block(h);
  return slot;
}

/* =========================================================================
 * 0x150C0:13BE -- UnloadFont(handle): validate slot, free its memory block
 * and release slot.
 * ========================================================================= */
int UnloadFont(uint16_t handle)
{
  TSlotRec UFONT_FAR* rec;
  TMemHandle h;
  int err;

  err = ufont_resolve_font_slot(handle, &rec);
  if (err != 0)
    return err;
  if (rec->slot != handle)
    return UFONT_ERR_BAD_FONT_OBJECT;

  h.ofs = rec->mem_ofs;
  h.seg = rec->mem_seg;
  err = ufont_free_block(h);
  if (err != 0)
    return err;
  return ufont_unregister_font(handle);
}

/* =========================================================================
 * 0x150C0:1427 -- SetFontColors(FG, BG): store font colour indices.
 * ========================================================================= */
int SetFontColors(uint16_t ForegroundColor, uint16_t BackgroundColor)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->color_fg = ForegroundColor;
  rec->color_bg = BackgroundColor;
  return 0;
}

/* =========================================================================
 * 0x150C0:1471 -- SetFontStyle(StyleWord, AttributeMask): alignment_flags =
 * swap_bytes(StyleWord) | AttributeMask.
 * ========================================================================= */
int SetFontStyle(uint16_t StyleWord, uint16_t AttributeMask)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->alignment_flags = (uint16_t)((((StyleWord << 8) | (StyleWord >> 8)) & 0xFFFF) | AttributeMask);
  return 0;
}

/* =========================================================================
 * 0x150C0:14BB -- SetFontLayoutFlags(LayoutFlags).
 * ========================================================================= */
int SetFontLayoutFlags(uint16_t LayoutFlags)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->layout_flags = LayoutFlags;
  return 0;
}

/* =========================================================================
 * 0x150C0:14FE -- SetFontFlags(FontFlags): store object flag bits (+0x0E).
 * ========================================================================= */
int SetFontFlags(uint16_t FontFlags)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->flags = FontFlags;
  return 0;
}

/* =========================================================================
 * 0x150C0:1541 -- SetFontFixedAdvance(FixedAdvance): fixed glyph advance / width.
 * ========================================================================= */
int SetFontFixedAdvance(uint16_t FixedAdvance)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->fixed_advance = FixedAdvance;
  return 0;
}

/* =========================================================================
 * 0x150C0:1584 -- SetFontSpacing(value): inter-character spacing (+0x16).
 * ========================================================================= */
int SetFontSpacing(uint16_t CharSpacing)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->spacing = CharSpacing;
  return 0;
}

/* =========================================================================
 * 0x150C0:15C7 -- SetFontYAdjust(value): vertical offset adjustment (+0x12).
 * ========================================================================= */
int SetFontYAdjust(uint16_t YAdjust)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->y_adjust = YAdjust;
  return 0;
}

/* =========================================================================
 * 0x150C0:160A -- SetFontRenderMode(value): write ROP mode (+0x10).
 * ========================================================================= */
int SetFontRenderMode(uint16_t RenderMode)
{
  int h;
  TSlotRec UFONT_FAR* rec;
  int err;

  h = GetActiveFont();
  if (h < 0)
    return h;
  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;
  rec->style = RenderMode;
  return 0;
}

/* =========================================================================
 * 0x150C0:164D -- DrawGlyph(ch, x, y): set up per-glyph values in the
 * shared frame and tail-dispatch to the selected mode callback.
 * ========================================================================= */
int DrawGlyph(uint16_t ch, uint16_t x, uint16_t y)
{
  int slot;
  int err;
  TSlotRec UFONT_FAR* rec;
  TDriverRec UFONT_FAR* drv;
  TMemHandle h;
  FarPtr base;
  uint16_t first_char, last_char;
  uint16_t glyph_index, glyph_offs;
  uint16_t glyph_width;
  uint16_t bitmap_ofs;
  TFontObject UFONT_FAR* font;
  GlyphContext ctx;

  if (U.drivers_installed != 1)
    InstallDrivers();

  slot = GetActiveFont();
  if (slot <= 0)
    return slot;

  err = ufont_resolve_font_slot((uint16_t)slot, &rec);
  if (err != 0)
    return err;

  h.ofs = rec->mem_ofs;
  h.seg = rec->mem_seg;
  err = ufont_lock_block(h, &base);
  if (err != 0)
    return err;

  font = font_object_at(base);
  first_char = FROM_LE16(font->header.first_char);
  last_char = FROM_LE16(font->header.last_char);
  if (ch < first_char || ch > last_char)
    return UFONT_ERR_BAD_CHAR;

  glyph_index = (uint16_t)(ch - first_char);
  glyph_width = FROM_LE16(font->widths[glyph_index]);
  glyph_offs = FROM_LE16(font->offsets[glyph_index]);
  bitmap_ofs = (uint16_t)(FROM_LE16(font->header.bitmap_ofs) + glyph_offs);
  if ((int16_t)glyph_width <= 0)
    return UFONT_ERR_BAD_CHAR;

  err = GetCurrentMode();
  if (err < 0)
    return err;
  if (ufont_resolve_driver_record((uint16_t)err, &drv) != 0)
    return UFONT_ERR_FONT_RANGE;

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
  ctx.bitmap = make_far(FROM_LE16(font->header.bitmap_seg), bitmap_ofs);
  ctx.height_offset = (uint16_t)(FROM_LE16(font->header.row_count) - FROM_LE16(font->header.descent) + rec->y_adjust);
  ctx.slot = (uint16_t)slot;
  ctx.page = U.current_page;
  ctx.row_stride = FROM_LE16(font->header.row_stride);
  ctx.rows = FROM_LE16(font->header.row_count);
  ctx.font_data = base;
  ctx.slot_rec = rec;
  ctx.drv = drv;
  ctx.last_bank = -1;
  ctx.first_bank_valid = 0;

  switch (drv->callback_ofs)
  {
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
  return 0;
}

/* =========================================================================
 * 0x150C0:174A -- InstallDrivers: install per-mode callback offsets and
 * segment 0x251C into all 22 display-mode records.
 * ========================================================================= */
void InstallDrivers(void)
{
  U.mode_table[0].callback_ofs = 0x191E;
  U.mode_table[0].callback_seg = 0x251C;
  U.mode_table[1].callback_ofs = 0x1CDE;
  U.mode_table[1].callback_seg = 0x251C;
  U.mode_table[2].callback_ofs = 0x1F7C;
  U.mode_table[2].callback_seg = 0x251C;
  U.mode_table[3].callback_ofs = 0x1F7C;
  U.mode_table[3].callback_seg = 0x251C;
  U.mode_table[4].callback_ofs = 0x1F7C;
  U.mode_table[4].callback_seg = 0x251C;
  U.mode_table[5].callback_ofs = 0x1F7C;
  U.mode_table[5].callback_seg = 0x251C;
  U.mode_table[6].callback_ofs = 0x1F7C;
  U.mode_table[6].callback_seg = 0x251C;
  U.mode_table[7].callback_ofs = 0x1F7C;
  U.mode_table[7].callback_seg = 0x251C;
  U.mode_table[8].callback_ofs = 0x224E;
  U.mode_table[8].callback_seg = 0x251C;
  U.mode_table[9].callback_ofs = 0x2416;
  U.mode_table[9].callback_seg = 0x251C;
  U.mode_table[0x0A].callback_ofs = 0x1F7C;
  U.mode_table[0x0A].callback_seg = 0x251C;
  U.mode_table[0x0B].callback_ofs = 0x26FD;
  U.mode_table[0x0B].callback_seg = 0x251C;
  U.mode_table[0x0C].callback_ofs = 0x26FD;
  U.mode_table[0x0C].callback_seg = 0x251C;
  U.mode_table[0x0D].callback_ofs = 0x26FD;
  U.mode_table[0x0D].callback_seg = 0x251C;
  U.mode_table[0x0E].callback_ofs = 0x1F7C;
  U.mode_table[0x0E].callback_seg = 0x251C;
  U.mode_table[0x0F].callback_ofs = 0x1F7C;
  U.mode_table[0x0F].callback_seg = 0x251C;
  U.mode_table[0x10].callback_ofs = 0x2A29;
  U.mode_table[0x10].callback_seg = 0x251C;
  U.mode_table[0x11].callback_ofs = 0x2A29;
  U.mode_table[0x11].callback_seg = 0x251C;
  U.mode_table[0x12].callback_ofs = 0x1F7C;
  U.mode_table[0x12].callback_seg = 0x251C;
  U.mode_table[0x13].callback_ofs = 0x2CD7;
  U.mode_table[0x13].callback_seg = 0x251C;
  U.mode_table[0x14].callback_ofs = 0x2CD7;
  U.mode_table[0x14].callback_seg = 0x251C;
  U.mode_table[0x15].callback_ofs = 0x2CD7;
  U.mode_table[0x15].callback_seg = 0x251C;
  U.drivers_installed = 1;
}

/* =========================================================================
 * 0x150C0:2FDB -- SetFontScale(x_scale, y_scale): optional aspect scaling;
 * aspect_active=0 only when both factors are 1.
 * ========================================================================= */
int SetFontScale(uint16_t x_scale, uint16_t y_scale)
{
  U.scale_x = x_scale;
  U.scale_y = y_scale;
  U.aspect_active = 1;
  if (x_scale == 1 && y_scale == 1)
    U.aspect_active = 0;
  return 0;
}

/* =========================================================================
 * 0x150C0:301F -- DrawString(pascal_string_far_ptr, x, y).
 * Copies the length-prefixed string to a 0x92-byte local buffer, scans for
 * NUL up to 0x80 bytes, measures width (respecting fixed advance, spacing
 * and alignment in alignment_flags), renders each glyph with DrawGlyph and advances
 * X (or Y when layout_flags bit 3 is set).
 * ========================================================================= */
int DrawString(FarPtr str, uint16_t x, uint16_t y)
{
  char buf[0x92];
  uint16_t len;
  uint16_t scan;
  int h;
  TSlotRec UFONT_FAR* rec;
  TMemHandle mem_handle;
  FarPtr base;
  int err;
  uint16_t first_char, last_char;
  uint16_t alignment_flags, layout_flags;
  uint16_t fixed_advance, spacing;
  uint16_t total_width, adv;
  uint16_t ch;
  uint16_t height_rows, ascent_rows;
  TFontObject UFONT_FAR* font;
  const uint8_t UFONT_FAR* width_bytes;
  int i;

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
    return 0;
  len = scan;

  h = GetActiveFont();
  if (h < 0)
    return h;

  err = ufont_resolve_font_slot((uint16_t)h, &rec);
  if (err != 0)
    return err;

  mem_handle.ofs = rec->mem_ofs;
  mem_handle.seg = rec->mem_seg;
  err = ufont_lock_block(mem_handle, &base);
  if (err != 0)
    return err;

  font = font_object_at(base);
  first_char = FROM_LE16(font->header.first_char);
  last_char = FROM_LE16(font->header.last_char);
  height_rows = FROM_LE16(font->header.row_count);
  ascent_rows = FROM_LE16(font->header.ascent);

  alignment_flags = rec->alignment_flags;
  layout_flags = rec->layout_flags;
  if ((rec->flags & 0x10) == 0)
    fixed_advance = 0;
  else
    fixed_advance = rec->fixed_advance;
  spacing = rec->spacing;

  if (U.aspect_active != 0)
  {
    x *= U.scale_x;
    y *= U.scale_y;
  }

  /* Copy 0x200-byte glyph width table to the shared scratch buffer
       (DS:0x18AE in original). */
  width_bytes = (const uint8_t UFONT_FAR*)&font->widths[0];
  for (i = 0; i < 0x200; i++)
    U.font_buffer[i] = width_bytes[i];

  /* First pass: measure total width. */
  total_width = 0;
  for (i = 0; i < (int)len; i++)
  {
    ch = (uint16_t)(uint8_t)buf[i];
    if (ch >= first_char && ch <= last_char)
    {
      if (fixed_advance != 0)
      {
        adv = fixed_advance;
      }
      else
      {
        adv = ((uint16_t)U.font_buffer[(ch - first_char) * 2 + 1] << 8) | U.font_buffer[(ch - first_char) * 2];
        if (i < (int)len - 1)
          adv += spacing;
      }
      total_width += adv;
    }
  }

  /* Apply alignment encoded in alignment_flags: high byte = X alignment (2 centre,
       4 right), low byte = Y alignment (1 bottom, 2 baseline, 4 middle). */
  if (alignment_flags != 0x0108)
  {
    if ((uint8_t)(alignment_flags >> 8) == 2)
      x -= total_width >> 1;
    else if ((uint8_t)(alignment_flags >> 8) == 4)
      x -= total_width;

    if ((uint8_t)(alignment_flags & 0xFF) == 1)
      y -= height_rows;
    else if ((uint8_t)(alignment_flags & 0xFF) == 2)
      y -= ascent_rows;
    else if ((uint8_t)(alignment_flags & 0xFF) == 4)
      y -= height_rows >> 1;
  }

  /* Second pass: draw glyphs and advance cursor. */
  for (i = 0; i < (int)len; i++)
  {
    ch = (uint16_t)(uint8_t)buf[i];
    if (ch >= first_char && ch <= last_char)
    {
      (void)DrawGlyph(ch, x, y);
      if (layout_flags & 8)
      {
        y = (uint16_t)(y + height_rows);
      }
      else
      {
        if (fixed_advance != 0)
          adv = fixed_advance;
        else
          adv = ((uint16_t)U.font_buffer[(ch - first_char) * 2 + 1] << 8) | U.font_buffer[(ch - first_char) * 2];
        if (fixed_advance == 0)
          adv += spacing;
        x += adv;
      }
    }
  }
  return 0;
}
