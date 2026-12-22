#include "asset_loader.h"
#include "assets_data.h"
#include <algorithm>
#include <cctype>
#include <cstring>

static uint16_t rd16(const uint8_t* p)
{
  return (uint16_t)(p[0] | (p[1] << 8));
}

bool decodePcxAt(const uint8_t* data, size_t len, size_t offset, IndexedImage& out, size_t* endOffset)
{
  if (offset + 128 > len)
    return false;
  const uint8_t* h = data + offset;
  if (h[0] != 0x0a || h[1] != 0x05 || h[2] != 0x01)
    return false;
  int bpp = h[3];
  int xmin = rd16(h + 4), ymin = rd16(h + 6);
  int xmax = rd16(h + 8), ymax = rd16(h + 10);
  int planes = h[65];
  int bpl = rd16(h + 66);
  int w = xmax - xmin + 1;
  int hgt = ymax - ymin + 1;
  if (w <= 0 || hgt <= 0 || bpl <= 0 || planes <= 0)
    return false;
  size_t need = (size_t)bpl * planes * hgt;
  size_t pos = offset + 128;
  std::vector<uint8_t> raw;
  raw.reserve(need);
  while (raw.size() < need && pos < len)
  {
    uint8_t b = data[pos++];
    if ((b & 0xc0) == 0xc0)
    {
      int count = b & 0x3f;
      if (pos >= len)
        break;
      uint8_t val = data[pos++];
      for (int i = 0; i < count && raw.size() < need; ++i)
        raw.push_back(val);
    }
    else
    {
      raw.push_back(b);
    }
  }
  if (raw.size() < need)
    return false;
  out.width = w;
  out.height = hgt;
  out.pixels.assign((size_t)w * hgt, 0);
  if (bpp == 8 && planes == 1)
  {
    for (int y = 0; y < hgt; ++y)
      for (int x = 0; x < w; ++x)
        out.pixels[(size_t)y * w + x] = raw[(size_t)y * bpl + x];
  }
  else if (bpp == 1 && planes == 1)
  {
    for (int y = 0; y < hgt; ++y)
    {
      for (int x = 0; x < w; ++x)
      {
        int byte = raw[(size_t)y * bpl + (x >> 3)];
        int bit = (byte >> (7 - (x & 7))) & 1;
        out.pixels[(size_t)y * w + x] = (uint8_t)bit;
      }
    }
  }
  else if (bpp == 1 && planes == 4)
  {
    // Standard PCX 16-color 4-plane planar layout: each scanline stores
    // plane 0..3 byte rows consecutively.
    for (int y = 0; y < hgt; ++y)
    {
      for (int x = 0; x < w; ++x)
      {
        int color = 0;
        for (int p = 0; p < 4; ++p)
        {
          size_t row = (size_t)y * bpl * planes + (size_t)p * bpl;
          if (row + (size_t)(x >> 3) >= raw.size())
            continue;
          int byte = raw[row + (x >> 3)];
          int bit = (byte >> (7 - (x & 7))) & 1;
          color |= bit << p;
        }
        out.pixels[(size_t)y * w + x] = (uint8_t)color;
      }
    }
  }
  else if (bpp == 2 && planes == 1)
  {
    for (int y = 0; y < hgt; ++y)
    {
      for (int x = 0; x < w; ++x)
      {
        int byte = raw[(size_t)y * bpl + (x >> 2)];
        int shift = 6 - 2 * (x & 3);
        out.pixels[(size_t)y * w + x] = (uint8_t)((byte >> shift) & 3);
      }
    }
  }
  else if (bpp == 4 && planes == 1)
  {
    for (int y = 0; y < hgt; ++y)
      for (int x = 0; x < w; ++x)
      {
        int byte = raw[(size_t)y * bpl + (x >> 1)];
        out.pixels[(size_t)y * w + x] = (uint8_t)((x & 1) ? (byte & 0xf) : (byte >> 4));
      }
  }
  else
  {
    return false;
  }
  // Optional standard PCX 8-bit VGA palette trailer: 0x0c + 768 bytes at EOF.
  if (pos + 769 == len && data[pos] == 0x0c)
  {
    out.hasPalette = true;
    std::memcpy(out.palette.data(), data + pos + 1, 768);
    pos += 769;
  }
  if (endOffset)
  {
    // In pcxLib PCL archives the RLE data is followed by the archive's
    // metadata block (0x0c 0x01 <name> ...), not a 768-byte PCX palette.
    *endOffset = pos;
  }
  return true;
}

