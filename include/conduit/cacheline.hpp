#ifndef CONDUIT_CACHELINE_HPP
#define CONDUIT_CACHELINE_HPP

#include <cstddef>

#include "conduit/config.hpp"

namespace conduit {

// Keeps a value on its own cache line so neighboring fields can't false-share with it
template <class T>
struct alignas(kCacheLine) Padded {
  T value{};
};
static_assert(sizeof(Padded<char>) == kCacheLine);

}  // namespace conduit

#endif
