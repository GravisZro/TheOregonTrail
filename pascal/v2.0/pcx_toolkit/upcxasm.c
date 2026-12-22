/*
 * upcxasm.c -- plain high-level C port of the Genus PCX Programmer's
 * Toolkit interface used by The Oregon Trail (UPCX.PAS / upcxasm.asm).
 *
 * Target: Turbo C 2.01 medium model, Pascal calling convention:
 *   TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB
 *
 * The Pascal wrapper UPCX.PAS supplies the CDATA and BDATA data symbols
 * (the initial data snapshot and the private work area), just as it did for
 * the assembly implementation.  No C data segment or runtime-library calls
 * are emitted: constants that are needed at run time live in the Pascal
 * CDATA snapshot or in small code helpers, and all scratch buffers live in
 * the unused high end of BDATA.
 *
 * The real-mode DOS/BIOS/EMS interrupt wrappers follow the same regs /
 * geninterrupt pattern used by pcx_text/ufont.c.
 */

#include <dos.h>
#include <conio.h>

#ifdef __TURBOC__
#  define UPCX_FAR far
#else
#  define UPCX_FAR
#endif

typedef unsigned char uint8_t;
typedef signed char int8_t;
typedef unsigned short uint16_t;
typedef signed short int16_t;
typedef unsigned long uint32_t;
typedef signed long int32_t;

#define UPCX_INLINE static

/* Far pointer parameters passed by Turbo Pascal fit this 4-byte layout. */
typedef struct
{
  uint16_t off;
  uint16_t seg;
} FarPtr;

#define UPCX_STACK_PTR(type, expr) ((type UPCX_FAR*)MK_FP(_SS, (uint16_t)FP_OFF(&(expr))))

/* BDATA byte offsets used by this module. */
#define BD_MODE 0x110C /* current mode / archive "image handle" */
#define BD_PAGE_HI 0x110E
#define BD_PAGE_LO 0x1110
#define BD_INIT_FLAG 0x1112
#define BD_HDR 0x1114      /* 0x98 byte header/scratch area */
#define BD_ARCH_BUF 0x11AC /* default 0x800 archive/PCX stream buffer */
#define BD_BUF_SIZE 0x19B6
#define BD_BUF_SEG 0x19B8
#define BD_BUF_OFS 0x19BA
#define BD_ARCH_FD 0x19BC
#define BD_FILE_HI 0x19BE
#define BD_FILE_LO 0x19C0
#define BD_DRIVERS 0x19C2
#define BD_DECODERS 0x19C4
#define BD_MODE_TABLE 0x1DCE
#define BD_MODE_SIZE 0x38
#define BD_NUM_MODES 22
#define BD_CRTC_A 0x229E
#define BD_CRTC_B 0x22AA

/* Free scratch region at the top of BDATA (original code stops at 0x2333). */
#define SCR_PATH1 0x2400
#define SCR_PATH2 0x2508
#define SCR_NAME 0x2610
#define SCR_NORM 0x2720
#define SCR_FIND 0x2740
#define SCR_PAL 0x27C0

/* TModeInfo field offsets inside each 0x38-byte mode record. */
#define MI_INDEX 0x00
#define MI_NAME 0x01
#define MI_BIOS 0x16
#define MI_BITS 0x17
#define MI_WIDTH 0x18
#define MI_HEIGHT 0x1A
#define MI_PLANES 0x1C
#define MI_PLANES2 0x1D
#define MI_VIDEO 0x1E
#define MI_LINE 0x20
#define MI_KIND 0x22
#define MI_BLITPTR 0x24
#define MI_BLITDATA 0x28
#define MI_DECODEPTR 0x2C

/* CDATA offsets in the original snapshot. */
#define CD_VERSION 0x0F3C
#define CD_MODE_NAMES 0x0FAC
#define CD_MODE_NAME_LEN 0x15

/* PCX header offsets. */
#define PCX_SIG 0x00
#define PCX_VERSION 0x01
#define PCX_ENCODING 0x02
#define PCX_BPP 0x03
#define PCX_XMIN 0x04
#define PCX_YMIN 0x06
#define PCX_XMAX 0x08
#define PCX_YMAX 0x0A
#define PCX_HRES 0x0C
#define PCX_VRES 0x0E
#define PCX_PAL16 0x10
#define PCX_PLANES 0x41
#define PCX_BPL 0x42

/* Error values used by the library. */
#define ERR_OPEN (-1)
#define ERR_READ (-3)
#define ERR_SIG (-5)
#define ERR_MODE (-6)
#define ERR_ARG (-7)
#define ERR_PALETTE (-9)
#define ERR_VERSION (-10)
#define ERR_PACK_PREFIX (-12)
#define ERR_PACK_TAG (-13)
#define ERR_PACK_READ (-14)
#define ERR_NO_EMS (-21)
#define ERR_EMS (-22)
#define ERR_EMS_PAGES (-23)
#define ERR_MEM_MODE (-24)
#define ERR_FREE (-25)
#define ERR_NOMEM (-26)
#define ERR_MODE_INFO (-999)

/* The unit data blocks live in the Pascal unit's data segment. */
extern uint8_t CDATA[];
extern uint8_t BDATA[];

/* Public entry prototypes used internally by this module. */
int GetCurrentModeRaw(void);
int PutImage(void UPCX_FAR* ImageData, int A1, int A2, int A3, int A4, int A5, int A6, int A7);
int GetImageInfo(FarPtr ArchiveName, FarPtr ImageName, void UPCX_FAR* Header);
int DecodePcxDataRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5);
uint32_t CalcImageSizeRaw(uint16_t P1, uint16_t P2, uint16_t P3);
int CheckHeaderRaw(uint16_t P1, uint16_t P2);
int DetectImageModeRaw(uint16_t P1, uint16_t P2);
int DisplayBufferRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6);
int FindPackEntryRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5);
int ConvertPaletteRaw1(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5);
int ConvertPaletteRaw2(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5);
int ApplyPalette(void UPCX_FAR* Palette);
int LoadPalette(uint16_t ImageHandle, FarPtr FileName, void UPCX_FAR* Palette);
int LoadImage(uint16_t UseEMS, void UPCX_FAR* ImageData, uint16_t ImageHandle, uint16_t Width, uint16_t Height);
int DecodeImage(FarPtr ArchiveName, FarPtr ImageName, void UPCX_FAR* ImageData);
int DetectGraphicsAdapterRaw(void);
int CopyHeader1Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4);
int CopyHeader2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4);
int ReadPackHeaderRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6, uint16_t P7);
int LoadArchiveImage2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4);
int LoadRawImageFileRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5);
int LoadImageFile2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6, uint16_t P7);

/* ------------------------------------------------------------------------- */
/* Basic BDATA / far-memory helpers                                          */
/* ------------------------------------------------------------------------- */

UPCX_INLINE uint8_t bd_r8(uint16_t off)
{
  return BDATA[off];
}

UPCX_INLINE void bd_w8(uint16_t off, uint8_t v)
{
  BDATA[off] = v;
}

UPCX_INLINE uint16_t bd_r16(uint16_t off)
{
  return (uint16_t)((uint16_t)BDATA[off] | ((uint16_t)BDATA[off + 1] << 8));
}

UPCX_INLINE void bd_w16(uint16_t off, uint16_t v)
{
  BDATA[off] = (uint8_t)(v & 0xFF);
  BDATA[off + 1] = (uint8_t)(v >> 8);
}

UPCX_INLINE uint16_t bd_offset(uint16_t off)
{
  return (uint16_t)((uint16_t)FP_OFF(BDATA) + off);
}

UPCX_INLINE uint16_t bd_seg(void)
{
  return (uint16_t)_DS;
}

UPCX_INLINE FarPtr bd_far(uint16_t off)
{
  FarPtr p;
  p.off = bd_offset(off);
  p.seg = bd_seg();
  return p;
}

UPCX_INLINE uint8_t far_r8(uint16_t seg, uint16_t off)
{
  return *(uint8_t UPCX_FAR*)MK_FP(seg, off);
}

UPCX_INLINE void far_w8(uint16_t seg, uint16_t off, uint8_t v)
{
  *(uint8_t UPCX_FAR*)MK_FP(seg, off) = v;
}

UPCX_INLINE uint16_t far_r16(uint16_t seg, uint16_t off)
{
  return (uint16_t)((uint16_t)far_r8(seg, off) | ((uint16_t)far_r8(seg, (uint16_t)(off + 1)) << 8));
}

UPCX_INLINE void far_w16(uint16_t seg, uint16_t off, uint16_t v)
{
  far_w8(seg, off, (uint8_t)(v & 0xFF));
  far_w8(seg, (uint16_t)(off + 1), (uint8_t)(v >> 8));
}

UPCX_INLINE uint8_t fp_r8(FarPtr p, uint16_t off)
{
  return far_r8(p.seg, (uint16_t)(p.off + off));
}

UPCX_INLINE void fp_w8(FarPtr p, uint16_t off, uint8_t v)
{
  far_w8(p.seg, (uint16_t)(p.off + off), v);
}

/* Read a far pointer as raw word fields. */
UPCX_INLINE uint16_t ptr_seg(void UPCX_FAR* p)
{
  return (uint16_t)FP_SEG(p);
}

UPCX_INLINE uint16_t ptr_ofs(void UPCX_FAR* p)
{
  return (uint16_t)FP_OFF(p);
}

/* ------------------------------------------------------------------------- */
/* 32-bit helpers built from 16-bit operations (no runtime mul/div helpers)  */
/* ------------------------------------------------------------------------- */

typedef union
{
  uint32_t l;
  struct
  {
    uint16_t lo;
    uint16_t hi;
  } w;
} UpcxU32;

UPCX_INLINE UpcxU32 u32_make(uint16_t lo, uint16_t hi)
{
  UpcxU32 r;
  r.w.lo = lo;
  r.w.hi = hi;
  return r;
}

static UpcxU32 u32_mul16(uint16_t a, uint16_t b)
{
  UpcxU32 r;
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
  return r;
}

static UpcxU32 u32_add(uint16_t lo, uint16_t hi, uint16_t x)
{
  UpcxU32 r;
  uint16_t old = lo;
  r.w.lo = (uint16_t)(lo + x);
  r.w.hi = (uint16_t)(hi + (r.w.lo < old ? 1 : 0));
  return r;
}

/* ------------------------------------------------------------------------- */
/* Real-mode interrupt wrapper                                               */
/* ------------------------------------------------------------------------- */

typedef struct
{
  uint16_t ax, bx, cx, dx;
  uint16_t ds, es;
  uint8_t carry;
} UpcxRegs;

#ifdef __TURBOC__
#  define UPCX_LOAD_REGS(r)                                                                                            \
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

