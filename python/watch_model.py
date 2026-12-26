import argparse
import json
import os
from pathlib import Path
import sys

import numpy as np
import torch

ROOT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT_DIR))

from python.DQN import DQN


def resolve_model_path(log_directory: Path, model_name: str | None = None) -> Path:
    if model_name is not None:
        model_path = Path(model_name)
        if not model_path.is_absolute():
            model_path = log_directory / model_path
        if not model_path.is_file():
            raise FileNotFoundError(f"Model checkpoint not found: {model_path}")
        return model_path

    checkpoints = list(log_directory.glob("*_model.pth"))
    if not checkpoints:
        raise FileNotFoundError(f"No model checkpoints found in {log_directory}")

    def checkpoint_order(path: Path) -> tuple[int, str]:
        try:
            checkpoint_index = int(path.name.split("_", maxsplit=1)[0])
        except ValueError:
            checkpoint_index = -1
        return checkpoint_index, path.name

    return max(checkpoints, key=checkpoint_order)


def load_policy(log_directory: Path, model_path: Path) -> tuple[DQN, dict]:
    with (log_directory / "config.json").open(encoding="utf-8") as config_file:
        config = json.load(config_file)

    model = DQN(
        input_dim=config["input_dimensions"],
        output_dim=1,
        target_max=config["set_target_in_actions"],
        number_of_neurons=config["num_neurons"],
    )
    model.load_state_dict(torch.load(model_path, map_location="cpu", weights_only=True))
    model.eval()
    return model, config


def select_best_actions(model: DQN, candidate_states: np.ndarray) -> list[int]:
    batch = torch.from_numpy(np.asarray(candidate_states, dtype=np.float32))
    with torch.inference_mode():
        return model(batch).squeeze(-1).argmax(dim=1).tolist()


def play(log_directory: Path, model_path: Path) -> None:
    model, config = load_policy(log_directory, model_path)

    agent_directory = os.environ.get("TETRIS_AGENT_DIR")
    if agent_directory:
        sys.path.insert(0, agent_directory)

    import Tetris_AGENT

    games = Tetris_AGENT.MultiGame(
        1,
        config["survival_weight"],
        config["quadratic_weight"],
        config["loss_weight"],
        config["seed"],
    )
    games.resetAll()
    games.initGraphics()

    print(f"Watching model: {model_path}")
    try:
        generation_counter = "0"
        while True:
            games.render(generation_counter)
            if games.windowShouldClose():
                break

            candidate_states = np.asarray(games.lookAheadAll(), dtype=np.float32)
            actions = select_best_actions(model, candidate_states)
            step_results = games.stepAll(
                [Tetris_AGENT.PreciseActions(action) for action in actions]
            )

            if step_results[0].lost:
                games.resetThis(0)
    finally:
        games.closeGraphics()


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Watch a trained Tetris DQN model play."
    )
    parser.add_argument(
        "log_directory",
        type=Path,
        help="Training log directory containing config.json and model checkpoints",
    )
    parser.add_argument(
        "--model",
        help="Checkpoint filename in the log directory (defaults to the highest run index)",
    )
    args = parser.parse_args()

    log_directory = args.log_directory.resolve()
    if not log_directory.is_dir():
        parser.error(f"Log directory does not exist: {log_directory}")

    try:
        model_path = resolve_model_path(log_directory, args.model)
    except FileNotFoundError as error:
        parser.error(str(error))

    play(log_directory, model_path)


if __name__ == "__main__":
    main()
