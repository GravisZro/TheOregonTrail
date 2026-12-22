/*
 * bgi.c -- plain C port of the Turbo Pascal 5.0 Graph (BGI) module.
 *
 * This is a high-level, readable C implementation of the Borland Graphics
 * Interface code represented by pascal/v2.0/bgi/bgi.asm (image base 0x1ceb0) and
 * the interface used by the game.  It is written as C89 for Turbo C 2.01
 * medium model (-mm) and also builds with a normal hosted C compiler.
 *
 * No C++ is used.  String copies and the math helpers needed by the
 * rasteriser are implemented locally.  The Turbo C 2.01 build draws through
 * a far pointer to the 320x200 8-bit VGA aperture at A000:0000 so the
 * medium-model 64 KiB near-data limit is not exceeded; hosted builds use a
 * static 64000-byte framebuffer instead.
 *
 * Coordinates follow the BGI Graph unit convention: after SetViewPort the
 * origin is the upper-left corner of the viewport, drawing operations are
 * relative to that origin, and ClipOn restricts output to the viewport.
 * The default mode is the 320x200x256 VGA256 mode used by the game.
 */

#ifdef __TURBOC__
#  include <dos.h>
#  define BGI_FAR far
#else
#  define BGI_FAR
#endif

/* ------------------------------------------------------------------------- */
/* Graph unit constants (GRAPH.DOC / Turbo Pascal 5.0 Graph interface)       */
/* ------------------------------------------------------------------------- */

#define grOk 0
#define grNoInitGraph (-1)
#define grNotDetected (-2)
#define grFileNotFound (-3)
#define grInvalidDriver (-4)
#define grNoLoadMem (-5)
#define grNoScanMem (-6)
#define grNoFloodMem (-7)
#define grFontNotFound (-8)
#define grNoFontMem (-9)
#define grInvalidMode (-10)
#define grError (-11)
#define grIOerror (-12)
#define grInvalidFont (-13)
#define grInvalidFontNum (-14)
#define grInvalidVersion (-15)

#define Detect 0
#define CGA 1
#define MCGA 2
#define EGA 3
#define EGA64 4
#define EGAMono 5
#define IBM8514 6
#define HercMono 7
#define ATT400 8
#define VGA 9
#define PC3270 10
#define CurrentDriver (-128)

#define CGAC0 0
#define CGAC1 1
#define CGAC2 2
#define CGAC3 3
#define CGAHi 4
#define VGALo 0
#define VGAMed 1
#define VGAHi 2

#define Black 0
#define Blue 1
#define Green 2
#define Cyan 3
#define Red 4
#define Magenta 5
#define Brown 6
#define LightGray 7
#define DarkGray 8
#define LightBlue 9
#define LightGreen 10
#define LightCyan 11
#define LightRed 12
#define LightMagenta 13
#define Yellow 14
#define White 15

#define SolidLn 0
#define DottedLn 1
#define CenterLn 2
#define DashedLn 3
#define UserBitLn 4

#define NormWidth 1
#define ThickWidth 3

#define DefaultFont 0
#define TriplexFont 1
#define SmallFont 2
#define SansSerifFont 3
#define GothicFont 4

#define HorizDir 0
#define VertDir 1
#define UserCharSize 0

#define ClipOn 1
#define ClipOff 0
#define TopOn 1
#define TopOff 0

#define EmptyFill 0
#define SolidFill 1
#define LineFill 2
#define LtSlashFill 3
#define SlashFill 4
#define BkSlashFill 5
#define LtBkSlashFill 6
#define HatchFill 7
#define XHatchFill 8
#define InterleaveFill 9
#define WideDotFill 10
#define CloseDotFill 11
#define UserFill 12

#define CopyPut 0
#define NormalPut 0
#define XORPut 1
#define OrPut 2
#define AndPut 3
#define NotPut 4

#define LeftText 0
#define CenterText 1
#define RightText 2
#define BottomText 0
#define TopText 2

#define BGI_SCREEN_W 320
#define BGI_SCREEN_H 200
#define BGI_MAX_COLOR 255

typedef struct
{
  unsigned char r;
  unsigned char g;
  unsigned char b;
} Color;

typedef struct
{
  unsigned char size;
  signed char colors[16];
} PaletteType;

typedef struct
{
  int lineStyle;
  unsigned int pattern;
  int thickness;
} LineSettingsType;

typedef struct
{
  int font;
  int direction;
  int charSize;
  int horiz;
  int vert;
} TextSettingsType;

typedef struct
{
  int pattern;
  int color;
} FillSettingsType;

typedef struct
{
  int x1;
  int y1;
  int x2;
  int y2;
  int clip;
} ViewPortType;

typedef struct
{
  int x;
  int y;
  int xstart;
  int ystart;
  int xend;
  int yend;
} ArcCoordsType;

/* ------------------------------------------------------------------------- */
/* State                                                                     */
/* ------------------------------------------------------------------------- */

#ifdef __TURBOC__
static unsigned char BGI_FAR* g_fb;
#else
static unsigned char g_fb[BGI_SCREEN_W * BGI_SCREEN_H];
#endif
static unsigned char g_palette[256][3];

static int g_initialized;
static int g_error;
static int g_driver;
static int g_mode;
static char g_driver_name[32];
static char g_user_driver[10][16];
static int g_user_driver_count;

static int g_color;
static int g_bkcolor;
static int g_fill_style;
static int g_fill_color;
static unsigned char g_fill_pattern[8];
static int g_line_style;
static unsigned int g_line_pattern;
static int g_line_thickness;
static int g_write_mode;

static int g_x;
static int g_y;

/* Viewport rectangle in absolute screen coordinates. */
static int g_vx1;
static int g_vy1;
static int g_vx2;
static int g_vy2;
static int g_clip;

static int g_text_font;
static int g_text_direction;
static int g_text_charsize;
static int g_text_horiz;
static int g_text_vert;
static int g_user_multx;
static int g_user_divx;
static int g_user_multy;
static int g_user_divy;

static int g_aspect_x;
static int g_aspect_y;

static int g_arc_x, g_arc_y;
static int g_arc_xstart, g_arc_ystart;
static int g_arc_xend, g_arc_yend;

static int g_active_page;
static int g_visual_page;

/* ------------------------------------------------------------------------- */
/* Embedded 8x8 default bitmap font (ASCII 32..126, bit 7 = leftmost pixel)  */
/* The printable glyphs are taken from the game's BIT8X8 font asset.         */
/* ------------------------------------------------------------------------- */

