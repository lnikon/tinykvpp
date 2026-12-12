#include <algorithm>
#include <print>
#include <utility>

#include "core/status.hpp"
#include "engine/engine.hpp"
#include "storage/memtable.hpp"

namespace frankie::engine {

std::expected<engine, core::status> engine::create(core::config config) noexcept {
  storage::memtable memtable_active = storage::memtable::create(config.memtable_capacity_);
  std::uint64_t max_sequence_number = 0;
  auto reader = wal_reader::open(config.wal_path_);
  if (!reader) {
    // not_found = no WAL on disk yet (first start). eof = WAL exists but is
    // empty. Both are clean-start cases; anything else is a real failure that
    // must propagate so the caller doesn't silently lose existing entries.
    if (reader.error().code_ != core::status_code::not_found && reader.error().code_ != core::status_code::eof) [[unlikely]] {
      std::println("engine::create: failed to open WAL reader. path={}, status={}", config.wal_path_.c_str(), core::to_cstring(reader.error().code_));
      return core::unexpected(reader.error());
    }
  } else {
    std::expected<wal_entry, core::status> entry{core::unexpected(core::status_code::eof)};
    while ((entry = reader->read())) {
      const auto &wal_entry = entry.value();

      switch (wal_entry.operation_) {
        case wal_operation::put:
          if (auto status = memtable_active.put(wal_entry.key_, wal_entry.value_, wal_entry.sequence_, wal_entry.tombstone_); !status) {
            return core::unexpected(status.error());
          }
          break;
        case wal_operation::del:
          if (auto status = memtable_active.put(wal_entry.key_, "", wal_entry.sequence_, wal_entry.tombstone_); !status) {
            return core::unexpected(status.error());
          }
          break;
        default:
          FR_VERIFY_MSG(false, "missing handler for WAL operation");
          break;
      }

      max_sequence_number = std::max(max_sequence_number, wal_entry.sequence_);
    }

    if (entry.error().code_ != core::status_code::eof) [[unlikely]] {
      std::println("engine::create: failed to recover WAL. path={}, status={}", config.wal_path_.c_str(), core::to_cstring(entry.error().code_));
      return core::unexpected(entry.error());
    }
  }

  auto writer = wal_writer::open(config.wal_path_, config.wal_capacity_);
  if (!writer) {
    std::println("engine::create: failed to open WAL writer. path={}", config.wal_path_.c_str());
    return core::unexpected(writer.error());
  }

  engine result;
  result.config_ = std::move(config);
  result.sequence_ = max_sequence_number + 1;
  result.memtable_active_ = std::move(memtable_active);
  result.wal_ = std::move(writer.value());
  return result;
}

std::expected<void, core::status> engine::put(std::string_view key, std::string_view value) noexcept {
  const auto sequence = get_next_sequence();

  if (!wal_.append({
          .operation_ = wal_operation::put,
          .sequence_ = sequence,
          .key_ = key,
          .value_ = value,
          .tombstone_ = false,
      })) {
    return core::unexpected(core::status_code::io_error);
  }

  if (auto status = memtable_active_.put(key, value, sequence, false); !status) {
    return status;
  }

  return {};
}

std::expected<std::string_view, core::status> engine::get(std::string_view key) noexcept {
  auto entry = memtable_active_.get(key);
  if (entry) {
    if (entry->tombstone_) {
      return core::unexpected(core::status_code::not_found);
    }
    return entry->value_;
  }

  return core::unexpected(core::status_code::not_found);
}

std::expected<void, core::status> engine::del(std::string_view key) noexcept {
  const auto sequence = get_next_sequence();

  if (!wal_.append({
          .operation_ = wal_operation::del,
          .sequence_ = sequence,
          .key_ = key,
          .value_ = "",
          .tombstone_ = true,
      })) {
    return core::unexpected(core::status_code::io_error);
  }

  if (auto status = memtable_active_.put(key, {}, sequence, true); !status) {
    return status;
  }

  return {};
}

// TODO(lnikon): Interface tdb
void engine::scan(std::string_view range_start_key, std::string_view range_end_key) noexcept {
  (void)range_start_key;
  (void)range_end_key;
}

std::uint64_t engine::get_next_sequence() noexcept { return sequence_++; }

}  // namespace frankie::engine
