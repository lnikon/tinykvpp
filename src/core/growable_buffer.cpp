#include <algorithm>
#include <cstdlib>
#include <utility>
#include "core/status.hpp"

#include "growable_buffer.hpp"

namespace frankie::core {

growable_buffer::growable_buffer(growable_buffer &&other) noexcept
    : buffer_{std::exchange(other.buffer_, nullptr)}, capacity_{std::exchange(other.capacity_, 0)}, size_{std::exchange(other.size_, 0)} {}

growable_buffer &growable_buffer::operator=(growable_buffer &&other) noexcept {
  if (this == &other) {
    return *this;
  }

  release();

  buffer_ = std::exchange(other.buffer_, nullptr);
  size_ = std::exchange(other.size_, 0);
  capacity_ = std::exchange(other.capacity_, 0);

  return *this;
}

growable_buffer::~growable_buffer() noexcept {
  // Questionable life choice.
  release();
}

[[nodiscard]] std::expected<growable_buffer, core::status> growable_buffer::create(std::uint64_t capacity) noexcept {
  growable_buffer result;
  char *ptr = result.extend(capacity);
  if (ptr == nullptr) {
    return core::unexpected(core::status_code::out_of_memory);
  }
  result.size_ = 0;
  return result;
}

char *growable_buffer::extend(std::uint64_t count) noexcept {
  if (count > capacity_ - size_) {
    capacity_ = std::max(capacity_ * kGrowthFactor, size_ + count);
    char *new_buffer = static_cast<char *>(std::realloc(buffer_, capacity_));
    if (new_buffer == nullptr) {
      return nullptr;
    }
    buffer_ = new_buffer;
  }
  char *ptr = buffer_ + size_;
  size_ += count;
  return ptr;
}

void growable_buffer::clear() noexcept { size_ = 0; }

void growable_buffer::release() noexcept {
  if (buffer_ != nullptr) {
    std::free(buffer_);
    buffer_ = nullptr;
    capacity_ = 0;
    size_ = 0;
  }
}

std::span<char> growable_buffer::bytes() noexcept { return {buffer_, size_}; }

std::span<const char> growable_buffer::bytes() const noexcept { return {buffer_, size_}; }

}  // namespace frankie::core