static const unsigned char g_font8x8[96 * 8] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /* ' ' */
  0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00, /* '!' */
  0x6C, 0x6C, 0x6C, 0x00, 0x00, 0x00, 0x00, 0x00, /* '"' */
  0x6C, 0x6C, 0xFE, 0x6C, 0xFE, 0x6C, 0x6C, 0x00, /* '#' */
  0x10, 0x7C, 0xD0, 0x7C, 0x16, 0x7C, 0x10, 0x00, /* '$' */
  0x43, 0xA6, 0x4C, 0x18, 0x32, 0x65, 0xC2, 0x00, /* '%' */
  0x70, 0xD8, 0xD8, 0x72, 0xDC, 0xD8, 0x76, 0x00, /* '&' */
  0x18, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, /* ''' */
  0x18, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x18, /* '(' */
  0x30, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x30, /* ')' */
  0x00, 0x6C, 0x38, 0xFE, 0x38, 0x6C, 0x00, 0x00, /* '*' */
  0x00, 0x18, 0x18, 0x7E, 0x18, 0x18, 0x00, 0x00, /* '+' */
  0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x10, 0x20, /* ',' */
  0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, /* '-' */
  0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x00, /* '.' */
  0x00, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0x00, /* '/' */
  0x7C, 0xC6, 0xCE, 0xD6, 0xE6, 0xC6, 0x7C, 0x00, /* '0' */
  0x18, 0x78, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00, /* '1' */
  0x7C, 0xC6, 0x06, 0x1C, 0x70, 0xC0, 0xFE, 0x00, /* '2' */
  0x7C, 0xC6, 0x06, 0x3C, 0x06, 0xC6, 0x7C, 0x00, /* '3' */
  0x0C, 0x1C, 0x3C, 0x6C, 0xCC, 0xFE, 0x0C, 0x00, /* '4' */
  0xFC, 0xC0, 0xFC, 0x06, 0x06, 0xC6, 0x7C, 0x00, /* '5' */
  0x7C, 0xC0, 0xFC, 0xC6, 0xC6, 0xC6, 0x7C, 0x00, /* '6' */
  0xFE, 0xC6, 0x0C, 0x0C, 0x18, 0x18, 0x18, 0x00, /* '7' */
  0x7C, 0xC6, 0xC6, 0x7C, 0xC6, 0xC6, 0x7C, 0x00, /* '8' */
  0x7C, 0xC6, 0xC6, 0xC6, 0x7E, 0x06, 0x7C, 0x00, /* '9' */
  0x00, 0x30, 0x30, 0x00, 0x00, 0x30, 0x30, 0x00, /* ':' */
  0x00, 0x30, 0x30, 0x00, 0x30, 0x30, 0x10, 0x20, /* ';' */
  0x0C, 0x18, 0x30, 0x60, 0x30, 0x18, 0x0C, 0x00, /* '<' */
  0x00, 0x00, 0xFE, 0x00, 0x00, 0xFE, 0x00, 0x00, /* '=' */
  0x60, 0x30, 0x18, 0x0C, 0x18, 0x30, 0x60, 0x00, /* '>' */
  0x3C, 0x66, 0x06, 0x0C, 0x18, 0x00, 0x18, 0x00, /* '?' */
  0x7C, 0xC6, 0xCE, 0xD6, 0xCE, 0xC0, 0x7E, 0x00, /* '@' */
  0x38, 0x6C, 0x6C, 0xC6, 0xC6, 0xFE, 0xC6, 0x00, /* 'A' */
  0xFC, 0xC6, 0xC6, 0xFC, 0xC6, 0xC6, 0xFC, 0x00, /* 'B' */
  0x3C, 0x66, 0xC0, 0xC0, 0xC0, 0x66, 0x3C, 0x00, /* 'C' */
  0xF8, 0xCC, 0xC6, 0xC6, 0xC6, 0xCC, 0xF8, 0x00, /* 'D' */
  0xFE, 0xC0, 0xC0, 0xF8, 0xC0, 0xC0, 0xFE, 0x00, /* 'E' */
  0xFE, 0xC0, 0xC0, 0xF8, 0xC0, 0xC0, 0xC0, 0x00, /* 'F' */
  0x7C, 0xC6, 0xC0, 0xCE, 0xC6, 0xC6, 0x7C, 0x00, /* 'G' */
  0xC6, 0xC6, 0xC6, 0xFE, 0xC6, 0xC6, 0xC6, 0x00, /* 'H' */
  0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00, /* 'I' */
  0x06, 0x06, 0x06, 0x06, 0x06, 0x66, 0x3C, 0x00, /* 'J' */
  0xC6, 0xCC, 0xD8, 0xF0, 0xD8, 0xCC, 0xC6, 0x00, /* 'K' */
  0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00, /* 'L' */
  0xC6, 0xEE, 0xEE, 0xFE, 0xD6, 0xD6, 0xC6, 0x00, /* 'M' */
  0xC6, 0xE6, 0xF6, 0xFE, 0xDE, 0xCE, 0xC6, 0x00, /* 'N' */
  0x7C, 0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0x00, /* 'O' */
  0xFC, 0xC6, 0xC6, 0xFC, 0xC0, 0xC0, 0xC0, 0x00, /* 'P' */
  0x7C, 0xC6, 0xC6, 0xC6, 0xF6, 0xDE, 0x7C, 0x06, /* 'Q' */
  0xFC, 0xC6, 0xC6, 0xFC, 0xD8, 0xCC, 0xC6, 0x00, /* 'R' */
  0x7C, 0xC6, 0xE0, 0x7C, 0x0E, 0xC6, 0x7C, 0x00, /* 'S' */
  0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00, /* 'T' */
  0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0x00, /* 'U' */
  0xC6, 0xC6, 0xC6, 0x6C, 0x6C, 0x6C, 0x38, 0x00, /* 'V' */
  0xC6, 0xD6, 0xD6, 0xD6, 0xFE, 0x6C, 0x6C, 0x00, /* 'W' */
  0xC6, 0xC6, 0x6C, 0x38, 0x6C, 0xC6, 0xC6, 0x00, /* 'X' */
  0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x00, /* 'Y' */
  0x7E, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E, 0x00, /* 'Z' */
  0x3C, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x3C, /* '[' */
  0x00, 0xC0, 0x60, 0x30, 0x18, 0x0C, 0x06, 0x00, /* '\' */
  0x3C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x3C, /* ']' */
  0x10, 0x38, 0x6C, 0x00, 0x00, 0x00, 0x00, 0x00, /* '^' */
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, /* '_' */
  0x30, 0x18, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, /* '`' */
  0x00, 0x00, 0x7C, 0x06, 0x7E, 0xC6, 0x7E, 0x00, /* 'a' */
  0xC0, 0xC0, 0xFC, 0xC6, 0xC6, 0xC6, 0xFC, 0x00, /* 'b' */
  0x00, 0x00, 0x7C, 0xC6, 0xC0, 0xC6, 0x7C, 0x00, /* 'c' */
  0x06, 0x06, 0x7E, 0xC6, 0xC6, 0xC6, 0x7E, 0x00, /* 'd' */
  0x00, 0x00, 0x7C, 0xC6, 0xFE, 0xC0, 0x7C, 0x00, /* 'e' */
  0x1E, 0x30, 0xFC, 0x30, 0x30, 0x30, 0x30, 0x00, /* 'f' */
  0x00, 0x00, 0x7E, 0xC6, 0xC6, 0x7E, 0x06, 0x7C, /* 'g' */
  0xC0, 0xC0, 0xFC, 0xC6, 0xC6, 0xC6, 0xC6, 0x00, /* 'h' */
  0x18, 0x00, 0x78, 0x18, 0x18, 0x18, 0x7E, 0x00, /* 'i' */
  0x06, 0x00, 0x1E, 0x06, 0x06, 0x06, 0x66, 0x3C, /* 'j' */
  0x60, 0x60, 0x66, 0x6C, 0x78, 0x6C, 0x66, 0x00, /* 'k' */
  0x78, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00, /* 'l' */
  0x00, 0x00, 0xFC, 0xD6, 0xD6, 0xD6, 0xC6, 0x00, /* 'm' */
  0x00, 0x00, 0xFC, 0xC6, 0xC6, 0xC6, 0xC6, 0x00, /* 'n' */
  0x00, 0x00, 0x7C, 0xC6, 0xC6, 0xC6, 0x7C, 0x00, /* 'o' */
  0x00, 0x00, 0xFC, 0xC6, 0xC6, 0xFC, 0xC0, 0xC0, /* 'p' */
  0x00, 0x00, 0x7E, 0xC6, 0xC6, 0x7E, 0x06, 0x06, /* 'q' */
  0x00, 0x00, 0x6E, 0x70, 0x60, 0x60, 0x60, 0x00, /* 'r' */
  0x00, 0x00, 0x7C, 0xC0, 0x7C, 0x06, 0x7C, 0x00, /* 's' */
  0x10, 0x30, 0x7C, 0x30, 0x30, 0x36, 0x1C, 0x00, /* 't' */
  0x00, 0x00, 0xC6, 0xC6, 0xC6, 0xC6, 0x7E, 0x00, /* 'u' */
  0x00, 0x00, 0xC6, 0xC6, 0x6C, 0x6C, 0x38, 0x00, /* 'v' */
  0x00, 0x00, 0xC6, 0xD6, 0xD6, 0xFE, 0x6C, 0x00, /* 'w' */
  0x00, 0x00, 0xC6, 0x6C, 0x38, 0x6C, 0xC6, 0x00, /* 'x' */
  0x00, 0x00, 0xC6, 0xC6, 0x6C, 0x38, 0x30, 0xE0, /* 'y' */
  0x00, 0x00, 0x7E, 0x06, 0x18, 0x60, 0x7E, 0x00, /* 'z' */
  0x1C, 0x30, 0x30, 0xE0, 0x30, 0x30, 0x30, 0x1C, /* '{' */
  0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00, /* '|' */
  0x70, 0x18, 0x18, 0x0E, 0x18, 0x18, 0x18, 0x70, /* '}' */
  0x76, 0xDC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  /* '~' */
};

/* ------------------------------------------------------------------------- */
/* Small local helpers (avoid C runtime dependencies)                        */
/* ------------------------------------------------------------------------- */

static int bgi_strlen(const char* s)
{
  int n;
  n = 0;
  if (s == 0)
    return 0;
  while (s[n] != '\0')
    n++;
  return n;
}

static void bgi_strcopy(char* dst, const char* src, int max)
{
  int i;
  if (dst == 0 || max <= 0)
    return;
  i = 0;
  if (src != 0)
  {
    while (i < max - 1 && src[i] != '\0')
    {
      dst[i] = src[i];
      i++;
    }
  }
  dst[i] = '\0';
}

static double bgi_sin_deg(int deg)
{
  double x, x2, term, sum;
  int d;
  d = deg % 360;
  if (d < 0)
    d += 360;
  if (d > 180)
    d -= 360;
  x = ((double)d) * 3.14159265358979323846 / 180.0;
  x2 = x * x;
  term = x;
  sum = x;
  term = -term * x2 / 6.0;
  sum += term;
  term = -term * x2 / 20.0;
  sum += term;
  term = -term * x2 / 42.0;
  sum += term;
  term = -term * x2 / 72.0;
  sum += term;
  term = -term * x2 / 110.0;
  sum += term;
  return sum;
}

static double bgi_cos_deg(int deg)
{
  return bgi_sin_deg(deg + 90);
}

static int bgi_round(double v)
{
  if (v >= 0.0)
    return (int)(v + 0.5);
  return (int)(v - 0.5);
}

static double bgi_sqrt(double v)
{
  double g;
  int i;
  if (v <= 0.0)
    return 0.0;
  g = v;
  if (g > 1.0)
    g = g * 0.5;
  for (i = 0; i < 24; i++)
    g = (g + v / g) * 0.5;
  return g;
}

/* ------------------------------------------------------------------------- */
/* Palette                                                                   */
/* ------------------------------------------------------------------------- */

static const unsigned char g_ega_rgb[16][3] = {
  { 0,   0,   0   },
  { 0,   0,   170 },
  { 0,   170, 0   },
  { 0,   170, 170 },
  { 170, 0,   0   },
  { 170, 0,   170 },
  { 170, 85,  0   },
  { 170, 170, 170 },
  { 85,  85,  85  },
  { 85,  85,  255 },
  { 85,  255, 85  },
  { 85,  255, 255 },
  { 255, 85,  85  },
  { 255, 85,  255 },
  { 255, 255, 85  },
  { 255, 255, 255 }
};