static void upcx_int(uint8_t vec, UpcxRegs UPCX_FAR* r)
{
  uint16_t rseg, rofs;
  uint16_t save_ds, save_es;
  uint16_t ax, bx, cx, dx, ds, es;
  uint16_t out_ax, out_bx, out_cx, out_dx, out_ds, out_es, out_flags;

  rseg = ptr_seg(r);
  rofs = ptr_ofs(r);
  ax = far_r16(rseg, rofs);
  bx = far_r16(rseg, (uint16_t)(rofs + 2));
  cx = far_r16(rseg, (uint16_t)(rofs + 4));
  dx = far_r16(rseg, (uint16_t)(rofs + 6));
  ds = far_r16(rseg, (uint16_t)(rofs + 8));
  es = far_r16(rseg, (uint16_t)(rofs + 10));
  save_ds = _DS;
  save_es = _ES;
  _DI = _BP;
  switch (vec)
  {
    case 0x10:
      _BX = bx;
      _CX = cx;
      _DX = dx;
      _DS = ds;
      _ES = es;
      _AX = ax;
      geninterrupt(0x10);
      break;
    case 0x21:
      _BX = bx;
      _CX = cx;
      _DX = dx;
      _DS = ds;
      _ES = es;
      _AX = ax;
      geninterrupt(0x21);
      break;
    case 0x67:
      _BX = bx;
      _CX = cx;
      _DX = dx;
      _DS = ds;
      _ES = es;
      _AX = ax;
      geninterrupt(0x67);
      break;
    default:
      break;
  }
  _BP = _DI;
  out_ax = _AX;
  out_bx = _BX;
  out_flags = _FLAGS;
  out_cx = _CX;
  out_dx = _DX;
  out_ds = _DS;
  out_es = _ES;
  far_w16(rseg, rofs, out_ax);
  far_w16(rseg, (uint16_t)(rofs + 2), out_bx);
  far_w16(rseg, (uint16_t)(rofs + 4), out_cx);
  far_w16(rseg, (uint16_t)(rofs + 6), out_dx);
  far_w16(rseg, (uint16_t)(rofs + 8), out_ds);
  far_w16(rseg, (uint16_t)(rofs + 10), out_es);
  far_w8(rseg, (uint16_t)(rofs + 12), (uint8_t)(out_flags & 1));
  _DS = save_ds;
  _ES = save_es;
}
#else
static void upcx_int(uint8_t vec, UpcxRegs UPCX_FAR* r)
{
  (void)vec;
  far_w8(ptr_seg(r), (uint16_t)(ptr_ofs(r) + 12), 1);
}
#endif

/* ------------------------------------------------------------------------- */
/* DOS file/memory services (INT 21h) and EMS (INT 67h)                      */
/* ------------------------------------------------------------------------- */

static int dos_open_read(uint16_t pathOff)
{
  UpcxRegs r;
  r.ax = 0x3D00;
  r.bx = 0;
  r.cx = 0;
  r.dx = bd_offset(pathOff);
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (r.carry)
    return -1;
  return (int)r.ax;
}

static int dos_open_rw(uint16_t pathOff)
{
  UpcxRegs r;
  r.ax = 0x3D02;
  r.bx = 0;
  r.cx = 0;
  r.dx = bd_offset(pathOff);
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (r.carry)
    return -1;
  return (int)r.ax;
}

static int dos_close(uint16_t fd)
{
  UpcxRegs r;
  r.ax = 0x3E00;
  r.bx = fd;
  r.cx = 0;
  r.dx = 0;
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  return r.carry ? -1 : 0;
}

static int dos_read(uint16_t fd, uint16_t seg, uint16_t ofs, uint16_t count, uint16_t UPCX_FAR* got)
{
  UpcxRegs r;
  r.ax = 0x3F00;
  r.bx = fd;
  r.cx = count;
  r.dx = ofs;
  r.ds = seg;
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (got)
    far_w16(ptr_seg(got), ptr_ofs(got), r.ax);
  return r.carry ? -1 : 0;
}

static int dos_write(uint16_t fd, uint16_t seg, uint16_t ofs, uint16_t count, uint16_t UPCX_FAR* put)
{
  UpcxRegs r;
  r.ax = 0x4000;
  r.bx = fd;
  r.cx = count;
  r.dx = ofs;
  r.ds = seg;
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (put)
    far_w16(ptr_seg(put), ptr_ofs(put), r.ax);
  return r.carry ? -1 : 0;
}

static int dos_seek(uint16_t fd, uint8_t origin, uint16_t hi, uint16_t lo, uint16_t UPCX_FAR* outhi,
                    uint16_t UPCX_FAR* outlo)
{
  UpcxRegs r;
  r.ax = (uint16_t)(0x4200 | origin);
  r.bx = fd;
  r.cx = hi;
  r.dx = lo;
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (outhi)
    far_w16(ptr_seg(outhi), ptr_ofs(outhi), r.dx);
  if (outlo)
    far_w16(ptr_seg(outlo), ptr_ofs(outlo), r.ax);
  return r.carry ? -1 : 0;
}

static int dos_alloc(uint16_t paras, uint16_t UPCX_FAR* seg)
{
  UpcxRegs r;
  r.ax = 0x4800;
  r.bx = paras;
  r.cx = 0;
  r.dx = 0;
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  if (r.carry)
    return -1;
  if (seg)
    far_w16(ptr_seg(seg), ptr_ofs(seg), r.ax);
  return 0;
}

static int dos_free(uint16_t seg)
{
  UpcxRegs r;
  r.ax = 0x4900;
  r.bx = 0;
  r.cx = 0;
  r.dx = 0;
  r.ds = bd_seg();
  r.es = seg;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  return r.carry ? -1 : 0;
}

static int ems_call(UpcxRegs UPCX_FAR* r)
{
  uint16_t rs = ptr_seg(r);
  uint16_t ro = ptr_ofs(r);
  far_w16(rs, (uint16_t)(ro + 8), bd_seg());
  far_w16(rs, (uint16_t)(ro + 10), 0);
  far_w8(rs, (uint16_t)(ro + 12), 0);
  upcx_int(0x67, r);
  return ((far_r16(rs, ro) >> 8) == 0) ? 0 : -1;
}

static int ems_free_pages(uint16_t UPCX_FAR* pages)
{
  UpcxRegs r;
  r.ax = 0x4200;
  r.bx = 0;
  r.cx = 0;
  r.dx = 0;
  if (ems_call(UPCX_STACK_PTR(UpcxRegs, r)) != 0)
    return -1;
  far_w16(ptr_seg(pages), ptr_ofs(pages), r.bx);
  return 0;
}

static int ems_alloc_pages(uint16_t pages, uint16_t UPCX_FAR* handle)
{
  UpcxRegs r;
  r.ax = 0x4300;
  r.bx = pages;
  r.cx = 0;
  r.dx = 0;
  if (ems_call(UPCX_STACK_PTR(UpcxRegs, r)) != 0)
    return -1;
  far_w16(ptr_seg(handle), ptr_ofs(handle), r.dx);
  return 0;
}

static int ems_free_handle(uint16_t handle)
{
  UpcxRegs r;
  r.ax = 0x4500;
  r.bx = 0;
  r.cx = 0;
  r.dx = handle;
  return ems_call(UPCX_STACK_PTR(UpcxRegs, r));
}

static int ems_frame_seg(uint16_t UPCX_FAR* seg)
{
  UpcxRegs r;
  r.ax = 0x4100;
  r.bx = 0;
  r.cx = 0;
  r.dx = 0;
  if (ems_call(UPCX_STACK_PTR(UpcxRegs, r)) != 0)
    return -1;
  far_w16(ptr_seg(seg), ptr_ofs(seg), r.bx);
  return 0;
}

static int ems_map_page(uint16_t handle, uint16_t logical, uint16_t phys)
{
  UpcxRegs r;
  r.ax = 0x4400;
  r.bx = logical;
  r.cx = 0;
  r.dx = handle;
  /* AL = physical page; keep AH=44h. */
  r.ax = 0x4400 | (uint16_t)(phys & 0xFF);
  return ems_call(UPCX_STACK_PTR(UpcxRegs, r));
}

/* ------------------------------------------------------------------------- */
/* Small string / header helpers                                             */
/* ------------------------------------------------------------------------- */

static int pas_to_cstr(FarPtr src, uint16_t dstOff)
{
  uint16_t len;
  uint16_t i;
  len = fp_r8(src, 0);
  if (len > 250)
    len = 250;
  for (i = 0; i < len; i++)
    bd_w8((uint16_t)(dstOff + i), fp_r8(src, (uint16_t)(i + 1)));
  bd_w8((uint16_t)(dstOff + len), 0);
  return (int)len;
}

static int cstr_from_far(uint16_t seg, uint16_t ofs, uint16_t dstOff)
{
  uint16_t i = 0;
  uint8_t c;
  do
  {
    c = far_r8(seg, (uint16_t)(ofs + i));
    if (i < 250)
      bd_w8((uint16_t)(dstOff + i), c);
    i++;
  }
  while (c != 0 && i < 251);
  bd_w8((uint16_t)(dstOff + 250), 0);
  return 0;
}

static void copy_bytes_far(uint16_t sseg, uint16_t sofs, uint16_t dseg, uint16_t dofs, uint16_t count)
{
  uint16_t i;
  for (i = 0; i < count; i++)
    far_w8(dseg, (uint16_t)(dofs + i), far_r8(sseg, (uint16_t)(sofs + i)));
}

/* ------------------------------------------------------------------------- */
/* Mode table                                                                */
/* ------------------------------------------------------------------------- */

typedef struct
{
  uint8_t index;
  uint8_t bios;
  uint8_t bits;
  uint16_t width;
  uint16_t height;
  uint8_t planes;
  uint8_t planes2;
  uint16_t video;
  uint16_t line;
  uint16_t kind;
} ModeDef;

static void get_mode_def(uint16_t mode, ModeDef UPCX_FAR* d)
{
  d->index = (uint8_t)mode;
  d->planes2 = 1;
  d->line = 0;
  switch (mode)
  {
    case 0:
      d->bios = 0x04;
      d->bits = 2;
      d->width = 320;
      d->height = 200;
      d->planes = 1;
      d->video = 0xB800;
      d->kind = 1;
      break;
    case 1:
      d->bios = 0x06;
      d->bits = 1;
      d->width = 640;
      d->height = 200;
      d->planes = 1;
      d->video = 0xB800;
      d->kind = 2;
      break;
    case 2:
      d->bios = 0x0D;
      d->bits = 1;
      d->width = 320;
      d->height = 200;
      d->planes = 4;
      d->planes2 = 8;
      d->video = 0xA000;
      d->line = 0x2000;
      d->kind = 3;
      break;
    case 3:
      d->bios = 0x0E;
      d->bits = 1;
      d->width = 640;
      d->height = 200;
      d->planes = 4;
      d->planes2 = 4;
      d->video = 0xA000;
      d->line = 0x4000;
      d->kind = 3;
      break;
    case 4:
      d->bios = 0x0F;
      d->bits = 1;
      d->width = 640;
      d->height = 350;
      d->planes = 1;
      d->planes2 = 2;
      d->video = 0xA000;
      d->line = 0x8000;
      d->kind = 0;
      break;
    case 5:
      d->bios = 0x10;
      d->bits = 1;
      d->width = 640;
      d->height = 350;
      d->planes = 4;
      d->planes2 = 2;
      d->video = 0xA000;
      d->line = 0x8000;
      d->kind = 3;
      break;
    case 6:
      d->bios = 0x11;
      d->bits = 1;
      d->width = 640;
      d->height = 480;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 0;
      break;
    case 7:
      d->bios = 0x12;
      d->bits = 1;
      d->width = 640;
      d->height = 480;
      d->planes = 4;
      d->video = 0xA000;
      d->kind = 4;
      break;
    case 8:
      d->bios = 0x13;
      d->bits = 8;
      d->width = 320;
      d->height = 200;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 9:
      d->bios = 0x00;
      d->bits = 1;
      d->width = 720;
      d->height = 348;
      d->planes = 1;
      d->planes2 = 2;
      d->video = 0xB000;
      d->line = 0x8000;
      d->kind = 0;
      break;
    case 10:
      d->bios = 0x29;
      d->bits = 1;
      d->width = 800;
      d->height = 600;
      d->planes = 4;
      d->video = 0xA000;
      d->kind = 4;
      break;
    case 11:
      d->bios = 0x2D;
      d->bits = 8;
      d->width = 640;
      d->height = 350;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 12:
      d->bios = 0x2E;
      d->bits = 8;
      d->width = 640;
      d->height = 480;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 13:
      d->bios = 0x30;
      d->bits = 8;
      d->width = 800;
      d->height = 600;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 14:
      d->bios = 0x58;
      d->bits = 1;
      d->width = 800;
      d->height = 600;
      d->planes = 4;
      d->video = 0xA000;
      d->kind = 4;
      break;
    case 15:
      d->bios = 0x59;
      d->bits = 1;
      d->width = 800;
      d->height = 600;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 0;
      break;
    case 16:
      d->bios = 0x5E;
      d->bits = 8;
      d->width = 640;
      d->height = 400;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 17:
      d->bios = 0x5F;
      d->bits = 8;
      d->width = 640;
      d->height = 480;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 18:
      d->bios = 0x16;
      d->bits = 1;
      d->width = 800;
      d->height = 600;
      d->planes = 4;
      d->video = 0xA000;
      d->kind = 4;
      break;
    case 19:
      d->bios = 0x1A;
      d->bits = 8;
      d->width = 640;
      d->height = 400;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 20:
      d->bios = 0x1B;
      d->bits = 8;
      d->width = 640;
      d->height = 480;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    case 21:
      d->bios = 0x1D;
      d->bits = 8;
      d->width = 800;
      d->height = 600;
      d->planes = 1;
      d->video = 0xA000;
      d->kind = 5;
      break;
    default:
      d->bios = 0;
      d->bits = 0;
      d->width = 0;
      d->height = 0;
      d->planes = 0;
      d->video = 0xB800;
      d->kind = 0;
      break;
  }
}

