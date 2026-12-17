#pragma once
#include <cstdint>
#include <string>
#include <vector>

// SDL/framebuffer equivalents for the original BGI graphics library module
// (image base 0x1ceb0).  The SDL frontend renders via render:: functions; this small
// surface preserves the graphics-library semantics for the audit mapping.
namespace re_graphics
{
  struct Color
  {
    uint8_t r = 0, g = 0, b = 0;
  };
  extern const int kWidth;
  extern const int kHeight;
  void initgraph(int driver = 0, int mode = 0, const std::string& path = "");
  void closegraph();
  void cleardevice();
  void setcolor(int color);
  void setbkcolor(int color);
  void setpalette(int index, Color c);
  void setrgbpalette(int index, int r, int g, int b);
  void getpalette(int index, Color& out);
  void setfillstyle(int style, int color);
  void setlinestyle(int style, unsigned pattern, int thickness);
  void moveto(int x, int y);
  void lineto(int x, int y);
  void linerel(int dx, int dy);
  void line(int x1, int y1, int x2, int y2);
  void rectangle(int x1, int y1, int x2, int y2);
  void bar(int x1, int y1, int x2, int y2);
  void bar3d(int x1, int y1, int x2, int y2, int depth, int top);
  void circle(int x, int y, int r);
  void ellipse(int x, int y, int sa, int ea, int xr, int yr);
  void fillellipse(int x, int y, int xr, int yr);
  void drawpoly(int count, const int* points);
  void fillpoly(int count, const int* points);
  void outtextxy(int x, int y, const std::string& text);
  void outtext(const std::string& text);
  int textwidth(const std::string& text);
  int textheight(const std::string& text);
  int getmaxx();
  int getmaxy();
  void setviewport(int x1, int y1, int x2, int y2, int clip);
  void clearviewport();
  int getpixel(int x, int y);
  void putpixel(int x, int y, int color);
  unsigned imagesize(int x1, int y1, int x2, int y2);
  void getimage(int x1, int y1, int x2, int y2, void* dst);
  void putimage(int x, int y, const void* src, int op);
  int installuserdriver(const std::string& name);
  void registerbgidriver(void* driver);
  const char* getdrivername();
  void graphdefaults();
  void detectgraph(int& driver, int& mode);
  uint8_t* framebuffer();
} // namespace re_graphics
