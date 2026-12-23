#pragma once

// Shared Turbo Pascal data segment.
//
// The original units use `absolute` aliases into one DS block.  The C++
// translation models that block as a byte array; each unit declares its
// aliases with ds::ref<T>(offset), keeping the Pascal variable names and the
// original storage layout.

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace pascal
{
namespace ds
{

// v2.0: 0x1400 bytes of initialized DATA followed by BSS up to 0x3BA0.
inline uint8_t data[0x3BA0] = {};

template <typename T>
inline T& ref(std::size_t offset)
{
  return *reinterpret_cast<T*>(data + offset);
}

template <typename T>
inline const T& cref(std::size_t offset)
{
  return *reinterpret_cast<const T*>(data + offset);
}

// Copy the original initialized DATA image (0x0000..0x13FF) into the block.
// Implemented in ds.cpp so the 5 KiB table lives in one translation unit.
void init();

} // namespace ds
} // namespace pascal