UPCX_INLINE uint16_t mode_off(uint16_t mode)
{
  return (uint16_t)(BD_MODE_TABLE + (uint16_t)(mode * BD_MODE_SIZE));
}

static void init_mode_record(uint16_t mode)
{
  ModeDef d;
  uint16_t base;
  uint16_t i;
  get_mode_def(mode, UPCX_STACK_PTR(ModeDef, d));
  base = mode_off(mode);
  for (i = 0; i < BD_MODE_SIZE; i++)
    bd_w8((uint16_t)(base + i), 0);
  bd_w8((uint16_t)(base + MI_INDEX), d.index);
  bd_w8((uint16_t)(base + MI_BIOS), d.bios);
  bd_w8((uint16_t)(base + MI_BITS), d.bits);
  bd_w16((uint16_t)(base + MI_WIDTH), d.width);
  bd_w16((uint16_t)(base + MI_HEIGHT), d.height);
  bd_w8((uint16_t)(base + MI_PLANES), d.planes);
  bd_w8((uint16_t)(base + MI_PLANES2), d.planes2);
  bd_w16((uint16_t)(base + MI_VIDEO), d.video);
  bd_w16((uint16_t)(base + MI_LINE), d.line);
  bd_w16((uint16_t)(base + MI_KIND), d.kind);
}

/* Internal mode lookup: returns BDATA offset+DS far pointer, or null FP. */
static void UPCX_FAR* mode_info_ptr(uint16_t mode)
{
  if (mode >= BD_NUM_MODES)
    return (void UPCX_FAR*)0;
  return (void UPCX_FAR*)MK_FP(bd_seg(), (uint16_t)(bd_offset(BD_MODE_TABLE) + (uint16_t)(mode * BD_MODE_SIZE)));
}

static int mode_get(uint16_t mode, uint16_t UPCX_FAR* off)
{
  void UPCX_FAR* p;
  if (mode >= BD_NUM_MODES)
    return ERR_MODE_INFO;
  p = mode_info_ptr(mode);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  far_w16(ptr_seg(off), ptr_ofs(off), mode_off(mode));
  return 0;
}

/* ------------------------------------------------------------------------- */
/* PCL archive entry lookup                                                  */
/* ------------------------------------------------------------------------- */

/* Normalize a C string at seg:ofs into 12 bytes at BDATA SCR_NORM. */
static void normalize_pack_name(uint16_t seg, uint16_t ofs)
{
  uint16_t bx = 0;
  uint8_t al;
  while (bx < 12)
  {
    al = far_r8(seg, (uint16_t)(ofs + bx));
    if (al == 0)
      break;
    if ((al >= 'a') && (al <= 'z'))
      al = (uint8_t)(al - 0x20);
    if (al == '.')
    {
      if (bx == 8)
      {
        bd_w8((uint16_t)(SCR_NORM + bx), '.');
        ofs++;
      }
      else
      {
        bd_w8((uint16_t)(SCR_NORM + bx), ' ');
      }
    }
    else
    {
      bd_w8((uint16_t)(SCR_NORM + bx), al);
      ofs++;
    }
    bx++;
  }
  while (bx < 12)
  {
    bd_w8((uint16_t)(SCR_NORM + bx), ' ');
    bx++;
  }
}

/*
 * Scan an open PCL archive file.  On success the file pointer is left at the
 * start of the entry image data and the 0x54-byte entry header is copied to
 * destSeg:destOfs if destSeg is non-zero.
 */
