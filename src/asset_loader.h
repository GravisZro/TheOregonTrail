#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <map>

struct IndexedImage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> pixels; // palette indices, width*height
};

struct Palette {
    uint8_t rgb[256][3]{};
};

struct HighScore {
    std::string name;
    uint16_t score = 0;
};

struct Dialogue {
    std::string speaker;
    std::string text;
};

struct Tombstone {
    std::string name;
    std::string epitaph;
};

struct BitmapFont {
    bool valid = false;
    int height = 8;
    uint8_t widths[256]{};
    uint8_t glyphs[256][8]{};
    bool decodeGft(const uint8_t* data, size_t len);
    uint8_t glyphRow(unsigned char ch, int row) const {
        if (!valid || row < 0 || row >= height) return 0;
        return glyphs[ch][row];
    }
    uint8_t charWidth(unsigned char ch) const { return valid ? widths[ch] : 8; }
};

class AssetStore {
public:
    AssetStore();
    bool load();

    const IndexedImage* image(const std::string& name) const;
    const std::vector<IndexedImage>& frames(const std::string& name) const;
    const Palette& palette() const { return palette_; }
    const BitmapFont& font() const { return font_; }
    const std::vector<HighScore>& defaultHighScores() const { return defaultHighScores_; }
    const std::vector<Dialogue>& dialogues() const { return dialogues_; }
    const std::vector<Tombstone>& tombstones() const { return tombstones_; }
    const std::vector<uint8_t>& logo() const { return logoPixels_; }
    int logoWidth() const { return 320; }
    int logoHeight() const { return 200; }
    const std::vector<std::string>& songs() const { return songs_; }

private:
    Palette palette_;
    BitmapFont font_;
    std::map<std::string, std::vector<IndexedImage>> images_;
    std::vector<HighScore> defaultHighScores_;
    std::vector<Dialogue> dialogues_;
    std::vector<Tombstone> tombstones_;
    std::vector<uint8_t> logoPixels_;
    std::vector<std::string> songs_;
    void parsePcl();
    void parseRecords();
};

bool decodePcxAt(const uint8_t* data, size_t len, size_t offset,
                 IndexedImage& out, size_t* endOffset = nullptr);
