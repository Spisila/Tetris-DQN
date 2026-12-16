#include <tetris.hpp>
#include <random_agent.hpp>

RandomAgent::RandomAgent(int _seed) : game(0, _seed),
                                      gen(_seed),
                                      dist(0, static_cast<int>(PreciseActions::ROTATION_3_COLUMN_9))
{
  seed = _seed;
}

RandomAgent::~RandomAgent()
{
}

void RandomAgent::takeRandomAction()
{

  int ran_action = dist(gen);

  int rotation = ran_action % 4;
  int column = ran_action / 4;

  game.getBoard().moveTetrominoToColumnWithRotation(column, rotation);
  game.hardDrop();
}