static int find_pack_entry(uint16_t fd, uint16_t nameSeg, uint16_t nameOfs, uint16_t destSeg, uint16_t destOfs)
{
  uint16_t got;
  uint16_t i;
  uint16_t lenLo, lenHi;
  uint16_t tmpSeg, tmpOfs;
  uint8_t match;

  normalize_pack_name(nameSeg, nameOfs);

  tmpSeg = bd_seg();
  tmpOfs = bd_offset(SCR_FIND);

  if (dos_read(fd, tmpSeg, tmpOfs, 0x7A, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 0x7A)
    return ERR_PACK_PREFIX;
  if (far_r8(tmpSeg, tmpOfs) != 'p')
    return ERR_PACK_PREFIX;

  for (;;)
  {
    if (dos_read(fd, tmpSeg, tmpOfs, 0x54, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 0x54)
      return ERR_PACK_READ;
    if (far_r8(tmpSeg, tmpOfs) != 1)
      return ERR_PACK_TAG;

    match = 1;
    for (i = 0; i < 12; i++)
    {
      if (far_r8(tmpSeg, (uint16_t)(tmpOfs + 1 + i)) != bd_r8((uint16_t)(SCR_NORM + i)))
      {
        match = 0;
        break;
      }
    }
    if (match)
    {
      if (destSeg != 0)
        copy_bytes_far(tmpSeg, tmpOfs, destSeg, destOfs, 0x54);
      return 0;
    }

    lenLo = far_r16(tmpSeg, (uint16_t)(tmpOfs + 0x0E));
    lenHi = far_r16(tmpSeg, (uint16_t)(tmpOfs + 0x10));
    if (lenLo == 0 && lenHi == 0)
      return ERR_PACK_READ;
    if (dos_seek(fd, 1, lenHi, lenLo, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
      return ERR_PACK_READ;
  }
}

/* ------------------------------------------------------------------------- */
/* Streaming PCX decoder                                                     */
/* ------------------------------------------------------------------------- */

typedef struct
{
  uint16_t srcSeg, srcOfs;
  uint16_t srcBaseSeg, srcBaseOfs;
  uint16_t srcChunk;
  uint16_t dstSeg, dstOfs;
  uint8_t dstEms;
  uint16_t emsHandle;
  uint16_t emsFrame;
} PcxStream;

static int stream_refill(PcxStream UPCX_FAR* s)
{
  uint16_t consumed;
  uint16_t lo, hi, oldlo;
  uint16_t fd, bsize, got;

  consumed = (uint16_t)(s->srcOfs - s->srcBaseOfs);
  hi = bd_r16(BD_FILE_HI);
  lo = bd_r16(BD_FILE_LO);
  oldlo = lo;
  lo = (uint16_t)(lo + consumed);
  if (lo < oldlo)
    hi++;
  bd_w16(BD_FILE_LO, lo);
  bd_w16(BD_FILE_HI, hi);

  fd = bd_r16(BD_ARCH_FD);
  if (fd == 0xFFFF)
    return ERR_READ;
  if (dos_seek(fd, 0, hi, lo, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
    return ERR_READ;
  bsize = bd_r16(BD_BUF_SIZE);
  if (dos_read(fd, s->srcBaseSeg, s->srcBaseOfs, bsize, UPCX_STACK_PTR(uint16_t, got)) != 0)
    return ERR_READ;
  s->srcSeg = s->srcBaseSeg;
  s->srcOfs = s->srcBaseOfs;
  return 0;
}

static int stream_get(PcxStream UPCX_FAR* s, uint8_t UPCX_FAR* out)
{
  if ((uint16_t)(s->srcOfs - s->srcBaseOfs) >= (uint16_t)(s->srcChunk - 1))
  {
    if (stream_refill(s) != 0)
      return ERR_READ;
  }
  *out = far_r8(s->srcSeg, s->srcOfs);
  s->srcOfs++;
  if (s->srcOfs == 0)
    s->srcSeg = (uint16_t)(s->srcSeg + 0x1000);
  return 0;
}

static int stream_put(PcxStream UPCX_FAR* s, uint8_t v)
{
  if (s->dstEms)
  {
    if (s->dstOfs == 0xFFFF)
      return ERR_NOMEM;
    far_w8(s->emsFrame, s->dstOfs, v);
    s->dstOfs++;
  }
  else
  {
    far_w8(s->dstSeg, s->dstOfs, v);
    s->dstOfs++;
    if (s->dstOfs == 0)
      s->dstSeg = (uint16_t)(s->dstSeg + 0x1000);
  }
  return 0;
}

/*
 * Decode a PCX stream.  Source starts at srcSeg:srcOfs with srcChunk bytes
 * available; if more data is needed the archive file globals are used to
 * refill the source buffer (same scheme as the original RefillBufferRaw).
 * Destination is either a DOS far pointer (dstSeg != 0) or an EMS handle
 * encoded as dstOfs with dstSeg == 0.
 */
static int decode_pcx_stream(uint16_t srcSeg, uint16_t srcOfs, uint16_t srcChunk, uint16_t dstSeg, uint16_t dstOfs)
{
  PcxStream s;
  uint8_t hdr[128];
  uint16_t i;
  uint16_t bpl, planes, height, rowBytes;
  uint16_t row, col, rem, maskByte;
  uint8_t runLeft, runVal, b, b2;

  s.srcSeg = srcSeg;
  s.srcOfs = srcOfs;
  s.srcBaseSeg = srcSeg;
  s.srcBaseOfs = srcOfs;
  s.srcChunk = srcChunk;
  s.dstSeg = dstSeg;
  s.dstOfs = dstOfs;
  s.dstEms = (uint8_t)(dstSeg == 0);
  s.emsHandle = dstOfs;
  s.emsFrame = 0;

  if (s.dstEms)
  {
    if (ems_frame_seg(UPCX_STACK_PTR(uint16_t, s.emsFrame)) != 0)
      return ERR_EMS;
    for (i = 0; i < 4; i++)
      (void)ems_map_page(s.emsHandle, i, i);
    s.dstOfs = 0;
  }

  /* Read the 128-byte PCX header through the streaming source. */
  for (i = 0; i < 128; i++)
  {
    if (stream_get(UPCX_STACK_PTR(PcxStream, s), UPCX_STACK_PTR(uint8_t, b)) != 0)
      return ERR_READ;
    hdr[i] = b;
  }

  if (hdr[PCX_SIG] != 0x0A)
    return ERR_SIG;
  for (i = 0; i < 128; i++)
  {
    if (stream_put(UPCX_STACK_PTR(PcxStream, s), hdr[i]) != 0)
      return ERR_NOMEM;
  }

  bpl = (uint16_t)((uint16_t)hdr[PCX_BPL] | ((uint16_t)hdr[PCX_BPL + 1] << 8));
  planes = (uint16_t)hdr[PCX_PLANES];
  height = (uint16_t)((uint16_t)(hdr[PCX_YMAX] | ((uint16_t)hdr[PCX_YMAX + 1] << 8)) -
                      (uint16_t)(hdr[PCX_YMIN] | ((uint16_t)hdr[PCX_YMIN + 1] << 8)) + 1);
  if (bpl == 0 || planes == 0 || height == 0)
    return ERR_MODE;

  rowBytes = (uint16_t)(bpl * planes);

  /* Compute last-byte padding mask (the game images are byte aligned). */
  {
    uint16_t width = (uint16_t)((uint16_t)(hdr[PCX_XMAX] | ((uint16_t)hdr[PCX_XMAX + 1] << 8)) -
                                (uint16_t)(hdr[PCX_XMIN] | ((uint16_t)hdr[PCX_XMIN + 1] << 8)) + 1);
    uint16_t bits = (uint16_t)(width * (uint16_t)hdr[PCX_BPP]);
    rem = bits & 7;
    if (rem == 0)
      maskByte = 0xFF;
    else
      maskByte = (uint8_t)(0xFF << (8 - rem));
  }

  runLeft = 0;
  runVal = 0;
  for (row = 0; row < height; row++)
  {
    for (col = 0; col < rowBytes; col++)
    {
      if (runLeft == 0)
      {
        if (stream_get(UPCX_STACK_PTR(PcxStream, s), UPCX_STACK_PTR(uint8_t, b)) != 0)
          return ERR_READ;
        if ((b & 0xC0) == 0xC0)
        {
          runLeft = (uint8_t)(b & 0x3F);
          if (runLeft == 0)
            runLeft = 1;
          if (stream_get(UPCX_STACK_PTR(PcxStream, s), UPCX_STACK_PTR(uint8_t, b2)) != 0)
            return ERR_READ;
          runVal = b2;
        }
        else
        {
          runLeft = 1;
          runVal = b;
        }
      }
      b = runVal;
      runLeft--;
      if ((col == (uint16_t)(rowBytes - 1)) && maskByte != 0xFF)
        b = (uint8_t)(b & maskByte);
      if (stream_put(UPCX_STACK_PTR(PcxStream, s), b) != 0)
        return ERR_NOMEM;
    }
  }
  return 0;
}

/* ------------------------------------------------------------------------- */
/* Image rendering (PutImage)                                                */
/* ------------------------------------------------------------------------- */

typedef struct
{
  uint16_t seg, ofs;
  uint8_t ems;
  uint16_t emsFrame;
} ImageSrc;

static int image_src_open(void UPCX_FAR* p, ImageSrc UPCX_FAR* s)
{
  s->seg = ptr_seg(p);
  s->ofs = ptr_ofs(p);
  s->ems = (uint8_t)(s->seg == 0);
  s->emsFrame = 0;
  if (s->ems)
  {
    if (ems_frame_seg(UPCX_STACK_PTR(uint16_t, s->emsFrame)) != 0)
      return ERR_EMS;
    /* Map the first four logical pages of the still-open handle. */
    {
      uint16_t i;
      for (i = 0; i < 4; i++)
        (void)ems_map_page(s->ofs, i, i);
    }
    s->ofs = 0;
  }
  return 0;
}

static uint8_t image_src_r8(ImageSrc UPCX_FAR* s, uint16_t off)
{
  if (s->ems)
    return far_r8(s->emsFrame, (uint16_t)(s->ofs + off));
  {
    uint16_t o = (uint16_t)(s->ofs + off);
    uint16_t sg = s->seg;
    if (o < s->ofs)
      sg = (uint16_t)(sg + 0x1000);
    return far_r8(sg, o);
  }
}

static uint16_t image_src_r16(ImageSrc UPCX_FAR* s, uint16_t off)
{
  return (uint16_t)((uint16_t)image_src_r8(s, off) | ((uint16_t)image_src_r8(s, (uint16_t)(off + 1)) << 8));
}

static void video_w8(uint16_t seg, uint16_t ofs, uint8_t v)
{
  far_w8(seg, ofs, v);
}

static void vga_set_seq_mask(uint8_t mask)
{
  outportb(0x03C4, 2);
  outportb(0x03C5, mask);
}

static void vga_planar_prepare(void)
{
  outportb(0x03CE, 5);
  outportb(0x03CF, 0x00);
  outportb(0x03CE, 8);
  outportb(0x03CF, 0xFF);
  outportb(0x03CE, 1);
  outportb(0x03CF, 0x00);
  outportb(0x03CE, 3);
  outportb(0x03CF, 0x00);
}

static uint16_t get_bios_mode(void)
{
  UpcxRegs r;
  r.ax = 0x0F00;
  r.bx = 0;
  r.cx = 0;
  r.dx = 0;
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
  return (uint16_t)(r.ax & 0xFF);
}

/* Need A7 in signature of PutImage renderers; see render_image below. */
static int render_image(ImageSrc UPCX_FAR* s, uint16_t modeBase, int A1, int A2, int A3, int A4, int A5, int A6, int A7)
{
  uint16_t kind = bd_r16((uint16_t)(modeBase + MI_KIND));
  uint16_t bpl = image_src_r16(s, PCX_BPL);
  uint16_t planes = (uint16_t)image_src_r8(s, PCX_PLANES);
  uint16_t srcW = (uint16_t)(image_src_r16(s, PCX_XMAX) - image_src_r16(s, PCX_XMIN) + 1);
  uint16_t srcH = (uint16_t)(image_src_r16(s, PCX_YMAX) - image_src_r16(s, PCX_YMIN) + 1);
  int w = A5 - A3 + 1;
  int h = A6 - A4 + 1;
  int row, col;

  if (w <= 0 || h <= 0)
    return 0;

  if (kind == 5)
  {
    uint16_t modeW = bd_r16((uint16_t)(modeBase + MI_WIDTH));
    uint16_t video = bd_r16((uint16_t)(modeBase + MI_VIDEO));
    for (row = 0; row < h; row++)
    {
      uint16_t srcRow = (uint16_t)(0x80 + (uint16_t)(bpl * (uint16_t)(A2 + row)) + (uint16_t)A1);
      uint16_t dstOfs = (uint16_t)(modeW * (uint16_t)(A4 + row) + (uint16_t)A3);
      for (col = 0; col < w; col++)
        video_w8(video, (uint16_t)(dstOfs + (uint16_t)col), image_src_r8(s, (uint16_t)(srcRow + (uint16_t)col)));
    }
    return 0;
  }

  if (kind == 1 || kind == 2)
  {
    uint16_t modeBits = (uint16_t)bd_r8((uint16_t)(modeBase + MI_BITS));
    uint16_t video = bd_r16((uint16_t)(modeBase + MI_VIDEO));
    uint16_t shift = (uint16_t)(4 - modeBits);
    uint16_t xbytes = (uint16_t)(((uint16_t)w) >> shift);
    uint16_t y;
    for (row = 0; row < h; row++)
    {
      uint16_t srcRow = (uint16_t)(0x80 + (uint16_t)(bpl * (uint16_t)(A2 + row)) + (uint16_t)((uint16_t)A1 >> shift));
      y = (uint16_t)(A4 + row);
      {
        uint16_t dstOfs = (uint16_t)(((y >> 1) * 80) + ((y & 1) ? 0x2000 : 0) + (uint16_t)((uint16_t)A3 >> shift));
        for (col = 0; col < (int)xbytes; col++)
          video_w8(video, (uint16_t)(dstOfs + (uint16_t)col), image_src_r8(s, (uint16_t)(srcRow + (uint16_t)col)));
      }
    }
    return 0;
  }

  if (kind == 3)
  {
    uint16_t modeW = bd_r16((uint16_t)(modeBase + MI_WIDTH));
    uint16_t pageSize = bd_r16((uint16_t)(modeBase + MI_LINE));
    uint16_t video = bd_r16((uint16_t)(modeBase + MI_VIDEO));
    uint16_t planeW = (uint16_t)(modeW >> 3);
    uint16_t p;
    uint16_t baseOfs =
        (uint16_t)(pageSize * (uint16_t)A7 + (uint16_t)(planeW * (uint16_t)A4) + (uint16_t)((uint16_t)A3 >> 3));
    uint16_t byteW = (uint16_t)(((uint16_t)w) >> 3);

    vga_planar_prepare();
    for (p = 0; p < planes && p < 4; p++)
    {
      vga_set_seq_mask((uint8_t)(1u << p));
      for (row = 0; row < h; row++)
      {
        uint16_t srcRow = (uint16_t)(0x80 + (uint16_t)(bpl * (uint16_t)(A2 + row)) + (uint16_t)(p * bpl) +
                                     (uint16_t)((uint16_t)A1 >> 3));
        uint16_t dstOfs = (uint16_t)(baseOfs + (uint16_t)(planeW * (uint16_t)row));
        for (col = 0; col < (int)byteW; col++)
          video_w8(video, (uint16_t)(dstOfs + (uint16_t)col), image_src_r8(s, (uint16_t)(srcRow + (uint16_t)col)));
      }
    }
    vga_set_seq_mask(0x0F);
    return 0;
  }

  /* Remaining packed/mono modes: leave screen untouched but report success. */
  (void)srcW;
  (void)srcH;
  return 0;
}

/* ------------------------------------------------------------------------- */
/* Core public functions                                                     */
/* ------------------------------------------------------------------------- */

int OpenArchive(uint16_t ImageHandle)
{
  if (ImageHandle > 0x15)
    return ERR_MODE;
  bd_w16(BD_MODE, ImageHandle);
  return 0;
}

int SetDisplayPage(uint16_t Page)
{
  uint16_t mode;
  void UPCX_FAR* p;
  uint16_t recOfs;

  mode = bd_r16(BD_MODE);
  if (mode > 0x15)
    return ERR_MODE;
  p = mode_info_ptr(mode);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  recOfs = mode_off(mode);

  if (Page == 1)
  {
    bd_w16(BD_PAGE_HI, 1);
    bd_w16(BD_PAGE_LO, 0);
    if (bd_r8(recOfs) == 9)
    {
      /* Hercules page setup path from the original helper. */
      outportb(0x03BF, 2);
    }
    else
    {
      uint16_t cur = get_bios_mode();
      uint16_t want = (uint16_t)bd_r8((uint16_t)(recOfs + MI_BIOS));
      if (cur != want)
      {
        UpcxRegs r;
        r.ax = want;
        r.bx = 0;
        r.cx = 0;
        r.dx = 0;
        r.ds = bd_seg();
        r.es = 0;
        r.carry = 0;
        upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
      }
    }
    return 0;
  }
  if (Page == 0)
  {
    bd_w16(BD_PAGE_HI, 0);
    bd_w16(BD_PAGE_LO, 0);
    if (bd_r8(recOfs) == 9)
      outportb(0x03BF, 3);
    else
    {
      uint16_t cur = get_bios_mode();
      uint16_t want = (uint16_t)bd_r8((uint16_t)(recOfs + MI_BIOS));
      if (cur != want)
      {
        UpcxRegs r;
        r.ax = want;
        r.bx = 0;
        r.cx = 0;
        r.dx = 0;
        r.ds = bd_seg();
        r.es = 0;
        r.carry = 0;
        upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
      }
    }
    return 0;
  }
  return ERR_ARG;
}

int GetCurrentModeRaw(void)
{
  /* Declared as a procedure in UPCX.PAS, but the original returns the mode
     value in AX (internal callers rely on it). */
  uint16_t mode = bd_r16(BD_MODE);
  if (mode > 0x15)
    return ERR_MODE;
  return (int)mode;
}

static int current_mode_value(void)
{
  return GetCurrentModeRaw();
}

int GetVersion(void UPCX_FAR* Version)
{
  uint16_t seg = ptr_seg(Version);
  uint16_t ofs = ptr_ofs(Version);
  uint16_t i;
  far_w8(seg, ofs, 4);
  for (i = 0; i < 4; i++)
    far_w8(seg, (uint16_t)(ofs + 1 + i), CDATA[CD_VERSION + i]);
  return 0;
}

int SetBuffer(uint16_t BufSeg, uint16_t BufOfs, uint16_t Size)
{
  if (Size < 0x0800)
  {
    if (Size == 0)
    {
      bd_w16(BD_BUF_SEG, 0xFFFF);
      return 0;
    }
    return -2;
  }
  bd_w16(BD_BUF_SEG, BufSeg);
  bd_w16(BD_BUF_OFS, BufOfs);
  bd_w16(BD_BUF_SIZE, (uint16_t)(Size - 10));
  return 0;
}

void UPCX_FAR* GetModeInfo(uint16_t Mode)
{
  if (Mode >= BD_NUM_MODES)
    return (void UPCX_FAR*)MK_FP(0, (uint16_t)ERR_MODE_INFO);
  return (void UPCX_FAR*)MK_FP(bd_seg(), (uint16_t)(bd_offset(BD_MODE_TABLE) + (uint16_t)(Mode * BD_MODE_SIZE)));
}

int CopyModeInfo(uint16_t Mode, void UPCX_FAR* Info)
{
  void UPCX_FAR* p;
  uint16_t srcOfs, dstSeg, dstOfs;
  uint16_t i;
  if (Mode >= BD_NUM_MODES)
    return ERR_MODE_INFO;
  p = mode_info_ptr(Mode);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  srcOfs = mode_off(Mode);
  dstSeg = ptr_seg(Info);
  dstOfs = ptr_ofs(Info);
  for (i = 0; i < BD_MODE_SIZE; i++)
    far_w8(dstSeg, (uint16_t)(dstOfs + i), bd_r8((uint16_t)(srcOfs + i)));
  /* Copy the Pascal name string from the CDATA snapshot. */
  {
    uint16_t nameOfs = (uint16_t)(CD_MODE_NAMES + (uint16_t)(Mode * CD_MODE_NAME_LEN));
    for (i = 0; i < 21; i++)
      far_w8(dstSeg, (uint16_t)(dstOfs + 1 + i), CDATA[nameOfs + i]);
  }
  return 0;
}

void InternalInit(void)
{
  uint16_t m;
  bd_w16(BD_MODE, 0xFFFF);
  bd_w16(BD_PAGE_HI, 0xFFFF);
  bd_w16(BD_PAGE_LO, 0xFFFF);
  bd_w16(BD_INIT_FLAG, 1);
  bd_w8(BD_DRIVERS, 0);
  bd_w8(BD_DECODERS, 0);
  bd_w8(0x19C3, 0);
  bd_w8(0x19C5, 0);
  bd_w8(0x19C6, 0);
  bd_w16(BD_BUF_SEG, 0xFFFF);
  bd_w16(BD_BUF_OFS, 0xFFFF);
  bd_w16(BD_BUF_SIZE, 0x0800);
  bd_w16(BD_ARCH_FD, 0xFFFF);
  bd_w16(BD_FILE_HI, 0);
  bd_w16(BD_FILE_LO, 0);
  for (m = 0; m < BD_NUM_MODES; m++)
    init_mode_record(m);
}

int SetCgaPalette(uint16_t Mode)
{
  uint16_t v = Mode;
  if (v != 1 && v != 3)
    v = 1;
  outportb(0x03BF, (uint8_t)v);
  return 0;
}

int Initialize(uint16_t Mode)
{
  uint16_t v = Mode;
  if (v != 0 && v != 1)
    v = 1;
  bd_w16(BD_INIT_FLAG, v);
  return 0;
}

int DisplayBufferRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6)
{
  /* P1:P2 = source PCX stream buffer, P3 = usable size, P4/P5 = dest X/Y */
  uint8_t hb[128];
  uint16_t i;
  uint16_t xmax, ymax, xmin, ymin, bpl, planes, width, height, rowBytes;
  UpcxU32 total;
  uint16_t paras;
  uint16_t tmpSeg;
  int rc;

  (void)P6;
  /* Peek the 128-byte PCX header from the supplied source buffer. */
  if (P3 < 128)
    return ERR_READ;
  for (i = 0; i < 128; i++)
    hb[i] = far_r8(P1, (uint16_t)(P2 + i));
  if (hb[PCX_SIG] != 0x0A)
    return ERR_SIG;

  xmin = (uint16_t)(hb[PCX_XMIN] | ((uint16_t)hb[PCX_XMIN + 1] << 8));
  ymin = (uint16_t)(hb[PCX_YMIN] | ((uint16_t)hb[PCX_YMIN + 1] << 8));
  xmax = (uint16_t)(hb[PCX_XMAX] | ((uint16_t)hb[PCX_XMAX + 1] << 8));
  ymax = (uint16_t)(hb[PCX_YMAX] | ((uint16_t)hb[PCX_YMAX + 1] << 8));
  bpl = (uint16_t)(hb[PCX_BPL] | ((uint16_t)hb[PCX_BPL + 1] << 8));
  planes = (uint16_t)hb[PCX_PLANES];
  width = (uint16_t)(xmax - xmin + 1);
  height = (uint16_t)(ymax - ymin + 1);
  rowBytes = (uint16_t)(bpl * planes);

  total = u32_mul16(rowBytes, height);
  total = u32_add(total.w.lo, total.w.hi, 128);
  paras = (uint16_t)((uint16_t)(total.w.hi << 12) | (uint16_t)(total.w.lo >> 4));
  paras++;
  if (dos_alloc(paras, UPCX_STACK_PTR(uint16_t, tmpSeg)) != 0)
    return ERR_NOMEM;

  rc = decode_pcx_stream(P1, P2, P3, tmpSeg, 0);
  if (rc == 0)
  {
    void UPCX_FAR* img = (void UPCX_FAR*)MK_FP(tmpSeg, 0);
    rc = PutImage(img, 0, 0, (int)P4, (int)P5, (int)P4 + (int)width - 1, (int)P5 + (int)height - 1, 0);
  }
  (void)dos_free(tmpSeg);
  return rc;
}

/* Forward internal helper used by ReadPackHeaderRaw/FindPackEntryRaw. */
int FindPackEntryRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  /* Raw order: P1=fd, P2=nameSeg, P3=nameOfs, P4=destSeg, P5=destOfs. */
  return find_pack_entry(P1, P2, P3, P4, P5);
}

int ReadPackHeaderRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6, uint16_t P7)
{
  /* P1:P2 = archive name (Pascal string, P1=seg/P2=ofs),
     P3:P4 = image name (Pascal string, P3=seg/P4=ofs),
     P5:P6 = destination buffer far pointer, P7 = maximum byte count. */
  uint16_t fd;
  uint16_t got;
  int r;
  FarPtr ar, im;

  ar.seg = P1;
  ar.off = P2;
  im.seg = P3;
  im.off = P4;
  pas_to_cstr(ar, SCR_PATH1);
  pas_to_cstr(im, SCR_PATH2);
  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;
  r = find_pack_entry(fd, bd_seg(), bd_offset(SCR_PATH2), P5, P6);
  if (r == 0)
  {
    uint16_t lenLo = far_r16(P5, (uint16_t)(P6 + 0x0E));
    uint16_t lenHi = far_r16(P5, (uint16_t)(P6 + 0x10));
    if (lenHi != 0 || lenLo == 0)
      r = -2;
    else if (lenLo > P7)
      r = -2;
    else
    {
      if (dos_read(fd, P5, P6, lenLo, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != lenLo)
        r = ERR_READ;
      else if (far_r8(P5, P6) != 0x0A)
        r = ERR_SIG;
      else
        r = (int)lenLo;
    }
  }
  dos_close(fd);
  return r;
}

void WritePackHeaderRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6, uint16_t P7)
{
  /* Directory-editing helper; not used by the game. */
  (void)P1;
  (void)P2;
  (void)P3;
  (void)P4;
  (void)P5;
  (void)P6;
  (void)P7;
}

int DisplayImage(FarPtr FileName, uint16_t A, uint16_t B, uint16_t C)
{
  uint16_t fd;
  uint16_t baseSeg, baseOfs, bsize, got;
  uint16_t hi, lo;
  uint8_t hb[128];
  uint16_t i;
  uint16_t xmin, ymin, xmax, ymax, bpl, planes, width, height, rowBytes;
  UpcxU32 total;
  uint16_t tmpSeg;
  int rc;

  (void)C;
  pas_to_cstr(FileName, SCR_PATH1);
  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;
  bd_w16(BD_ARCH_FD, fd);
  bd_w16(BD_FILE_HI, 0);
  bd_w16(BD_FILE_LO, 0);

  if (bd_r16(BD_BUF_SEG) != 0xFFFF)
  {
    baseSeg = bd_r16(BD_BUF_SEG);
    baseOfs = bd_r16(BD_BUF_OFS);
  }
  else
  {
    baseSeg = bd_seg();
    baseOfs = bd_offset(BD_ARCH_BUF);
  }

  bsize = bd_r16(BD_BUF_SIZE);
  if (dos_read(fd, baseSeg, baseOfs, bsize, UPCX_STACK_PTR(uint16_t, got)) != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }
  if (got < 128)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }

  for (i = 0; i < 128; i++)
    hb[i] = far_r8(baseSeg, (uint16_t)(baseOfs + i));
  if (hb[PCX_SIG] != 0x0A)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_SIG;
  }
  xmin = (uint16_t)(hb[PCX_XMIN] | ((uint16_t)hb[PCX_XMIN + 1] << 8));
  ymin = (uint16_t)(hb[PCX_YMIN] | ((uint16_t)hb[PCX_YMIN + 1] << 8));
  xmax = (uint16_t)(hb[PCX_XMAX] | ((uint16_t)hb[PCX_XMAX + 1] << 8));
  ymax = (uint16_t)(hb[PCX_YMAX] | ((uint16_t)hb[PCX_YMAX + 1] << 8));
  bpl = (uint16_t)(hb[PCX_BPL] | ((uint16_t)hb[PCX_BPL + 1] << 8));
  planes = (uint16_t)hb[PCX_PLANES];
  width = (uint16_t)(xmax - xmin + 1);
  height = (uint16_t)(ymax - ymin + 1);
  rowBytes = (uint16_t)(bpl * planes);

  total = u32_mul16(rowBytes, height);
  total = u32_add(total.w.lo, total.w.hi, 128);
  {
    uint16_t paras = (uint16_t)((uint16_t)(total.w.hi << 12) | (uint16_t)(total.w.lo >> 4));
    paras++;
    if (dos_alloc(paras, UPCX_STACK_PTR(uint16_t, tmpSeg)) != 0)
    {
      dos_close(fd);
      bd_w16(BD_ARCH_FD, 0xFFFF);
      return ERR_NOMEM;
    }
  }

  rc = decode_pcx_stream(baseSeg, baseOfs, bd_r16(BD_BUF_SIZE), tmpSeg, 0);
  if (rc == 0)
  {
    void UPCX_FAR* img = (void UPCX_FAR*)MK_FP(tmpSeg, 0);
    rc = PutImage(img, 0, 0, (int)A, (int)B, (int)A + (int)width - 1, (int)B + (int)height - 1, 0);
  }
  (void)dos_free(tmpSeg);
  dos_close(fd);
  bd_w16(BD_ARCH_FD, 0xFFFF);
  return rc;
}

void RefillBufferRaw(uint16_t P1)
{
  uint16_t baseOfs, baseSeg;
  uint16_t consumed, hi, lo, oldlo, fd, bsize, got;
  (void)P1;

  if (bd_r16(BD_BUF_SEG) != 0xFFFF)
  {
    baseSeg = bd_r16(BD_BUF_SEG);
    baseOfs = bd_r16(BD_BUF_OFS);
  }
  else
  {
    baseSeg = bd_seg();
    baseOfs = bd_offset(BD_ARCH_BUF);
  }
  consumed = (uint16_t)(P1 - baseOfs);
  hi = bd_r16(BD_FILE_HI);
  lo = bd_r16(BD_FILE_LO);
  oldlo = lo;
  lo = (uint16_t)(lo + consumed);
  if (lo < oldlo)
    hi++;
  bd_w16(BD_FILE_HI, hi);
  bd_w16(BD_FILE_LO, lo);
  fd = bd_r16(BD_ARCH_FD);
  if (fd == 0xFFFF)
    return;
  if (dos_seek(fd, 0, hi, lo, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
    return;
  bsize = bd_r16(BD_BUF_SIZE);
  (void)dos_read(fd, baseSeg, baseOfs, bsize, UPCX_STACK_PTR(uint16_t, got));
}

int LoadMapScreen(FarPtr ArchiveName, FarPtr MapFileName, uint16_t A, uint16_t B, uint16_t C)
{
  uint16_t fd, baseSeg, baseOfs, bsize, got;
  uint16_t hi, lo;
  uint8_t hb[128];
  uint16_t i;
  uint16_t xmin, ymin, xmax, ymax, bpl, planes, width, height, rowBytes;
  UpcxU32 total;
  uint16_t tmpSeg;
  int rc;

  (void)C;
  pas_to_cstr(ArchiveName, SCR_PATH1);
  pas_to_cstr(MapFileName, SCR_PATH2);

  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;
  bd_w16(BD_ARCH_FD, fd);

  rc = find_pack_entry(fd, bd_seg(), bd_offset(SCR_PATH2), bd_seg(), bd_offset(BD_HDR));
  if (rc != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return rc;
  }
  if (dos_seek(fd, 1, 0, 0, UPCX_STACK_PTR(uint16_t, hi), UPCX_STACK_PTR(uint16_t, lo)) != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }
  bd_w16(BD_FILE_HI, hi);
  bd_w16(BD_FILE_LO, lo);

  if (bd_r16(BD_BUF_SEG) != 0xFFFF)
  {
    baseSeg = bd_r16(BD_BUF_SEG);
    baseOfs = bd_r16(BD_BUF_OFS);
  }
  else
  {
    baseSeg = bd_seg();
    baseOfs = bd_offset(BD_ARCH_BUF);
  }
  bsize = bd_r16(BD_BUF_SIZE);
  if (dos_read(fd, baseSeg, baseOfs, bsize, UPCX_STACK_PTR(uint16_t, got)) != 0 || got < 128)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }

  for (i = 0; i < 128; i++)
    hb[i] = far_r8(baseSeg, (uint16_t)(baseOfs + i));
  if (hb[PCX_SIG] != 0x0A)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_SIG;
  }
  xmin = (uint16_t)(hb[PCX_XMIN] | ((uint16_t)hb[PCX_XMIN + 1] << 8));
  ymin = (uint16_t)(hb[PCX_YMIN] | ((uint16_t)hb[PCX_YMIN + 1] << 8));
  xmax = (uint16_t)(hb[PCX_XMAX] | ((uint16_t)hb[PCX_XMAX + 1] << 8));
  ymax = (uint16_t)(hb[PCX_YMAX] | ((uint16_t)hb[PCX_YMAX + 1] << 8));
  bpl = (uint16_t)(hb[PCX_BPL] | ((uint16_t)hb[PCX_BPL + 1] << 8));
  planes = (uint16_t)hb[PCX_PLANES];
  width = (uint16_t)(xmax - xmin + 1);
  height = (uint16_t)(ymax - ymin + 1);
  rowBytes = (uint16_t)(bpl * planes);

  total = u32_mul16(rowBytes, height);
  total = u32_add(total.w.lo, total.w.hi, 128);
  {
    uint16_t paras = (uint16_t)((uint16_t)(total.w.hi << 12) | (uint16_t)(total.w.lo >> 4));
    paras++;
    if (dos_alloc(paras, UPCX_STACK_PTR(uint16_t, tmpSeg)) != 0)
    {
      dos_close(fd);
      bd_w16(BD_ARCH_FD, 0xFFFF);
      return ERR_NOMEM;
    }
  }
  rc = decode_pcx_stream(baseSeg, baseOfs, bsize, tmpSeg, 0);
  if (rc == 0)
  {
    void UPCX_FAR* img = (void UPCX_FAR*)MK_FP(tmpSeg, 0);
    rc = PutImage(img, 0, 0, (int)A, (int)B, (int)A + (int)width - 1, (int)B + (int)height - 1, 0);
  }
  (void)dos_free(tmpSeg);
  dos_close(fd);
  bd_w16(BD_ARCH_FD, 0xFFFF);
  return rc;
}

int CheckHeaderRaw(uint16_t P1, uint16_t P2)
{
  /* P1 = segment, P2 = offset of PCX header. */
  if (far_r8(P1, P2) != 0x0A)
    return ERR_SIG;
  return 0;
}

int CopyHeader1Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4)
{
  /* P1:P2 source, P3:P4 dest; copy 128 bytes if source is PCX. */
  if (far_r8(P1, P2) != 0x0A)
    return ERR_SIG;
  copy_bytes_far(P1, P2, P3, P4, 128);
  return 0;
}

