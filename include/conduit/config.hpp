#ifndef CONDUIT_CONFIG_HPP
#define CONDUIT_CONFIG_HPP

#include <cstddef>

#ifndef CONDUIT_CACHELINE
#define CONDUIT_CACHELINE 64
#endif

namespace conduit {

inline constexpr std::size_t kCacheLine = CONDUIT_CACHELINE;

struct test_start_index_t {
  explicit test_start_index_t() = default;
};
inline constexpr test_start_index_t test_start_index{};

}  // namespace conduit

#endif
