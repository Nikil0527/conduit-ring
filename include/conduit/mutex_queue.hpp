#ifndef CONDUIT_MUTEX_QUEUE_HPP
#define CONDUIT_MUTEX_QUEUE_HPP

#include <cstddef>
#include <memory>
#include <mutex>
#include <new>
#include <utility>

namespace conduit {

template <class T, std::size_t Capacity>
  requires(Capacity >= 1)
class MutexQueue {
 public:
  MutexQueue() = default;
  ~MutexQueue() {
    while (count_ > 0) {
      std::destroy_at(slot(head_));
      head_ = (head_ + 1) % Capacity;
      --count_;
    }
  }
  MutexQueue(const MutexQueue&) = delete;
  MutexQueue& operator=(const MutexQueue&) = delete;

  [[nodiscard]] bool try_push(const T& v) { return try_emplace(v); }
  [[nodiscard]] bool try_push(T&& v) { return try_emplace(std::move(v)); }

  template <class... Args>
  [[nodiscard]] bool try_emplace(Args&&... args) {
    std::lock_guard lock(mu_);
    if (count_ == Capacity) return false;
    std::construct_at(slot(tail_), std::forward<Args>(args)...);
    tail_ = (tail_ + 1) % Capacity;
    ++count_;
    return true;
  }

  [[nodiscard]] bool try_pop(T& out) {
    std::lock_guard lock(mu_);
    if (count_ == 0) return false;
    T* p = slot(head_);
    out = std::move(*p);
    std::destroy_at(p);
    head_ = (head_ + 1) % Capacity;
    --count_;
    return true;
  }

  static constexpr std::size_t capacity() noexcept { return Capacity; }

 private:
  T* slot(std::size_t i) noexcept {
    return std::launder(reinterpret_cast<T*>(storage_ + i * sizeof(T)));
  }

  std::mutex mu_;
  std::size_t head_{0};
  std::size_t tail_{0};
  std::size_t count_{0};
  alignas(T) std::byte storage_[sizeof(T) * Capacity];
};

}  // namespace conduit

#endif
