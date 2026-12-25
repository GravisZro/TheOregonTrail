#pragma once

// Pascal (Turbo Pascal 5.0) language support for the C++ reconstruction.
//
// The game units are translated one-for-one from pascal/v2.0/*.PAS.  This
// header supplies the Pascal scalar types, the short-string type and the
// handful of runtime helpers the translated code uses (Length, Copy, Pos,
// Val, Str, ...).  Names are kept in Pascal spelling so the translated
// bodies read like the Pascal source.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <string>

#include "lib/real48.h"

namespace pascal
{

using Byte = uint8_t;
using ShortInt = int8_t;
using Word = uint16_t;
using Integer = int16_t;
using LongInt = int32_t;
using Boolean = bool;
using Char = char;
using Real = Real48;
using Pointer = void*;

// Turbo Pascal record with four Integer fields.  Some units spell the fields
// A/B/C/D and others X/Y/W/H; the union keeps both spellings on one 8-byte
// layout (a GNU anonymous-struct extension, accepted by the project's GCC).
struct TFrameRect
{
  union
  {
    struct
    {
      Integer A, B, C, D;
    };
    struct
    {
      Integer X, Y, W, H;
    };
  };
};

// ---------------------------------------------------------------------------
// Short string.  Layout is exactly the Turbo Pascal string[N]:
//   byte 0      length (0..N)
//   bytes 1..N  characters
// Indexing is 1-based for characters; index 0 is the length byte.
// ---------------------------------------------------------------------------
template <std::size_t N>
class String
{
public:
  uint8_t data_[N + 1];

  String()
  {
    data_[0] = 0;
  }
  String(const char* s)
  {
    assign(s ? s : "", s ? std::strlen(s) : 0);
  }
  String(const std::string& s)
  {
    assign(s.data(), s.size());
  }
  String(char c)
  {
    data_[0] = 1;
    data_[1] = c;
  }
  template <std::size_t M>
  String(const String<M>& s)
  {
    assign(reinterpret_cast<const char*>(s.data_ + 1), s.data_[0]);
  }

  String& operator=(const char* s)
  {
    assign(s ? s : "", s ? std::strlen(s) : 0);
    return *this;
  }
  String& operator=(const std::string& s)
  {
    assign(s.data(), s.size());
    return *this;
  }
  template <std::size_t M>
  String& operator=(const String<M>& s)
  {
    assign(reinterpret_cast<const char*>(s.data_ + 1), s.data_[0]);
    return *this;
  }

  uint8_t length() const
  {
    return data_[0];
  }
  void setLength(uint8_t n)
  {
    data_[0] = static_cast<uint8_t>(n > N ? N : n);
  }

  // Pascal S[i]: i == 0 is the length byte, 1..N are characters.
  char& operator[](std::size_t i)
  {
    return reinterpret_cast<char&>(data_[i]);
  }
  const char& operator[](std::size_t i) const
  {
    return reinterpret_cast<const char&>(data_[i]);
  }

  const char* chars() const
  {
    return reinterpret_cast<const char*>(data_ + 1);
  }
  char* chars()
  {
    return reinterpret_cast<char*>(data_ + 1);
  }

