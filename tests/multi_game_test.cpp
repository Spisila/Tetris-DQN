#include <gtest/gtest.h>
#include <rl/multi_game.hpp>

class MultiGameTests : public ::testing::Test
{
};

TEST_F(MultiGameTests, constructorRejectsZeroGames)
{
    EXPECT_THROW((MultiGame(0, 1.0f, 10.0f, -20.0f, 42)), std::invalid_argument);
}

TEST_F(MultiGameTests, constructorCreatesStateForEachGame)
{
    MultiGame games(3, 1.0f, 10.0f, -20.0f, 42);
    const auto states = games.getStates();

    ASSERT_EQ(states.size(), 3);
    for (const auto &state : states)
    {
        ASSERT_EQ(state.ndim(), 1);
        EXPECT_EQ(state.shape(0), STATE_SIZE);
    }
}

TEST_F(MultiGameTests, stepAllStepsEachGameAndReturnsItsReward)
{
    MultiGame games(3, 1.0f, 10.0f, -20.0f, 42);

    const auto rewards = games.stepAll({
        PreciseActions::ROTATION_0_COLUMN_5,
        PreciseActions::ROTATION_0_COLUMN_5,
        PreciseActions::ROTATION_0_COLUMN_5});

    ASSERT_EQ(rewards.size(), 3);
    for (const StepData &reward : rewards)
    {
        EXPECT_FLOAT_EQ(reward.reward, 1.0f);
        EXPECT_TRUE(reward.piece_placed);
        EXPECT_FALSE(reward.lost);
    }
}

TEST_F(MultiGameTests, resetThisAndResetAllKeepStateCacheInSync)
{
    MultiGame games(1, 1.0f, 10.0f, -20.0f, 42);

    games.stepAll({PreciseActions::ROTATION_0_COLUMN_5});
    games.resetThis(0);
    ASSERT_EQ(games.getStates().size(), 1);
    EXPECT_EQ(games.getStates()[0].shape(0), STATE_SIZE);

    games.stepAll({PreciseActions::ROTATION_0_COLUMN_5});
    games.resetAll();
    EXPECT_EQ(games.getStates().size(), 1);
    EXPECT_EQ(games.getStates()[0].shape(0), STATE_SIZE);
}

TEST_F(MultiGameTests, clearCountAndLineTotalsStartAtZero)
{
    MultiGame games(1, 1.0f, 10.0f, -20.0f, 42);

    EXPECT_EQ(games.getAllClearCounts(), (std::array<unsigned int, 4>{0, 0, 0, 0}));
    EXPECT_EQ(games.getLinesCleared(), 0);
}
