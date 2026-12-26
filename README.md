GEORGE: Parallel DQN Tetris Engine in C++20

A high-performance, multi-threaded Tetris engine written in C++20 with custom Python bindings via pybind11, trained using Deep Q-Networks (DQN) with afterstate action evaluations.

!GEORGE Agent Playing

Training Curve

!Training Curve

2. Key Features
Decoupled C++20 Engine: Pure, deterministic simulation logic with zero external runtime dependencies on the RL loop.
Lock-Free Parallel Environments: Uses std::barrier across C++ worker threads, with Python's GIL explicitly released via py::gil_scoped_release for maximum throughput.
Zero-Copy pybind11 Integration: Direct memory sharing between C++ state containers and NumPy/PyTorch arrays.
Afterstate DQN Architecture: Evaluates full board projections (40 placements per turn) instead of raw step-by-step motor actions.
3. Architecture Overview
mermaid
graph TD
    A[Python Training Loop main.py] -->|Calls stepAll / lookAheadAll| B[pybind11 Wrapper]
    B -->|Releases GIL| C[MultiGame Manager C++]
    C -->|std::barrier Synchronization| D[Worker Threads 8 Envs]
    D -->|Executes Action| E[RLEnv State & Reward]
    E -->|Updates Board| F[Game / Board Core Engine]
    F -->|Returns Next State & Reward| A

4. How the Agent Works
Action Space: 40 Placements

The agent directly selects a destination column (0–9) and piece rotation (0–3), bypassing low-level movement inputs.

State Space: 67 Dimensions

The state representation includes:

Landing height and eroded piece cells, sigmoid-scaled.
Board metrics:
Row transitions.
Column transitions.
Number of holes.
Well sums.
Column top heights and height differences.
One-hot encodings for the current piece and the next five queued pieces.
Reward Function

The reward function is defined as:

𝑅
=
survival_weight
+
(
lines_cleared
2
)
×
quadratic_weight
+
loss_penalty

This reward structure encourages survival and rewards clearing multiple lines, with a quadratic bonus for larger clears and a penalty for losing.

Hyperparameters & Optuna Tuning

Automated three-seed hyperparameter optimization using Optuna, focusing on:

Learning rate.
Replay buffer capacity.
Sigmoid scale factors 
𝑘
.
5. Engineering Journey & Lessons Learned
From C to Modern C++20

Coming from a pure C background with manual memory allocation (malloc/calloc), building GEORGE was a journey toward adopting modern C++ paradigms.

The engine transitioned to zero-allocation RAII patterns, std::array, std::span, and a clean object-oriented architecture.

The game engine was initially built as a standalone application with Raylib graphics in main.cpp to ensure reliable game mechanics before introducing reinforcement learning.

Action Space Evolution

The initial agent used seven raw keyboard actions, including left, right, rotate, and soft drop.

This required the network to learn basic motor control and spatial positioning simultaneously, resulting in poor convergence.

Switching to an afterstate placement space with 40 discrete combinations allowed the agent to focus entirely on high-level board strategy.

The Critical Role of Observability

Early training relied on visually inspecting the agent, which obscured subtle bugs. Implementing structured CSV logging and tracking decision metrics revealed several critical edge cases.

The HOLD Addiction

Logging action frequencies revealed that the agent exploited HOLD in an infinite loop to stall the game and avoid defeat penalties.

Solution: HOLD was disabled.

Line Clear Order Bug

Lines were being cleared before reward calculation, causing cleared-line rewards to evaluate to zero.

As a result, the agent was learning purely through penalty minimization rather than score maximization.

Solution: Correct the order of line-clear processing and reward calculation so that rewards reflect the actual number of lines cleared.

Piece Cloning Bug

Placements at maximum board height triggered a clipping bug that duplicated blocks downward, allowing the agent to ignore an entire column.

Solution: Fix the board placement and clipping logic to prevent block duplication at maximum height.

6. Build & Execution
Prerequisites
Windows 10/11 with MSVC (Visual Studio 2022).
CMake 3.10 or later.
Python 3.10 or later.
PyTorch.
NumPy.
Build Commands
bash
# Clone the repository
git clone https://github.com/your-username/DQN-Tetris-in-CPP.git

# Navigate to the project directory
cd DQN-Tetris-in-CPP

# Configure the project for a Release build
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build the Release binaries and Python module (.pyd)
cmake --build build --config Release

Run Training
bash
python main.py

7. Testing & Folder Structure
Running Unit Tests

Run the GoogleTest executable:

bash
./build/bin/Release/GEORGE_TESTS.exe

Alternatively, run a mode from the repository root using Git Bash:

```bash
bash run.sh help
bash run.sh train
bash run.sh hpo --hpo_trials 10
bash run.sh test
bash run.sh game
```

`bash run.sh test` runs both the C++ and Python unit tests. Training and HPO
accept the configuration options described by `bash run.sh help`.
HPO runs three seeds per trial, with 500,000 steps per seed.
Each completed training run saves its DQN policy weights as `<run-index>_model.pth`
inside the same timestamped `logs/` folder as its training metrics CSV.

Watch a saved policy play from the repository root with Git Bash:

```bash
bash run.sh watch logs/<training-log-folder>
```

By default, this selects the checkpoint with the highest run index. To choose
another model in the same folder, pass `--model <checkpoint-file>`. Close the
game window to stop playback.

Directory Structure
text
GEORGE/
├── CMakeLists.txt
├── docs/                      # Screenshots, GIFs, and training plots
│   ├── agent_playing.gif
│   └── training_curve.png
├── include/
│   ├── core/                  # Core Tetris logic (Board, Game, Tetromino)
│   ├── rl/                    # RL wrappers (RLEnv, MultiGame)
│   └── shared.hpp
├── python/                    # PyTorch DQN, playback, replay buffer, and logger
│   ├── DQN.py
│   ├── replay_buffer.py
│   ├── training_loop.py
│   └── watch_model.py
├── src/
│   ├── bindings.cpp           # pybind11 module bindings
│   ├── core/                  # Engine implementations
│   └── rl/                    # Multi-threading logic
├── tests/                     # GoogleTest unit tests
│   ├── board_test.cpp
│   └── game_test.cpp
└── main.py                    # Entry point for training and HPO

8. Limitations & Future Work
Current Limitations
HOLD Disabled: HOLD remains disabled pending a redesign that prevents infinite delay loops during high-pressure board states.
Platform Support: Currently configured for Windows and MSVC build outputs (.pyd). Linux and macOS compatibility is planned.
Future Improvements
7-Bag Preview Lookaheads: Improve planning by incorporating the Tetris 7-bag piece generation system into lookahead strategies.
Prioritized Experience Replay (PER): Improve sample efficiency by prioritizing informative experiences during training.
Cross-Platform Support: Extend build and runtime compatibility to Linux and macOS.
HOLD Redesign: Reintroduce HOLD with safeguards against reward exploitation and infinite delay loops.
License

Add your project's license information here.