  std::string toStd() const
  {
    return std::string(chars(), data_[0]);
  }

private:
  void assign(const char* s, std::size_t n)
  {
    if (n > N)
      n = N;
    data_[0] = static_cast<uint8_t>(n);
    if (n)
      std::memcpy(data_ + 1, s, n);
  }
};

using string = String<255>;

template <std::size_t N>
inline uint8_t Length(const String<N>& s)
{
  return s.data_[0];
}
template <std::size_t N>
inline void SetLength(String<N>& s, std::size_t n)
{
  s.setLength(static_cast<uint8_t>(n));
}

template <std::size_t N, std::size_t M>
inline bool operator==(const String<N>& a, const String<M>& b)
{
  if (a.data_[0] != b.data_[0])
    return false;
  return std::memcmp(a.data_ + 1, b.data_ + 1, a.data_[0]) == 0;
}
template <std::size_t N>
inline bool operator==(const String<N>& a, const char* b)
{
  std::size_t n = b ? std::strlen(b) : 0;
  return a.data_[0] == n && std::memcmp(a.data_ + 1, b, n) == 0;
}
template <std::size_t N>
inline bool operator==(const char* a, const String<N>& b)
{
  return b == a;
}
template <std::size_t N, std::size_t M>
inline bool operator!=(const String<N>& a, const String<M>& b)
{
  return !(a == b);
}
template <std::size_t N>
inline bool operator!=(const String<N>& a, const char* b)
{
  return !(a == b);
}
template <std::size_t N, std::size_t M>
inline int Compare(const String<N>& a, const String<M>& b)
{
  uint8_t n = std::min(a.data_[0], b.data_[0]);
  int c = std::memcmp(a.data_ + 1, b.data_ + 1, n);
  if (c != 0)
    return c < 0 ? -1 : 1;
  if (a.data_[0] == b.data_[0])
    return 0;
  return a.data_[0] < b.data_[0] ? -1 : 1;
}
template <std::size_t N, std::size_t M>
inline bool operator<(const String<N>& a, const String<M>& b)
{
  return Compare(a, b) < 0;
}
template <std::size_t N, std::size_t M>
inline bool operator>(const String<N>& a, const String<M>& b)
{
  return Compare(a, b) > 0;
}
template <std::size_t N, std::size_t M>
inline bool operator<=(const String<N>& a, const String<M>& b)
{
  return Compare(a, b) <= 0;
}
template <std::size_t N, std::size_t M>
inline bool operator>=(const String<N>& a, const String<M>& b)
{
  return Compare(a, b) >= 0;
}

// Pascal + concatenation: result is an untyped string (max 255).
template <std::size_t N, std::size_t M>
inline string operator+(const String<N>& a, const String<M>& b)
{
  string r;
  // Clamp each length to its string capacity first.  Besides handling a
  // corrupt length byte, this lets the compiler prove that the memcpy sizes
  // stay inside the source objects (avoiding -Wstringop-overread).
  std::size_t n = std::min<std::size_t>(a.data_[0], N);
  std::size_t m = std::min<std::size_t>(b.data_[0], M);
  n = std::min<std::size_t>(n, 255);
  m = std::min<std::size_t>(m, 255 - n);
  r.data_[0] = static_cast<uint8_t>(n + m);
  std::memcpy(r.data_ + 1, a.data_ + 1, n);
  std::memcpy(r.data_ + 1 + n, b.data_ + 1, m);
  return r;
}
template <std::size_t N>
inline string operator+(const String<N>& a, const char* b)
{
  return a + string(b ? b : "");
}
template <std::size_t N>
inline string operator+(const char* a, const String<N>& b)
{
  return string(a ? a : "") + b;
}
template <std::size_t N>
inline string operator+(const String<N>& a, char b)
{
  return a + string(b);
}
template <std::size_t N>
inline string operator+(char a, const String<N>& b)
{
  return string(a) + b;
}

// ---------------------------------------------------------------------------
// Runtime helpers
// ---------------------------------------------------------------------------
template <std::size_t N>
inline string Copy(const String<N>& s, int start, int count)
{
  string r;
  if (start < 1)
    start = 1;
  if (count <= 0 || start > s.data_[0])
    return r;
  int n = s.data_[0] - start + 1;
  if (n > count)
    n = count;
  if (n > 255)
    n = 255;
  r.data_[0] = static_cast<uint8_t>(n);
  std::memcpy(r.data_ + 1, s.data_ + start, n);
  return r;
}
inline string Copy(const char* s, int start, int count)
{
  return Copy(string(s ? s : ""), start, count);
}

template <std::size_t N, std::size_t M>
inline int Pos(const String<N>& sub, const String<M>& s)
{
  if (sub.data_[0] == 0)
    return 1;
  if (s.data_[0] < sub.data_[0])
    return 0;
  for (int i = 1; i + sub.data_[0] - 1 <= s.data_[0]; ++i)
  {
    if (std::memcmp(s.data_ + i, sub.data_ + 1, sub.data_[0]) == 0)
      return i;
  }
  return 0;
}
template <std::size_t M>
inline int Pos(const char* sub, const String<M>& s)
{
  return Pos(string(sub ? sub : ""), s);
}
template <std::size_t N>
inline int Pos(char c, const String<N>& s)
{
  for (int i = 1; i <= s.data_[0]; ++i)
    if (s.data_[i] == static_cast<unsigned char>(c))
      return i;
  return 0;
}
inline int Pos(char c, const char* s)
{
  return Pos(c, string(s ? s : ""));
}

template <std::size_t N>
inline void Delete(String<N>& s, int start, int count)
{
  if (start < 1 || start > s.data_[0] || count <= 0)
    return;
  int n = s.data_[0] - start + 1;
  if (n > count)
    n = count;
  std::memmove(s.data_ + start, s.data_ + start + n, s.data_[0] - start - n + 1);
  s.data_[0] = static_cast<uint8_t>(s.data_[0] - n);
}
template <std::size_t N, std::size_t M>
inline void Insert(const String<M>& ins, String<N>& s, int start)
{
  if (start < 1)
    start = 1;
  if (start > s.data_[0] + 1)
    start = s.data_[0] + 1;
  std::size_t room = N - s.data_[0];
  std::size_t n = std::min<std::size_t>(ins.data_[0], room);
  std::memmove(s.data_ + start + n, s.data_ + start, s.data_[0] - start + 1);
  std::memcpy(s.data_ + start, ins.data_ + 1, n);
  s.data_[0] = static_cast<uint8_t>(s.data_[0] + n);
}

inline char UpCase(char c)
{
  return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
}

inline int Ord(char c)
{
  return static_cast<unsigned char>(c);
}
inline char Chr(int n)
{
  return static_cast<char>(n & 0xff);
}

inline int Trunc(double v)
{
  return static_cast<int>(v);
}
inline int Round(double v)
{
  return static_cast<int>(v < 0 ? v - 0.5 : v + 0.5);
}
inline int Abs(int v)
{
  return v < 0 ? -v : v;
}
inline double Abs(double v)
{
  return std::fabs(v);
}
inline bool Odd(int v)
{
  return (v & 1) != 0;
}

// Str(X, S) / Str(X:Width:Decimals, S)
template <std::size_t N>
inline void Str(double value, String<N>& out, int width = 0, int decimals = 0)
{
  char buf[128];
  if (decimals > 0)
    std::snprintf(buf, sizeof buf, "%.*f", decimals, value);
  else
    std::snprintf(buf, sizeof buf, "%.0f", value);
  std::string s(buf);
  if (width > static_cast<int>(s.size()))
    s.insert(s.begin(), width - s.size(), ' ');
  out = s.c_str();
}
template <std::size_t N>
inline void Str(int value, String<N>& out, int width = 0)
{
  char buf[64];
  std::snprintf(buf, sizeof buf, "%d", value);
  std::string s(buf);
  if (width > static_cast<int>(s.size()))
    s.insert(s.begin(), width - s.size(), ' ');
  out = s.c_str();
}
template <std::size_t N>
inline void Str(long value, String<N>& out, int width = 0)
{
  char buf[64];
  std::snprintf(buf, sizeof buf, "%ld", value);
  std::string s(buf);
  if (width > static_cast<int>(s.size()))
    s.insert(s.begin(), width - s.size(), ' ');
  out = s.c_str();
}

// Val(S, X, Code)
template <std::size_t N>
inline void Val(const String<N>& s, int& out, int& code)
{
  std::string t = s.toStd();
  char* end = nullptr;
  long v = std::strtol(t.c_str(), &end, 10);
  if (end == t.c_str())
  {
    code = 1;
    out = 0;
    return;
  }
  code = (end && *end) ? static_cast<int>(end - t.c_str()) + 1 : 0;
  out = static_cast<int>(v);
}
template <std::size_t N>
inline void Val(const String<N>& s, Word& out, int& code)
{
  int v = 0;
  Val(s, v, code);
  out = static_cast<Word>(v);
}
template <std::size_t N>
inline void Val(const String<N>& s, Integer& out, int& code)
{
  int v = 0;
  Val(s, v, code);
  out = static_cast<Integer>(v);
}
template <std::size_t N>
inline void Val(const String<N>& s, Byte& out, int& code)
{
  int v = 0;
  Val(s, v, code);
  out = static_cast<Byte>(v);
}
template <std::size_t N>
inline void Val(const String<N>& s, ShortInt& out, int& code)
{
  int v = 0;
  Val(s, v, code);
  out = static_cast<ShortInt>(v);
}
template <std::size_t N>
inline void Val(const String<N>& s, double& out, int& code)
{
  std::string t = s.toStd();
  char* end = nullptr;
  double v = std::strtod(t.c_str(), &end);
  if (end == t.c_str())
  {
    code = 1;
    out = 0;
    return;
  }
  code = (end && *end) ? static_cast<int>(end - t.c_str()) + 1 : 0;
  out = v;
}

inline int Int(double v)
{
  return static_cast<int>(v);
}
inline double Frac(double v)
{
  return v - std::floor(v);
}

} // namespace pascal
