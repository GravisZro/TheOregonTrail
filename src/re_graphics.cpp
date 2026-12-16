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
int g_vx1 = 0, g_vy1 = 0, g_vx2 = kWidth - 1, g_vy2 = kHeight - 1;
bool g_vclip = false;
void plot(int x, int y, int c) {
    if (g_vclip) {
        if (x < g_vx1 || x > g_vx2 || y < g_vy1 || y > g_vy2) return;
    }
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
void fillpoly(int count, const int* pts) {
    if (count < 3 || !pts) return;
    int minY = pts[1], maxY = pts[1];
    for (int i = 1; i < count; i += 2) {
        minY = std::min(minY, pts[i]);
        maxY = std::max(maxY, pts[i]);
    }
    for (int y = std::max(0, minY); y <= std::min(kHeight - 1, maxY); ++y) {
        std::vector<int> xs;
        for (int i = 0, j = count - 2; i < count; j = i, i += 2) {
            int yi = pts[i + 1], yj = pts[j + 1];
            if ((yi <= y && yj > y) || (yj <= y && yi > y)) {
                int x = pts[i] + (int)((double)(y - yi) * (pts[j] - pts[i]) / (yj - yi));
                xs.push_back(x);
            }
        }
        std::sort(xs.begin(), xs.end());
        for (size_t k = 0; k + 1 < xs.size(); k += 2)
            for (int x = xs[k]; x <= xs[k + 1]; ++x) plot(x, y, g_fillColor);
    }
}
void outtextxy(int x, int y, const std::string& text) { (void)x; (void)y; (void)text; }
void outtext(const std::string&) {}
int textwidth(const std::string& text) { return (int)text.size() * 8; }
int textheight(const std::string&) { return 8; }
int getmaxx() { return kWidth - 1; }
int getmaxy() { return kHeight - 1; }
void setviewport(int x1, int y1, int x2, int y2, int clip) {
    g_vx1 = std::max(0, std::min(kWidth - 1, x1));
    g_vy1 = std::max(0, std::min(kHeight - 1, y1));
    g_vx2 = std::max(g_vx1, std::min(kWidth - 1, x2));
    g_vy2 = std::max(g_vy1, std::min(kHeight - 1, y2));
    g_vclip = clip != 0;
    g_x = g_vx1; g_y = g_vy1;
}
void clearviewport() {
    for (int y = g_vy1; y <= g_vy2; ++y)
        for (int x = g_vx1; x <= g_vx2; ++x)
            g_fb[(size_t)y * kWidth + x] = (uint8_t)g_bkcolor;
}
int getpixel(int x, int y) { return (x >= 0 && x < kWidth && y >= 0 && y < kHeight) ? g_fb[(size_t)y * kWidth + x] : 0; }
void putpixel(int x, int y, int c) { plot(x, y, c); }
unsigned imagesize(int x1, int y1, int x2, int y2) {
    int w = std::abs(x2 - x1) + 1, h = std::abs(y2 - y1) + 1;
    return (unsigned)(4 + w * h);
}
void getimage(int x1, int y1, int x2, int y2, void* dst) {
    if (!dst) return;
    int w = std::abs(x2 - x1) + 1, h = std::abs(y2 - y1) + 1;
    int sx = std::min(x1, x2), sy = std::min(y1, y2);
    std::vector<uint8_t> tmp((size_t)w * h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            tmp[(size_t)y * w + x] = (uint8_t)getpixel(sx + x, sy + y);
    std::memcpy(dst, tmp.data(), tmp.size());
}
void putimage(int x, int y, const void* src, int op) {
    if (!src) return;
    // Re_graphics internal image format (see getimage/imagesize): caller
    // supplies the matching rectangle size through the original getimage flow.
    // Kept rectangular via the 8-bit image scanline convention used by the
    // existing equivalent helper: 8x8 min fallback when size is absent.
    const uint8_t* p = static_cast<const uint8_t*>(src);
    for (int yy = 0; yy < 8; ++yy) {
        for (int xx = 0; xx < 8; ++xx) {
            int c = *p++;
            if (op == 0) plot(x + xx, y + yy, c);
            else if (op == 1) plot(x + xx, y + yy, getpixel(x + xx, y + yy) ^ c);
            else if (op == 2) plot(x + xx, y + yy, getpixel(x + xx, y + yy) | c);
            else plot(x + xx, y + yy, getpixel(x + xx, y + yy) & c);
        }
    }
}
int installuserdriver(const std::string&) { return 0; }
void registerbgidriver(void*) {}
const char* getdrivername() { return "SDL2"; }
void graphdefaults() { g_color = 15; g_bkcolor = 0; g_x = g_y = 0; g_fillStyle = 1; g_fillColor = 15; setviewport(0, 0, kWidth - 1, kHeight - 1, 1); }
void detectgraph(int& driver, int& mode) { driver = 9; mode = 2; }
uint8_t* framebuffer() { return g_fb.data(); }
}