static void bgi_reset_palette(void)
{
  int i;
  for (i = 0; i < 16; i++)
  {
    g_palette[i][0] = g_ega_rgb[i][0];
    g_palette[i][1] = g_ega_rgb[i][1];
    g_palette[i][2] = g_ega_rgb[i][2];
  }
  for (i = 16; i < 256; i++)
  {
    g_palette[i][0] = (unsigned char)i;
    g_palette[i][1] = (unsigned char)i;
    g_palette[i][2] = (unsigned char)i;
  }
}

/* ------------------------------------------------------------------------- */
/* Pixel and clipping primitives                                             */
/* ------------------------------------------------------------------------- */

static int bgi_screen_in_bounds(int x, int y)
{
  return x >= 0 && x < BGI_SCREEN_W && y >= 0 && y < BGI_SCREEN_H;
}

static int bgi_clip_ok(int x, int y)
{
  if (!bgi_screen_in_bounds(x, y))
    return 0;
  if (g_clip)
  {
    if (x < g_vx1 || x > g_vx2 || y < g_vy1 || y > g_vy2)
      return 0;
  }
  return 1;
}

static unsigned char bgi_read_screen(int x, int y)
{
  if (!bgi_screen_in_bounds(x, y))
    return 0;
  return g_fb[(unsigned long)y * BGI_SCREEN_W + x];
}

static void bgi_write_screen(int x, int y, int color, int use_write_mode)
{
  unsigned long idx;
  if (!bgi_clip_ok(x, y))
    return;
  idx = (unsigned long)y * BGI_SCREEN_W + x;
  color &= 0xFF;
  if (use_write_mode && g_write_mode == XORPut)
    g_fb[idx] = (unsigned char)(g_fb[idx] ^ (unsigned char)color);
  else
    g_fb[idx] = (unsigned char)color;
}

static void bgi_plot_rel(int x, int y, int color, int use_write_mode)
{
  bgi_write_screen(g_vx1 + x, g_vy1 + y, color, use_write_mode);
}

static int bgi_getpixel_rel(int x, int y)
{
  return (int)bgi_read_screen(g_vx1 + x, g_vy1 + y);
}

/* ------------------------------------------------------------------------- */
/* Fill patterns                                                             */
/* ------------------------------------------------------------------------- */

