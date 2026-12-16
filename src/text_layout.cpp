#include "text_layout.h"
#include <algorithm>
#include <sstream>

int otStringWidthPx(const std::string& text) {
    return (int)text.size() * 8;
}

std::string otWrapText(const std::string& input, int widthPx) {
    if (widthPx <= 0) return input;
    const int maxChars = widthPx / 8;
    std::string S = input;
    std::string out;
    while ((int)S.size() * 8 > widthPx) {
        size_t first = S.find_first_not_of(' ');
        if (first != std::string::npos && first > 0) S.erase(0, first);
        if ((int)S.size() * 8 <= widthPx) break;
        std::string line;
        while (true) {
            // Position of first space (1-based), 0 if none.
            int r = 0;
            for (size_t i = 0; i < S.size(); ++i) {
                if (S[i] == ' ') { r = (int)i + 1; break; }
            }
            if (r == 0 || maxChars + 1 < r) {
                int insPos = widthPx / 9; // original fallback: width / 9
                int idx = insPos > 0 ? insPos - 1 : 0;
                if (idx > (int)S.size()) idx = (int)S.size();
                S.insert(S.begin() + idx, ' ');
                r = insPos > 0 ? insPos : 1;
            }
            int tokenLen = r - 1;
            std::string token = S.substr(0, std::min<int>(tokenLen, (int)S.size()));
            std::string candidate = line.empty() ? token : line + " " + token;
            if ((int)candidate.size() * 8 <= widthPx) {
                line = candidate;
                S.erase(0, std::min<int>(r, (int)S.size()));
                if (S.empty()) break;
            } else {
                out += line;
                out.push_back('\\');
                line.clear();
                break;
            }
        }
    }
    out += S;
    return out;
}

std::vector<std::string> wrapDisplayLines(const std::string& text, int maxChars) {
    std::vector<std::string> lines;
    if (maxChars < 1) maxChars = 1;
    // Split on explicit display newlines first; also honour the original
    // backslash newline convention for strings loaded directly from the game.
    std::vector<std::string> paragraphs;
    std::string cur;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\n' || c == '\r') {
            paragraphs.push_back(cur);
            cur.clear();
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else if (c == '\\') {
            paragraphs.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    paragraphs.push_back(cur);
    for (auto& para : paragraphs) {
        if (para.empty()) { lines.emplace_back(""); continue; }
        int widthPx = maxChars * 8;
        std::string wrapped = otWrapText(para, widthPx);
        // otWrapText inserts backslash characters as wrap markers.
        std::string line;
        for (char c : wrapped) {
            if (c == '\\') { lines.push_back(line); line.clear(); }
            else line.push_back(c);
        }
        lines.push_back(line);
    }
    // Trim a trailing empty line produced by a final newline.
    if (!lines.empty() && lines.back().empty() && !text.empty() &&
        (text.back() == '\n' || text.back() == '\\')) lines.pop_back();
    return lines;
}

std::vector<PascalTextLine> otPascalLines(const std::string& input, int x, int y,
                                          int* finalY, int* endX, int* endY) {
    std::vector<PascalTextLine> lines;
    int cy = y, lx = x, ly = y;
    std::string rem = input;
    while (true) {
        size_t pos = rem.find('\\');
        int idx = (pos == std::string::npos) ? 0 : (int)pos + 1;
        if (idx == 0) {
            if (!rem.empty()) lines.push_back({x, cy, rem});
            lx = x + (int)rem.size() * 8;
            ly = cy;
            cy += 9;
            break;
        } else if (idx > 1) {
            std::string seg = rem.substr(0, (size_t)idx - 1);
            lines.push_back({x, cy, seg});
            lx = x + (int)seg.size() * 8;
            ly = cy;
            rem.erase(0, (size_t)idx);
            cy += 9;
        } else {
            lx = x;
            ly = cy;
            rem.erase(0, 1);
            cy += 9;
        }
    }
    if (finalY) *finalY = cy;
    if (endX) *endX = lx;
    if (endY) *endY = ly;
    return lines;
}

std::string otFormatMoneyCents(int cents, bool padded) {
    // 0x10490:0x2ccc formats Real dollars with two decimals, strips leading
    // spaces and prepends "$".  Flag 1 pads the result to 8 characters.
    if (cents < 0) cents = 0;
    std::stringstream ss;
    ss << "$" << (cents / 100) << "."
       << (cents % 100 < 10 ? "0" : "") << (cents % 100);
    std::string out = ss.str();
    if (padded && out.size() < 8) out = std::string(8 - out.size(), ' ') + out;
    return out;
}
