# GEORGE: Tetris with a C++20 DQN Agent

GEORGE is a Tetris engine and reinforcement-learning project. The game and parallel environment manager are implemented in C++20, exposed to Python through pybind11, and trained with a PyTorch Deep Q-Network (DQN).

The agent evaluates possible piece placements rather than learning low-level keyboard controls. This project explores game simulation, C++/Python integration, parallel environments, reinforcement learning, experiment logging, and model playback.

## Demo

![Trained GEORGE agent playing Tetris](docs/gifs/playing.gif)

Training plots and the recorded experiment files are available in [`docs/figures`](docs/figures/) and [`docs/results`](docs/results/).

## How it works

- **C++20 game engine:** board, tetromino, piece queue, scoring, and game rules.
- **Afterstate action evaluation:** for each decision, the environment generates 40 candidate placements (four rotations across ten columns). The DQN scores each resulting state, and the highest-valued placement is selected.
- **State representation:** 67 values describing board features, the current piece, and the visible piece queue.
- **Parallel environments:** `MultiGame` advances multiple environments using C++ worker threads and a barrier. The pybind11 wrapper releases Python's GIL while the environments step.
- **Python training:** PyTorch DQN, target network, epsilon-greedy exploration, replay buffer, CSV logging, and Optuna hyperparameter search.
- **Playback:** saved model checkpoints can be loaded and watched in the Raylib window.

The learned action space contains the 40 placements; HOLD is not part of the DQN's placement candidates.

### Architecture

```mermaid
graph TD
    A[Python training loop] --> B[PyTorch DQN]
    B -->|scores candidate afterstates| C[pybind11 interface]
    C --> D[MultiGame]
    D -->|parallel steps| E[RLEnv instances]
    E --> F[C++ Tetris engine]
    F -->|states and rewards| C
    C --> A
```

## Recorded experiment

The repository includes the artifacts from a training run and a 10-trial Optuna search:

- The search ran three seeds per trial (45, 99, and 150), with a configured target of 500,000 steps per seed.
- The highest recorded HPO objective was **4,212,797.04** (trial 4).
- Its selected parameters are recorded in [`hpo_summary.csv`](docs/results/hpo_summary.csv) and [`config.json`](docs/results/config.json).
- The published [`training_metrics.csv`](docs/results/training_metrics.csv) contains 1,250 log rows and reaches 625,000 aggregate environment steps, including post-training monitoring.
- The plots below visualize the recorded training metrics.

| Training rewards | Total lines cleared |
| --- | --- |
| ![Recorded training rewards](docs/figures/rewards.png) | ![Recorded total lines cleared](docs/figures/total_lines.png) |

**Important:** these are training and HPO metrics, not a held-out evaluation. In particular, the HPO objective is computed from the tail of the cumulative `rewards` log column, so its value is not a per-game score and should not be interpreted as proof of generalization or compared directly with another agent. A future evaluation on fresh seeds, ideally against a random or heuristic baseline, would provide a stronger performance claim.

## Build and run

### Requirements

- Windows 10/11 and Visual Studio with MSVC
- CMake
- Git Bash
- Python 3.10 or later
- Python packages: PyTorch, NumPy, pandas, Optuna, Matplotlib, and Seaborn

CMake FetchContent downloads the C++ dependencies (Raylib, pybind11, and GoogleTest) during configuration.

### Commands

Run commands from the repository root in Git Bash:

```bash
bash run.sh help
bash run.sh train
bash run.sh hpo --hpo_trials 10
bash run.sh test
bash run.sh game
```

To watch the latest checkpoint in a training run:

```bash
bash run.sh watch logs/<training-log-folder>
```

Select a specific checkpoint with `--model`:

```bash
bash run.sh watch logs/<training-log-folder> --model 0_model.pth
```

The `train` and `hpo` commands accept the options listed by `bash run.sh help`. Set `PYTHON` to choose a Python executable, or let the script use `.venv` when present. `BUILD_DIR` and `BUILD_CONFIG` can override the default CMake build directory and configuration.

The training entry point saves metrics, configuration, and model checkpoints under a timestamped folder in `logs/`. The `watch` command loads a checkpoint from that folder. The plotting script in [`python/data_visualizer.py`](python/data_visualizer.py) saves its generated chart under `docs/figures/`.

## Tests

Run the C++ and Python test suites with:

```bash
bash run.sh test
```

The current suites cover the board, game, RL environment, multi-environment manager, and saved-model playback helpers.

## Current scope and next steps

- The DQN focuses on fixed placement actions; HOLD is not included in its action candidates.
- The build and Python extension are currently configured for Windows/MSVC.
- Published experiment results do not yet include a held-out evaluation or baseline comparison.
- Potential follow-ups include evaluating across fresh seeds, comparing against a random or heuristic player, and adding cross-platform build support.

## License

No license file is currently included. Add a license before redistributing or inviting reuse of the project.