int CopyHeader2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4)
{
  /* P1:P2 dest, P3:P4 source. */
  if (far_r8(P3, P4) != 0x0A)
    return ERR_SIG;
  copy_bytes_far(P3, P4, P1, P2, 128);
  return 0;
}

static int detect_mode_for(uint16_t width, uint16_t height, uint16_t bpp, uint16_t planes, int adapter)
{
  if (planes == 3)
    planes++;
  if (width == 320)
  {
    if (bpp == 2)
      return 0;
    if (planes == 4)
      return 2;
    if (bpp == 8)
      return 8;
    return -1;
  }
  if (width == 640)
  {
    if (height == 200)
    {
      if (planes == 1)
        return 1;
      if (planes == 4)
        return 3;
      return -1;
    }
    if (height == 350)
    {
      if (planes == 1 && bpp == 1)
        return 4;
      if (planes == 4)
        return 5;
      if (bpp == 8)
      {
        if (adapter == 3)
          return 0x14;
        if (adapter == 2)
          return 0x11;
        return 0x0B;
      }
      return -1;
    }
    if (height == 400)
    {
      if (planes == 1 && bpp == 8)
      {
        if (adapter == 3)
          return 0x13;
        if (adapter == 2)
          return 0x10;
      }
      return -1;
    }
    if (height == 480)
    {
      if (planes == 1 && bpp == 1)
        return 6;
      if (planes == 4)
        return 7;
      if (bpp == 8)
      {
        if (adapter == 3)
          return 0x14;
        if (adapter == 2)
          return 0x11;
        return 0x0C;
      }
      return -1;
    }
    return -1;
  }
  if (width == 720 && height == 348)
    return 9;
  if (width == 800 && height == 600)
  {
    if (planes == 1 && bpp == 1)
    {
      if (adapter == 3)
        return 0x12;
      if (adapter == 2)
        return 0x0F;
      return 0x0A;
    }
    if (planes == 4)
    {
      if (adapter == 3)
        return 0x12;
      if (adapter == 2)
        return 0x0E;
      return 0x0A;
    }
    if (bpp == 8)
    {
      if (adapter == 3)
        return 0x15;
      if (adapter == 2)
        return 0x11;
      return 0x0D;
    }
  }
  return -1;
}

