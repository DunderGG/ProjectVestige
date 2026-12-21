# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import unittest
from pathlib import Path


PROJECT = Path(__file__).resolve().parents[2]


class OfflineModeTests(unittest.TestCase):
    def run_isolated_check(self, script):
        environment = os.environ.copy()
        environment.pop("HF_HUB_OFFLINE", None)
        result = subprocess.run(
            [sys.executable, "-c", script],
            cwd=PROJECT,
            env=environment,
            capture_output=True,
            text=True,
            check=False,
        )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.strip(), "1")

    def test_audition_forces_offline_mode(self):
        script = (
            "import importlib, os, sys\n"
            f"sys.path.insert(0, {str(PROJECT / 'Tools')!r})\n"
            "os.environ['HF_HUB_OFFLINE'] = '0'\n"
            "importlib.import_module('voice_audition')\n"
            "print(os.environ['HF_HUB_OFFLINE'])\n"
        )
        self.run_isolated_check(script)

    def test_word_check_forces_offline_mode_before_loading_dependencies(self):
        script = (
            "import os, sys, types\n"
            f"sys.path.insert(0, {str(PROJECT / 'Tools')!r})\n"
            "os.environ['HF_HUB_OFFLINE'] = '0'\n"
            "import voice_word_check\n"
            "torch = types.ModuleType('torch')\n"
            "torch.float16 = 'float16-stub'\n"
            "transformers = types.ModuleType('transformers')\n"
            "transformers.pipeline = lambda *args, **kwargs: 'pipeline-stub'\n"
            "sys.modules['torch'] = torch\n"
            "sys.modules['transformers'] = transformers\n"
            "voice_word_check.load_recognizer('model-stub')\n"
            "print(os.environ['HF_HUB_OFFLINE'])\n"
        )
        self.run_isolated_check(script)


if __name__ == "__main__":
    unittest.main()
