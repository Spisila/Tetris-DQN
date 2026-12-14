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
  test             Build and run the C++ test suite (no command options).
  game             Build and launch the standalone game (no command options).
  help             Show this help message.

Examples:
  bash ${0##*/} train --tag experiment
  bash ${0##*/} hpo --hpo_trials 10 --tag tuning
  bash ${0##*/} test
  bash ${0##*/} game

Train and HPO options (use --name value; boolean values are true or false):
  --tag TEXT                       Label appended to the log folder name (default: empty).
  --num_games INT                  Parallel game environments (default: 8).
  --action_space_size INT          Number of available actions (default: 40).
  --input_dimensions INT           State-vector size (default: 67).
  --num_neurons INT                Hidden-layer width (default: 256).
  --set_target_in_actions INT      Target-network update interval (default: 500).
  --gamma FLOAT                    Discount factor (default: 0.999).
  --lr_start FLOAT                 Starting learning rate (default: 0.001).
  --lr_min FLOAT                   Learning-rate floor (default: 0.00001).
  --lr_decay_steps INT             Learning-rate decay interval (default: 300000).
  --epsilon_min FLOAT              Minimum exploration rate (default: 0.05).
  --epsilon_reduction FLOAT        Exploration reduction per step (default: 0.00005).
  --batch_size INT                 Replay batch size (default: 256).
  --buffer_capacity INT            Replay-buffer capacity (default: 250000).
  --train_start INT                Replay size before learning starts (default: 10000).
  --log_every INT                  CSV logging interval (default: 500).
  --watch_training BOOL            Currently forced off by main.py.
  --watch_post_training BOOL       Reserved; not currently used by the entry point.
  --post_training_threshold INT    Reserved; not currently used by the entry point.
  --hpo BOOL                       Internal mode selector; prefer the hpo command.
  --hpo_trials INT                 Number of Optuna trials for hpo (default: 10).

The current baseline train call in main.py fixes its learning rate, epsilon settings,
batch size, buffer capacity, training length, reward weights, and disables watching.
These preset values override corresponding config values in baseline mode. HPO runs
3 seeds per trial, 500000 steps per seed, and tunes reward weights, learning rate,
and epsilon settings. HPO always uses batch size 128 and buffer capacity 250000.
--watch_training is disabled by the baseline entry point and ignored by HPO.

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
    test)
        if [[ $# -gt 1 ]]; then
            printf 'Error: test does not accept command options.\n' >&2
            usage >&2
            exit 2
        fi
        build_target GEORGE_TESTS
        ctest --test-dir "$BUILD_DIR" -C "$BUILD_CONFIG" --output-on-failure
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
