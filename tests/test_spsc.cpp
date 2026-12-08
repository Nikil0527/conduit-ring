#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <memory>

#include "conduit/spsc_ring.hpp"
#include "conduit/spsc_ring_naive.hpp"

// outside the anonymous namespace so ctest shows plain type names
struct NaiveRing {
  template <class T, std::size_t N>
  using ring = conduit::SpscRingNaive<T, N>;
};

struct PaddedRing {
  template <class T, std::size_t N>
  using ring = conduit::SpscRing<T, N>;
};

namespace {

template <class Impl, class T, std::size_t N>
using Ring = typename Impl::template ring<T, N>;

template <class Impl>
class SpscTest : public ::testing::Test {};

using Impls = ::testing::Types<NaiveRing, PaddedRing>;
TYPED_TEST_SUITE(SpscTest, Impls);

struct Counted {
  static inline int live = 0;
  int value;

  explicit Counted(int v) noexcept : value(v) { ++live; }
  Counted(const Counted& o) noexcept : value(o.value) { ++live; }
  Counted(Counted&& o) noexcept : value(o.value) { ++live; }
  Counted& operator=(const Counted&) noexcept = default;
  Counted& operator=(Counted&&) noexcept = default;
  ~Counted() { --live; }
};

struct Pair {
  int a;
  int b;
  bool from_copy = false;
  bool from_move = false;

  Pair(int x, int y) noexcept : a(x), b(y) {}
  Pair(const Pair& o) noexcept : a(o.a), b(o.b), from_copy(true) {}
  Pair(Pair&& o) noexcept : a(o.a), b(o.b), from_move(true) {}
};

}  // namespace

TYPED_TEST(SpscTest, EmptyOnConstruction) {
  Ring<TypeParam, int, 8> ring;
  EXPECT_TRUE(ring.empty_approx());
  EXPECT_EQ(ring.size_approx(), 0u);
  EXPECT_EQ(ring.capacity(), 8u);
}

TYPED_TEST(SpscTest, PushPopSingle) {
  Ring<TypeParam, int, 8> ring;
  ASSERT_TRUE(ring.try_push(42));
  EXPECT_EQ(ring.size_approx(), 1u);

  int v = 0;
  ASSERT_TRUE(ring.try_pop(v));
  EXPECT_EQ(v, 42);
  EXPECT_TRUE(ring.empty_approx());
}

TYPED_TEST(SpscTest, FillToCapacityThenFull) {
  Ring<TypeParam, int, 8> ring;
  for (int i = 0; i < 8; ++i) ASSERT_TRUE(ring.try_push(i));
  EXPECT_FALSE(ring.try_push(99));
  EXPECT_EQ(ring.size_approx(), ring.capacity());
}

TYPED_TEST(SpscTest, PopFromEmptyReturnsFalse) {
  Ring<TypeParam, int, 8> ring;
  int v = 7;
  EXPECT_FALSE(ring.try_pop(v));
  EXPECT_EQ(v, 7);
}

TYPED_TEST(SpscTest, FifoOrderSingleThread) {
  Ring<TypeParam, int, 64> ring;
  constexpr int kTotal = 10'000;
  int next_in = 0;
  int next_out = 0;

  while (next_out < kTotal) {
    while (next_in < kTotal && ring.try_push(next_in)) ++next_in;
    int v = 0;
    while (ring.try_pop(v)) {
      ASSERT_EQ(v, next_out);
      ++next_out;
    }
  }
}

TYPED_TEST(SpscTest, WrapAroundManyTimes) {
  Ring<TypeParam, int, 16> ring;
  for (int i = 0; i < 10 * 16; ++i) {
    ASSERT_TRUE(ring.try_push(i));
    int v = -1;
    ASSERT_TRUE(ring.try_pop(v));
    EXPECT_EQ(v, i);
  }
  EXPECT_TRUE(ring.empty_approx());
}

TYPED_TEST(SpscTest, IndexOverflowSafety) {
  constexpr std::size_t kCap = 8;
  Ring<TypeParam, int, kCap> ring(conduit::test_start_index,
                                  std::numeric_limits<std::size_t>::max() - 3 * kCap);
  int next_in = 0;
  int next_out = 0;

  for (int round = 0; round < 6; ++round) {
    for (std::size_t i = 0; i < kCap; ++i) ASSERT_TRUE(ring.try_push(next_in++));
    EXPECT_FALSE(ring.try_push(-1));
    EXPECT_EQ(ring.size_approx(), kCap);

    int v = 0;
    for (std::size_t i = 0; i < kCap; ++i) {
      ASSERT_TRUE(ring.try_pop(v));
      EXPECT_EQ(v, next_out++);
    }
    EXPECT_TRUE(ring.empty_approx());
  }
}

TYPED_TEST(SpscTest, MoveOnlyType) {
  Ring<TypeParam, std::unique_ptr<int>, 4> ring;
  ASSERT_TRUE(ring.try_push(std::make_unique<int>(7)));

  std::unique_ptr<int> out;
  ASSERT_TRUE(ring.try_pop(out));
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(*out, 7);
}

TYPED_TEST(SpscTest, DestructorBalance) {
  Counted::live = 0;
  {
    Ring<TypeParam, Counted, 8> ring;
    for (int i = 0; i < 5; ++i) ASSERT_TRUE(ring.try_emplace(i));

    Counted out(0);
    ASSERT_TRUE(ring.try_pop(out));
    EXPECT_EQ(Counted::live, 5);
  }
  EXPECT_EQ(Counted::live, 0);
}

TYPED_TEST(SpscTest, EmplaceConstructsInPlace) {
  Ring<TypeParam, Pair, 4> ring;
  ASSERT_TRUE(ring.try_emplace(1, 2));

  Pair* p = ring.front();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->a, 1);
  EXPECT_EQ(p->b, 2);
  EXPECT_FALSE(p->from_copy);
  EXPECT_FALSE(p->from_move);
}

TYPED_TEST(SpscTest, FrontAndPop) {
  Ring<TypeParam, int, 4> ring;
  EXPECT_EQ(ring.front(), nullptr);
  ASSERT_TRUE(ring.try_push(5));
  ASSERT_TRUE(ring.try_push(6));

  int* p = ring.front();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 5);
  ring.pop();

  p = ring.front();
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(*p, 6);
  ring.pop();
  EXPECT_EQ(ring.front(), nullptr);
}