static std::string extractPclName(const uint8_t* p, size_t n)
{
  // Look for the last uppercase/spaced name ending in .PCC or .PCX.
  std::string best;
  size_t i = 0;
  while (i < n)
  {
    if (std::isupper(p[i]) || std::isdigit(p[i]))
    {
      size_t j = i;
      while (j < n && (std::isupper(p[j]) || std::isdigit(p[j]) || p[j] == ' '))
        ++j;
      if (j + 4 <= n && p[j] == '.')
      {
        std::string ext((const char*)p + j, 4);
        for (auto& c : ext)
          c = (char)std::toupper((unsigned char)c);
        if (ext == ".PCC" || ext == ".PCX")
        {
          std::string name((const char*)p + i, j - i);
          while (!name.empty() && name.back() == ' ')
            name.pop_back();
          best = name;
        }
      }
      i = j;
    }
    else
    {
      ++i;
    }
  }
  return best;
}

static std::string upperAssetFileName(const std::string& fileName)
{
  // Drop any directory and fold to upper case, keeping the extension.
  std::string name = fileName;
  auto slash = name.find_last_of("/\\");
  if (slash != std::string::npos)
    name.erase(0, slash + 1);
  for (auto& c : name)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return name;
}

static std::string normalizeAssetName(const std::string& fileName)
{
  // Archive images are stored under their Pascal base name (no directory and
  // no extension), e.g. "MAP.PCX" and "map.pcx" both become "MAP".
  std::string name = upperAssetFileName(fileName);
  auto dot = name.find_last_of('.');
  if (dot != std::string::npos)
    name.resize(dot);
  return name;
}

AssetStore::AssetStore()
{
}

void AssetStore::parsePcl()
{
  const uint8_t* data = asset_otmcga_pcl;
  size_t len = asset_otmcga_pcl_size;
  size_t pos = 0, prev = 0;
  int idx = 0;
  while (pos + 128 < len)
  {
    size_t off = pos;
    while (off + 128 < len && !(data[off] == 0x0a && data[off + 1] == 0x05 && data[off + 2] == 0x01))
      ++off;
    if (off + 128 >= len)
      break;
    int xmax = rd16(data + off + 8), ymax = rd16(data + off + 10);
    if (xmax > 700 || ymax > 400)
    {
      pos = off + 1;
      continue;
    }
    IndexedImage img;
    size_t end = 0;
    if (!decodePcxAt(data, len, off, img, &end))
    {
      pos = off + 1;
      continue;
    }
    std::string name = extractPclName(data + prev, off - prev);
    if (name.empty())
      name = "IMG" + std::to_string(idx);
    m_images[name].push_back(std::move(img));
    ++idx;
    // The metadata block (0x0c 0x01 <name> ...) sits immediately after
    // this image's RLE data and names the next image in the archive.
    prev = end;
    pos = end > off + 128 ? end : off + 1;
    if (pos == off + 128)
      ++pos;
    // Avoid rescanning the same header if malformed.
    if (pos == off)
      ++pos;
  }
}

