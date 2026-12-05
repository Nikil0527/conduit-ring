#include <gtest/gtest.h>

#include "conduit/mutex_queue.hpp"

TEST(MutexQueue, PushPopFifo) {
  conduit::MutexQueue<int, 4> q;
  EXPECT_TRUE(q.try_push(1));
  EXPECT_TRUE(q.try_push(2));

  int v = 0;
  EXPECT_TRUE(q.try_pop(v));
  EXPECT_EQ(v, 1);
  EXPECT_TRUE(q.try_pop(v));
  EXPECT_EQ(v, 2);
  EXPECT_FALSE(q.try_pop(v));
}

TEST(MutexQueue, FillToCapacityThenFull) {
  conduit::MutexQueue<int, 2> q;
  EXPECT_TRUE(q.try_push(1));
  EXPECT_TRUE(q.try_push(2));
  EXPECT_FALSE(q.try_push(3));
}