static const unsigned char g_fill_patterns[12][8] = {
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* EmptyFill */
  { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, /* SolidFill */
  { 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00 }, /* LineFill */
  { 0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11 }, /* LtSlashFill */
  { 0xFF, 0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22 }, /* SlashFill */
  { 0x11, 0x22, 0x44, 0x88, 0x11, 0x22, 0x44, 0x88 }, /* BkSlashFill */
  { 0x88, 0xC4, 0x62, 0x31, 0x88, 0xC4, 0x62, 0x31 }, /* LtBkSlashFill */
  { 0xFF, 0x88, 0x88, 0x88, 0xFF, 0x88, 0x88, 0x88 }, /* HatchFill */
  { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55 }, /* XHatchFill */
  { 0xAA, 0xAA, 0x55, 0x55, 0xAA, 0xAA, 0x55, 0x55 }, /* InterleaveFill */
  { 0x80, 0x00, 0x00, 0x20, 0x00, 0x00, 0x08, 0x00 }, /* WideDotFill */
  { 0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00 }  /* CloseDotFill */
};

static int bgi_fill_bit(int sx, int sy)
{
  unsigned char row;
  int bit;
  if (g_fill_style == EmptyFill)
    return 0;
  if (g_fill_style == SolidFill)
    return 1;
  if (g_fill_style == UserFill)
  {
    row = g_fill_pattern[sy & 7];
    bit = (row >> (7 - (sx & 7))) & 1;
    return bit;
  }
  if (g_fill_style < 0 || g_fill_style > 11)
    return 1;
  row = g_fill_patterns[g_fill_style][sy & 7];
  bit = (row >> (7 - (sx & 7))) & 1;
  return bit;
}

static void bgi_fill_pixel_screen(int sx, int sy)
{
  int color;
  if (!bgi_screen_in_bounds(sx, sy))
    return;
  if (g_clip && (sx < g_vx1 || sx > g_vx2 || sy < g_vy1 || sy > g_vy2))
    return;
  if (g_fill_style == EmptyFill)
    color = g_bkcolor;
  else if (bgi_fill_bit(sx, sy))
    color = g_fill_color;
  else
    return;
  g_fb[(unsigned long)sy * BGI_SCREEN_W + sx] = (unsigned char)(color & 0xFF);
}

static void bgi_fill_rect_screen(int x1, int y1, int x2, int y2)
{
  int y, x, t;
  if (x1 > x2)
  {
    t = x1;
    x1 = x2;
    x2 = t;
  }
  if (y1 > y2)
  {
    t = y1;
    y1 = y2;
    y2 = t;
  }
  if (x1 < 0)
    x1 = 0;
  if (y1 < 0)
    y1 = 0;
  if (x2 >= BGI_SCREEN_W)
    x2 = BGI_SCREEN_W - 1;
  if (y2 >= BGI_SCREEN_H)
    y2 = BGI_SCREEN_H - 1;
  if (g_clip)
  {
    if (x1 < g_vx1)
      x1 = g_vx1;
    if (y1 < g_vy1)
      y1 = g_vy1;
    if (x2 > g_vx2)
      x2 = g_vx2;
    if (y2 > g_vy2)
      y2 = g_vy2;
  }
  for (y = y1; y <= y2; y++)
    for (x = x1; x <= x2; x++)
      bgi_fill_pixel_screen(x, y);
}

/* ------------------------------------------------------------------------- */
/* Line styles and line rasteriser                                           */
/* ------------------------------------------------------------------------- */

static unsigned int bgi_line_mask(void)
{
  switch (g_line_style)
  {
    case DottedLn:
      return 0xAAAAU;
    case CenterLn:
      return 0xFCFCU;
    case DashedLn:
      return 0xF0F0U;
    case UserBitLn:
      return g_line_pattern;
    case SolidLn:
    default:
      return 0xFFFFU;
  }
}

static int bgi_line_bit(unsigned int mask, unsigned long step)
{
  int bit;
  bit = (int)(15 - (step & 15));
  return ((mask >> bit) & 1U) != 0;
}

static void bgi_draw_line_rel(int x1, int y1, int x2, int y2, int color, int use_style)
{
  int dx, dy, sx, sy, err, e2, t;
  unsigned long step;
  int px, py;
  unsigned int mask;
  int thick, k, ox, oy;
  dx = x2 - x1;
  dy = y2 - y1;
  sx = dx >= 0 ? 1 : -1;
  sy = dy >= 0 ? 1 : -1;
  if (dx < 0)
    dx = -dx;
  if (dy < 0)
    dy = -dy;
  err = dx - dy;
  step = 0;
  mask = use_style ? bgi_line_mask() : 0xFFFFU;
  thick = use_style ? g_line_thickness : 1;
  if (thick < 1)
    thick = 1;
  if (thick > 3)
    thick = 3;
  for (;;)
  {
    if (bgi_line_bit(mask, step))
    {
      if (thick == 1)
      {
        bgi_plot_rel(x1, y1, color, 1);
      }
      else
      {
        for (k = 0; k < thick; k++)
        {
          if (dx >= dy)
          {
            ox = 0;
            oy = k - (thick / 2);
          }
          else
          {
            ox = k - (thick / 2);
            oy = 0;
          }
          px = x1 + ox;
          py = y1 + oy;
          bgi_plot_rel(px, py, color, 1);
        }
      }
    }
    step++;
    if (x1 == x2 && y1 == y2)
      break;
    e2 = err * 2;
    if (e2 > -dy)
    {
      err -= dy;
      x1 += sx;
    }
    if (e2 < dx)
    {
      err += dx;
      y1 += sy;
    }
    /* Guard against pathological overflow in the loop variables. */
    t = 0;
    (void)t;
  }
}

/* ------------------------------------------------------------------------- */
/* Polygon fill                                                              */
/* ------------------------------------------------------------------------- */

#define BGI_MAX_INTERSECTIONS 256
static int g_intersections[BGI_MAX_INTERSECTIONS];

static void bgi_fill_polygon_rel(int count, const int* pts)
{
  int i, j, y, miny, maxy, n, k, m, tmp;
  int y1, y2, x1, x2;
  long num, den, xi;
  int screen_x1, screen_x2;
  if (count < 3 || pts == 0)
    return;
  miny = pts[1];
  maxy = pts[1];
  for (i = 1; i < count; i++)
  {
    int py;
    py = pts[2 * i + 1];
    if (py < miny)
      miny = py;
    if (py > maxy)
      maxy = py;
  }
  /* Coordinates supplied are viewport-relative.  Convert the vertical
     extent to screen rows once and clamp it to the physical screen and,
     with clipping enabled, the viewport. */
  {
    int ytop, ybot, t;
    ytop = g_vy1 + miny;
    ybot = g_vy1 + maxy;
    if (ytop > ybot)
    {
      t = ytop;
      ytop = ybot;
      ybot = t;
    }
    if (ytop < 0)
      ytop = 0;
    if (ybot >= BGI_SCREEN_H)
      ybot = BGI_SCREEN_H - 1;
    if (g_clip)
    {
      if (ytop < g_vy1)
        ytop = g_vy1;
      if (ybot > g_vy2)
        ybot = g_vy2;
    }
    miny = ytop - g_vy1;
    maxy = ybot - g_vy1;
  }

  for (y = miny; y <= maxy; y++)
  {
    int sy;
    sy = g_vy1 + y;
    if (sy < 0 || sy >= BGI_SCREEN_H)
      continue;
    if (g_clip && (sy < g_vy1 || sy > g_vy2))
      continue;
    n = 0;
    j = count - 1;
    for (i = 0; i < count; i++)
    {
      y1 = pts[2 * j + 1];
      y2 = pts[2 * i + 1];
      x1 = pts[2 * j];
      x2 = pts[2 * i];
      if ((y1 <= y && y2 > y) || (y2 <= y && y1 > y))
      {
        den = (long)(y2 - y1);
        if (den != 0)
        {
          num = (long)(y - y1) * (long)(x2 - x1);
          xi = (long)x1 + num / den;
          if (n < BGI_MAX_INTERSECTIONS)
            g_intersections[n++] = (int)xi;
        }
      }
      j = i;
    }
    /* Insertion sort intersections. */
    for (k = 1; k < n; k++)
    {
      m = g_intersections[k];
      i = k - 1;
      while (i >= 0 && g_intersections[i] > m)
      {
        g_intersections[i + 1] = g_intersections[i];
        i--;
      }
      g_intersections[i + 1] = m;
    }
    for (k = 0; k + 1 < n; k += 2)
    {
      screen_x1 = g_vx1 + g_intersections[k];
      screen_x2 = g_vx1 + g_intersections[k + 1];
      if (screen_x1 > screen_x2)
      {
        tmp = screen_x1;
        screen_x1 = screen_x2;
        screen_x2 = tmp;
      }
      if (screen_x1 < 0)
        screen_x1 = 0;
      if (screen_x2 >= BGI_SCREEN_W)
        screen_x2 = BGI_SCREEN_W - 1;
      if (g_clip)
      {
        if (screen_x1 < g_vx1)
          screen_x1 = g_vx1;
        if (screen_x2 > g_vx2)
          screen_x2 = g_vx2;
      }
      for (i = screen_x1; i <= screen_x2; i++)
        bgi_fill_pixel_screen(i, sy);
    }
  }
}

/* ------------------------------------------------------------------------- */
/* Ellipse / arc helpers                                                     */
/* ------------------------------------------------------------------------- */

static void bgi_set_arc_coords(int cx, int cy, int st, int en, int xr, int yr)
{
  g_arc_x = cx;
  g_arc_y = cy;
  g_arc_xstart = cx + bgi_round((double)xr * bgi_cos_deg(st));
  g_arc_ystart = cy - bgi_round((double)yr * bgi_sin_deg(st));
  g_arc_xend = cx + bgi_round((double)xr * bgi_cos_deg(en));
  g_arc_yend = cy - bgi_round((double)yr * bgi_sin_deg(en));
}

static void bgi_draw_ellipse_rel(int cx, int cy, int st, int en, int xr, int yr, int color, int use_write)
{
  int span, maxr, steps, i, x, y;
  double t;
  if (xr < 0)
    xr = -xr;
  if (yr < 0)
    yr = -yr;
  if (xr == 0 && yr == 0)
  {
    bgi_plot_rel(cx, cy, color, use_write);
    return;
  }
  st %= 360;
  en %= 360;
  if (st < 0)
    st += 360;
  if (en < 0)
    en += 360;
  if (st == 0 && en == 0)
    en = 360;
  span = en - st;
  if (span <= 0)
    span += 360;
  maxr = xr > yr ? xr : yr;
  steps = (span * maxr) / 50 + 16;
  if (steps < 16)
    steps = 16;
  if (steps > 16384)
    steps = 16384;
  for (i = 0; i <= steps; i++)
  {
    t = (double)st + (double)span * (double)i / (double)steps;
    x = cx + bgi_round((double)xr * bgi_cos_deg((int)bgi_round(t)));
    y = cy - bgi_round((double)yr * bgi_sin_deg((int)bgi_round(t)));
    bgi_plot_rel(x, y, color, use_write);
  }
  bgi_set_arc_coords(cx, cy, st, en, xr, yr);
}

/* ------------------------------------------------------------------------- */
/* Text helpers                                                              */
/* ------------------------------------------------------------------------- */

static int bgi_char_cell_w(void)
{
  int w;
  if (g_text_charsize == 0)
  {
    if (g_user_divx <= 0)
      return 8;
    w = (8 * g_user_multx) / g_user_divx;
    if (w < 1)
      w = 1;
    return w;
  }
  if (g_text_charsize < 1)
    return 8;
  return 8 * g_text_charsize;
}

static int bgi_char_cell_h(void)
{
  int h;
  if (g_text_charsize == 0)
  {
    if (g_user_divy <= 0)
      return 8;
    h = (8 * g_user_multy) / g_user_divy;
    if (h < 1)
      h = 1;
    return h;
  }
  if (g_text_charsize < 1)
    return 8;
  return 8 * g_text_charsize;
}

static void bgi_draw_char_at(int ch, int x, int y, int color)
{
  int row, col, px, py;
  unsigned char bits;
  int cw, chh;
  int x0, x1, y0, y1;
  cw = bgi_char_cell_w();
  chh = bgi_char_cell_h();
  if (ch < 32 || ch > 126)
    ch = '?';
  bits = 0;
  for (row = 0; row < 8; row++)
  {
    bits = g_font8x8[(ch - 32) * 8 + row];
    for (col = 0; col < 8; col++)
    {
      if ((bits & (unsigned char)(0x80 >> col)) == 0)
        continue;
      if (g_text_direction == VertDir)
      {
        /* Rotated 90 degrees counter-clockwise. */
        y0 = y - ((col + 1) * cw) / 8;
        y1 = y - (col * cw) / 8 - 1;
        if (y1 < y0)
          y1 = y0;
        x0 = x + (row * chh) / 8;
        x1 = x + ((row + 1) * chh) / 8 - 1;
        if (x1 < x0)
          x1 = x0;
        for (py = y0; py <= y1; py++)
          for (px = x0; px <= x1; px++)
            bgi_plot_rel(px, py, color, 0);
      }
      else
      {
        x0 = x + (col * cw) / 8;
        x1 = x + ((col + 1) * cw) / 8 - 1;
        if (x1 < x0)
          x1 = x0;
        y0 = y + (row * chh) / 8;
        y1 = y + ((row + 1) * chh) / 8 - 1;
        if (y1 < y0)
          y1 = y0;
        for (py = y0; py <= y1; py++)
          for (px = x0; px <= x1; px++)
            bgi_plot_rel(px, py, color, 0);
      }
    }
  }
}

static void bgi_draw_text_at(int x, int y, const char* text)
{
  int len, i, cw, chh, width, height;
  int start_x, start_y;
  if (text == 0)
    return;
  len = bgi_strlen(text);
  cw = bgi_char_cell_w();
  chh = bgi_char_cell_h();
  if (g_text_direction == VertDir)
  {
    width = chh;
    height = len * cw;
  }
  else
  {
    width = len * cw;
    height = chh;
  }
  start_x = x;
  start_y = y;
  if (g_text_horiz == CenterText)
    start_x -= width / 2;
  else if (g_text_horiz == RightText)
    start_x -= width;
  if (g_text_vert == CenterText)
    start_y -= height / 2;
  else if (g_text_vert == BottomText)
    start_y -= height;
  else /* TopText */
    start_y -= 0;
  for (i = 0; i < len; i++)
  {
    if (g_text_direction == VertDir)
      bgi_draw_char_at((unsigned char)text[i], start_x, start_y - i * cw, g_color);
    else
      bgi_draw_char_at((unsigned char)text[i], start_x + i * cw, start_y, g_color);
  }
}

/* ------------------------------------------------------------------------- */
/* Initialization / defaults                                                 */
/* ------------------------------------------------------------------------- */

static void bgi_default_state(void)
{
  g_color = White;
  g_bkcolor = Black;
  g_fill_style = SolidFill;
  g_fill_color = White;
  {
    int i;
    for (i = 0; i < 8; i++)
      g_fill_pattern[i] = 0xFF;
  }
  g_line_style = SolidLn;
  g_line_pattern = 0xFFFFU;
  g_line_thickness = NormWidth;
  g_write_mode = CopyPut;
  g_vx1 = 0;
  g_vy1 = 0;
  g_vx2 = BGI_SCREEN_W - 1;
  g_vy2 = BGI_SCREEN_H - 1;
  g_clip = ClipOn;
  g_x = 0;
  g_y = 0;
  g_text_font = DefaultFont;
  g_text_direction = HorizDir;
  g_text_charsize = 1;
  g_text_horiz = LeftText;
  g_text_vert = TopText;
  g_user_multx = 1;
  g_user_divx = 1;
  g_user_multy = 1;
  g_user_divy = 1;
  g_aspect_x = 10000;
  g_aspect_y = 10000;
  g_arc_x = g_arc_y = 0;
  g_arc_xstart = g_arc_ystart = 0;
  g_arc_xend = g_arc_yend = 0;
  g_active_page = 0;
  g_visual_page = 0;
  g_driver = VGA;
  g_mode = VGAHi;
}

/* ------------------------------------------------------------------------- */
/* Lower-case C API (matching re_graphics / Graph semantics)                 */
/* ------------------------------------------------------------------------- */

void initgraph(int driver, int mode, const char* path)
{
  (void)path;
#ifdef __TURBOC__
  if (g_fb == 0)
    g_fb = (unsigned char BGI_FAR*)MK_FP(0xA000, 0x0000);
#endif
  if (driver == Detect)
  {
    driver = VGA;
    mode = VGAHi;
  }
  if ((driver < 0 || driver > 10) && driver != CurrentDriver)
  {
    g_error = grInvalidDriver;
    return;
  }
  if (mode < 0 || mode > 5)
  {
    g_error = grInvalidMode;
    return;
  }
  g_driver = driver;
  g_mode = mode;
  g_driver_name[0] = '\0';
  if (g_user_driver_count > 0)
    bgi_strcopy(g_driver_name, g_user_driver[0], sizeof(g_driver_name));
  else
    bgi_strcopy(g_driver_name, "VGA256", sizeof(g_driver_name));
  g_initialized = 1;
  bgi_default_state();
  bgi_reset_palette();
  {
    unsigned long i;
    for (i = 0; i < (unsigned long)BGI_SCREEN_W * BGI_SCREEN_H; i++)
      g_fb[i] = 0;
  }
  g_error = grOk;
}

void closegraph(void)
{
  if (!g_initialized)
  {
    g_error = grNoInitGraph;
    return;
  }
  g_initialized = 0;
  g_x = 0;
  g_y = 0;
}

void cleardevice(void)
{
  unsigned long i;
  int color;
  color = g_bkcolor & 0xFF;
  for (i = 0; i < (unsigned long)BGI_SCREEN_W * BGI_SCREEN_H; i++)
    g_fb[i] = (unsigned char)color;
  g_x = 0;
  g_y = 0;
}

void setcolor(int color)
{
  if (color < 0)
    color = 0;
  if (color > BGI_MAX_COLOR)
    color = BGI_MAX_COLOR;
  g_color = color;
}

void setbkcolor(int color)
{
  if (color < 0)
    color = 0;
  if (color > BGI_MAX_COLOR)
    color = BGI_MAX_COLOR;
  g_bkcolor = color;
}

int getcolor(void)
{
  return g_color;
}

int getbkcolor(void)
{
  return g_bkcolor;
}

void setpalette(int index, Color c)
{
  if (index < 0 || index > 255)
    return;
  g_palette[index][0] = c.r;
  g_palette[index][1] = c.g;
  g_palette[index][2] = c.b;
}

void setrgbpalette(int index, int r, int g, int b)
{
  if (index < 0 || index > 255)
    return;
  g_palette[index][0] = (unsigned char)(r & 0xFF);
  g_palette[index][1] = (unsigned char)(g & 0xFF);
  g_palette[index][2] = (unsigned char)(b & 0xFF);
}

void getpalette(int index, Color* out)
{
  if (out == 0 || index < 0 || index > 255)
    return;
  out->r = g_palette[index][0];
  out->g = g_palette[index][1];
  out->b = g_palette[index][2];
}

void setfillstyle(int style, int color)
{
  if (style < 0 || style > UserFill)
  {
    g_error = grError;
    return;
  }
  g_fill_style = style;
  if (color < 0)
    color = 0;
  if (color > BGI_MAX_COLOR)
    color = BGI_MAX_COLOR;
  g_fill_color = color;
}

void setfillpattern(const unsigned char* pattern, int color)
{
  int i;
  if (pattern == 0)
    return;
  if (color < 0 || color > BGI_MAX_COLOR)
  {
    g_error = grError;
    return;
  }
  for (i = 0; i < 8; i++)
    g_fill_pattern[i] = pattern[i];
  g_fill_style = UserFill;
  g_fill_color = color;
}

void setlinestyle(int style, unsigned int pattern, int thickness)
{
  if (style < SolidLn || style > UserBitLn)
  {
    g_error = grError;
    return;
  }
  if (thickness < NormWidth || thickness > ThickWidth)
  {
    g_error = grError;
    return;
  }
  g_line_style = style;
  g_line_pattern = style == UserBitLn ? pattern : 0xFFFFU;
  if (style == UserBitLn)
    g_line_pattern = pattern;
  g_line_thickness = thickness;
}

void moveto(int x, int y)
{
  g_x = x;
  g_y = y;
}

void moverel(int dx, int dy)
{
  g_x += dx;
  g_y += dy;
}

void lineto(int x, int y)
{
  bgi_draw_line_rel(g_x, g_y, x, y, g_color, 1);
  g_x = x;
  g_y = y;
}

void linerel(int dx, int dy)
{
  int x2, y2;
  x2 = g_x + dx;
  y2 = g_y + dy;
  bgi_draw_line_rel(g_x, g_y, x2, y2, g_color, 1);
  g_x = x2;
  g_y = y2;
}

void line(int x1, int y1, int x2, int y2)
{
  bgi_draw_line_rel(x1, y1, x2, y2, g_color, 1);
}

void rectangle(int x1, int y1, int x2, int y2)
{
  bgi_draw_line_rel(x1, y1, x2, y1, g_color, 1);
  bgi_draw_line_rel(x2, y1, x2, y2, g_color, 1);
  bgi_draw_line_rel(x2, y2, x1, y2, g_color, 1);
  bgi_draw_line_rel(x1, y2, x1, y1, g_color, 1);
}

void bar(int x1, int y1, int x2, int y2)
{
  int t;
  if (x1 > x2)
  {
    t = x1;
    x1 = x2;
    x2 = t;
  }
  if (y1 > y2)
  {
    t = y1;
    y1 = y2;
    y2 = t;
  }
  bgi_fill_rect_screen(g_vx1 + x1, g_vy1 + y1, g_vx1 + x2, g_vy1 + y2);
}

void bar3d(int x1, int y1, int x2, int y2, int depth, int top)
{
  int t, pts[8];
  int sx1, sy1, sx2, sy2;
  if (x1 > x2)
  {
    t = x1;
    x1 = x2;
    x2 = t;
  }
  if (y1 > y2)
  {
    t = y1;
    y1 = y2;
    y2 = t;
  }
  if (depth < 0)
    depth = 0;
  /* Front face. */
  bgi_fill_rect_screen(g_vx1 + x1, g_vy1 + y1, g_vx1 + x2, g_vy1 + y2);
  /* Right side face. */
  if (depth > 0)
  {
    pts[0] = x2;
    pts[1] = y1;
    pts[2] = x2 + depth;
    pts[3] = y1 - depth;
    pts[4] = x2 + depth;
    pts[5] = y2 - depth;
    pts[6] = x2;
    pts[7] = y2;
    bgi_fill_polygon_rel(4, pts);
    if (top)
    {
      pts[0] = x1;
      pts[1] = y1;
      pts[2] = x1 + depth;
      pts[3] = y1 - depth;
      pts[4] = x2 + depth;
      pts[5] = y1 - depth;
      pts[6] = x2;
      pts[7] = y1;
      bgi_fill_polygon_rel(4, pts);
    }
    bgi_draw_line_rel(x1, y1, x2, y1, g_color, 1);
    bgi_draw_line_rel(x2, y1, x2, y2, g_color, 1);
    bgi_draw_line_rel(x2, y2, x1, y2, g_color, 1);
    bgi_draw_line_rel(x1, y2, x1, y1, g_color, 1);
    bgi_draw_line_rel(x2, y1, x2 + depth, y1 - depth, g_color, 1);
    bgi_draw_line_rel(x2, y2, x2 + depth, y2 - depth, g_color, 1);
    bgi_draw_line_rel(x2 + depth, y1 - depth, x2 + depth, y2 - depth, g_color, 1);
    if (top)
    {
      bgi_draw_line_rel(x1, y1, x1 + depth, y1 - depth, g_color, 1);
      bgi_draw_line_rel(x1 + depth, y1 - depth, x2 + depth, y1 - depth, g_color, 1);
    }
  }
  else
  {
    bgi_draw_line_rel(x1, y1, x2, y1, g_color, 1);
    bgi_draw_line_rel(x2, y1, x2, y2, g_color, 1);
    bgi_draw_line_rel(x2, y2, x1, y2, g_color, 1);
    bgi_draw_line_rel(x1, y2, x1, y1, g_color, 1);
  }
  sx1 = sy1 = sx2 = sy2 = 0;
  (void)sx1;
  (void)sy1;
  (void)sx2;
  (void)sy2;
}

void circle(int x, int y, int r)
{
  if (r < 0)
    r = -r;
  bgi_draw_ellipse_rel(x, y, 0, 360, r, r, g_color, 1);
}

void ellipse(int x, int y, int stangle, int endangle, int xr, int yr)
{
  bgi_draw_ellipse_rel(x, y, stangle, endangle, xr, yr, g_color, 1);
}

void fillellipse(int x, int y, int xr, int yr)
{
  int yy, xx, span, sy, sx;
  double v, f;
  if (xr < 0)
    xr = -xr;
  if (yr < 0)
    yr = -yr;
  if (xr == 0 && yr == 0)
  {
    bgi_fill_pixel_screen(g_vx1 + x, g_vy1 + y);
    return;
  }
  for (yy = -yr; yy <= yr; yy++)
  {
    if (yr == 0)
      span = xr;
    else
    {
      v = 1.0 - ((double)yy * (double)yy) / ((double)yr * (double)yr);
      if (v < 0.0)
        v = 0.0;
      f = (double)xr * bgi_sqrt(v);
      span = bgi_round(f);
    }
    sy = g_vy1 + y + yy;
    if (sy < 0 || sy >= BGI_SCREEN_H)
      continue;
    if (g_clip && (sy < g_vy1 || sy > g_vy2))
      continue;
    for (xx = -span; xx <= span; xx++)
    {
      sx = g_vx1 + x + xx;
      if (sx < 0 || sx >= BGI_SCREEN_W)
        continue;
      if (g_clip && (sx < g_vx1 || sx > g_vx2))
        continue;
      bgi_fill_pixel_screen(sx, sy);
    }
  }
}

void drawpoly(int count, const int* points)
{
  int i;
  if (count < 2 || points == 0)
    return;
  for (i = 0; i < count; i++)
  {
    int j;
    j = (i + 1) % count;
    bgi_draw_line_rel(points[2 * i], points[2 * i + 1], points[2 * j], points[2 * j + 1], g_color, 1);
  }
}

void fillpoly(int count, const int* points)
{
  int i;
  if (count < 3 || points == 0)
    return;
  bgi_fill_polygon_rel(count, points);
  /* FillPoly also draws the polygon border in the current drawing color. */
  for (i = 0; i < count; i++)
  {
    int j;
    j = (i + 1) % count;
    bgi_draw_line_rel(points[2 * i], points[2 * i + 1], points[2 * j], points[2 * j + 1], g_color, 1);
  }
}

void outtextxy(int x, int y, const char* text)
{
  bgi_draw_text_at(x, y, text);
}

void outtext(const char* text)
{
  int len, cw, chh, prev_vert;
  if (text == 0)
    return;
  bgi_draw_text_at(g_x, g_y, text);
  len = bgi_strlen(text);
  cw = bgi_char_cell_w();
  chh = bgi_char_cell_h();
  prev_vert = 0;
  (void)prev_vert;
  if (g_text_direction == VertDir)
  {
    /* OutText advances in the text direction. */
    g_y -= len * cw;
    (void)chh;
  }
  else
  {
    g_x += len * cw;
  }
}

int textwidth(const char* text)
{
  int len, cw, chh;
  len = bgi_strlen(text);
  cw = bgi_char_cell_w();
  chh = bgi_char_cell_h();
  if (g_text_direction == VertDir)
  {
    (void)len;
    return chh;
  }
  return len * cw;
}

int textheight(const char* text)
{
  int len, cw, chh;
  len = bgi_strlen(text);
  cw = bgi_char_cell_w();
  chh = bgi_char_cell_h();
  if (g_text_direction == VertDir)
    return len * cw;
  return chh;
}

int getmaxx(void)
{
  return BGI_SCREEN_W - 1;
}

int getmaxy(void)
{
  return BGI_SCREEN_H - 1;
}

int getx(void)
{
  return g_x;
}

int gety(void)
{
  return g_y;
}

void setviewport(int x1, int y1, int x2, int y2, int clip)
{
  if (x1 < 0 || y1 < 0 || x2 < 0 || y2 < 0 || x1 > x2 || y1 > y2 || x2 > BGI_SCREEN_W - 1 || y2 > BGI_SCREEN_H - 1)
  {
    g_error = grError;
    return;
  }
  g_vx1 = x1;
  g_vy1 = y1;
  g_vx2 = x2;
  g_vy2 = y2;
  g_clip = clip ? ClipOn : ClipOff;
  g_x = 0;
  g_y = 0;
}

void clearviewport(void)
{
  int x, y, color;
  color = g_bkcolor & 0xFF;
  for (y = g_vy1; y <= g_vy2; y++)
  {
    if (y < 0 || y >= BGI_SCREEN_H)
      continue;
    for (x = g_vx1; x <= g_vx2; x++)
    {
      if (x < 0 || x >= BGI_SCREEN_W)
        continue;
      g_fb[(unsigned long)y * BGI_SCREEN_W + x] = (unsigned char)color;
    }
  }
  g_x = 0;
  g_y = 0;
}

int getpixel(int x, int y)
{
  return bgi_getpixel_rel(x, y);
}

void putpixel(int x, int y, int color)
{
  bgi_plot_rel(x, y, color, 0);
}

unsigned imagesize(int x1, int y1, int x2, int y2)
{
  unsigned long w, h, total;
  w = (unsigned long)(x2 >= x1 ? x2 - x1 + 1 : x1 - x2 + 1);
  h = (unsigned long)(y2 >= y1 ? y2 - y1 + 1 : y1 - y2 + 1);
  total = 6UL + w * h;
  if (total > 0xFFFFUL)
  {
    g_error = grError;
    return 0xFFFFU;
  }
  return (unsigned)total;
}

void getimage(int x1, int y1, int x2, int y2, void* dst)
{
  unsigned char* out;
  int w, h, x, y, sx, sy;
  if (dst == 0)
    return;
  if (x1 > x2)
  {
    int t = x1;
    x1 = x2;
    x2 = t;
  }
  if (y1 > y2)
  {
    int t = y1;
    y1 = y2;
    y2 = t;
  }
  w = x2 - x1 + 1;
  h = y2 - y1 + 1;
  out = (unsigned char*)dst;
  out[0] = (unsigned char)(w & 0xFF);
  out[1] = (unsigned char)((w >> 8) & 0xFF);
  out[2] = (unsigned char)(h & 0xFF);
  out[3] = (unsigned char)((h >> 8) & 0xFF);
  out[4] = 0xDE;
  out[5] = 0xAD;
  out += 6;
  for (y = 0; y < h; y++)
  {
    sy = g_vy1 + y1 + y;
    for (x = 0; x < w; x++)
    {
      sx = g_vx1 + x1 + x;
      *out++ = bgi_read_screen(sx, sy);
    }
  }
}

void putimage(int x, int y, const void* src, int op)
{
  const unsigned char* p;
  int w, h, off, xx, yy, sx, sy, c, old;
  if (src == 0)
    return;
  p = (const unsigned char*)src;
  w = (int)p[0] | ((int)p[1] << 8);
  h = (int)p[2] | ((int)p[3] << 8);
  if (w <= 0 || h <= 0 || w > BGI_SCREEN_W * 2 || h > BGI_SCREEN_H * 2)
    return;
  if (p[4] == 0xDE && p[5] == 0xAD)
    off = 6;
  else
    off = 4;
  p += off;
  for (yy = 0; yy < h; yy++)
  {
    sy = g_vy1 + y + yy;
    if (sy < 0 || sy >= BGI_SCREEN_H)
      continue;
    if (g_clip && (sy < g_vy1 || sy > g_vy2))
      continue;
    for (xx = 0; xx < w; xx++)
    {
      sx = g_vx1 + x + xx;
      if (sx < 0 || sx >= BGI_SCREEN_W)
        continue;
      if (g_clip && (sx < g_vx1 || sx > g_vx2))
        continue;
      c = (int)p[yy * w + xx];
      old = (int)g_fb[(unsigned long)sy * BGI_SCREEN_W + sx];
      if (op == XORPut)
        c = old ^ c;
      else if (op == OrPut)
        c = old | c;
      else if (op == AndPut)
        c = old & c;
      else if (op == NotPut)
        c = (~c) & 0xFF;
      g_fb[(unsigned long)sy * BGI_SCREEN_W + sx] = (unsigned char)(c & 0xFF);
    }
  }
}

int installuserdriver(const char* name, ...)
{
  if (name != 0 && name[0] != '\0')
  {
    bgi_strcopy(g_driver_name, name, sizeof(g_driver_name));
    if (g_user_driver_count < 10)
    {
      bgi_strcopy(g_user_driver[g_user_driver_count], name, 16);
      g_user_driver_count++;
    }
  }
  return 0;
}

int registerbgidriver(void* driver)
{
  (void)driver;
  return 0;
}

const char* getdrivername(void)
{
  if (g_driver_name[0] == '\0')
    bgi_strcopy(g_driver_name, "VGA256", sizeof(g_driver_name));
  return g_driver_name;
}

void graphdefaults(void)
{
  bgi_default_state();
  bgi_reset_palette();
}

void detectgraph(int* driver, int* mode)
{
  int d, m;
  d = VGA;
  m = VGAHi;
  if (driver != 0)
    *driver = d;
  if (mode != 0)
    *mode = m;
  g_driver = d;
  g_mode = m;
  g_error = grOk;
}

void setwritemode(int mode)
{
  if (mode == XORPut || mode == CopyPut)
    g_write_mode = mode;
}

void settextstyle(int font, int direction, int charsize)
{
  if (font < 0 || font > 20)
  {
    g_error = grInvalidFontNum;
    font = DefaultFont;
    charsize = 1;
  }
  if (direction != HorizDir && direction != VertDir)
  {
    g_error = grError;
    return;
  }
  if (charsize < 0)
  {
    g_error = grError;
    return;
  }
  g_text_font = font;
  g_text_direction = direction;
  g_text_charsize = charsize;
}

void settextjustify(int horiz, int vert)
{
  if (horiz < LeftText || horiz > RightText || vert < BottomText || vert > TopText)
  {
    g_error = grError;
    return;
  }
  g_text_horiz = horiz;
  g_text_vert = vert;
}

void setusercharsize(int multx, int divx, int multy, int divy)
{
  if (multx <= 0 || divx <= 0 || multy <= 0 || divy <= 0)
  {
    g_error = grError;
    return;
  }
  g_user_multx = multx;
  g_user_divx = divx;
  g_user_multy = multy;
  g_user_divy = divy;
  g_text_charsize = UserCharSize;
}

int graphresult(void)
{
  int e;
  e = g_error;
  g_error = grOk;
  return e;
}

const char* grapherrormsg(int errcode)
{
  switch (errcode)
  {
    case grOk:
      return "No error";
    case grNoInitGraph:
      return "(BGI) graphics not installed";
    case grNotDetected:
      return "Graphics hardware not detected";
    case grFileNotFound:
      return "Device driver file not found";
    case grInvalidDriver:
      return "Invalid device driver file";
    case grNoLoadMem:
      return "Not enough memory to load driver";
    case grNoScanMem:
      return "Out of memory in scan fill";
    case grNoFloodMem:
      return "Out of memory in flood fill";
    case grFontNotFound:
      return "Font file not found";
    case grNoFontMem:
      return "Not enough memory to load font";
    case grInvalidMode:
      return "Invalid graphics mode for selected driver";
    case grError:
      return "Graphics error";
    case grIOerror:
      return "Graphics I/O error";
    case grInvalidFont:
      return "Invalid font file";
    case grInvalidFontNum:
      return "Invalid font number";
    case grInvalidVersion:
      return "Invalid version";
    default:
      return "Graphics error";
  }
}

unsigned char BGI_FAR* framebuffer(void)
{
#ifdef __TURBOC__
  if (g_fb == 0)
    g_fb = (unsigned char BGI_FAR*)MK_FP(0xA000, 0x0000);
#endif
  return g_fb;
}

/* ------------------------------------------------------------------------- */
/* Additional Graph helpers used by the game/UI                              */
/* ------------------------------------------------------------------------- */

void arc(int x, int y, int stangle, int endangle, int radius)
{
  if (radius < 0)
    radius = -radius;
  bgi_draw_ellipse_rel(x, y, stangle, endangle, radius, radius, g_color, 1);
}

void pieslice(int x, int y, int stangle, int endangle, int radius)
{
  int pts[2 * 129];
  int i, steps, span, st, en, n;
  if (radius < 0)
    radius = -radius;
  st = stangle % 360;
  if (st < 0)
    st += 360;
  en = endangle % 360;
  if (en < 0)
    en += 360;
  if (st == 0 && en == 0)
    en = 360;
  span = en - st;
  if (span <= 0)
    span += 360;
  steps = span / 3 + 2;
  if (steps > 128)
    steps = 128;
  pts[0] = x;
  pts[1] = y;
  n = 1;
  for (i = 0; i <= steps; i++)
  {
    int a;
    a = st + span * i / steps;
    pts[2 * n] = x + bgi_round((double)radius * bgi_cos_deg(a));
    pts[2 * n + 1] = y - bgi_round((double)radius * bgi_sin_deg(a));
    n++;
  }
  bgi_fill_polygon_rel(n, pts);
  for (i = 0; i < n; i++)
  {
    int j;
    j = (i + 1) % n;
    bgi_draw_line_rel(pts[2 * i], pts[2 * i + 1], pts[2 * j], pts[2 * j + 1], g_color, 1);
  }
  bgi_set_arc_coords(x, y, st, en, radius, radius);
}

void sector(int x, int y, int stangle, int endangle, int xradius, int yradius)
{
  int pts[2 * 129];
  int i, steps, span, st, en, n;
  if (xradius < 0)
    xradius = -xradius;
  if (yradius < 0)
    yradius = -yradius;
  st = stangle % 360;
  if (st < 0)
    st += 360;
  en = endangle % 360;
  if (en < 0)
    en += 360;
  if (st == 0 && en == 0)
    en = 360;
  span = en - st;
  if (span <= 0)
    span += 360;
  steps = span / 3 + 2;
  if (steps > 128)
    steps = 128;
  pts[0] = x;
  pts[1] = y;
  n = 1;
  for (i = 0; i <= steps; i++)
  {
    int a;
    a = st + span * i / steps;
    pts[2 * n] = x + bgi_round((double)xradius * bgi_cos_deg(a));
    pts[2 * n + 1] = y - bgi_round((double)yradius * bgi_sin_deg(a));
    n++;
  }
  bgi_fill_polygon_rel(n, pts);
  for (i = 0; i < n; i++)
  {
    int j;
    j = (i + 1) % n;
    bgi_draw_line_rel(pts[2 * i], pts[2 * i + 1], pts[2 * j], pts[2 * j + 1], g_color, 1);
  }
  bgi_set_arc_coords(x, y, st, en, xradius, yradius);
}

void floodfill(int x, int y, int border)
{
  static int stack_x[2048];
  static int stack_y[2048];
  static int sp;
  int seed, old, fill;
  int seedx, seedy;
  int xl, xr, i;
  int minx, miny, maxx, maxy;
  if (!bgi_clip_ok(g_vx1 + x, g_vy1 + y))
    return;
  seed = bgi_getpixel_rel(x, y);
  if (seed == border)
    return;
  fill = g_fill_color & 0xFF;
  if (seed == fill)
    return;
  old = seed;
  minx = g_clip ? 0 : -g_vx1;
  miny = g_clip ? 0 : -g_vy1;
  maxx = g_clip ? (g_vx2 - g_vx1) : (BGI_SCREEN_W - 1 - g_vx1);
  maxy = g_clip ? (g_vy2 - g_vy1) : (BGI_SCREEN_H - 1 - g_vy1);
  if (!g_clip)
  {
    if (minx + g_vx1 < 0)
      minx = -g_vx1;
    if (miny + g_vy1 < 0)
      miny = -g_vy1;
    if (maxx + g_vx1 >= BGI_SCREEN_W)
      maxx = BGI_SCREEN_W - 1 - g_vx1;
    if (maxy + g_vy1 >= BGI_SCREEN_H)
      maxy = BGI_SCREEN_H - 1 - g_vy1;
  }
  sp = 0;
  stack_x[sp] = x;
  stack_y[sp] = y;
  sp++;
  while (sp > 0)
  {
    sp--;
    seedx = stack_x[sp];
    seedy = stack_y[sp];
    if (bgi_getpixel_rel(seedx, seedy) != old)
      continue;
    xl = seedx;
    while (xl > minx && bgi_getpixel_rel(xl - 1, seedy) == old)
      xl--;
    xr = seedx;
    while (xr < maxx && bgi_getpixel_rel(xr + 1, seedy) == old)
      xr++;
    for (i = xl; i <= xr; i++)
      bgi_plot_rel(i, seedy, fill, 0);
    if (seedy > miny)
    {
      for (i = xl; i <= xr; i++)
      {
        if (bgi_getpixel_rel(i, seedy - 1) == old)
        {
          if (sp < 2048)
          {
            stack_x[sp] = i;
            stack_y[sp] = seedy - 1;
            sp++;
          }
          else
          {
            g_error = grNoFloodMem;
            return;
          }
        }
      }
    }
    if (seedy < maxy)
    {
      for (i = xl; i <= xr; i++)
      {
        if (bgi_getpixel_rel(i, seedy + 1) == old)
        {
          if (sp < 2048)
          {
            stack_x[sp] = i;
            stack_y[sp] = seedy + 1;
            sp++;
          }
          else
          {
            g_error = grNoFloodMem;
            return;
          }
        }
      }
    }
  }
}

void setallpalette(const unsigned char* palette)
{
  int i, size;
  if (palette == 0)
    return;
  size = palette[0];
  if (size > 16)
    size = 16;
  for (i = 0; i < size; i++)
  {
    int c;
    c = (signed char)palette[1 + i];
    if (c >= 0 && c < 16)
    {
      g_palette[i][0] = g_ega_rgb[c][0];
      g_palette[i][1] = g_ega_rgb[c][1];
      g_palette[i][2] = g_ega_rgb[c][2];
    }
  }
}

void setgraphmode(int mode)
{
  if (mode < 0 || mode > 5)
  {
    g_error = grInvalidMode;
    return;
  }
  g_mode = mode;
}

int getgraphmode(void)
{
  return g_mode;
}
int getmaxmode(void)
{
  return VGAHi;
}

void getmoderange(int driver, int* lomode, int* himode)
{
  int lo, hi;
  switch (driver)
  {
    case CGA:
      lo = CGAC0;
      hi = CGAHi;
      break;
    case MCGA:
      lo = 0;
      hi = 5;
      break;
    case EGA:
      lo = 0;
      hi = 1;
      break;
    case EGA64:
      lo = 0;
      hi = 1;
      break;
    case EGAMono:
      lo = 3;
      hi = 3;
      break;
    case HercMono:
      lo = 0;
      hi = 0;
      break;
    case ATT400:
      lo = 0;
      hi = 5;
      break;
    case VGA:
      lo = 0;
      hi = 2;
      break;
    case PC3270:
      lo = 0;
      hi = 0;
      break;
    case IBM8514:
      lo = 0;
      hi = 1;
      break;
    default:
      lo = 0;
      hi = 0;
      break;
  }
  if (lomode != 0)
    *lomode = lo;
  if (himode != 0)
    *himode = hi;
}

const char* getmodename(int mode)
{
  switch (mode)
  {
    case 0:
      return "VGALo";
    case 1:
      return "VGAMed";
    case 2:
      return "VGAHi";
    case 3:
      return "CGAC0";
    case 4:
      return "CGAHi";
    case 5:
      return "MCGAHi";
    default:
      return "Unknown";
  }
}

void restorecrtmode(void)
{
  g_initialized = 0;
}

void setvisualpage(int page)
{
  g_visual_page = page;
}
void setactivepage(int page)
{
  g_active_page = page;
}
int getpalettesize(void)
{
  return 16;
}

void getdefaultpalette(unsigned char* palette)
{
  int i;
  if (palette == 0)
    return;
  palette[0] = 16;
  for (i = 0; i < 16; i++)
    palette[1 + i] = (unsigned char)i;
}

void getlineinfo(LineSettingsType* ls)
{
  if (ls == 0)
    return;
  ls->lineStyle = g_line_style;
  ls->pattern = g_line_pattern;
  ls->thickness = g_line_thickness;
}

void getfillsettings(FillSettingsType* fs)
{
  if (fs == 0)
    return;
  fs->pattern = g_fill_style;
  fs->color = g_fill_color;
}

void getfillpattern(unsigned char* pattern)
{
  int i;
  if (pattern == 0)
    return;
  for (i = 0; i < 8; i++)
    pattern[i] = g_fill_pattern[i];
}

void gettextsettings(TextSettingsType* ts)
{
  if (ts == 0)
    return;
  ts->font = g_text_font;
  ts->direction = g_text_direction;
  ts->charSize = g_text_charsize;
  ts->horiz = g_text_horiz;
  ts->vert = g_text_vert;
}

void getviewsettings(ViewPortType* vp)
{
  if (vp == 0)
    return;
  vp->x1 = g_vx1;
  vp->y1 = g_vy1;
  vp->x2 = g_vx2;
  vp->y2 = g_vy2;
  vp->clip = g_clip;
}

void getarccoords(ArcCoordsType* ac)
{
  if (ac == 0)
    return;
  ac->x = g_arc_x;
  ac->y = g_arc_y;
  ac->xstart = g_arc_xstart;
  ac->ystart = g_arc_ystart;
  ac->xend = g_arc_xend;
  ac->yend = g_arc_yend;
}

void getaspectratio(int* xasp, int* yasp)
{
  if (xasp != 0)
    *xasp = g_aspect_x;
  if (yasp != 0)
    *yasp = g_aspect_y;
}

void setaspectratio(int xasp, int yasp)
{
  if (xasp <= 0 || yasp <= 0)
  {
    g_error = grError;
    return;
  }
  g_aspect_x = xasp;
  g_aspect_y = yasp;
}

int getmaxcolor(void)
{
  return BGI_MAX_COLOR;
}

int installuserfont(const char* filename)
{
  (void)filename;
  return 0;
}

int registerbgifont(void* font)
{
  (void)font;
  return 0;
}

void setgraphbufsize(unsigned bufsize)
{
  (void)bufsize;
}

const char* getgraphmode_name(void)
{
  return getmodename(g_mode);
}

/* ------------------------------------------------------------------------- */
/* Pascal Graph-style wrappers (Turbo Pascal names, C spelling)              */
/* ------------------------------------------------------------------------- */

void InitGraph(int* graphdriver, int* graphmode, const char* pathtodriver)
{
  int d, m;
  d = graphdriver != 0 ? *graphdriver : Detect;
  m = graphmode != 0 ? *graphmode : 0;
  initgraph(d, m, pathtodriver);
  if (graphdriver != 0)
    *graphdriver = g_driver;
  if (graphmode != 0)
    *graphmode = g_mode;
}

void DetectGraph(int* graphdriver, int* graphmode)
{
  detectgraph(graphdriver, graphmode);
}

void CloseGraph(void)
{
  closegraph();
}
void RestoreCrtMode(void)
{
  restorecrtmode();
}
void GraphDefaults(void)
{
  graphdefaults();
}
void ClearDevice(void)
{
  cleardevice();
}

void SetColor(int color)
{
  setcolor(color);
}
void SetBkColor(int color)
{
  setbkcolor(color);
}
int GetColor(void)
{
  return getcolor();
}
int GetBkColor(void)
{
  return getbkcolor();
}
int GetMaxColor(void)
{
  return getmaxcolor();
}
int GetMaxX(void)
{
  return getmaxx();
}
int GetMaxY(void)
{
  return getmaxy();
}
int GetX(void)
{
  return getx();
}
int GetY(void)
{
  return gety();
}

void SetPalette(int colornum, int color)
{
  if (colornum < 0 || colornum > 255)
    return;
  if (color < 0)
  {
    if (colornum < 16)
    {
      g_palette[colornum][0] = g_ega_rgb[colornum][0];
      g_palette[colornum][1] = g_ega_rgb[colornum][1];
      g_palette[colornum][2] = g_ega_rgb[colornum][2];
    }
  }
  else if (color < 16)
  {
    g_palette[colornum][0] = g_ega_rgb[color][0];
    g_palette[colornum][1] = g_ega_rgb[color][1];
    g_palette[colornum][2] = g_ega_rgb[color][2];
  }
}

void GetPalette(unsigned char* palette)
{
  int i;
  if (palette == 0)
    return;
  palette[0] = 16;
  for (i = 0; i < 16; i++)
    palette[1 + i] = (unsigned char)i;
}

void SetAllPalette(const unsigned char* palette)
{
  setallpalette(palette);
}
void SetRGBPalette(int colornum, int red, int green, int blue)
{
  setrgbpalette(colornum, red, green, blue);
}
void GetDefaultPalette(unsigned char* palette)
{
  getdefaultpalette(palette);
}
int GetPaletteSize(void)
{
  return getpalettesize();
}

void SetFillStyle(int pattern, int color)
{
  setfillstyle(pattern, color);
}
void SetFillPattern(const unsigned char* pattern, int color)
{
  setfillpattern(pattern, color);
}
void GetFillSettings(FillSettingsType* fillinfo)
{
  getfillsettings(fillinfo);
}
void GetFillPattern(unsigned char* pattern)
{
  getfillpattern(pattern);
}

void SetLineStyle(int linestyle, unsigned int pattern, int thickness)
{
  setlinestyle(linestyle, pattern, thickness);
}
void GetLineSettings(LineSettingsType* lineinfo)
{
  getlineinfo(lineinfo);
}

void MoveTo(int x, int y)
{
  moveto(x, y);
}
void MoveRel(int dx, int dy)
{
  moverel(dx, dy);
}
void LineTo(int x, int y)
{
  lineto(x, y);
}
void LineRel(int dx, int dy)
{
  linerel(dx, dy);
}
void Line(int x1, int y1, int x2, int y2)
{
  line(x1, y1, x2, y2);
}
void Rectangle(int x1, int y1, int x2, int y2)
{
  rectangle(x1, y1, x2, y2);
}
void Bar(int x1, int y1, int x2, int y2)
{
  bar(x1, y1, x2, y2);
}
void Bar3D(int x1, int y1, int x2, int y2, int depth, int top)
{
  bar3d(x1, y1, x2, y2, depth, top);
}
void DrawPoly(int numpoints, const int* polypoints)
{
  drawpoly(numpoints, polypoints);
}
void FillPoly(int numpoints, const int* polypoints)
{
  fillpoly(numpoints, polypoints);
}
void FloodFill(int x, int y, int border)
{
  floodfill(x, y, border);
}

void Circle(int x, int y, int radius)
{
  circle(x, y, radius);
}
void Arc(int x, int y, int stangle, int endangle, int radius)
{
  arc(x, y, stangle, endangle, radius);
}
void Ellipse(int x, int y, int stangle, int endangle, int xradius, int yradius)
{
  ellipse(x, y, stangle, endangle, xradius, yradius);
}
void FillEllipse(int x, int y, int xradius, int yradius)
{
  fillellipse(x, y, xradius, yradius);
}
void PieSlice(int x, int y, int stangle, int endangle, int radius)
{
  pieslice(x, y, stangle, endangle, radius);
}
void Sector(int x, int y, int stangle, int endangle, int xradius, int yradius)
{
  sector(x, y, stangle, endangle, xradius, yradius);
}
void GetArcCoords(ArcCoordsType* arccoords)
{
  getarccoords(arccoords);
}
void GetAspectRatio(int* xasp, int* yasp)
{
  getaspectratio(xasp, yasp);
}
void SetAspectRatio(int xasp, int yasp)
{
  setaspectratio(xasp, yasp);
}

void ClearViewPort(void)
{
  clearviewport();
}
void SetViewPort(int x1, int y1, int x2, int y2, int clip)
{
  setviewport(x1, y1, x2, y2, clip);
}
void GetViewSettings(ViewPortType* viewport)
{
  getviewsettings(viewport);
}

void PutPixel(int x, int y, int pixel)
{
  putpixel(x, y, pixel);
}
int GetPixel(int x, int y)
{
  return getpixel(x, y);
}
void SetWriteMode(int writemode)
{
  setwritemode(writemode);
}

unsigned ImageSize(int x1, int y1, int x2, int y2)
{
  return imagesize(x1, y1, x2, y2);
}
void GetImage(int x1, int y1, int x2, int y2, void* bitmap)
{
  getimage(x1, y1, x2, y2, bitmap);
}
void PutImage(int x, int y, const void* bitmap, int bitblt)
{
  putimage(x, y, bitmap, bitblt);
}

void OutText(const char* text)
{
  outtext(text);
}
void OutTextXY(int x, int y, const char* text)
{
  outtextxy(x, y, text);
}
int TextWidth(const char* text)
{
  return textwidth(text);
}
int TextHeight(const char* text)
{
  return textheight(text);
}
void SetTextStyle(int font, int direction, int charsize)
{
  settextstyle(font, direction, charsize);
}
void SetTextJustify(int horiz, int vert)
{
  settextjustify(horiz, vert);
}
void SetUserCharSize(int multx, int divx, int multy, int divy)
{
  setusercharsize(multx, divx, multy, divy);
}
void GetTextSettings(TextSettingsType* textinfo)
{
  gettextsettings(textinfo);
}

int GraphResult(void)
{
  return graphresult();
}
const char* GraphErrorMsg(int errorcode)
{
  return grapherrormsg(errorcode);
}
const char* GetDriverName(void)
{
  return getdrivername();
}
int RegisterBGIDriver(void* driver)
{
  return registerbgidriver(driver);
}
int RegisterBGIFont(void* font)
{
  return registerbgifont(font);
}
int InstallUserDriver(const char* filename, void* autodetect)
{
  return installuserdriver(filename, autodetect);
}
int InstallUserFont(const char* filename)
{
  return installuserfont(filename);
}
void SetGraphBufSize(unsigned bufsize)
{
  setgraphbufsize(bufsize);
}
void SetGraphMode(int mode)
{
  setgraphmode(mode);
}
int GetGraphMode(void)
{
  return getgraphmode();
}
int GetMaxMode(void)
{
  return getmaxmode();
}
void GetModeRange(int driver, int* lomode, int* himode)
{
  getmoderange(driver, lomode, himode);
}
const char* GetModeName(int mode)
{
  return getmodename(mode);
}
void SetVisualPage(int page)
{
  setvisualpage(page);
}
void SetActivePage(int page)
{
  setactivepage(page);
}
