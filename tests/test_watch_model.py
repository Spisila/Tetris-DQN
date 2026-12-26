import json
from pathlib import Path
import tempfile
import unittest

import numpy as np
import torch

from python.DQN import DQN
from python.watch_model import load_policy, resolve_model_path, select_best_actions


class WatchModelTests(unittest.TestCase):
    def test_resolve_model_path_chooses_highest_run_index(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            log_directory = Path(temporary_directory)
            (log_directory / "2_model.pth").touch()
            (log_directory / "10_model.pth").touch()

            self.assertEqual(
                resolve_model_path(log_directory),
                log_directory / "10_model.pth",
            )

    def test_load_policy_recreates_network_and_loads_checkpoint(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            log_directory = Path(temporary_directory)
            config = {
                "input_dimensions": 3,
                "set_target_in_actions": 10,
                "num_neurons": 4,
            }
            (log_directory / "config.json").write_text(json.dumps(config), encoding="utf-8")

            expected_model = DQN(input_dim=3, output_dim=1, target_max=10, number_of_neurons=4)
            checkpoint_path = log_directory / "0_model.pth"
            torch.save(expected_model.state_dict(), checkpoint_path)

            loaded_model, loaded_config = load_policy(log_directory, checkpoint_path)

            self.assertEqual(loaded_config, config)
            self.assertFalse(loaded_model.training)
            for expected, actual in zip(expected_model.parameters(), loaded_model.parameters()):
                self.assertTrue(torch.equal(expected, actual))

    def test_select_best_actions_returns_highest_scoring_candidate(self):
        class CandidateScorer:
            def __call__(self, candidates):
                scores = torch.zeros((*candidates.shape[:2], 1))
                scores[:, 7, 0] = 2.0
                return scores

        candidates = np.zeros((2, 40, 3), dtype=np.float32)

        self.assertEqual(select_best_actions(CandidateScorer(), candidates), [7, 7])


if __name__ == "__main__":
    unittest.main()
