#include "real48.h"
#include <algorithm>
#include <cmath>
#include <cstring>

static constexpr uint64_t kHidden = 1ull << 39;
static constexpr uint64_t kMask39 = kHidden - 1;

// Portable 64x64 -> 128-bit multiply using 32-bit limbs.
static void mul64(uint64_t a, uint64_t b, uint64_t& hi, uint64_t& lo)
{
  const uint64_t a0 = (uint32_t)a;
  const uint64_t a1 = a >> 32;
  const uint64_t b0 = (uint32_t)b;
  const uint64_t b1 = b >> 32;
  const uint64_t p00 = a0 * b0;
  const uint64_t p01 = a0 * b1;
  const uint64_t p10 = a1 * b0;
  const uint64_t p11 = a1 * b1;
  const uint64_t middle = (p00 >> 32) + (uint32_t)p01 + (uint32_t)p10;
  lo = (p00 & 0xffffffffull) | (middle << 32);
  hi = p11 + (p01 >> 32) + (p10 >> 32) + (middle >> 32);
}

static int bitLength128(uint64_t hi, uint64_t lo)
{
  if (hi != 0)
  {
    int bits = 64;
    while (hi)
    {
      hi >>= 1;
      ++bits;
    }
    return bits;
  }
  int bits = 0;
  while (lo)
  {
    lo >>= 1;
    ++bits;
  }
  return bits;
}

static uint64_t shiftRight128(uint64_t hi, uint64_t lo, int shift)
{
  if (shift <= 0)
    return lo;
  if (shift >= 128)
    return 0;
  if (shift >= 64)
    return hi >> (shift - 64);
  return (lo >> shift) | (hi << (64 - shift));
}

// Exact floor((num << shift) / den) for 40-bit num and den.
static uint64_t divShifted(uint64_t num, int shift, uint64_t den)
{
  uint64_t rem = 0, q = 0;
  const int totalBits = 40 + shift;
  for (int bit = totalBits - 1; bit >= 0; --bit)
  {
    const uint64_t nextBit = (bit >= shift) ? ((num >> (bit - shift)) & 1ull) : 0ull;
    rem = (rem << 1) | nextBit;
    q <<= 1;
    if (rem >= den)
    {
      rem -= den;
      q |= 1ull;
    }
  }
  return q;
}

uint64_t Real48::mantissa40() const
{
  if (b[0] == 0)
    return 0;
  uint64_t frac = (uint64_t)b[1] | ((uint64_t)b[2] << 8) | ((uint64_t)b[3] << 16) | ((uint64_t)b[4] << 24) |
                  ((uint64_t)(b[5] & 0x7f) << 32);
  return kHidden | (frac & kMask39);
}

void Real48::setMantissa(uint64_t m, int exp, bool neg)
{
  if (m == 0 || exp <= 0 || exp > 255)
  {
    std::memset(b, 0, sizeof(b));
    return;
  }
  uint64_t frac = m & kMask39;
  b[0] = (uint8_t)exp;
  b[1] = (uint8_t)(frac & 0xff);
  b[2] = (uint8_t)((frac >> 8) & 0xff);
  b[3] = (uint8_t)((frac >> 16) & 0xff);
  b[4] = (uint8_t)((frac >> 24) & 0xff);
  b[5] = (uint8_t)(((frac >> 32) & 0x7f) | (neg ? 0x80 : 0));
}

double Real48::toDouble() const
{
  if (b[0] == 0)
    return 0.0;
  double m = (double)mantissa40(); // exact (40 bits)
  double v = std::ldexp(m, (int)b[0] - 168);
  return negative() ? -v : v;
}

Real48 Real48::fromDouble(double v)
{
  Real48 r;
  if (v == 0.0 || !std::isfinite(v))
    return r;
  bool neg = v < 0;
  double a = std::fabs(v);
  int e2 = 0;
  double f = std::frexp(a, &e2); // a = f * 2^e2, f in [0.5,1)
  // Normalize to [1,2): a = (2f) * 2^(e2-1)
  double m = f * 2.0;
  int exp = e2 - 1 + 129;
  // 39 fraction bits.
  uint64_t frac = (uint64_t)std::llround((m - 1.0) * (double)(1ull << 39));
  uint64_t mant = kHidden + frac;
  if (mant >= (1ull << 40))
  {
    mant >>= 1;
    ++exp;
  }
  r.setMantissa(mant, exp, neg);
  return r;
}

Real48 Real48::fromInt(int32_t v)
{
  if (v == 0)
    return Real48 {};
  bool neg = v < 0;
  uint64_t a = neg ? (uint64_t)(-(int64_t)v) : (uint64_t)v;
#if defined(_MSC_VER)
  int msb = 0;
  uint64_t tmp = a;
  while (tmp >>= 1)
    ++msb;
#else
  int msb = 63 - __builtin_clzll(a);
#endif
  // Move mantissa to bit 39.
  uint64_t mant;
  int exp = msb + 129;
  if (msb <= 39)
    mant = a << (39 - msb);
  else
    mant = a >> (msb - 39);
  Real48 r;
  r.setMantissa(mant, exp, neg);
  return r;
}

