#pragma once
#include <cstdint>
#include <cstddef>

// Borland/Turbo Pascal 48-bit software real (six bytes, memory layout used by
// OREGON.EXE runtime helpers 0x20a40:0xa29..0xb20):
//   byte 0      exponent (0 == zero), biased by 129
//   bytes 1..4  low 32 bits of the 39-bit fraction
//   byte 5      bits 0..6 = fraction bits 32..38, bit 7 = sign
// Nonzero values are sign * (1 + fraction/2^39) * 2^(exp-129).
struct Real48
{
  uint8_t b[6] {};

  // Drop-in arithmetic/comparison behaviour: Real48 converts to double for
  // expressions and back on assignment, while the 6-byte Turbo Pascal layout
  // (and the exact add/sub/mul/div helpers) remain available.
  Real48() = default;
  Real48(int v)
  {
    *this = fromInt(v);
  }
  Real48(long v)
  {
    *this = fromInt(static_cast<int32_t>(v));
  }
  Real48(unsigned v)
  {
    *this = fromInt(static_cast<int32_t>(v));
  }
  Real48(double v)
  {
    *this = fromDouble(v);
  }
  Real48(float v)
  {
    *this = fromDouble(static_cast<double>(v));
  }

  operator double() const
  {
    return toDouble();
  }

  static Real48 zero()
  {
    return Real48 {};
  }
  bool isZero() const
  {
    return b[0] == 0 && b[1] == 0 && b[2] == 0 && b[3] == 0 && b[4] == 0 && (b[5] & 0x7f) == 0;
  }
  bool negative() const
  {
    return (b[5] & 0x80) != 0;
  }
  int exponent() const
  {
    return b[0];
  }
  uint64_t mantissa40() const; // zero if exponent==0
  void setMantissa(uint64_t m, int exp, bool neg);

  double toDouble() const;
  static Real48 fromDouble(double v);
  static Real48 fromInt(int32_t v);

  // 0x20a40:0xb14 / 0xb18 / 0xb20 conversions.
  int32_t toIntTrunc() const;
  int32_t toIntRound() const;

  // 0x20a40:0xaee add, 0xaf4 subtract, 0xb00 multiply, 0xb06 divide,
  // 0xb10 compare (returns -1,0,1).
  static Real48 add(const Real48& a, const Real48& b);
  static Real48 sub(const Real48& a, const Real48& b);
  static Real48 mul(const Real48& a, const Real48& b);
  static Real48 div(const Real48& a, const Real48& b);
  static int compare(const Real48& a, const Real48& b);

};

// Parse/encode the little-endian 6-byte representation from a buffer.
Real48 real48FromBytes(const uint8_t* p);
void real48ToBytes(const Real48& r, uint8_t* p);
