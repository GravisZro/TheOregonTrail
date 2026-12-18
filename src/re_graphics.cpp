#include "re_graphics.h"
#include "asset_loader.h"
#include "assets_data.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace re_graphics
{
  const int kWidth = 320;
  const int kHeight = 200;
  static std::vector<uint8_t> g_fb(kWidth* kHeight, 0);
  static int g_color = 15, g_bkcolor = 0, g_x = 0, g_y = 0;
  static int g_fillStyle = 1, g_fillColor = 15;
  static int g_lineStyle = 0, g_lineThickness = 1;
  static unsigned g_linePattern = 0xffff;
  static uint8_t g_palette[256][3] {};
  static int g_vx1 = 0, g_vy1 = 0, g_vx2 = kWidth - 1, g_vy2 = kHeight - 1;
  static bool g_vclip = false;
  static void plot(int x, int y, int c)
  {
    if (g_vclip)
    {
      if (x < g_vx1 || x > g_vx2 || y < g_vy1 || y > g_vy2)
        return;
    }
    if (x >= 0 && x < kWidth && y >= 0 && y < kHeight)
      g_fb[(size_t)y * kWidth + x] = (uint8_t)c;
  }
  static bool fillPatternBit(int style, int x, int y)
  {
    if (style == 0)
      return false;
    if (style == 1)
      return true;
    int row = ((y % 8) + 8) % 8, col = ((x % 8) + 8) % 8;
    switch (style)
    {
      case 2:
        return row == 0;
      case 3:
        return (row + col) % 4 == 0;
      case 4:
        return (row + col) % 2 == 0;
      case 5:
        return (row - col + 8) % 2 == 0;
      case 6:
        return (row - col + 8) % 4 == 0;
      case 7:
        return (row % 2 == 0) || (col % 2 == 0);
      case 8:
        return ((row ^ col) & 1) == 0;
      case 9:
        return (row % 2 == 0) && (col % 2 == 0);
      case 10:
        return row == 0 && (col % 2 == 0);
      case 11:
        return row == 0 && col == 0;
      default:
        return true;
    }
  }
  void initgraph(int, int, const std::string&)
  {
    cleardevice();
  }
  void closegraph()
  {
  }
  void cleardevice()
  {
    std::fill(g_fb.begin(), g_fb.end(), (uint8_t)g_bkcolor);
  }
  void setcolor(int c)
  {
    g_color = c;
  }
  void setbkcolor(int c)
  {
    g_bkcolor = c;
  }
  void setpalette(int index, Color c)
  {
    if (index >= 0 && index < 256)
    {
      g_palette[index][0] = c.r;
      g_palette[index][1] = c.g;
      g_palette[index][2] = c.b;
    }
  }
  void setrgbpalette(int index, int r, int g, int b)
  {
    if (index >= 0 && index < 256)
    {
      g_palette[index][0] = (uint8_t)r;
      g_palette[index][1] = (uint8_t)g;
      g_palette[index][2] = (uint8_t)b;
    }
  }
  void getpalette(int index, Color& out)
  {
    if (index >= 0 && index < 256)
    {
      out.r = g_palette[index][0];
      out.g = g_palette[index][1];
      out.b = g_palette[index][2];
    }
  }
  void setfillstyle(int style, int color)
  {
    g_fillStyle = style;
    g_fillColor = color;
  }
  void setlinestyle(int style, unsigned pattern, int thickness)
  {
    g_lineStyle = style;
    g_linePattern = (unsigned short)pattern;
    g_lineThickness = std::max(1, thickness);
  }
  void moveto(int x, int y)
  {
    g_x = x;
    g_y = y;
  }
  void line(int x1, int y1, int x2, int y2)
  {
    int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    int step = 0;
    while (true)
    {
      bool on = true;
      if (g_lineStyle == 2)
        on = (g_linePattern & (1u << (15 - (step & 15)))) != 0;
      else if (g_lineStyle == 3)
        on = (step & 1) == 0;
      else if (g_lineStyle == 4)
        on = (step & 1) != 0;
      if (on)
        for (int t = 0; t < g_lineThickness; ++t)
          plot(x1, y1 + t, g_color);
      ++step;
      if (x1 == x2 && y1 == y2)
        break;
      int e2 = 2 * err;
      if (e2 >= dy)
      {
        err += dy;
        x1 += sx;
      }
      if (e2 <= dx)
      {
        err += dx;
        y1 += sy;
      }
    }
  }
  void lineto(int x, int y)
  {
    line(g_x, g_y, x, y);
    g_x = x;
    g_y = y;
  }
  void linerel(int dx, int dy)
  {
    line(g_x, g_y, g_x + dx, g_y + dy);
    g_x += dx;
    g_y += dy;
  }
  void rectangle(int x1, int y1, int x2, int y2)
  {
    line(x1, y1, x2, y1);
    line(x2, y1, x2, y2);
    line(x2, y2, x1, y2);
    line(x1, y2, x1, y1);
  }
  void bar(int x1, int y1, int x2, int y2)
  {
    if (x1 > x2)
      std::swap(x1, x2);
    if (y1 > y2)
      std::swap(y1, y2);
    for (int y = std::max(0, y1); y <= std::min(kHeight - 1, y2); ++y)
      for (int x = std::max(0, x1); x <= std::min(kWidth - 1, x2); ++x)
        if (fillPatternBit(g_fillStyle, x, y))
          plot(x, y, g_fillColor);
  }
  void bar3d(int x1, int y1, int x2, int y2, int depth, int top)
  {
    bar(x1, y1, x2, y2);
    if (depth > 0)
    {
      line(x1, y1, x2, y1);
      line(x2, y1, x2 + depth, y1 - depth);
      line(x2, y2, x2 + depth, y2 - depth);
      line(x2 + depth, y1 - depth, x2 + depth, y2 - depth);
      line(x2, y2, x1, y2);
      line(x1, y1, x1, y2);
      if (top)
      {
        line(x2, y1, x2 + depth, y1 - depth);
        line(x1, y1, x1 + depth, y1 - depth);
        line(x1 + depth, y1 - depth, x2 + depth, y1 - depth);
      }
    }
  }
  void circle(int x, int y, int r)
  {
    ellipse(x, y, 0, 360, r, r);
  }
  void ellipse(int x, int y, int, int, int xr, int yr)
  {
    if (xr < 0)
      xr = -xr;
    if (yr < 0)
      yr = -yr;
    if (xr == 0 && yr == 0)
    {
      plot(x, y, g_color);
      return;
    }
    // Midpoint ellipse rasterization (connected 4-symmetric octants).
    long long x0 = 0, y0 = yr;
    long long a2 = (long long)xr * xr, b2 = (long long)yr * yr;
    long long d1 = b2 - a2 * yr + a2 / 4;
    long long dx = 0, dy = 2 * a2 * y0;
    auto p4 = [&](long long px, long long py)
    {
      plot(x + (int)px, y + (int)py, g_color);
      plot(x - (int)px, y + (int)py, g_color);
      plot(x + (int)px, y - (int)py, g_color);
      plot(x - (int)px, y - (int)py, g_color);
    };
    while (dx < dy)
    {
      p4(x0, y0);
      if (d1 < 0)
      {
        ++x0;
        dx += 2 * b2;
        d1 += dx + b2;
      }
      else
      {
        ++x0;
        --y0;
        dx += 2 * b2;
        dy -= 2 * a2;
        d1 += dx - dy + b2;
      }
    }
    long long d2 = b2 * (x0 + 1) * (x0 + 1) + a2 * (y0 - 1) * (y0 - 1) - a2 * b2;
    while (y0 >= 0)
    {
      p4(x0, y0);
      if (d2 > 0)
      {
        --y0;
        dy -= 2 * a2;
        d2 += a2 - dy;
      }
      else
      {
        --y0;
        ++x0;
        dx += 2 * b2;
        dy -= 2 * a2;
        d2 += dx - dy + a2;
      }
    }
  }
  void fillellipse(int x, int y, int xr, int yr)
  {
    if (xr < 0)
      xr = -xr;
    if (yr < 0)
      yr = -yr;
    for (int yy = -yr; yy <= yr; ++yy)
    {
      for (int xx = -xr; xx <= xr; ++xx)
      {
        if ((long long)xx * xx * yr * yr + (long long)yy * yy * xr * xr <= (long long)xr * xr * yr * yr)
          if (fillPatternBit(g_fillStyle, x + xx, y + yy))
            plot(x + xx, y + yy, g_fillColor);
      }
    }
  }
  // BGI polygon API: count is the number of vertices, and pts holds
  // count (x,y) integer pairs (2*count ints), e.g. FillPoly(4, points).
  void drawpoly(int count, const int* pts)
  {
    if (count < 2 || !pts)
      return;
    for (int i = 0; i < count; ++i)
    {
      int j = (i + 1) % count;
      line(pts[2 * i], pts[2 * i + 1], pts[2 * j], pts[2 * j + 1]);
    }
  }
  void fillpoly(int count, const int* pts)
  {
    if (count < 3 || !pts)
      return;
    int minY = pts[1], maxY = pts[1];
    for (int i = 0; i < count; ++i)
    {
      minY = std::min(minY, pts[2 * i + 1]);
      maxY = std::max(maxY, pts[2 * i + 1]);
    }
    for (int y = std::max(0, minY); y <= std::min(kHeight - 1, maxY); ++y)
    {
      std::vector<int> xs;
      for (int i = 0, j = count - 1; i < count; j = i, ++i)
      {
        int yi = pts[2 * i + 1], yj = pts[2 * j + 1];
        if ((yi <= y && yj > y) || (yj <= y && yi > y))
        {
          int x = pts[2 * i] + (int)((double)(y - yi) * (pts[2 * j] - pts[2 * i]) / (yj - yi));
          xs.push_back(x);
        }
      }
      std::sort(xs.begin(), xs.end());
      for (size_t k = 0; k + 1 < xs.size(); k += 2)
        for (int x = xs[k]; x <= xs[k + 1]; ++x)
          if (fillPatternBit(g_fillStyle, x, y))
            plot(x, y, g_fillColor);
    }
    drawpoly(count, pts);
  }
  static const BitmapFont& gDebugFont()
  {
    static BitmapFont font;
    static bool init = false;
    if (!init)
    {
      font.decodeGft(asset_bit8x8_gft, asset_bit8x8_gft_size);
      init = true;
    }
    return font;
  }
  void outtextxy(int x, int y, const std::string& text)
  {
    const BitmapFont& font = gDebugFont();
    int cx = x;
    for (unsigned char ch : text)
    {
      if (font.valid)
      {
        int gw = std::max(1, std::min(8, (int)font.charWidth(ch)));
        for (int row = 0; row < font.height && row < 8; ++row)
        {
          uint8_t g = font.glyphRow(ch, row);
          for (int col = 0; col < gw; ++col)
            if (g & (1 << (7 - col)))
              plot(cx + col, y + row, g_color);
        }
        cx += gw;
      }
      else
      {
        cx += 8;
      }
    }
    g_x = cx;
    g_y = y;
  }
  void outtext(const std::string& text)
  {
    outtextxy(g_x, g_y, text);
  }
  int textwidth(const std::string& text)
  {
    return (int)text.size() * 8;
  }
  int textheight(const std::string&)
  {
    return 8;
  }
  int getmaxx()
  {
    return kWidth - 1;
  }
  int getmaxy()
  {
    return kHeight - 1;
  }
  void setviewport(int x1, int y1, int x2, int y2, int clip)
  {
    g_vx1 = std::max(0, std::min(kWidth - 1, x1));
    g_vy1 = std::max(0, std::min(kHeight - 1, y1));
    g_vx2 = std::max(g_vx1, std::min(kWidth - 1, x2));
    g_vy2 = std::max(g_vy1, std::min(kHeight - 1, y2));
    g_vclip = clip != 0;
    g_x = g_vx1;
    g_y = g_vy1;
  }
  void clearviewport()
  {
    for (int y = g_vy1; y <= g_vy2; ++y)
      for (int x = g_vx1; x <= g_vx2; ++x)
        g_fb[(size_t)y * kWidth + x] = (uint8_t)g_bkcolor;
  }
  int getpixel(int x, int y)
  {
    return (x >= 0 && x < kWidth && y >= 0 && y < kHeight) ? g_fb[(size_t)y * kWidth + x] : 0;
  }
  void putpixel(int x, int y, int c)
  {
    plot(x, y, c);
  }
  unsigned imagesize(int x1, int y1, int x2, int y2)
  {
    int w = std::abs(x2 - x1) + 1, h = std::abs(y2 - y1) + 1;
    return (unsigned)(4 + w * h);
  }
  void getimage(int x1, int y1, int x2, int y2, void* dst)
  {
    if (!dst)
      return;
    int w = std::abs(x2 - x1) + 1, h = std::abs(y2 - y1) + 1;
    int sx = std::min(x1, x2), sy = std::min(y1, y2);
    uint8_t* out = static_cast<uint8_t*>(dst);
    out[0] = (uint8_t)(w & 0xff);
    out[1] = (uint8_t)(w >> 8);
    out[2] = (uint8_t)(h & 0xff);
    out[3] = (uint8_t)(h >> 8);
    out += 4;
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        *out++ = (uint8_t)getpixel(sx + x, sy + y);
  }
  void putimage(int x, int y, const void* src, int op)
  {
    if (!src)
      return;
    const uint8_t* p = static_cast<const uint8_t*>(src);
    int w = p[0] | (p[1] << 8);
    int h = p[2] | (p[3] << 8);
    p += 4;
    if (w <= 0 || h <= 0 || w > kWidth * 2 || h > kHeight * 2)
      return;
    for (int yy = 0; yy < h; ++yy)
    {
      for (int xx = 0; xx < w; ++xx)
      {
        int c = *p++;
        if (op == 0)
          plot(x + xx, y + yy, c);
        else if (op == 1)
          plot(x + xx, y + yy, getpixel(x + xx, y + yy) ^ c);
        else if (op == 2)
          plot(x + xx, y + yy, getpixel(x + xx, y + yy) | c);
        else
          plot(x + xx, y + yy, getpixel(x + xx, y + yy) & c);
      }
    }
  }
  int installuserdriver(const std::string&)
  {
    return 0;
  }
  void registerbgidriver(void*)
  {
  }
  const char* getdrivername()
  {
    return "SDL2";
  }
  void graphdefaults()
  {
    g_color = 15;
    g_bkcolor = 0;
    g_x = g_y = 0;
    g_fillStyle = 1;
    g_fillColor = 15;
    g_lineStyle = 0;
    g_linePattern = 0xffff;
    g_lineThickness = 1;
    setviewport(0, 0, kWidth - 1, kHeight - 1, 1);
  }
  void detectgraph(int& driver, int& mode)
  {
    driver = 9;
    mode = 2;
  }
  uint8_t* framebuffer()
  {
    return g_fb.data();
  }
} // namespace re_graphics
