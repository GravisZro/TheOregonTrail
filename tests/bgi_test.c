#include <stdio.h>
#include <string.h>

#include "../pascal/v2.0/bgi/BGI.C"

#define CHECK(c)                                                                                                       \
  do                                                                                                                   \
  {                                                                                                                    \
    if (!(c))                                                                                                          \
    {                                                                                                                  \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                                                     \
      return 1;                                                                                                        \
    }                                                                                                                  \
  }                                                                                                                    \
  while (0)

static int test_init_and_pixels(void)
{
  int driver = Detect;
  int mode = 0;

  initgraph(Detect, 0, "");
  CHECK(g_error == grOk);
  CHECK(g_initialized == 1);
  CHECK(getmaxx() == 319);
  CHECK(getmaxy() == 199);
  CHECK(graphresult() == grOk);

  setcolor(14);
  putpixel(10, 20, 7);
  CHECK(getpixel(10, 20) == 7);
  line(0, 0, 10, 0);
  CHECK(getpixel(5, 0) == 14);
  rectangle(2, 2, 8, 8);
  CHECK(getpixel(2, 2) == 14);

  setfillstyle(SolidFill, 4);
  bar(20, 20, 30, 30);
  CHECK(getpixel(25, 25) == 4);
  CHECK(getpixel(19, 25) == 0);

  detectgraph(&driver, &mode);
  CHECK(driver == VGA);
  CHECK(mode == VGAHi);
  closegraph();
  CHECK(g_initialized == 0);
  return 0;
}

static int test_palette_and_text(void)
{
  Color c;

  initgraph(VGA, VGAHi, "");
  setrgbpalette(3, 0x12, 0x34, 0x56);
  getpalette(3, &c);
  CHECK(c.r == 0x12);
  CHECK(c.g == 0x34);
  CHECK(c.b == 0x56);

  settextstyle(DefaultFont, HorizDir, 1);
  CHECK(textwidth("AB") == 16);
  CHECK(textheight("AB") == 8);
  moveto(5, 5);
  outtext("A");
  CHECK(getx() == 13);
  CHECK(gety() == 5);
  closegraph();
  return 0;
}

static int test_viewport_and_images(void)
{
  unsigned char image[6 + 2 * 2];

  initgraph(VGA, VGAHi, "");
  setviewport(10, 10, 20, 20, ClipOn);
  CHECK(getmaxx() == 319);
  putpixel(0, 0, 9);
  CHECK(getpixel(0, 0) == 9);
  putpixel(11, 0, 9);
  CHECK(getpixel(11, 0) == 0);
  clearviewport();
  CHECK(getpixel(0, 0) == 0);

  setviewport(0, 0, 319, 199, ClipOn);
  setcolor(11);
  putpixel(1, 1, 11);
  putpixel(2, 1, 12);
  putpixel(1, 2, 13);
  putpixel(2, 2, 14);
  CHECK(imagesize(1, 1, 2, 2) == sizeof(image));
  getimage(1, 1, 2, 2, image);
  putimage(30, 30, image, CopyPut);
  CHECK(getpixel(30, 30) == 11);
  CHECK(getpixel(31, 31) == 14);
  closegraph();
  return 0;
}

static int test_polygon(void)
{
  int pts[8];
  int i;

  initgraph(VGA, VGAHi, "");
  setfillstyle(SolidFill, 6);
  setcolor(2);
  pts[0] = 5;
  pts[1] = 5;
  pts[2] = 15;
  pts[3] = 5;
  pts[4] = 15;
  pts[5] = 15;
  pts[6] = 5;
  pts[7] = 15;
  fillpoly(4, pts);
  for (i = 7; i <= 13; i++)
    CHECK(getpixel(i, 10) == 6);
  CHECK(getpixel(5, 5) == 2);
  closegraph();
  return 0;
}

static struct
{
  const char* name;
  int (*fn)(void);
} tests[] = {
  { "init_and_pixels",     test_init_and_pixels     },
  { "palette_and_text",    test_palette_and_text    },
  { "viewport_and_images", test_viewport_and_images },
  { "polygon",             test_polygon             },
};

int main(void)
{
  int i;
  int failures = 0;
  int count = (int)(sizeof(tests) / sizeof(tests[0]));

  for (i = 0; i < count; i++)
  {
    if (tests[i].fn() != 0)
      failures++;
  }
  if (failures != 0)
  {
    fprintf(stderr, "%d/%d BGI tests failed\n", failures, count);
    return 1;
  }
  printf("%d BGI tests passed\n", count);
  return 0;
}