void AssetStore::parseRecords()
{
  // High scores: 10 records of 18 bytes; name is a length-prefixed string padded to 16.
  const uint8_t* hs = asset_hiscores_rec;
  for (int i = 0; i < 10 && (i + 1) * 18 <= (int)asset_hiscores_rec_size; ++i)
  {
    const uint8_t* r = hs + i * 18;
    int L = r[0];
    if (L > 15)
      L = 15;
    HighScore s;
    s.name.assign((const char*)r + 1, L);
    s.score = rd16(r + 16);
    m_defaultHighScores.push_back(s);
  }
  // Dialogues: each entry is rounded up to a 143-byte boundary.
  const uint8_t* dl = asset_dialogs_rec;
  size_t len = asset_dialogs_rec_size, off = 0;
  while (off + 31 <= len)
  {
    int sl = dl[off];
    if (sl < 0 || sl > 29)
      break;
    Dialogue d;
    d.speaker.assign((const char*)dl + off + 1, sl);
    int ml = dl[off + 30];
    if (off + 31 + ml > len)
      break;
    d.text.assign((const char*)dl + off + 31, ml);
    m_dialogues.push_back(std::move(d));
    size_t total = 30 + ml;
    size_t step = ((total + 142) / 143) * 143;
    off += step;
  }
  // Tombstones: 2 records of 55 bytes: landmark/next/distance bytes at
  // +0..2, Pascal name at +3 (length + 10 bytes), Pascal epitaph at +14
  // (length + 40 bytes).
  const uint8_t* tb = asset_tomb_rec;
  for (int i = 0; i < 2 && (i + 1) * 55 <= (int)asset_tomb_rec_size; ++i)
  {
    const uint8_t* r = tb + i * 55;
    Tombstone t;
    int nl = r[3];
    if (nl > 10)
      nl = 10;
    t.name.assign((const char*)r + 4, nl);
    int el = r[14];
    if (el > 40)
      el = 40;
    t.epitaph.assign((const char*)r + 15, el);
    m_tombstones.push_back(std::move(t));
  }
  // Songs: each line is one ABC-style tune.
  const uint8_t* sg = asset_songs_txt;
  std::string cur;
  for (size_t i = 0; i < asset_songs_txt_size; ++i)
  {
    char c = (char)sg[i];
    if (c == '\n' || c == '\r' || c == 0x1a)
    {
      if (!cur.empty())
      {
        m_songs.push_back(cur);
        cur.clear();
      }
    }
    else
      cur.push_back(c);
  }
  if (!cur.empty())
    m_songs.push_back(cur);
}

bool BitmapFont::decodeGft(const uint8_t* data, size_t len)
{
  valid = false;
  if (!data || len < 0x54)
    return false;
  if (std::memcmp(data + 4, "BIT8X8", 6) != 0)
    return false;
  firstChar = rd16(data + 0x24);
  lastChar = rd16(data + 0x26);
  uint32_t tableOff = (uint32_t)data[0x48] | ((uint32_t)data[0x49] << 8);
  uint32_t compOff = (uint32_t)data[0x4c] | ((uint32_t)data[0x4d] << 8);
  uint16_t count = rd16(data + 0x50);
  uint16_t rows = rd16(data + 0x52);
  if (count == 0 || count > 256 || rows == 0 || rows > 8)
    return false;
  if (tableOff + (size_t)(count + 1) * 2 > len)
    return false;
  uint16_t offsets[257] {};
  for (int i = 0; i <= count; ++i)
    offsets[i] = rd16(data + tableOff + i * 2);
  for (int i = 0; i < count; ++i)
    widths[i] = (uint8_t)(offsets[i + 1] - offsets[i]);
  for (int i = count; i < 256; ++i)
    widths[i] = 8;
  height = rows;
  ascent = rd16(data + 0x2a);
  descent = rd16(data + 0x2e);
  size_t bytesPerRow = (offsets[count] + 7) / 8;
  if (bytesPerRow == 0 || compOff + bytesPerRow * rows > len)
    return false;
  for (int r = 0; r < rows; ++r)
  {
    const uint8_t* buf = data + compOff + (size_t)r * bytesPerRow;
    for (int ch = 0; ch < count; ++ch)
    {
      uint16_t off = offsets[ch];
      uint16_t bits = widths[ch];
      if (bits == 0)
      {
        glyphs[ch][r] = 0;
        continue;
      }
      uint8_t rem = (uint8_t)(bits & 7);
      uint8_t maskShift = (uint8_t)(((rem ^ 7) + 1) & 7);
      uint8_t mask = (uint8_t)(0xffu << maskShift);
      if (bits <= 8)
      {
        size_t byteOff = off >> 3;
        uint8_t bitShift = (uint8_t)(off & 7);
        uint16_t b0 = byteOff < bytesPerRow ? buf[byteOff] : 0;
        uint16_t b1 = byteOff + 1 < bytesPerRow ? buf[byteOff + 1] : 0;
        uint16_t ax = (uint16_t)(((b0 << 8) | b1) << bitShift);
        glyphs[ch][r] = (uint8_t)((ax >> 8) & mask);
      }
      else
      {
        // Generic bit extraction for wider glyphs.
        uint8_t out = 0;
        size_t bit = off;
        for (int k = 0; k < 8 && k < bits; ++k)
        {
          size_t bi = bit >> 3;
          int sh = 7 - (int)(bit & 7);
          if (bi < bytesPerRow && (buf[bi] & (1 << sh)))
            out |= (uint8_t)(1 << (7 - k));
          ++bit;
        }
        glyphs[ch][r] = out;
      }
    }
  }
  valid = true;
  return true;
}

