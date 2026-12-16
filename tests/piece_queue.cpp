#include <gtest/gtest.h>
#include <tetris.hpp>

class PieceQueueTests : public ::testing::Test
{
protected:
  PieceQueue p{1};
};

TEST_F(PieceQueueTests, sameSeedGeneratesSameQueue)
{

  auto q_1 = p.getPieceQueue();

  PieceQueue p2 = PieceQueue{1};

  auto q_2 = p2.getPieceQueue();

  int sames = 0;

  for (int i = 0; i < q_1.size(); i++)
  {
    if (q_1.at(i) == q_2.at(i))
    {
      sames++;
    }
  }

  EXPECT_EQ(sames, q_1.size());
}

TEST_F(PieceQueueTests, differentSeedGeneratesDifferentQueue)
{

  auto q_1 = p.getPieceQueue();

  PieceQueue p2 = PieceQueue{2};

  auto q_2 = p2.getPieceQueue();

  int sames = 0;

  for (int i = 0; i < q_1.size(); i++)
  {
    if (q_1.at(i) == q_2.at(i))
    {
      sames++;
    }
  }

  EXPECT_NE(sames, q_1.size());
}