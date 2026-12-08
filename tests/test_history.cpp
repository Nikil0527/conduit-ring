#include <gtest/gtest.h>

#include <cstdint>

#include "conduit/sequenced_history_naive.hpp"

namespace {

struct Msg {
  std::uint64_t seq;
  std::uint64_t price;
};

Msg make_msg(std::uint64_t seq) { return Msg{seq, seq * 10}; }

using NaiveHistory = conduit::SequencedHistoryNaive<Msg, 4096>;
using SmallNaiveHistory = conduit::SequencedHistoryNaive<Msg, 8>;

}  // namespace

TEST(SequencedHistoryNaive, AppendThenGetWithinWindow) {
  NaiveHistory h;
  for (std::uint64_t s = 1; s <= 100; ++s) EXPECT_EQ(h.append(make_msg(s)), s);

  Msg out{};
  for (std::uint64_t s = 1; s <= 100; ++s) {
    ASSERT_TRUE(h.get(s, out));
    EXPECT_EQ(out.seq, s);
  }
}

TEST(SequencedHistoryNaive, FutureSeqNotFound) {
  NaiveHistory h;
  h.append(make_msg(1));
  Msg out{};
  EXPECT_FALSE(h.get(2, out));
}

TEST(SequencedHistoryNaive, EvictedSeqNotFound) {
  SmallNaiveHistory h;
  for (std::uint64_t s = 1; s <= 20; ++s) h.append(make_msg(s));

  Msg out{};
  EXPECT_FALSE(h.get(12, out));
  ASSERT_TRUE(h.get(13, out));
  EXPECT_EQ(out.seq, 13u);
}

// same numbers as the jane street post: restored from a snapshot, ring not full, old request
TEST(SequencedHistoryNaive, ServesZeroedBytesAfterRestore) {
  NaiveHistory h;
  h.restore(NaiveHistory::Snapshot{315567});
  for (int i = 0; i < 10; ++i) h.append(make_msg(h.next_seq()));

  Msg out{1, 1};
  ASSERT_TRUE(h.get(313425, out));
  EXPECT_EQ(out.seq, 0u);
  EXPECT_EQ(out.price, 0u);
}

TEST(SequencedHistoryNaive, OldRequestRejectedOnceRingRefills) {
  SmallNaiveHistory h;
  h.restore(SmallNaiveHistory::Snapshot{100});
  for (int i = 0; i < 8; ++i) h.append(make_msg(h.next_seq()));

  Msg out{};
  EXPECT_FALSE(h.get(99, out));
  ASSERT_TRUE(h.get(100, out));
  EXPECT_EQ(out.seq, 100u);
}
