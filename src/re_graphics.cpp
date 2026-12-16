#include "re_graphics.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace re_graphics {
const int kWidth = 320;
const int kHeight = 200;
namespace {
std::vector<uint8_t> g_fb(kWidth * kHeight, 0);
int g_color = 15, g_bkcolor = 0, g_x = 0, g_y = 0;
int g_fillStyle = 1, g_fillColor = 15;
uint8_t g_palette[256][3]{};
void plot(int x, int y, int c) {
    if (x >= 0 && x < kWidth && y >= 0 && y < kHeight) g_fb[(size_t)y * kWidth + x] = (uint8_t)c;
}
}
void initgraph(int, int, const std::string&) { cleardevice(); }
void closegraph() {}
void cleardevice() { std::fill(g_fb.begin(), g_fb.end(), (uint8_t)g_bkcolor); }
void setcolor(int c) { g_color = c; }
void setbkcolor(int c) { g_bkcolor = c; }
void setpalette(int index, Color c) { if (index >= 0 && index < 256) { g_palette[index][0] = c.r; g_palette[index][1] = c.g; g_palette[index][2] = c.b; } }
void setrgbpalette(int index, int r, int g, int b) { if (index >= 0 && index < 256) { g_palette[index][0] = (uint8_t)r; g_palette[index][1] = (uint8_t)g; g_palette[index][2] = (uint8_t)b; } }
void getpalette(int index, Color& out) { if (index >= 0 && index < 256) { out.r = g_palette[index][0]; out.g = g_palette[index][1]; out.b = g_palette[index][2]; } }
void setfillstyle(int style, int color) { g_fillStyle = style; g_fillColor = color; }
void setlinestyle(int, unsigned, int) {}
void moveto(int x, int y) { g_x = x; g_y = y; }
void line(int x1, int y1, int x2, int y2) {
    int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        plot(x1, y1, g_color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x1 += sx; }
        if (e2 <= dx) { err += dx; y1 += sy; }
    }
}
void lineto(int x, int y) { line(g_x, g_y, x, y); g_x = x; g_y = y; }
void linerel(int dx, int dy) { line(g_x, g_y, g_x + dx, g_y + dy); g_x += dx; g_y += dy; }
void rectangle(int x1, int y1, int x2, int y2) {
    line(x1, y1, x2, y1); line(x2, y1, x2, y2); line(x2, y2, x1, y2); line(x1, y2, x1, y1);
}
void bar(int x1, int y1, int x2, int y2) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    for (int y = std::max(0, y1); y <= std::min(kHeight - 1, y2); ++y)
        for (int x = std::max(0, x1); x <= std::min(kWidth - 1, x2); ++x) plot(x, y, g_fillColor);
}
void bar3d(int x1, int y1, int x2, int y2, int depth, int top) {
    bar(x1, y1, x2, y2);
    if (depth) { line(x2, y1, x2 + depth, y1 - depth); line(x2 + depth, y1 - depth, x2 + depth, y2 - depth); line(x2, y2, x2 + depth, y2 - depth); }
    (void)top;
}
void circle(int x, int y, int r) { ellipse(x, y, 0, 360, r, r); }
void ellipse(int x, int y, int, int, int xr, int yr) {
    for (int a = 0; a < 360; ++a) plot(x + (int)(xr * std::cos(a * 3.14159265 / 180.0)), y + (int)(yr * std::sin(a * 3.14159265 / 180.0)), g_color);
}
void fillellipse(int x, int y, int xr, int yr) {
    for (int yy = -yr; yy <= yr; ++yy) for (int xx = -xr; xx <= xr; ++xx)
        if ((xr && yr) && (xx * xx * yr * yr + yy * yy * xr * xr <= xr * xr * yr * yr)) plot(x + xx, y + yy, g_fillColor);
}
void drawpoly(int count, const int* pts) {
    for (int i = 0; i + 2 < count; i += 2) line(pts[i], pts[i + 1], pts[(i + 2) % count], pts[(i + 3) % count]);
}
void fillpoly(int count, const int* pts) { (void)pts; (void)count; }
void outtextxy(int x, int y, const std::string& text) { (void)x; (void)y; (void)text; }
void outtext(const std::string&) {}
int textwidth(const std::string& text) { return (int)text.size() * 8; }
int textheight(const std::string&) { return 8; }
int getmaxx() { return kWidth - 1; }
int getmaxy() { return kHeight - 1; }
void setviewport(int, int, int, int, int) {}
void clearviewport() {}
int getpixel(int x, int y) { return (x >= 0 && x < kWidth && y >= 0 && y < kHeight) ? g_fb[(size_t)y * kWidth + x] : 0; }
void putpixel(int x, int y, int c) { plot(x, y, c); }
unsigned imagesize(int x1, int y1, int x2, int y2) { return (unsigned)(std::abs(x2 - x1) + 1) * (unsigned)(std::abs(y2 - y1) + 1); }
void getimage(int x1, int y1, int x2, int y2, void* dst) {
    if (!dst) return;
    uint8_t* p = static_cast<uint8_t*>(dst);
    for (int y = y1; y <= y2; ++y) for (int x = x1; x <= x2; ++x) *p++ = (uint8_t)getpixel(x, y);
}
void putimage(int x, int y, const void* src, int) {
    if (!src) return;
    const uint8_t* p = static_cast<const uint8_t*>(src);
    for (int yy = 0; yy < 8; ++yy) for (int xx = 0; xx < 8; ++xx) plot(x + xx, y + yy, *p++);
}
int installuserdriver(const std::string&) { return 0; }
void registerbgidriver(void*) {}
const char* getdrivername() { return "SDL2"; }
void graphdefaults() { g_color = 15; g_bkcolor = 0; g_x = g_y = 0; }
void detectgraph(int& driver, int& mode) { driver = 9; mode = 2; }
uint8_t* framebuffer() { return g_fb.data(); }
}