int32_t Real48::toIntTrunc() const
{
  if (b[0] == 0)
    return 0;
  uint64_t m = mantissa40();
  int shift = (int)b[0] - 168;
  uint64_t mag = 0;
  if (shift >= 0)
  {
    if (shift >= 32)
      return 0; // overflow guard
    mag = (shift >= 25) ? (m << shift) : (m << shift);
  }
  else
  {
    int k = -shift;
    if (k >= 64)
      mag = 0;
    else
      mag = m >> k;
  }
  int64_t v = negative() ? -(int64_t)mag : (int64_t)mag;
  return (int32_t)v;
}

int32_t Real48::toIntRound() const
{
  if (b[0] == 0)
    return 0;
  uint64_t m = mantissa40();
  int shift = (int)b[0] - 168;
  uint64_t mag = 0;
  if (shift >= 0)
  {
    if (shift >= 32)
      return 0;
    mag = m << shift;
  }
  else
  {
    int k = -shift;
    if (k <= 0)
      mag = m;
    else if (k >= 64)
      mag = 0;
    else
    {
      mag = m >> k;
      // Original 0xa92 rounds up when the bit shifted out is 1.
      if (m & (1ull << (k - 1)))
        ++mag;
    }
  }
  int64_t v = negative() ? -(int64_t)mag : (int64_t)mag;
  return (int32_t)v;
}

Real48 Real48::add(const Real48& a0, const Real48& b0)
{
  Real48 a = a0, b = b0;
  if (b.b[0] == 0)
    return a;
  if (a.b[0] == 0)
    return b;
  if (a.b[0] > b.b[0])
    std::swap(a, b);
  int diff = (int)b.b[0] - (int)a.b[0];
  if (diff >= 40)
    return b;
  uint64_t m1 = a.mantissa40() >> diff;
  uint64_t m2 = b.mantissa40();
  int exp = b.b[0];
  bool neg;
  if (a.negative() == b.negative())
  {
    uint64_t m = m1 + m2;
    neg = b.negative();
    if (m >= (1ull << 40))
    {
      m >>= 1;
      ++exp;
    }
    if (exp > 255)
      return Real48 {};
    Real48 r;
    r.setMantissa(m, exp, neg);
    return r;
  }
  uint64_t m;
  if (m1 >= m2)
  {
    m = m1 - m2;
    neg = a.negative();
  }
  else
  {
    m = m2 - m1;
    neg = b.negative();
  }
  if (m == 0)
    return Real48 {};
  while (m < kHidden)
  {
    m <<= 1;
    --exp;
    if (exp <= 0)
      return Real48 {};
  }
  Real48 r;
  r.setMantissa(m, exp, neg);
  return r;
}

Real48 Real48::sub(const Real48& a, const Real48& b)
{
  if (b.b[0] == 0)
    return a;
  Real48 nb = b;
  nb.b[5] ^= 0x80;
  return add(a, nb);
}

Real48 Real48::mul(const Real48& a, const Real48& b)
{
  if (a.b[0] == 0 || b.b[0] == 0)
    return Real48 {};
  uint64_t hi = 0, lo = 0;
  mul64(a.mantissa40(), b.mantissa40(), hi, lo);
  // Product has bit length 79 or 80.
  const int top = bitLength128(hi, lo);
  const int k = top - 40; // 39 or 40
  uint64_t m = shiftRight128(hi, lo, k);
  int exp = (int)a.b[0] + (int)b.b[0] + k - 168;
  if (exp <= 0 || exp > 255)
    return Real48 {};
  Real48 r;
  r.setMantissa(m, exp, a.negative() != b.negative());
  return r;
}

Real48 Real48::div(const Real48& a, const Real48& b)
{
  if (a.b[0] == 0)
    return Real48 {};
  if (b.b[0] == 0)
    return Real48 {};
  uint64_t m1 = a.mantissa40(), m2 = b.mantissa40();
  int exp;
  uint64_t q;
  if (m1 >= m2)
  {
    q = divShifted(m1, 39, m2);
    exp = (int)a.b[0] - (int)b.b[0] + 129;
  }
  else
  {
    q = divShifted(m1, 40, m2);
    exp = (int)a.b[0] - (int)b.b[0] + 128;
  }
  if (q >= (1ull << 40))
  {
    q >>= 1;
    ++exp;
  }
  if (exp <= 0 || exp > 255)
    return Real48 {};
  Real48 r;
  r.setMantissa(q, exp, a.negative() != b.negative());
  return r;
}

int Real48::compare(const Real48& a, const Real48& b)
{
  double x = a.toDouble(), y = b.toDouble();
  if (x < y)
    return -1;
  if (x > y)
    return 1;
  return 0;
}

Real48 real48FromBytes(const uint8_t* p)
{
  Real48 r;
  std::memcpy(r.b, p, 6);
  return r;
}
void real48ToBytes(const Real48& r, uint8_t* p)
{
  std::memcpy(p, r.b, 6);
}
