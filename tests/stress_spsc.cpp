#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <thread>

#include "conduit/spsc_ring.hpp"
#include "conduit/spsc_ring_naive.hpp"

namespace {

std::uint64_t stress_count() {
  const char* env = std::getenv("CONDUIT_STRESS_N");
  return env != nullptr ? std::strtoull(env, nullptr, 10) : 10'000'000;
}

template <class Ring>
void run_ordered_stress() {
  auto ring = std::make_unique<Ring>();
  const std::uint64_t n = stress_count();

  std::thread producer([&] {
    for (std::uint64_t i = 0; i < n; ++i) {
      while (!ring->try_push(i)) {
      }
    }
  });

  std::uint64_t expected = 0;
  std::uint64_t mismatches = 0;
  std::uint64_t v = 0;
  while (expected < n) {
    if (!ring->try_pop(v)) continue;
    if (v != expected) ++mismatches;
    ++expected;
  }
  producer.join();

  EXPECT_EQ(mismatches, 0u);
  EXPECT_TRUE(ring->empty_approx());
}

}  // namespace

TEST(StressSpscNaive, Capacity2) { run_ordered_stress<conduit::SpscRingNaive<std::uint64_t, 2>>(); }

TEST(StressSpscNaive, Capacity64) {
  run_ordered_stress<conduit::SpscRingNaive<std::uint64_t, 64>>();
}

TEST(StressSpscNaive, Capacity65536) {
  run_ordered_stress<conduit::SpscRingNaive<std::uint64_t, 65536>>();
}

TEST(StressSpsc, Capacity2) { run_ordered_stress<conduit::SpscRing<std::uint64_t, 2>>(); }

TEST(StressSpsc, Capacity64) { run_ordered_stress<conduit::SpscRing<std::uint64_t, 64>>(); }

TEST(StressSpsc, Capacity65536) {
  run_ordered_stress<conduit::SpscRing<std::uint64_t, 65536>>();
}
