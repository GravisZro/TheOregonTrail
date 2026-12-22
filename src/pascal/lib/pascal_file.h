#pragma once

// Pascal file I/O over the embedded original data files.
//
// The game units open their data with Assign/Reset/Read/ReadLn/Seek/Write/
// Rewrite/Close.  The original files ship inside the executable in this port,
// so these routines present the same interface over the embedded bytes (and
// fall back to the working directory for writable save files).

#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

#include "asset_loader.h"
#include "assets_data.h"
#include "pascal.h"

namespace pascal
{

struct EmbeddedFile
{
  const unsigned char* Data = nullptr;
  size_t Size = 0;
  bool Found = false;
};

inline std::string upperFileName(const std::string& fileName)
{
  std::string name = fileName;
  auto slash = name.find_last_of("/\\");
  if (slash != std::string::npos)
    name.erase(0, slash + 1);
  for (auto& c : name)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return name;
}

inline EmbeddedFile embeddedFile(const std::string& fileName)
{
  const std::string name = upperFileName(fileName);
  auto is = [&](const char* pascalName) { return name == upperFileName(pascalName); };
  if (is(asset_file::Dialogs))
    return {asset_dialogs_rec, asset_dialogs_rec_size, true};
  if (is(asset_file::Games))
    return {asset_games_rec, asset_games_rec_size, true};
  if (is(asset_file::HighScores))
    return {asset_hiscores_rec, asset_hiscores_rec_size, true};
  if (is(asset_file::Tomb))
    return {asset_tomb_rec, asset_tomb_rec_size, true};
  if (is(asset_file::JoyCal))
    return {asset_joycal_rec, asset_joycal_rec_size, true};
  if (is(asset_file::Songs))
    return {asset_songs_txt, asset_songs_txt_size, true};
  if (is(asset_file::Palette))
    return {asset_pal_256, asset_pal_256_size, true};
  if (is(asset_file::Font))
    return {asset_bit8x8_gft, asset_bit8x8_gft_size, true};
  if (is(asset_file::Logo))
    return {asset_logo_256, asset_logo_256_size, true};
  if (is(asset_file::LogoCga))
    return {asset_logo_004, asset_logo_004_size, true};
  if (is(asset_file::Archive))
    return {asset_otmcga_pcl, asset_otmcga_pcl_size, true};
  if (is(asset_file::ArchiveCga))
    return {asset_otcga_pcl, asset_otcga_pcl_size, true};
  return {};
}

// Pascal `Text`: ReadLn reads one line, Eof reports end of file.
struct Text
{
  std::string Name;
  bool Open = false;
  bool FromEmbedded = false;
  const unsigned char* Data = nullptr;
  size_t Size = 0;
  size_t Pos = 0;
  std::FILE* Handle = nullptr;
};

inline void Assign(Text& F, const std::string& fileName)
{
  F = Text{};
  F.Name = fileName;
}

template <std::size_t N>
inline void Assign(Text& F, const String<N>& fileName)
{
  Assign(F, fileName.toStd());
}

inline bool Reset(Text& F)
{
  EmbeddedFile embedded = embeddedFile(F.Name);
  if (embedded.Found)
  {
    F.FromEmbedded = true;
    F.Data = embedded.Data;
    F.Size = embedded.Size;
    F.Pos = 0;
    F.Open = true;
    F.Handle = nullptr;
    return true;
  }
  F.Handle = std::fopen(F.Name.c_str(), "rb");
  F.Open = F.Handle != nullptr;
  F.FromEmbedded = false;
  F.Pos = 0;
  return F.Open;
}

inline bool Eof(const Text& F)
{
  if (F.FromEmbedded)
    return F.Pos >= F.Size || F.Data[F.Pos] == 0x1a;
  if (F.Handle)
  {
    int c = std::fgetc(F.Handle);
    if (c == EOF)
      return true;
    std::ungetc(c, F.Handle);
    return c == 0x1a;
  }
  return true;
}

inline void ReadLn(Text& F, string& Line)
{
  std::string text;
  for (;;)
  {
    int c;
    if (F.FromEmbedded)
    {
      if (F.Pos >= F.Size)
        break;
      c = F.Data[F.Pos++];
    }
    else if (F.Handle)
    {
      c = std::fgetc(F.Handle);
      if (c == EOF)
        break;
    }
    else
      break;
    if (c == '\n')
      break;
    if (c == 0x1a)
    {
      // Turbo Pascal Text treats ^Z as the end of the file.
      if (F.FromEmbedded)
        F.Pos = F.Size;
      break;
    }
    if (c == '\r')
      continue;
    text.push_back(static_cast<char>(c));
  }
  Line = text;
}

inline void Close(Text& F)
{
  if (F.Handle)
  {
    std::fclose(F.Handle);
    F.Handle = nullptr;
  }
  F.Open = false;
  F.FromEmbedded = false;
}

// Pascal `file of T`: fixed-size records, read from the embedded original or
// a writable file in the working directory.
template <typename T>
struct FileOf
{
  std::string Name;
  bool Open = false;
  bool FromEmbedded = false;
  bool Writing = false;
  const unsigned char* Data = nullptr;
  size_t Size = 0;
  size_t Pos = 0;
  std::FILE* Handle = nullptr;
};

template <typename T>
inline void Assign(FileOf<T>& F, const std::string& fileName)
{
  F = FileOf<T>{};
  F.Name = fileName;
}

template <typename T, std::size_t N>
inline void Assign(FileOf<T>& F, const String<N>& fileName)
{
  Assign(F, fileName.toStd());
}

template <typename T>
inline bool Reset(FileOf<T>& F)
{
  // A saved copy on disk wins so the player's changes persist.
  F.Handle = std::fopen(F.Name.c_str(), "rb");
  if (F.Handle)
  {
    F.Open = true;
    F.FromEmbedded = false;
    F.Writing = false;
    F.Pos = 0;
    return true;
  }
  EmbeddedFile embedded = embeddedFile(F.Name);
  if (!embedded.Found)
  {
    F.Open = false;
    return false;
  }
  F.Data = embedded.Data;
  F.Size = embedded.Size;
  F.Pos = 0;
  F.Open = true;
  F.FromEmbedded = true;
  F.Writing = false;
  return true;
}

template <typename T>
inline bool Rewrite(FileOf<T>& F)
{
  if (F.Handle)
    std::fclose(F.Handle);
  F.Handle = std::fopen(F.Name.c_str(), "wb");
  F.Open = F.Handle != nullptr;
  F.FromEmbedded = false;
  F.Writing = true;
  F.Pos = 0;
  F.Data = nullptr;
  F.Size = 0;
  return F.Open;
}

template <typename T>
inline bool Eof(const FileOf<T>& F)
{
  if (F.FromEmbedded)
    return F.Pos >= F.Size;
  if (F.Handle)
  {
    long pos = std::ftell(F.Handle);
    int c = std::fgetc(F.Handle);
    if (c == EOF)
      return true;
    std::fseek(F.Handle, pos, SEEK_SET);
    return false;
  }
  return true;
}

template <typename T>
inline void Seek(FileOf<T>& F, long Index)
{
  const size_t offset = static_cast<size_t>(Index) * sizeof(T);
  if (F.FromEmbedded)
    F.Pos = offset;
  else if (F.Handle)
    std::fseek(F.Handle, static_cast<long>(offset), SEEK_SET);
}

template <typename T>
inline void Read(FileOf<T>& F, T& Rec)
{
  if (F.FromEmbedded)
  {
    if (F.Pos + sizeof(T) <= F.Size)
      std::memcpy(&Rec, F.Data + F.Pos, sizeof(T));
    else
      std::memset(&Rec, 0, sizeof(T));
    F.Pos += sizeof(T);
  }
  else if (F.Handle)
  {
    if (std::fread(&Rec, sizeof(T), 1, F.Handle) != 1)
      std::memset(&Rec, 0, sizeof(T));
  }
}

template <typename T>
inline void Write(FileOf<T>& F, const T& Rec)
{
  if (F.Handle)
    std::fwrite(&Rec, sizeof(T), 1, F.Handle);
}

template <typename T>
inline void Close(FileOf<T>& F)
{
  if (F.Handle)
  {
    std::fclose(F.Handle);
    F.Handle = nullptr;
  }
  F.Open = false;
  F.FromEmbedded = false;
}

} // namespace pascal
