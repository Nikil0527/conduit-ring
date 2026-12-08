#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "conduit/sequenced_history.hpp"
#include "conduit/sequenced_history_naive.hpp"

namespace {

using conduit::Lookup;

struct Msg {
  std::uint64_t seq;
  std::uint64_t price;
};

Msg make_msg(std::uint64_t seq) { return Msg{seq, seq * 10}; }

using NaiveHistory = conduit::SequencedHistoryNaive<Msg, 4096>;
using SmallNaiveHistory = conduit::SequencedHistoryNaive<Msg, 8>;
using History = conduit::SequencedHistory<Msg, 4096>;
using SmallHistory = conduit::SequencedHistory<Msg, 8>;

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

// same numbers as the jane street post, restored from a snapshot with the ring not full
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

TEST(SequencedHistory, AppendThenGetWithinWindow) {
  History h;
  for (std::uint64_t s = 1; s <= 100; ++s) EXPECT_EQ(h.append(make_msg(s)), s);

  Msg out{};
  for (std::uint64_t s = 1; s <= 100; ++s) {
    ASSERT_EQ(h.get(s, out), Lookup::Ok);
    EXPECT_EQ(out.seq, s);
    EXPECT_EQ(out.price, s * 10);
  }
}

TEST(SequencedHistory, FutureSeqIsNotYet) {
  History h;
  h.append(make_msg(1));
  Msg out{};
  EXPECT_EQ(h.get(2, out), Lookup::NotYet);
  EXPECT_EQ(h.get(0, out), Lookup::TooOld);
}

TEST(SequencedHistory, EvictedSeqIsTooOld) {
  SmallHistory h;
  for (std::uint64_t s = 1; s <= 20; ++s) h.append(make_msg(s));

  Msg out{};
  EXPECT_EQ(h.oldest_seq(), 13u);
  EXPECT_EQ(h.get(12, out), Lookup::TooOld);
  ASSERT_EQ(h.get(13, out), Lookup::Ok);
  EXPECT_EQ(out.seq, 13u);
}

// same request that got zeroed bytes from the naive ring
TEST(SequencedHistory, RejectsSeqBeforeSnapshot) {
  History h;
  h.restore(History::Snapshot{315567});
  for (int i = 0; i < 10; ++i) h.append(make_msg(h.next_seq()));

  Msg out{1, 1};
  EXPECT_EQ(h.get(313425, out), Lookup::TooOld);
  EXPECT_EQ(out.seq, 1u);
  ASSERT_EQ(h.get(315567, out), Lookup::Ok);
  EXPECT_EQ(out.seq, 315567u);
}

TEST(SequencedHistory, OldestSeqAfterRestoreThenRefill) {
  SmallHistory h;
  h.restore(SmallHistory::Snapshot{100});
  EXPECT_EQ(h.oldest_seq(), 100u);

  for (int i = 0; i < 8; ++i) h.append(make_msg(h.next_seq()));
  EXPECT_EQ(h.oldest_seq(), 100u);
  h.append(make_msg(h.next_seq()));
  EXPECT_EQ(h.oldest_seq(), 101u);

  Msg out{};
  EXPECT_EQ(h.get(99, out), Lookup::TooOld);
  EXPECT_EQ(h.get(100, out), Lookup::TooOld);
  ASSERT_EQ(h.get(101, out), Lookup::Ok);
  EXPECT_EQ(out.seq, 101u);
}

TEST(SequencedHistory, RestoreDropsEverythingBeforeSnapshot) {
  SmallHistory h;
  for (int i = 0; i < 5; ++i) h.append(make_msg(h.next_seq()));
  const auto snap = h.snapshot();
  for (int i = 0; i < 3; ++i) h.append(make_msg(h.next_seq()));
  h.restore(snap);

  Msg out{};
  EXPECT_EQ(h.next_seq(), 6u);
  EXPECT_EQ(h.get(3, out), Lookup::TooOld);
  EXPECT_EQ(h.get(7, out), Lookup::NotYet);

  h.append(make_msg(6));
  ASSERT_EQ(h.get(6, out), Lookup::Ok);
  EXPECT_EQ(out.seq, 6u);
}

TEST(SequencedHistory, OddSizedPayload) {
  using Bytes = std::array<std::uint8_t, 13>;
  conduit::SequencedHistory<Bytes, 8> h;
  Bytes in{};
  for (std::size_t i = 0; i < in.size(); ++i) in[i] = static_cast<std::uint8_t>(i + 1);

  const std::uint64_t seq = h.append(in);
  Bytes out{};
  ASSERT_EQ(h.get(seq, out), Lookup::Ok);
  EXPECT_EQ(out, in);
}
