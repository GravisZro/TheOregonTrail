#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <map>

struct IndexedImage
{
  int width = 0;
  int height = 0;
  std::vector<uint8_t> pixels; // palette indices, width*height
  bool hasPalette = false;
  std::array<uint8_t, 768> palette {}; // optional embedded PCX palette (RGB bytes)
};

struct Palette
{
  uint8_t rgb[256][3] {};
};

struct HighScore
{
  std::string name;
  uint16_t score = 0;
};

struct Dialogue
{
  std::string speaker;
  std::string text;
};

struct Tombstone
{
  std::string name;
  std::string epitaph;
};

// Original Pascal asset file names.  These are the literals used by the
// Turbo Pascal units (UIMAGE, UTRAVEL, UARRIVAL, UUI, UOPTIONS); the asset
// store is keyed by them so the port reads like the original source.
namespace asset_file
{
inline constexpr const char* Archive = "OTMCGA.PCL";      // UIMAGE.ArchiveFileName (VGA)
inline constexpr const char* ArchiveCga = "OTCGA.PCL";    // UIMAGE.ArchiveFileName (CGA)
inline constexpr const char* Font = "BIT8X8.GFT";         // UFont.Initialize
inline constexpr const char* Palette = "PAL.256";         // UPCX.LoadPalette
inline constexpr const char* Logo = "LOGO.256";           // UIMAGE.LogoName (VGA)
inline constexpr const char* LogoCga = "LOGO.004";        // UIMAGE.LogoName (CGA)
inline constexpr const char* Map = "MAP.PCX";             // UTRAVEL.MapFileName
inline constexpr const char* Dialogs = "DIALOGS.REC";     // UARRIVAL.S_DialogsRec
inline constexpr const char* Songs = "songs.txt";         // UTRAVEL.ShowArrivalPicture
inline constexpr const char* Tomb = "TOMB.REC";           // UOPTIONS.TombFileName
inline constexpr const char* HighScores = "hiscores.rec"; // UUI
inline constexpr const char* Games = "games.rec";         // UUI
inline constexpr const char* JoyCal = "JOYCAL.REC";       // UOPTIONS.JoyCalFileName
}

struct BitmapFont
{
  bool valid = false;
  int height = 8;
  uint16_t firstChar = 0;
  uint16_t lastChar = 255;
  uint16_t ascent = 0;
  uint16_t descent = 0;
  uint8_t widths[256] {};
  uint8_t glyphs[256][8] {};
  bool decodeGft(const uint8_t* data, size_t len);
  uint8_t glyphRow(unsigned char ch, int row) const
  {
    if (!valid || row < 0 || row >= height || ch < firstChar || ch > lastChar)
      return 0;
    unsigned idx = (unsigned)(ch - firstChar);
    return idx < 256 ? glyphs[idx][row] : 0;
  }
  uint8_t charWidth(unsigned char ch) const
  {
    if (!valid)
      return 8;
    if (ch < firstChar || ch > lastChar)
      return 0;
    unsigned idx = (unsigned)(ch - firstChar);
    return idx < 256 ? widths[idx] : 8;
  }
};

class AssetStore
{
public:
  AssetStore();
  bool load();

  // Every accessor takes the original Pascal file name.  Archive images are
  // looked up by base name, so "MAP.PCX", "map.pcx" and "MAP" all resolve to
  // the same embedded resource.
  const IndexedImage* image(const std::string& fileName) const;
  const std::vector<IndexedImage>& frames(const std::string& fileName) const;
  const Palette& palette(const std::string& fileName = asset_file::Palette) const
  {
    (void)fileName;
    return m_palette;
  }
  const BitmapFont& font(const std::string& fileName = asset_file::Font) const
  {
    (void)fileName;
    return m_font;
  }
  const std::vector<HighScore>& highScores(const std::string& fileName = asset_file::HighScores) const
  {
    (void)fileName;
    return m_defaultHighScores;
  }
  const std::vector<Dialogue>& dialogues(const std::string& fileName = asset_file::Dialogs) const
  {
    (void)fileName;
    return m_dialogues;
  }
  const std::vector<Tombstone>& tombstones(const std::string& fileName = asset_file::Tomb) const
  {
    (void)fileName;
    return m_tombstones;
  }
  const std::vector<uint8_t>& logo(const std::string& fileName = asset_file::Logo) const
  {
    (void)fileName;
    return m_logoPixels;
  }
  const std::vector<uint8_t>& logo004(const std::string& fileName = asset_file::LogoCga) const
  {
    (void)fileName;
    return m_logo004Pixels;
  }
  const Palette& cgaPalette() const
  {
    return m_cgaPalette;
  }
  int logoWidth() const
  {
    return 320;
  }
  int logoHeight() const
  {
    return 200;
  }
  const std::vector<std::string>& songs(const std::string& fileName = asset_file::Songs) const
  {
    (void)fileName;
    return m_songs;
  }

private:
  Palette m_palette;
  BitmapFont m_font;
  std::map<std::string, std::vector<IndexedImage>> m_images;
  std::vector<HighScore> m_defaultHighScores;
  std::vector<Dialogue> m_dialogues;
  std::vector<Tombstone> m_tombstones;
  std::vector<uint8_t> m_logoPixels;
  std::vector<uint8_t> m_logo004Pixels;
  IndexedImage m_logoImage;
  IndexedImage m_logo004Image;
  Palette m_cgaPalette;
  std::vector<std::string> m_songs;
  void parsePcl();
  void parseRecords();
};

bool decodePcxAt(const uint8_t* data, size_t len, size_t offset, IndexedImage& out, size_t* endOffset = nullptr);