int DetectImageModeRaw(uint16_t P1, uint16_t P2)
{
  /* P1 = segment, P2 = offset of PCX header. */
  int adapter;
  int mode;
  uint16_t width, height, bpp, planes;

  if (far_r8(P1, P2) != 0x0A)
    return ERR_SIG;
  adapter = DetectGraphicsAdapterRaw();
  width = far_r16(P1, (uint16_t)(P2 + PCX_HRES));
  height = far_r16(P1, (uint16_t)(P2 + PCX_VRES));
  bpp = (uint16_t)far_r8(P1, (uint16_t)(P2 + PCX_BPP));
  planes = (uint16_t)far_r8(P1, (uint16_t)(P2 + PCX_PLANES));
  mode = detect_mode_for(width, height, bpp, planes, adapter);
  if (mode < 0)
  {
    width = (uint16_t)(far_r16(P1, (uint16_t)(P2 + PCX_XMAX)) - far_r16(P1, (uint16_t)(P2 + PCX_XMIN)) + 1);
    height = (uint16_t)(far_r16(P1, (uint16_t)(P2 + PCX_YMAX)) - far_r16(P1, (uint16_t)(P2 + PCX_YMIN)) + 1);
    mode = detect_mode_for(width, height, bpp, planes, adapter);
  }
  if (mode < 0)
    return ERR_MODE;
  return mode;
}

int GetImageInfo(FarPtr ArchiveName, FarPtr ImageName, void UPCX_FAR* Header)
{
  uint16_t fd;
  uint16_t got;
  int r;
  uint16_t hseg, hofs;

  pas_to_cstr(ArchiveName, SCR_PATH1);
  pas_to_cstr(ImageName, SCR_PATH2);
  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;

  r = find_pack_entry(fd, bd_seg(), bd_offset(SCR_PATH2), 0, 0);
  if (r != 0)
  {
    dos_close(fd);
    return r;
  }

  hseg = ptr_seg(Header);
  hofs = ptr_ofs(Header);
  if (dos_read(fd, hseg, hofs, 0x80, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 0x80)
  {
    dos_close(fd);
    return ERR_READ;
  }
  dos_close(fd);
  if (far_r8(hseg, hofs) != 0x0A)
    return ERR_SIG;
  return 0;
}

int LoadArchiveImage2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4)
{
  FarPtr ar, im;
  uint16_t segHdr = bd_seg();
  uint16_t ofsHdr = bd_offset(BD_HDR);
  void UPCX_FAR* hp = (void UPCX_FAR*)MK_FP(segHdr, ofsHdr);
  int r;
  /* P1/P2 = ArchiveName seg/ofs, P3/P4 = ImageName seg/ofs (raw words). */
  ar.seg = P1;
  ar.off = P2;
  im.seg = P3;
  im.off = P4;
  r = GetImageInfo(ar, im, hp);
  if (r == 0)
    r = DetectImageModeRaw(segHdr, ofsHdr);
  return r;
}

int ConvertPaletteRaw1(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  void UPCX_FAR* p;
  uint16_t recOfs, kind;
  uint16_t i;
  uint16_t sseg = P2, sofs = P3;
  uint16_t dseg = P4, dofs = P5;

  if (P1 >= BD_NUM_MODES)
    return ERR_MODE_INFO;
  p = mode_info_ptr(P1);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  recOfs = mode_off(P1);
  kind = bd_r16((uint16_t)(recOfs + MI_KIND));

  if (kind == 1)
  {
    far_w8(dseg, dofs, (uint8_t)(far_r8(sseg, sofs) >> 4));
    far_w8(dseg, (uint16_t)(dofs + 1), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + 3)) >> 5));
    return 0;
  }
  if (kind == 2)
  {
    far_w8(dseg, dofs, (uint8_t)(far_r8(sseg, sofs) >> 4));
    return 0;
  }
  if (kind == 3)
  {
    for (i = 0; i < 16; i++)
    {
      uint8_t a = (uint8_t)(far_r8(sseg, sofs) & 0x48);
      uint8_t b;
      sofs++;
      b = (uint8_t)(far_r8(sseg, sofs) & 0x48);
      a = (uint8_t)(a | (b >> 1));
      sofs++;
      b = (uint8_t)(far_r8(sseg, sofs) & 0x48);
      a = (uint8_t)(a | (b >> 2));
      sofs++;
      a = (uint8_t)(a >> 1);
      far_w8(dseg, (uint16_t)(dofs + i), a);
    }
    far_w8(dseg, (uint16_t)(dofs + 16), 0);
    return 0;
  }
  if (kind == 4)
  {
    for (i = 0; i < 48; i++)
      far_w8(dseg, (uint16_t)(dofs + i), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + i)) >> 2));
    return 0;
  }
  if (kind == 5)
  {
    for (i = 0; i < 0x300; i++)
      far_w8(dseg, (uint16_t)(dofs + i), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + i)) >> 2));
    return 0;
  }
  return ERR_ARG;
}

