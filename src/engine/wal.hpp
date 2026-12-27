#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string_view>

#include "core/fs.hpp"
#include "core/growable_buffer.hpp"
#include "core/status.hpp"

namespace frankie::engine {

// Operation on an entry which has side effects.
// No point in putting 'get' here.
enum class wal_operation : std::uint8_t {
  put,
  del,
};

struct wal_entry final {
  static constexpr std::uint32_t kMetadataSize = 4     // record_len
                                                 + 4   // crc32
                                                 + 1   // operation
                                                 + 8   // sequence
                                                 + 1   // tombstone
                                                 + 4   // key_len
                                                 + 4;  // value_len

  wal_operation operation_;
  std::uint64_t sequence_;
  std::string_view key_;
  std::string_view value_;
  bool tombstone_;

  [[nodiscard]] std::string_view encode(core::growable_buffer &arena) const noexcept;

  [[nodiscard]] static std::expected<wal_entry, core::status> decode(std::string_view &encoded) noexcept;
};

class wal_writer final {
  core::append_only_file file_;
  core::growable_buffer wal_buffer_;

 public:
  wal_writer() = default;
  wal_writer(const wal_writer &) = delete;
  wal_writer &operator=(const wal_writer &) = delete;
  wal_writer(wal_writer &&) noexcept;
  wal_writer &operator=(wal_writer &&) noexcept;
  ~wal_writer() noexcept;

  [[nodiscard]] static std::expected<wal_writer, core::status> open(std::filesystem::path path, core::growable_buffer wal_buffer) noexcept;

  [[nodiscard]] std::expected<std::uint64_t, core::status> append(const wal_entry &entry) noexcept;

  [[nodiscard]] std::expected<void, core::status> sync() noexcept;

  [[nodiscard]] std::expected<void, core::status> truncate() noexcept;

  [[nodiscard]] std::expected<void, core::status> close() noexcept;
};

class wal_reader final {
  core::random_access_file file_;
  std::string_view wal_view_;

 public:
  wal_reader() = default;
  wal_reader(const wal_reader &) = delete;
  wal_reader &operator=(const wal_reader &) = delete;
  wal_reader(wal_reader &&) noexcept;
  wal_reader &operator=(wal_reader &&) noexcept;
  ~wal_reader() noexcept;

  [[nodiscard]] static std::expected<wal_reader, core::status> open(std::filesystem::path path, core::growable_buffer &wal_buffer) noexcept;

  [[nodiscard]] std::expected<wal_entry, core::status> read() noexcept;

  [[nodiscard]] std::expected<void, core::status> close() noexcept;
};

}  // namespace frankie::engine
