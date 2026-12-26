#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
BUILD_CONFIG="${BUILD_CONFIG:-Release}"

if [[ -z "${PYTHON:-}" ]]; then
    if [[ -x "$ROOT_DIR/.venv/Scripts/python.exe" ]]; then
        PYTHON="$ROOT_DIR/.venv/Scripts/python.exe"
    else
        PYTHON=python
    fi
fi

usage() {
    cat <<EOF
Usage: ${0##*/} <command> [options]

Commands:
  train [OPTIONS]  Build the Python extension and start baseline training.
  hpo [OPTIONS]    Run Optuna hyperparameter optimization.
  watch LOG_DIR [--model FILE]
                   Build the Python extension and watch a saved model play.
  test             Build and run the C++ test suite (no command options).
  game             Build and launch the standalone game (no command options).
  help             Show this help message.

Examples:
  bash ${0##*/} train --tag experiment
  bash ${0##*/} hpo --hpo_trials 10 --tag tuning
  bash ${0##*/} watch logs/2026-12-25_14-09-39
  bash ${0##*/} watch logs/2026-12-25_14-09-39 --model 0_model.pth
  bash ${0##*/} test
  bash ${0##*/} game

Train and HPO options (use --name value; boolean values are true or false):
  --tag TEXT                       Label appended to the log folder name (default: empty).
  --num_games INT                  Parallel game environments (default: 8).
  --action_space_size INT          Number of available actions (default: 40).
  --input_dimensions INT           State-vector size (default: 67).
  --seed INT                       Random seed for baseline training (default: 44).
  --train_until INT                Training steps before evaluation (default: 500000).
  --survival_weight FLOAT          Reward for each survived step (default: 1.36858).
  --quadratic_weight FLOAT         Reward multiplier for multi-line clears (default: 10).
  --loss_weight FLOAT              Game-over reward/penalty (default: -30).
  --num_neurons INT                Hidden-layer width (default: 256).
  --set_target_in_actions INT      Target-network update interval (default: 500).
  --gamma FLOAT                    Discount factor (default: 0.999).
  --lr_start FLOAT                 Starting learning rate (default: 0.003).
  --lr_min FLOAT                   Learning-rate floor (default: 0.00001).
  --lr_decay_steps INT             Learning-rate decay interval (default: 300000).
  --epsilon_min FLOAT              Minimum exploration rate (default: 0.0329581).
  --epsilon_reduction FLOAT        Exploration reduction per step (default: 0.00005).
  --batch_size INT                 Replay batch size (default: 128).
  --buffer_capacity INT            Replay-buffer capacity (default: 250000).
  --train_start INT                Replay size before learning starts (default: 10000).
  --log_every INT                  CSV logging interval (default: 500).
  --post_training_log_max INT      Samples used to score HPO trials (default: 250).
  --watch_training BOOL            Show the game window during baseline training (default: false).
  --watch_post_training BOOL       Reserved; not currently used by the entry point.
  --post_training_threshold INT    Reserved; not currently used by the entry point.
  --hpo BOOL                       Internal mode selector; use the hpo command.
  --hpo_trials INT                 Number of Optuna trials for hpo (default: 10).

These options apply to baseline training unless noted. HPO tunes reward weights,
learning rate, and epsilon settings; it uses seeds 45, 99, and 150, 500000 steps
per seed, batch size 128, and buffer capacity 250000. HPO ignores the CLI values
for --seed, --train_until, --survival_weight, --quadratic_weight, --loss_weight,
--lr_start, --epsilon_min, --epsilon_reduction, --batch_size, --buffer_capacity,
and --watch_training. Other shared model, environment, logging, and scoring options
are used by HPO as well.

Shared environment variables:
  BUILD_DIR     CMake build directory (default: ./build).
  BUILD_CONFIG  CMake configuration (default: Release).
  PYTHON        Python executable for train/hpo (default: .venv Python if present,
                otherwise python).
EOF
}

if [[ $# -lt 1 ]]; then
    usage >&2
    exit 2
fi

case "$1" in
    help|-h|--help)
        usage
        exit 0
        ;;
esac

if ! command -v cmake >/dev/null 2>&1; then
    printf 'Error: cmake is required to build the project.\n' >&2
    exit 1
fi

if [[ ! -f "$BUILD_DIR/CMakeCache.txt" ]]; then
    cmake -S "$ROOT_DIR" -B "$BUILD_DIR"
fi

build_target() {
    cmake --build "$BUILD_DIR" --config "$BUILD_CONFIG" --target "$1"
}

require_python() {
    if ! command -v "$PYTHON" >/dev/null 2>&1 && [[ ! -x "$PYTHON" ]]; then
        printf 'Error: Python executable not found: %s\n' "$PYTHON" >&2
        exit 1
    fi
}

prepare_python_runtime() {
    require_python
    local python_runtime_dir
    python_runtime_dir="$("$PYTHON" -c 'import sys; print(sys.base_prefix)')"
    export PATH="$python_runtime_dir:$PATH"
}

run_training() {
    build_target Tetris_AGENT
    cd "$ROOT_DIR"
    "$PYTHON" main.py "$@"
}

find_game() {
    local candidate
    for candidate in \
        "$ROOT_DIR/bin/$BUILD_CONFIG/GEORGE.exe" \
        "$ROOT_DIR/bin/GEORGE.exe" \
        "$ROOT_DIR/bin/$BUILD_CONFIG/GEORGE" \
        "$ROOT_DIR/bin/GEORGE"
    do
        if [[ -x "$candidate" ]]; then
            printf '%s\n' "$candidate"
            return 0
        fi
    done
    return 1
}

case "$1" in
    train)
        require_python
        run_training "${@:2}"
        ;;
    hpo)
        require_python
        run_training --hpo true "${@:2}"
        ;;
    watch)
        if [[ $# -lt 2 ]]; then
            printf 'Error: watch requires a log directory.\n' >&2
            usage >&2
            exit 2
        fi
        prepare_python_runtime
        build_target Tetris_AGENT
        export TETRIS_AGENT_DIR="$ROOT_DIR/$BUILD_CONFIG"
        if [[ ! -d "$TETRIS_AGENT_DIR" ]]; then
            export TETRIS_AGENT_DIR="$ROOT_DIR"
        fi
        cd "$ROOT_DIR"
        "$PYTHON" "$ROOT_DIR/python/watch_model.py" "${@:2}"
        ;;
    test)
        if [[ $# -gt 1 ]]; then
            printf 'Error: test does not accept command options.\n' >&2
            usage >&2
            exit 2
        fi
        prepare_python_runtime
        build_target GEORGE_TESTS
        ctest --test-dir "$BUILD_DIR" -C "$BUILD_CONFIG" --output-on-failure
        "$PYTHON" -m unittest discover -s "$ROOT_DIR/tests" -p "test_*.py"
        ;;
    game)
        if [[ $# -gt 1 ]]; then
            printf 'Error: game does not accept command options.\n' >&2
            usage >&2
            exit 2
        fi
        build_target GEORGE
        if ! game_executable="$(find_game)"; then
            printf 'Error: built GEORGE game executable was not found under %s/bin.\n' "$ROOT_DIR" >&2
            exit 1
        fi
        "$game_executable"
        ;;
    *)
        usage >&2
        exit 2
        ;;
esac