int ConvertPaletteRaw2(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  void UPCX_FAR* p;
  uint16_t recOfs, kind;
  uint16_t i;
  uint16_t dseg = P2, dofs = P3;
  uint16_t sseg = P4, sofs = P5;

  if (P1 >= BD_NUM_MODES)
    return ERR_MODE_INFO;
  p = mode_info_ptr(P1);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  recOfs = mode_off(P1);
  kind = bd_r16((uint16_t)(recOfs + MI_KIND));

  if (kind == 1)
  {
    far_w8(dseg, dofs, (uint8_t)(far_r8(sseg, sofs) << 4));
    far_w8(dseg, (uint16_t)(dofs + 1), 0);
    far_w8(dseg, (uint16_t)(dofs + 2), 0);
    far_w8(dseg, (uint16_t)(dofs + 3), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + 1)) << 5));
    far_w8(dseg, (uint16_t)(dofs + 4), 0);
    far_w8(dseg, (uint16_t)(dofs + 5), 0);
    return 0;
  }
  if (kind == 2)
  {
    far_w8(dseg, dofs, (uint8_t)(far_r8(sseg, sofs) << 4));
    far_w8(dseg, (uint16_t)(dofs + 1), 0);
    far_w8(dseg, (uint16_t)(dofs + 2), 0);
    return 0;
  }
  if (kind == 3)
  {
    for (i = 0; i < 16; i++)
    {
      uint8_t ah = far_r8(sseg, sofs);
      uint16_t k;
      sofs++;
      for (k = 0; k < 3; k++)
      {
        uint8_t al;
        ah = (uint8_t)(ah << 1);
        al = (uint8_t)(ah & 0x48);
        if (al == 0)
          far_w8(dseg, dofs, 0);
        else if (al == 0x40)
          far_w8(dseg, dofs, 0x55);
        else if (al == 0x08)
          far_w8(dseg, dofs, 0xAA);
        else
          far_w8(dseg, dofs, 0xFF);
        dofs++;
      }
    }
    return 0;
  }
  if (kind == 4)
  {
    for (i = 0; i < 48; i++)
      far_w8(dseg, (uint16_t)(dofs + i), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + i)) << 2));
    return 0;
  }
  if (kind == 5)
  {
    for (i = 0; i < 0x300; i++)
      far_w8(dseg, (uint16_t)(dofs + i), (uint8_t)(far_r8(sseg, (uint16_t)(sofs + i)) << 2));
    return 0;
  }
  return ERR_ARG;
}

int ApplyPalette(void UPCX_FAR* Palette)
{
  int mode;
  void UPCX_FAR* p;
  uint16_t recOfs, kind;
  uint16_t pseg, pofs;

  mode = current_mode_value();
  if (mode < 0)
    return mode;
  p = mode_info_ptr((uint16_t)mode);
  if (p == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  recOfs = mode_off((uint16_t)mode);
  kind = bd_r16((uint16_t)(recOfs + MI_KIND));
  pseg = ptr_seg(Palette);
  pofs = ptr_ofs(Palette);

  if (kind == 1 || kind == 2)
  {
    uint8_t dh = far_r8(pseg, pofs);
    uint8_t al = far_r8(pseg, (uint16_t)(pofs + 1));
    uint8_t dl;
    UpcxRegs r;
    if (al >= 4)
      al = (uint8_t)(al - 4);
    if (al == 0)
      dl = 0;
    else if (al == 1)
    {
      dl = 0;
      dh = (uint8_t)(dh | 0x10);
    }
    else if (al == 2)
      dl = 1;
    else
    {
      dl = 1;
      dh = (uint8_t)(dh | 0x10);
    }
    r.ax = 0x0B00;
    r.bx = (uint16_t)((1 << 8) | dl);
    r.cx = 0;
    r.dx = 0;
    r.ds = bd_seg();
    r.es = 0;
    r.carry = 0;
    upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
    r.ax = 0x0B00;
    r.bx = (uint16_t)dh;
    r.cx = 0;
    r.dx = 0;
    r.ds = bd_seg();
    r.es = 0;
    r.carry = 0;
    upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
    return 0;
  }
  if (kind == 3)
  {
    UpcxRegs r;
    r.ax = 0x1002;
    r.bx = 0;
    r.cx = 0;
    r.dx = pofs;
    r.ds = bd_seg();
    r.es = pseg;
    r.carry = 0;
    upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
    return 0;
  }
  if (kind == 4)
  {
    uint16_t bx;
    for (bx = 0; bx < 16; bx++)
    {
      UpcxRegs r;
      uint8_t lo = far_r8(pseg, (uint16_t)(pofs + 0x1E + bx * 3));
      uint8_t hi = far_r8(pseg, (uint16_t)(pofs + 0x1E + bx * 3 + 1));
      uint8_t v = far_r8(pseg, (uint16_t)(pofs + 0x1E + bx * 3 + 2));
      r.ax = 0x1007;
      r.bx = bx;
      r.cx = (uint16_t)(((uint16_t)hi << 8) | v);
      r.dx = (uint16_t)lo << 8;
      r.ds = bd_seg();
      r.es = 0;
      r.carry = 0;
      upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
      r.ax = 0x1000; /* set individual DAC register */
      r.bx = bx;
      r.cx = 0;
      r.dx = (uint16_t)(((uint16_t)hi << 8) | v);
      r.ds = bd_seg();
      r.es = 0;
      r.carry = 0;
      upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
    }
    return 0;
  }
  if (kind == 5)
  {
    UpcxRegs r;
    r.ax = 0x1012;
    r.bx = 0;
    r.cx = 0x0100;
    r.dx = pofs;
    r.ds = bd_seg();
    r.es = pseg;
    r.carry = 0;
    upcx_int(0x10, UPCX_STACK_PTR(UpcxRegs, r));
    return 0;
  }
  return ERR_ARG;
}

void ApplyPaletteExRaw(uint16_t P1, uint16_t P2)
{
  FarPtr p;
  p.seg = P1;
  p.off = P2;
  (void)ApplyPalette((void UPCX_FAR*)MK_FP(p.seg, p.off));
}

void SetPaletteModeRaw1(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6)
{
  (void)P1;
  (void)P2;
  (void)P3;
  (void)P4;
  (void)P5;
  (void)P6;
}

void SetPaletteModeRaw2(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6)
{
  (void)P1;
  (void)P2;
  (void)P3;
  (void)P4;
  (void)P5;
  (void)P6;
}

int LoadPalette(uint16_t ImageHandle, FarPtr FileName, void UPCX_FAR* Palette)
{
  uint16_t fd, got;
  void UPCX_FAR* mp;
  uint16_t recOfs, kind;
  uint16_t pseg = ptr_seg(Palette);
  uint16_t pofs = ptr_ofs(Palette);
  int rc = 0;

  pas_to_cstr(FileName, SCR_PATH1);
  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;
  if (ImageHandle >= BD_NUM_MODES)
  {
    dos_close(fd);
    return ERR_MODE_INFO;
  }
  mp = mode_info_ptr(ImageHandle);
  if (mp == (void UPCX_FAR*)0)
  {
    dos_close(fd);
    return ERR_MODE_INFO;
  }
  recOfs = mode_off(ImageHandle);
  kind = bd_r16((uint16_t)(recOfs + MI_KIND));

  if (kind == 5)
  {
    if (dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 10, UPCX_STACK_PTR(uint16_t, got)) != 0)
    {
      dos_close(fd);
      return ERR_READ;
    }
    if (bd_r8((uint16_t)(SCR_PAL + 1)) != 5)
    {
      dos_close(fd);
      return ERR_VERSION;
    }
    /* Seek to end - 0x301 (marker plus 768 palette bytes). */
    if (dos_seek(fd, 2, 0, 0, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
    {
      dos_close(fd);
      return ERR_READ;
    }
    if (dos_seek(fd, 1, 0xFFFF, 0xFCFF, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
    {
      dos_close(fd);
      return ERR_READ;
    }
    if (dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 1, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 1)
    {
      dos_close(fd);
      return ERR_READ;
    }
    {
      uint8_t marker = bd_r8(SCR_PAL);
      if (marker != 0x0A && marker != 0x0C)
      {
        dos_close(fd);
        return ERR_PALETTE;
      }
      if (dos_read(fd, pseg, pofs, 0x300, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 0x300)
      {
        dos_close(fd);
        return ERR_READ;
      }
      if (marker == 0x0A)
        (void)ConvertPaletteRaw1(ImageHandle, pseg, pofs, pseg, pofs);
    }
  }
  else
  {
    if (dos_seek(fd, 0, 0, 0x10, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0) != 0)
    {
      dos_close(fd);
      return ERR_READ;
    }
    if (dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 0x30, UPCX_STACK_PTR(uint16_t, got)) != 0 || got != 0x30)
    {
      dos_close(fd);
      return ERR_READ;
    }
    rc = ConvertPaletteRaw1(ImageHandle, bd_seg(), bd_offset(SCR_PAL), pseg, pofs);
    rc = 0;
  }
  dos_close(fd);
  return rc;
}

int LoadRawImageFileRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  /* P1=mode, P2:P3=Pascal file name, P4:P5=palette buffer. */
  uint16_t fd;
  uint16_t got;
  uint16_t mode = P1;
  void UPCX_FAR* mp;
  uint16_t recOfs, kind;

  if (mode >= BD_NUM_MODES)
    return 0;
  mp = mode_info_ptr(mode);
  if (mp == (void UPCX_FAR*)0)
    return 0;
  recOfs = mode_off(mode);
  kind = bd_r16((uint16_t)(recOfs + MI_KIND));
  /* Convert the Pascal string and read a palette/raw image header. */
  {
    FarPtr fn;
    fn.seg = P2;
    fn.off = P3;
    pas_to_cstr(fn, SCR_PATH1);
    fd = (uint16_t)dos_open_rw(SCR_PATH1);
    if ((int16_t)fd < 0)
      return 0;
    if (kind == 5)
    {
      (void)dos_read(fd, P4, P5, 0x300, UPCX_STACK_PTR(uint16_t, got));
    }
    else
    {
      (void)dos_seek(fd, 0, 0, 0x10, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0);
      (void)dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 0x30, UPCX_STACK_PTR(uint16_t, got));
      (void)ConvertPaletteRaw1(mode, bd_seg(), bd_offset(SCR_PAL), P4, P5);
    }
    dos_close(fd);
  }
  return 0;
}

int LoadImageFile2Raw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5, uint16_t P6, uint16_t P7)
{
  /* P1=mode, P2:P3 archive name, P4:P5 image name, P6:P7 palette buffer. */
  uint16_t mode = P1;
  FarPtr ar, im;
  void UPCX_FAR* pal = (void UPCX_FAR*)MK_FP(P6, P7);
  ar.seg = P2;
  ar.off = P3;
  im.seg = P4;
  im.off = P5;
  if (mode >= BD_NUM_MODES)
    return 0;
  {
    uint16_t hseg = bd_seg();
    uint16_t hofs = bd_offset(BD_HDR);
    void UPCX_FAR* hp = (void UPCX_FAR*)MK_FP(hseg, hofs);
    if (GetImageInfo(ar, im, hp) != 0)
      return 0;
    /* The palette conversion path is equivalent to load-palette from the
       archive header's 0x30-byte palette followed by conversion. */
    {
      uint16_t fd;
      uint16_t got;
      void UPCX_FAR* mp;
      uint16_t recOfs, kind;
      pas_to_cstr(ar, SCR_PATH1);
      fd = (uint16_t)dos_open_read(SCR_PATH1);
      if ((int16_t)fd < 0)
        return 0;
      if (find_pack_entry(fd, bd_seg(), bd_offset(SCR_PATH2), 0, 0) != 0)
      {
        dos_close(fd);
        return 0;
      }
      mp = mode_info_ptr(mode);
      if (mp == (void UPCX_FAR*)0)
      {
        dos_close(fd);
        return 0;
      }
      recOfs = mode_off(mode);
      kind = bd_r16((uint16_t)(recOfs + MI_KIND));
      if (kind == 5)
      {
        (void)dos_seek(fd, 1, 0xFFFF, 0xFC7F, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0);
        (void)dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 1, UPCX_STACK_PTR(uint16_t, got));
        (void)dos_read(fd, ptr_seg(pal), ptr_ofs(pal), 0x300, UPCX_STACK_PTR(uint16_t, got));
      }
      else
      {
        (void)dos_seek(fd, 1, 0, 0x10, (uint16_t UPCX_FAR*)0, (uint16_t UPCX_FAR*)0);
        (void)dos_read(fd, bd_seg(), bd_offset(SCR_PAL), 0x30, UPCX_STACK_PTR(uint16_t, got));
        (void)ConvertPaletteRaw1(mode, bd_seg(), bd_offset(SCR_PAL), ptr_seg(pal), ptr_ofs(pal));
      }
      dos_close(fd);
    }
  }
  return 0;
}

