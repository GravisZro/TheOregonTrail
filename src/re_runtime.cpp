#include "re_runtime.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

namespace re_runtime
{
  static std::vector<uint8_t> g_file;
  static long g_file_pos = 0;
  void startup_init()
  {
  }
  void stack_check(std::size_t)
  {
  }
  std::string string_copy(const std::string& s, std::size_t maxLen)
  {
    return s.substr(0, maxLen);
  }
  std::string string_concat(const std::string& a, const std::string& b, std::size_t maxLen)
  {
    std::string r = a + b;
    if (r.size() > maxLen)
      r.resize(maxLen);
    return r;
  }
  int string_compare(const std::string& a, const std::string& b)
  {
    if (a == b)
      return 0;
    return a < b ? -1 : 1;
  }
  int string_search(const std::string& needle, const std::string& haystack)
  {
    if (needle.empty())
      return 0;
    auto p = haystack.find(needle);
    return p == std::string::npos ? 0 : (int)p + 1;
  }
  std::string string_substr(const std::string& s, int start1Based, int maxLen)
  {
    if (start1Based < 1)
      start1Based = 1;
    if (maxLen < 0)
      maxLen = 0;
    size_t start = (size_t)(start1Based - 1);
    if (start >= s.size())
      return "";
    return s.substr(start, (size_t)maxLen);
  }
  std::string string_insert(const std::string& s, int pos1Based, const std::string& ins)
  {
    size_t idx = pos1Based > 0 ? (size_t)(pos1Based - 1) : 0;
    if (idx > s.size())
      idx = s.size();
    return s.substr(0, idx) + ins + s.substr(idx);
  }
  std::string string_delete(const std::string& s, int pos1Based, int count)
  {
    if (count <= 0)
      return s;
    size_t idx = pos1Based > 0 ? (size_t)(pos1Based - 1) : 0;
    if (idx >= s.size())
      return s;
    return s.substr(0, idx) + s.substr(std::min(s.size(), idx + (size_t)count));
  }
  std::string string_trim_left(const std::string& s)
  {
    size_t p = s.find_first_not_of(' ');
    return p == std::string::npos ? "" : s.substr(p);
  }
  std::size_t string_length(const std::string& s)
  {
    return s.size();
  }
  int32_t i32_mul(int32_t a, int32_t b)
  {
    return a * b;
  }
  int32_t i32_div(int32_t a, int32_t b)
  {
    return b == 0 ? 0 : a / b;
  }
  int32_t i32_mod(int32_t a, int32_t b)
  {
    return b == 0 ? 0 : a % b;
  }
  uint32_t u32_div(uint32_t a, uint32_t b)
  {
    return b == 0 ? 0 : a / b;
  }
  int32_t far_compare(int32_t a, int32_t b)
  {
    return (a > b) - (a < b);
  }
  void* alloc(std::size_t bytes)
  {
    return std::calloc(1, std::max<std::size_t>(1, bytes));
  }
  void dealloc(void* p)
  {
    std::free(p);
  }
  bool file_open(const std::string& path)
  {
    std::ifstream f(path, std::ios::binary);
    if (!f)
    {
      g_file.clear();
      g_file_pos = 0;
      return false;
    }
    g_file.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    g_file_pos = 0;
    return true;
  }
  std::size_t file_read(void* dst, std::size_t bytes)
  {
    if (g_file_pos < 0)
      g_file_pos = 0;
    size_t avail = g_file_pos < (long)g_file.size() ? g_file.size() - (size_t)g_file_pos : 0;
    size_t n = std::min(bytes, avail);
    if (n)
      std::memcpy(dst, g_file.data() + g_file_pos, n);
    g_file_pos += (long)n;
    return n;
  }
  std::size_t file_write(const void* src, std::size_t bytes)
  {
    size_t pos = (size_t)std::max<long>(0, g_file_pos);
    if (g_file.size() < pos + bytes)
      g_file.resize(pos + bytes);
    if (bytes)
      std::memcpy(g_file.data() + pos, src, bytes);
    g_file_pos += (long)bytes;
    return bytes;
  }
  long file_seek(long offset)
  {
    g_file_pos = offset;
    return g_file_pos;
  }
  void file_close()
  {
    g_file_pos = 0;
  }
  std::string format_number(long value)
  {
    return std::to_string(value);
  }
  std::string format_string(const std::string& fmt)
  {
    return fmt;
  }
  void mem_copy(void* dst, const void* src, std::size_t bytes)
  {
    std::memmove(dst, src, bytes);
  }
  void mem_set(void* dst, int value, std::size_t bytes)
  {
    std::memset(dst, value, bytes);
  }
  void indirect_call()
  {
  }
  void interrupt_dispatch(int)
  {
  }
  void bios_call(int)
  {
  }
} // namespace re_runtime
