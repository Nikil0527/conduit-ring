#ifndef CONDUIT_SEQUENCED_HISTORY_HPP
#define CONDUIT_SEQUENCED_HISTORY_HPP

#include <array>
#include <atomic>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "conduit/config.hpp"

namespace conduit {

enum class Lookup : std::uint8_t { Ok, TooOld, NotYet };

// each slot is a seqlock, the stamp is odd mid write, 2*seq once seq is stored and 0 when empty
template <class T, std::size_t Capacity>
  requires(std::is_trivially_copyable_v<T> && std::has_single_bit(Capacity))
class SequencedHistory {
 public:
  struct Snapshot {
    std::uint64_t next_seq;
  };

  explicit SequencedHistory(std::uint64_t first_seq = 1) noexcept
      : next_seq_{first_seq}, first_valid_seq_{first_seq} {
    assert(first_seq > 0);
  }

  SequencedHistory(const SequencedHistory&) = delete;
  SequencedHistory& operator=(const SequencedHistory&) = delete;

  std::uint64_t append(const T& v) noexcept {
    const std::uint64_t seq = next_seq_.load(std::memory_order_relaxed);
    Slot& s = slots_[seq & kMask];
    s.stamp.store(2 * seq - 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);

    std::array<std::uint64_t, kWords> buf{};
    std::memcpy(buf.data(), &v, sizeof(T));
    for (std::size_t i = 0; i < kWords; ++i) s.words[i].store(buf[i], std::memory_order_relaxed);

    s.stamp.store(2 * seq, std::memory_order_release);
    next_seq_.store(seq + 1, std::memory_order_release);
    return seq;
  }

  [[nodiscard]] Lookup get(std::uint64_t seq, T& out) const noexcept {
    const std::uint64_t next = next_seq_.load(std::memory_order_acquire);
    if (seq >= next) return Lookup::NotYet;
    if (seq < oldest_valid(next)) return Lookup::TooOld;

    // check the stamp too, trusting the index math alone is the naive bug
    const Slot& s = slots_[seq & kMask];
    const std::uint64_t before = s.stamp.load(std::memory_order_acquire);
    if (before != 2 * seq) return Lookup::TooOld;

    std::array<std::uint64_t, kWords> buf{};
    for (std::size_t i = 0; i < kWords; ++i) buf[i] = s.words[i].load(std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_acquire);
    if (s.stamp.load(std::memory_order_relaxed) != before) return Lookup::TooOld;

    std::memcpy(&out, buf.data(), sizeof(T));
    return Lookup::Ok;
  }

  [[nodiscard]] std::uint64_t next_seq() const noexcept {
    return next_seq_.load(std::memory_order_acquire);
  }
  [[nodiscard]] std::uint64_t oldest_seq() const noexcept { return oldest_valid(next_seq()); }
  [[nodiscard]] Snapshot snapshot() const noexcept { return {next_seq()}; }

  // only safe from the writer thread with no readers running
  void restore(const Snapshot& snap) noexcept {
    assert(snap.next_seq > 0);
    for (Slot& s : slots_) s.stamp.store(0, std::memory_order_relaxed);
    first_valid_seq_.store(snap.next_seq, std::memory_order_relaxed);
    next_seq_.store(snap.next_seq, std::memory_order_release);
  }

  static constexpr std::size_t capacity() noexcept { return Capacity; }

 private:
  static constexpr std::uint64_t kMask = Capacity - 1;
  static constexpr std::size_t kWords = (sizeof(T) + 7) / 8;
  static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

  struct Slot {
    std::atomic<std::uint64_t> stamp{0};
    std::array<std::atomic<std::uint64_t>, kWords> words{};
  };

  [[nodiscard]] std::uint64_t oldest_valid(std::uint64_t next) const noexcept {
    const std::uint64_t first = first_valid_seq_.load(std::memory_order_relaxed);
    return next - first > Capacity ? next - Capacity : first;
  }

  alignas(kCacheLine) std::atomic<std::uint64_t> next_seq_;
  std::atomic<std::uint64_t> first_valid_seq_;
  alignas(kCacheLine) std::array<Slot, Capacity> slots_{};
};

}  // namespace conduit

#endif