bool AssetStore::load()
{
  // Palette from PAL.256: last 768 bytes (preceded by 0x0c marker).
  if (asset_pal_256_size >= 768)
  {
    const uint8_t* src = asset_pal_256 + asset_pal_256_size - 768;
    // PCX stores 6-bit VGA DAC values in the upper 6 bits; the original
    // VGA hardware displays each 6-bit component scaled across 0..255.
    for (int i = 0; i < 768; ++i)
    {
      uint8_t v6 = (uint8_t)(src[i] >> 2);
      m_palette.rgb[i / 3][i % 3] = (uint8_t)((v6 << 2) | (v6 >> 4));
    }
  }
  m_font.decodeGft(asset_bit8x8_gft, asset_bit8x8_gft_size);
  // Logo PCX (VGA256 startup).
  IndexedImage logo;
  if (decodePcxAt(asset_logo_256, asset_logo_256_size, 0, logo))
  {
    m_logoImage = std::move(logo);
    m_logoPixels = m_logoImage.pixels;
  }
  // Logo PCX (CGA 2bpp fallback used by the original `cga` startup path).
  IndexedImage logo004;
  if (decodePcxAt(asset_logo_004, asset_logo_004_size, 0, logo004))
  {
    m_logo004Image = std::move(logo004);
    m_logo004Pixels = m_logo004Image.pixels;
  }
  // Standard CGA mode-4 palette 0 (black/green/red/brown).
  m_cgaPalette.rgb[0][0] = 0;
  m_cgaPalette.rgb[0][1] = 0;
  m_cgaPalette.rgb[0][2] = 0;
  m_cgaPalette.rgb[1][0] = 0;
  m_cgaPalette.rgb[1][1] = 170;
  m_cgaPalette.rgb[1][2] = 0;
  m_cgaPalette.rgb[2][0] = 170;
  m_cgaPalette.rgb[2][1] = 0;
  m_cgaPalette.rgb[2][2] = 0;
  m_cgaPalette.rgb[3][0] = 170;
  m_cgaPalette.rgb[3][1] = 85;
  m_cgaPalette.rgb[3][2] = 0;
  if (!m_font.valid)
    return false;
  parsePcl();
  parseRecords();
  return m_images.count("TRAVELOX") > 0;
}

const IndexedImage* AssetStore::image(const std::string& fileName) const
{
  // Standalone startup logos are not archive members, but they keep their
  // original Pascal file names in the same interface.
  const std::string full = upperAssetFileName(fileName);
  if (full == "LOGO.256")
    return m_logoImage.width ? &m_logoImage : nullptr;
  if (full == "LOGO.004")
    return m_logo004Image.width ? &m_logo004Image : nullptr;
  auto it = m_images.find(normalizeAssetName(fileName));
  if (it == m_images.end() || it->second.empty())
    return nullptr;
  return &it->second[0];
}
const std::vector<IndexedImage>& AssetStore::frames(const std::string& fileName) const
{
  static const std::vector<IndexedImage> empty;
  auto it = m_images.find(normalizeAssetName(fileName));
  return it == m_images.end() ? empty : it->second;
}
