#ifndef FRANKIE_GROWABLE_BUFFER_H
#define FRANKIE_GROWABLE_BUFFER_H

#include <cstdint>
#include <expected>
#include <span>

#include "core/status.hpp"

namespace frankie::core {

class growable_buffer final {
  static constexpr std::uint64_t kGrowthFactor = 2;

  char *buffer_ = nullptr;
  std::uint64_t capacity_ = 0;
  std::uint64_t size_ = 0;

 public:
  growable_buffer() = default;
  growable_buffer(const growable_buffer &) = delete;
  growable_buffer &operator=(const growable_buffer &) = delete;
  growable_buffer(growable_buffer &&) noexcept;
  growable_buffer &operator=(growable_buffer &&) noexcept;
  ~growable_buffer() noexcept;

  [[nodiscard]] static std::expected<growable_buffer, core::status> create(std::uint64_t capacity) noexcept;

  // May invalidate existing pointers.
  [[nodiscard]] char *extend(std::uint64_t count) noexcept;

  // Resets the size. Does not free the memory.
  void clear() noexcept;

  // Free the memory. Reset the buffer state.
  void release() noexcept;

  // Returns internal buffer as a span.
  [[nodiscard]] std::span<char> bytes() noexcept;
  [[nodiscard]] std::span<const char> bytes() const noexcept;
};

}  // namespace frankie::core

#endif  // FRANKIE_GROWABLE_BUFFER_H
