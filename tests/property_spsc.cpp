#include <gtest/gtest.h>
#include <rapidcheck.h>

#include <deque>
#include <vector>

#include "conduit/spsc_ring_naive.hpp"

namespace {

enum class Kind { Push, Pop, Front };

struct Op {
  Kind kind;
  int value;
  Op(Kind k, int v) : kind(k), value(v) {}
};

}  // namespace

TEST(PropertySpscNaive, MatchesDequeModel) {
  const bool ok = rc::check("naive ring behaves like a capacity 16 deque", [] {
    const auto ops = *rc::gen::container<std::vector<Op>>(rc::gen::construct<Op>(
        rc::gen::element(Kind::Push, Kind::Pop, Kind::Front), rc::gen::arbitrary<int>()));

    conduit::SpscRingNaive<int, 16> ring;
    std::deque<int> model;

    for (const Op& op : ops) {
      if (op.kind == Kind::Push) {
        const bool pushed = ring.try_push(op.value);
        RC_ASSERT(pushed == (model.size() < 16));
        if (pushed) model.push_back(op.value);
      } else if (op.kind == Kind::Pop) {
        int v = 0;
        const bool popped = ring.try_pop(v);
        RC_ASSERT(popped == !model.empty());
        if (popped) {
          RC_ASSERT(v == model.front());
          model.pop_front();
        }
      } else {
        const int* p = ring.front();
        RC_ASSERT((p == nullptr) == model.empty());
        if (p != nullptr) RC_ASSERT(*p == model.front());
      }
      RC_ASSERT(ring.size_approx() == model.size());
    }
  });
  EXPECT_TRUE(ok);
}
