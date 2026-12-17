#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

// C++ equivalents for the original runtime/library modules.  They are used as
// the audit targets for non-game assembly fragments (Borland-style runtime,
// string/math helpers, file wrappers, allocator, indirect-call helpers).
namespace re_runtime
{
  void startup_init();
  void stack_check(std::size_t bytes);
  std::string string_copy(const std::string& s, std::size_t maxLen = 255);
  std::string string_concat(const std::string& a, const std::string& b, std::size_t maxLen = 255);
  int string_compare(const std::string& a, const std::string& b);
  int string_search(const std::string& needle, const std::string& haystack);
  std::string string_substr(const std::string& s, int start1Based, int maxLen);
  std::string string_insert(const std::string& s, int pos1Based, const std::string& ins);
  std::string string_delete(const std::string& s, int pos1Based, int count);
  std::string string_trim_left(const std::string& s);
  std::size_t string_length(const std::string& s);
  int32_t i32_mul(int32_t a, int32_t b);
  int32_t i32_div(int32_t a, int32_t b);
  int32_t i32_mod(int32_t a, int32_t b);
  uint32_t u32_div(uint32_t a, uint32_t b);
  int32_t far_compare(int32_t a, int32_t b);
  void* alloc(std::size_t bytes);
  void dealloc(void* p);
  bool file_open(const std::string& path);
  std::size_t file_read(void* dst, std::size_t bytes);
  std::size_t file_write(const void* src, std::size_t bytes);
  long file_seek(long offset);
  void file_close();
  std::string format_number(long value);
  std::string format_string(const std::string& fmt);
  void mem_copy(void* dst, const void* src, std::size_t bytes);
  void mem_set(void* dst, int value, std::size_t bytes);
  void indirect_call();
  void interrupt_dispatch(int intno);
  void bios_call(int intno);
} // namespace re_runtime
