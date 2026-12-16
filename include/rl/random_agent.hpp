#include <tetris.hpp>

class RandomAgent
{
private:
  
  Game game;

  int seed;

  std::mt19937 gen;

  std::uniform_int_distribution<int> dist;

public:

  RandomAgent(int seed);
  ~RandomAgent();

  void takeRandomAction();

};


