#ifndef CONDUIT_SEQUENCED_HISTORY_NAIVE_HPP
#define CONDUIT_SEQUENCED_HISTORY_NAIVE_HPP

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace conduit {

// naive retransmit history with the jane street snapshot bug, kept for tests and the simulator
template <class T, std::size_t Capacity>
  requires(std::is_trivially_copyable_v<T> && std::has_single_bit(Capacity))
class SequencedHistoryNaive {
 public:
  struct Snapshot {
    std::uint64_t next_seq;
  };

  explicit SequencedHistoryNaive(std::uint64_t first_seq = 1) noexcept : next_seq_{first_seq} {}

  std::uint64_t append(const T& v) noexcept {
    slots_[next_seq_ & kMask] = v;
    return next_seq_++;
  }

  [[nodiscard]] bool get(std::uint64_t seq, T& out) const noexcept {
    if (seq >= next_seq_) return false;
    // assumes the last Capacity seqs are always stored, not true right after a restore
    if (next_seq_ - seq > Capacity) return false;
    out = slots_[seq & kMask];
    return true;
  }

  [[nodiscard]] std::uint64_t next_seq() const noexcept { return next_seq_; }
  [[nodiscard]] Snapshot snapshot() const noexcept { return {next_seq_}; }

  void restore(const Snapshot& s) noexcept {
    slots_ = {};
    next_seq_ = s.next_seq;
  }

 private:
  static constexpr std::uint64_t kMask = Capacity - 1;

  std::array<T, Capacity> slots_{};
  std::uint64_t next_seq_;
};

}  // namespace conduit

#endif
