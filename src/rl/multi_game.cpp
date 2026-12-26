
#include <iostream>
#include <algorithm>
#include <pybind11/pybind11.h>

namespace py = pybind11;

#include <rl/multi_game.hpp>

MultiGame::MultiGame(
    size_t parallel_game_count,
    float survival_weight,
    float quadratic_weight,
    float loss_weigth,
    int seed)
    : barrier(getThreadCount(parallel_game_count)),
      games(createGames(parallel_game_count, survival_weight, quadratic_weight, loss_weigth, seed)),
      renderer(games[0].getGameEnv())
{

  GAME_AMOUNT = parallel_game_count;
  
  look_ahead_cache.resize(GAME_AMOUNT);

  running = true;

  for (int i = 0; i < GAME_AMOUNT; i++)
  {
    states_cache.push_back(games[i].getGameState());
  }

  const size_t active_threads = getThreadCount(GAME_AMOUNT) - 1;
  const size_t segment_size = GAME_AMOUNT / active_threads;
  const size_t extra_games = GAME_AMOUNT % active_threads;

  std::span<RLEnv> game_view{games};
  size_t segment_start = 0;

  for (size_t i = 0; i < active_threads; ++i)
  {
    const size_t current_segment_size = segment_size + (i < extra_games ? 1 : 0);

    segments.push_back(game_view.subspan(segment_start, current_segment_size));
    segment_start += current_segment_size;

    game_workers.push_back(std::thread(&MultiGame::threadLoop, this, i));
  }
}

MultiGame::~MultiGame()
{

  running.store(false);
  barrier.arrive_and_wait();

  for (auto &worker : game_workers)
  {
    if (worker.joinable())
    {
      worker.join();
    }
  }
}

std::size_t MultiGame::getThreadCount(size_t game_count)
{
  auto cores = std::thread::hardware_concurrency();
  if (cores == 0)
  {
    throw std::runtime_error("Number of cores is 0");
  }
  return std::min(static_cast<size_t>(cores), game_count) + 1;
}

std::vector<RLEnv> MultiGame::createGames(
    size_t count,
    float survival_weight,
    float quadratic_weight,
    float loss_weigth,
    int seed)
{
  if (count == 0)
  {
    throw std::invalid_argument("parallel_game_count must be greater than 0");
  }

  std::vector<RLEnv> envs;
  envs.reserve(count);

  for (size_t i = 0; i < count; ++i)
  {
    const int game_index = static_cast<int>(i);
    envs.emplace_back(game_index, survival_weight, quadratic_weight, loss_weigth, seed + game_index);
  }

  return envs;
}

void MultiGame::threadLoop(size_t thread_segment_index)
{
  auto thread_segment = segments[thread_segment_index];

  while (true)
  {
    barrier.arrive_and_wait();

    if (!running.load())
    {
      break;
    }

    for (auto &game : thread_segment)
    {
      game.step();
    }

    barrier.arrive_and_wait();
  }
}

// TODO: Change from vector to array
std::vector<StepData> MultiGame::stepAll(std::vector<PreciseActions> _actions)
{

  for (int i = 0; i < games.size(); i++)
  {
    games[i].getGameEnv().next_precise_action = _actions[i];
  }

  {
    py::gil_scoped_release release;
    barrier.arrive_and_wait();
    barrier.arrive_and_wait();
  }

  std::vector<StepData> rewards;

  for (int i = 0; i < games.size(); i++)
  {
    rewards.push_back(games[i].calculateReward());
    states_cache[games[i].getGameEnvID()] = games[i].getGameState();
  }

  return rewards;
}

void MultiGame::stepThis(int index, Actions _action)
{
  games[index].step();
}

const std::vector<std::array<py::array_t<float>, ACTION_SPACE_SIZE>> &MultiGame::lookAheadAll()
{

  for (size_t i = 0; i < games.size(); i++)
  {
    look_ahead_cache[i] = games[i].testStep();
  }

  return look_ahead_cache;
}

void MultiGame::resetAll()
{

  for (int i = 0; i < games.size(); i++)
  {
    games[i].reset();
    states_cache[i] = games[i].getGameState();
  }
}

void MultiGame::resetThis(int index)
{
  games[index].reset();
  states_cache[index] = games[index].getGameState();
}

// int MultiGame::getSumScore()
// {
//   int sum = 0;
//   for (Game &game : games)
//   {
//     sum += game.get_score();
//   }
//   return sum;
// }

std::array<unsigned int, 4> MultiGame::getAllClearCounts()
{

  std::array<unsigned int, 4> sum_counts{};

  for (RLEnv &game : games)
  {

    auto clears = game.getGameEnv().getClearCounts();

    sum_counts[0] += clears[0]; // Singles
    sum_counts[1] += clears[1]; // Doubles
    sum_counts[2] += clears[2]; // Triples
    sum_counts[3] += clears[3]; // Tetris
  }

  return sum_counts;
}

int MultiGame::getLinesCleared()
{
  int sum = 0;
  for (RLEnv &game : games)
  {
    sum += game.getGameEnv().getLinesClearedLast();
  }
  return sum;
}

std::vector<py::array_t<float>> MultiGame::getStates()
{
  return states_cache;
}

void MultiGame::initGraphics()
{
  renderer.initWindow();
}

void MultiGame::render(std::string &generation_counter)
{
  renderer.drawLoop();
}

bool MultiGame::windowShouldClose() const
{
  return renderer.windowShouldClose();
}

void MultiGame::closeGraphics()
{
  renderer.closeWindow();
}