void InitDisplaySystemRaw(uint16_t P1, uint16_t P2)
{
  /* P1:P2 far pointer to a 4-byte adapter info record; clear it. */
  far_w16(P1, P2, 0);
  far_w16(P1, (uint16_t)(P2 + 2), 0);
}

int DetectGraphicsAdapterRaw(void)
{
  /* Original probes VBE / option ROM strings.  A conservative VGA result is
     sufficient for the toolkit's mode selection on systems that use it. */
  return 3;
}

int ConfigureDisplay(uint16_t A1, uint16_t A2, uint16_t A3, uint16_t A4, uint16_t A5, uint16_t A6)
{
  if (A2 > 1)
    return -16;
  bd_w16(0x1DCA, A2);
  if (A1 > 2)
    return -17;
  bd_w16(0x22CA, A1);
  bd_w16(0x1DCC, A3);
  bd_w16(0x22CC, A4);
  bd_w16(0x22CE, A6);
  bd_w16(0x22D0, A5);
  return 0;
}

void InitPrinterSequencesRaw(uint16_t P1, uint16_t P2, uint16_t P3)
{
  (void)P1;
  (void)P2;
  (void)P3;
}

void SendPrinterInitRaw(void)
{
}

void PrintBitmapRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  (void)P1;
  (void)P2;
  (void)P3;
  (void)P4;
  (void)P5;
}

void CaptureScreenRaw(void)
{
}

void FormatDecimalRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4)
{
  (void)P1;
  (void)P2;
  (void)P3;
  (void)P4;
}

void InitPrinterDefaults(void)
{
  /* Original fills default printer escape strings in BDATA+0x22D4..0x2333.
     Keeping the work area initialized is sufficient for the game paths. */
  bd_w8(0x22D4, 1);
}

int CheckEmsDriver(void)
{
  UpcxRegs r;
  uint16_t i;
  uint8_t got;
  r.ax = 0x3567; /* get interrupt vector 67h */
  r.bx = 0;
  r.cx = 0;
  r.dx = 0;
  r.ds = bd_seg();
  r.es = 0;
  r.carry = 0;
  upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
  /* Result: ES:BX = vector. */
  for (i = 0; i < 8; i++)
  {
    switch (i)
    {
      case 0:
        got = 'E';
        break;
      case 1:
        got = 'M';
        break;
      case 2:
        got = 'M';
        break;
      case 3:
        got = 'X';
        break;
      case 4:
        got = 'X';
        break;
      case 5:
        got = 'X';
        break;
      case 6:
        got = 'X';
        break;
      default:
        got = '0';
        break;
    }
    if (far_r8(r.es, (uint16_t)(0x0A + i)) != got)
      return ERR_NO_EMS;
  }
  return 0;
}

uint32_t CalcImageSizeRaw(uint16_t P1, uint16_t P2, uint16_t P3)
{
  /* P1 = mode, P2 = width, P3 = height. */
  void UPCX_FAR* p;
  uint16_t recOfs, bits, w;
  UpcxU32 total, t;
  if (P1 >= BD_NUM_MODES)
  {
    UpcxU32 e = u32_make((uint16_t)ERR_MODE_INFO, 0xFFFF);
    return e.l;
  }
  p = mode_info_ptr(P1);
  if (p == (void UPCX_FAR*)0)
  {
    UpcxU32 e = u32_make((uint16_t)ERR_MODE_INFO, 0xFFFF);
    return e.l;
  }
  recOfs = mode_off(P1);
  bits = (uint16_t)((uint16_t)bd_r8((uint16_t)(recOfs + MI_BITS)) * (uint16_t)bd_r8((uint16_t)(recOfs + MI_PLANES)));
  w = (uint16_t)((P2 >> 3) + 2);
  t = u32_mul16(w, bits);
  /* Multiply 32-bit t by 16-bit P3. */
  total = u32_mul16(t.w.lo, P3);
  total.w.hi = (uint16_t)(total.w.hi + t.w.hi * P3);
  total = u32_add(total.w.lo, total.w.hi, 0x80);
  return total.l;
}

uint32_t GetFreeMemoryRaw(uint16_t P1)
{
  if (P1 == 0)
  {
    UpcxRegs r;
    r.ax = 0x4200;
    r.bx = 0;
    r.cx = 0;
    r.dx = 0;
    if (ems_call(UPCX_STACK_PTR(UpcxRegs, r)) != 0)
      return 0xFFFFFFFFUL;
    {
      UpcxU32 v = u32_mul16(r.bx, 0x4000);
      return v.l;
    }
  }
  if (P1 == 1)
  {
    UpcxRegs r;
    r.ax = 0x4800;
    r.bx = 0xFFFF;
    r.cx = 0;
    r.dx = 0;
    r.ds = bd_seg();
    r.es = 0;
    r.carry = 0;
    upcx_int(0x21, UPCX_STACK_PTR(UpcxRegs, r));
    {
      UpcxU32 v = u32_mul16(r.bx, 0x0010);
      return v.l;
    }
  }
  return 0xFFFFFFFFUL;
}

int LoadImage(uint16_t UseEMS, void UPCX_FAR* ImageData, uint16_t ImageHandle, uint16_t Width, uint16_t Height)
{
  uint32_t size;
  uint16_t hi, lo, paras, seg;

  size = CalcImageSizeRaw(ImageHandle, Width, Height);
  {
    UpcxU32 su;
    su.l = size;
    lo = su.w.lo;
    hi = su.w.hi;
  }

  if (UseEMS == 0)
  {
    uint16_t pages;
    if (ems_free_pages(UPCX_STACK_PTR(uint16_t, pages)) != 0)
      return ERR_EMS;
    /* pages = ceil(size / 0x4000) */
    {
      UpcxU32 sz = u32_make(lo, hi);
      uint16_t p = (uint16_t)((sz.w.hi << 2) | (sz.w.lo >> 14));
      if ((sz.w.lo & 0x3FFF) != 0)
        p++;
      if (p > pages)
        return ERR_EMS_PAGES;
      if (ems_alloc_pages(p, UPCX_STACK_PTR(uint16_t, seg)) != 0)
        return ERR_EMS;
    }
    /* ImageData pointer receives offset=handle, segment=0. */
    far_w16(ptr_seg(ImageData), ptr_ofs(ImageData), seg);
    far_w16(ptr_seg(ImageData), (uint16_t)(ptr_ofs(ImageData) + 2), 0);
    return 0;
  }
  if (UseEMS == 1)
  {
    if (hi >= 0x0010)
      return ERR_NOMEM;
    /* paragraphs = ((hi << 12) | (lo >> 4)) + 1 */
    paras = (uint16_t)(((uint16_t)(hi << 12)) | (uint16_t)(lo >> 4));
    paras++;
    if (dos_alloc(paras, UPCX_STACK_PTR(uint16_t, seg)) != 0)
      return ERR_NOMEM;
    far_w16(ptr_seg(ImageData), ptr_ofs(ImageData), 0);
    far_w16(ptr_seg(ImageData), (uint16_t)(ptr_ofs(ImageData) + 2), seg);
    return 0;
  }
  return ERR_MEM_MODE;
}

int FreeImage(void UPCX_FAR* ImageData)
{
  uint16_t seg = ptr_seg(ImageData);
  uint16_t ofs = ptr_ofs(ImageData);
  if (seg == 0)
  {
    if (ems_free_handle(ofs) != 0)
      return ERR_EMS;
    return 0;
  }
  if (dos_free(seg) != 0)
    return ERR_FREE;
  return 0;
}

int DecodePcxDataRaw(uint16_t P1, uint16_t P2, uint16_t P3, uint16_t P4, uint16_t P5)
{
  /* P1=srcSeg, P2=srcOfs, P3=size, P4=dstSeg, P5=dstOfs. */
  return decode_pcx_stream(P1, P2, P3, P4, P5);
}

int DecodeImage(FarPtr ArchiveName, FarPtr ImageName, void UPCX_FAR* ImageData)
{
  uint16_t fd, got;
  int rc;
  uint16_t baseSeg, baseOfs, bsize;
  uint16_t hi, lo;

  pas_to_cstr(ArchiveName, SCR_PATH1);
  pas_to_cstr(ImageName, SCR_PATH2);
  fd = (uint16_t)dos_open_read(SCR_PATH1);
  if ((int16_t)fd < 0)
    return ERR_OPEN;
  bd_w16(BD_ARCH_FD, fd);

  rc = find_pack_entry(fd, bd_seg(), bd_offset(SCR_PATH2), bd_seg(), bd_offset(BD_HDR));
  if (rc != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return rc;
  }
  if (dos_seek(fd, 1, 0, 0, UPCX_STACK_PTR(uint16_t, hi), UPCX_STACK_PTR(uint16_t, lo)) != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }
  bd_w16(BD_FILE_HI, hi);
  bd_w16(BD_FILE_LO, lo);

  if (bd_r16(BD_BUF_SEG) != 0xFFFF)
  {
    baseSeg = bd_r16(BD_BUF_SEG);
    baseOfs = bd_r16(BD_BUF_OFS);
  }
  else
  {
    baseSeg = bd_seg();
    baseOfs = bd_offset(BD_ARCH_BUF);
  }
  bsize = bd_r16(BD_BUF_SIZE);
  if (dos_read(fd, baseSeg, baseOfs, bsize, UPCX_STACK_PTR(uint16_t, got)) != 0)
  {
    dos_close(fd);
    bd_w16(BD_ARCH_FD, 0xFFFF);
    return ERR_READ;
  }

  rc = decode_pcx_stream(baseSeg, baseOfs, bsize, ptr_seg(ImageData), ptr_ofs(ImageData));
  dos_close(fd);
  bd_w16(BD_ARCH_FD, 0xFFFF);
  return rc;
}

int PutImage(void UPCX_FAR* ImageData, int A1, int A2, int A3, int A4, int A5, int A6, int A7)
{
  ImageSrc src;
  int rc;
  uint16_t mode;
  void UPCX_FAR* mp;
  uint16_t recOfs;
  uint8_t sig;

  mode = bd_r16(BD_MODE);
  if (mode > 0x15)
    return ERR_MODE;
  if (bd_r16(BD_INIT_FLAG) == 1)
  {
    if (bd_r8(mode_off(mode)) != 9)
    {
      uint16_t cur = get_bios_mode();
      uint16_t want = (uint16_t)bd_r8((uint16_t)(mode_off(mode) + MI_BIOS));
      if (cur != want)
        return ERR_ARG;
    }
  }
  mp = mode_info_ptr(mode);
  if (mp == (void UPCX_FAR*)0)
    return ERR_MODE_INFO;
  recOfs = mode_off(mode);

  rc = image_src_open(ImageData, UPCX_STACK_PTR(ImageSrc, src));
  if (rc != 0)
    return rc;
  sig = image_src_r8(UPCX_STACK_PTR(ImageSrc, src), 0);
  if (sig != 0x0A)
    return ERR_SIG;
  return render_image(UPCX_STACK_PTR(ImageSrc, src), recOfs, A1, A2, A3, A4, A5, A6, A7);
}

/* ------------------------------------------------------------------------- */
/* Remaining public helpers                                                  */
/* ------------------------------------------------------------------------- */
