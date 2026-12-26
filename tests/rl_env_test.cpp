#include <gtest/gtest.h>
#include <rl/rl_env.hpp>

class RLEnvTests : public ::testing::Test
{
protected:
    RLEnv env{7, 1.0f, 10.0f, -20.0f, 42};
};

TEST_F(RLEnvTests, constructorStoresGameId)
{
    EXPECT_EQ(env.getGameEnvID(), 7);
}

TEST_F(RLEnvTests, gameStateHasExpectedShapeAndOneHotPieces)
{
    py::array_t<float> state = env.getGameState();

    ASSERT_EQ(state.ndim(), 1);
    ASSERT_EQ(state.shape(0), STATE_SIZE);

    auto values = state.unchecked<1>();
    for (int piece_group = 0; piece_group < 6; ++piece_group)
    {
        float sum = 0.0f;
        const int group_start = 25 + piece_group * 7;
        for (int i = 0; i < 7; ++i)
        {
            sum += values(group_start + i);
        }
        EXPECT_FLOAT_EQ(sum, 1.0f);
    }
}

TEST_F(RLEnvTests, calculateRewardReturnsSurvivalStepWhenNoPieceWasPlaced)
{
    const StepData step = env.calculateReward();

    EXPECT_FLOAT_EQ(step.reward, -0.005f);
    EXPECT_FALSE(step.piece_placed);
    EXPECT_FALSE(step.lost);
}

TEST_F(RLEnvTests, calculateRewardConsumesPiecePlacedFlag)
{
    env.getGameEnv().piece_set = true;

    const StepData step = env.calculateReward();

    EXPECT_FLOAT_EQ(step.reward, 1.0f);
    EXPECT_TRUE(step.piece_placed);
    EXPECT_FALSE(step.lost);
    EXPECT_FALSE(env.getGameEnv().piece_set);
}

TEST_F(RLEnvTests, calculateRewardReturnsConfiguredLossReward)
{
    env.getGameEnv().lost = true;

    const StepData step = env.calculateReward();

    EXPECT_FLOAT_EQ(step.reward, -20.0f);
    EXPECT_TRUE(step.piece_placed);
    EXPECT_TRUE(step.lost);
}

TEST_F(RLEnvTests, stepDropsTheSelectedPreciseAction)
{
    env.getGameEnv().next_precise_action = PreciseActions::ROTATION_0_COLUMN_5;

    env.step();

    EXPECT_TRUE(env.getGameEnv().piece_set);
    const StepData step = env.calculateReward();
    EXPECT_TRUE(step.piece_placed);
    EXPECT_FALSE(step.lost);
    EXPECT_FLOAT_EQ(step.reward, 1.0f);
}

TEST_F(RLEnvTests, resetClearsLossAndHoldState)
{
    env.getGameEnv().lost = true;
    env.getGameEnv().hold_used = true;
    env.getGameEnv().hold_piece_index = 4;

    env.reset();

    EXPECT_FALSE(env.getGameEnv().lost);
    EXPECT_FALSE(env.getGameEnv().hold_used);
    EXPECT_EQ(env.getGameEnv().hold_piece_index, -1);
}

TEST_F(RLEnvTests, sigmoidScaleMapsZeroToZeroAndPreservesOrder)
{
    EXPECT_FLOAT_EQ(env.sigmoidScale(0.0f, 2.0f), 0.0f);
    EXPECT_GT(env.sigmoidScale(2.0f, 2.0f), env.sigmoidScale(1.0f, 2.0f));
}
