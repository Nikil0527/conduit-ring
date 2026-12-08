#ifndef CONDUIT_SPSC_RING_HPP
#define CONDUIT_SPSC_RING_HPP

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include "conduit/config.hpp"

namespace conduit {

template <class T, std::size_t Capacity>
  requires(std::has_single_bit(Capacity) && Capacity >= 2 &&
           std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
class SpscRing {
 public:
  SpscRing() noexcept = default;
  SpscRing(test_start_index_t, std::size_t start) noexcept
      : tail_{start}, cached_head_{start}, head_{start}, cached_tail_{start} {}

  ~SpscRing() {
    const std::size_t t = tail_.load(std::memory_order_relaxed);
    for (std::size_t h = head_.load(std::memory_order_relaxed); h != t; ++h) {
      std::destroy_at(slot(h));
    }
  }

  SpscRing(const SpscRing&) = delete;
  SpscRing& operator=(const SpscRing&) = delete;

  [[nodiscard]] bool try_push(const T& v) noexcept
    requires std::is_nothrow_copy_constructible_v<T>
  {
    return try_emplace(v);
  }

  [[nodiscard]] bool try_push(T&& v) noexcept { return try_emplace(std::move(v)); }

  template <class... Args>
  [[nodiscard]] bool try_emplace(Args&&... args) noexcept
    requires std::is_nothrow_constructible_v<T, Args...>
  {
    const std::size_t t = tail_.load(std::memory_order_relaxed);
    if (!writable(t)) return false;
    std::construct_at(slot(t), std::forward<Args>(args)...);
    tail_.store(t + 1, std::memory_order_release);
    return true;
  }

  [[nodiscard]] bool try_pop(T& out) noexcept {
    const std::size_t h = head_.load(std::memory_order_relaxed);
    if (!readable(h)) return false;
    T* p = slot(h);
    out = std::move(*p);
    std::destroy_at(p);
    head_.store(h + 1, std::memory_order_release);
    return true;
  }

  [[nodiscard]] T* front() noexcept {
    const std::size_t h = head_.load(std::memory_order_relaxed);
    return readable(h) ? slot(h) : nullptr;
  }

  void pop() noexcept {
    const std::size_t h = head_.load(std::memory_order_relaxed);
    std::destroy_at(slot(h));
    head_.store(h + 1, std::memory_order_release);
  }

  [[nodiscard]] std::size_t size_approx() const noexcept {
    const std::size_t h = head_.load(std::memory_order_acquire);
    const std::size_t t = tail_.load(std::memory_order_acquire);
    return std::min(t - h, Capacity);
  }

  [[nodiscard]] bool empty_approx() const noexcept { return size_approx() == 0; }

  static constexpr std::size_t capacity() noexcept { return Capacity; }

 private:
  static constexpr std::size_t kMask = Capacity - 1;
  static_assert(alignof(T) <= kCacheLine);
  static_assert(std::atomic<std::size_t>::is_always_lock_free);

  T* slot(std::size_t i) noexcept {
    return std::launder(reinterpret_cast<T*>(storage_ + (i & kMask) * sizeof(T)));
  }

  // stale copy of the other side's index, only reloaded when the ring looks full or empty
  bool writable(std::size_t t) noexcept {
    if (t - cached_head_ != Capacity) return true;
    cached_head_ = head_.load(std::memory_order_acquire);
    return t - cached_head_ != Capacity;
  }

  bool readable(std::size_t h) noexcept {
    if (h != cached_tail_) return true;
    cached_tail_ = tail_.load(std::memory_order_acquire);
    return h != cached_tail_;
  }

  // tail and cached head share the producer's line, head and cached tail share the consumer's
  alignas(kCacheLine) std::atomic<std::size_t> tail_{0};
  std::size_t cached_head_{0};
  alignas(kCacheLine) std::atomic<std::size_t> head_{0};
  std::size_t cached_tail_{0};
  alignas(kCacheLine) std::byte storage_[sizeof(T) * Capacity];
};

}  // namespace conduit

#endif
