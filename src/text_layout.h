#pragma once
#include <string>
#include <vector>

// Text metrics/layout used by the reconstructed renderer.
// otStringWidthPx mirrors the original helper at far segment 0x2059:0x0e17
// (Pascal string length * 8 pixels).
int otStringWidthPx(const std::string& text);
std::string otFormatMoneyCents(int cents, bool padded = false); // 0x10490:0x2ccc

// Original word-wrapping routine at 0x2059:0x1938.  It treats '\\' (0x5c) as
// an ordinary glyph when measuring/wrapping; wrapped breaks are inserted as
// '\\', matching the game's text output convention.
std::string otWrapText(const std::string& text, int widthPx);

// Display-oriented wrapper: treats '\n' as an explicit line break and then
// applies the original pixel-width wrapping to each paragraph.  Returns the
// individual visible lines without reshaping backslashes that came from the
// input text.
std::vector<std::string> wrapDisplayLines(const std::string& text, int maxChars);

// Exact model of 0x10490:0x1855 Pascal-string line splitting: breaks on
// '\\', advances 9 px per line, returns each visible line and the final
// cursor state stored in DS:0x157a/157c and DS:0x157e/1580.
struct PascalTextLine { int x, y; std::string text; };
std::vector<PascalTextLine> otPascalLines(const std::string& s, int x, int y,
                                          int* finalY, int* endX, int* endY);
