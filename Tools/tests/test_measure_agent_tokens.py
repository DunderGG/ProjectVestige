# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import contextlib
import io
import json
import re
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from Tools import measure_agent_tokens as measure


def api_call(message_id, timestamp, model="claude-sonnet-5-5", input_tokens=5):
    return {
        "type": "assistant",
        "timestamp": timestamp,
        "message": {
            "id": message_id,
            "model": model,
            "usage": {
                "input_tokens": input_tokens,
                "cache_creation_input_tokens": 0,
                "cache_read_input_tokens": 0,
                "output_tokens": 1,
            },
            "content": [],
        },
    }


def write_records(path, records):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8") as transcript:
        for record in records:
            transcript.write(json.dumps(record, separators=(",", ":")) + "\n")


class MeasureAgentTokensTests(unittest.TestCase):
    def setUp(self):
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary_directory.name)
        measure.unknown_models.clear()
        measure.parse_errors = 0
        measure.multi_iteration_calls = 0

    def tearDown(self):
        self.temporary_directory.cleanup()

    def create_session(self, session_id, timestamp, agent_types=()):
        main_path = self.root / (session_id + ".jsonl")
        main_call = api_call("main-call", timestamp)
        write_records(main_path, [main_call, main_call])
        subagent_directory = self.root / session_id / "subagents"
        for index, agent_type in enumerate(agent_types):
            agent_id = "agent-" + str(index)
            agent_timestamp = "2026-12-01T10:00:{:02d}Z".format(index + 1)
            model = "audit-unpriced-model" if agent_type == "vestige-audio-designer" else "claude-sonnet-5-5"
            input_tokens = 1_000_000 if agent_type == "vestige-audio-designer" else 5
            write_records(
                subagent_directory / (agent_id + ".jsonl"),
                [api_call(agent_id + "-call", agent_timestamp, model, input_tokens)],
            )
            (subagent_directory / (agent_id + ".meta.json")).write_text(
                json.dumps({"agentType": agent_type}), encoding="utf-8"
            )
        return main_path

    def run_reporter(self, *arguments):
        output = io.StringIO()
        with patch.object(sys, "argv", ["measure_agent_tokens.py", *map(str, arguments)]):
            with contextlib.redirect_stdout(output):
                measure.main()
        return output.getvalue()

    def test_audio_role_unknown_pricing_and_usage_reconciliation(self):
        agent_types = [
            "vestige-game-designer",
            "vestige-architect",
            "vestige-reviewer",
            "vestige-implementer",
            "vestige-test-author",
            "vestige-artist",
            "vestige-art-reviewer",
            "vestige-audio-designer",
            "vestige-writer",
        ]
        main_path = self.create_session("older-with-agents", "2026-12-01T10:00:00Z", agent_types)
        orphan_path = main_path.parent / main_path.stem / "subagents" / "agent-orphan.jsonl"
        write_records(
            orphan_path,
            [api_call("orphan-call", "2026-12-01T10:00:20Z")],
        )

        session = measure.measure_session(main_path)

        expected_roles = {
            "Game designer",
            "Architect",
            "Design review",
            "Implementer",
            "Test author",
            "Artist",
            "Art review",
            "Audio designer",
            "Writer",
            measure.OTHER_ROLE,
        }
        self.assertTrue(expected_roles.issubset(session.role_totals))
        self.assertEqual(session.total.turns, 11)
        self.assertEqual(sum(totals.tokens() for totals in session.role_totals.values()), session.total.tokens())
        self.assertFalse(session.total.cost_complete)
        self.assertFalse(session.role_totals["Audio designer"].cost_complete)
        self.assertTrue(session.role_totals[measure.OTHER_ROLE].cost_complete)

        dashboard_path = self.root / "dashboard.html"
        output = self.run_reporter(
            "--session", "older-with-agents", "--project-dir", self.root, "--html", dashboard_path
        )
        listed = self.run_reporter("--last", "5", "--project-dir", self.root)
        self.assertIn("Audio designer", output)
        self.assertIn("Other", output)
        self.assertIn("Incomplete", output)
        self.assertIn("audit-unpriced-model", output)
        older_row = next(line for line in listed.splitlines() if "older-wi" in line)
        self.assertIn("Incomplete", older_row)

        dashboard = dashboard_path.read_text(encoding="utf-8")
        payload = re.search(r'<script id="data" type="application/json">(.*?)</script>', dashboard, re.S)
        self.assertIsNotNone(payload)
        data = json.loads(payload.group(1))
        self.assertFalse(data["sessions"][0]["total"]["cost_complete"])
        self.assertFalse(data["sessions"][0]["roles"]["Audio designer"]["cost_complete"])
        self.assertIn("disabled = !COST_COMPLETE", dashboard)
        self.assertIn('if (!COST_COMPLETE) state.metric = "tokens";', dashboard)

    def test_latest_includes_main_only_session_and_legacy_agent_selector_is_explicit(self):
        self.create_session(
            "older-with-agents",
            "2026-12-01T10:00:00Z",
            ["vestige-audio-designer"],
        )
        self.create_session("newest-main-only", "2026-12-01T11:00:00Z")

        newest = self.run_reporter("--session", "latest", "--project-dir", self.root)
        latest_with_agents = self.run_reporter("--session", "latest-with-agents", "--project-dir", self.root)
        listed = self.run_reporter("--last", "5", "--project-dir", self.root)

        self.assertIn("Session newest-main-only", newest)
        self.assertIn("Session older-with-agents", latest_with_agents)
        self.assertIn("newest-m", listed)
        self.assertIn("older-wi", listed)

    def test_haiku_55_uses_long_prompt_rates_only_above_threshold(self):
        self.assertEqual(measure.model_price("claude-haiku-5-5", 100_000), (0.10, 0.50, 0.01))
        self.assertEqual(measure.model_price("claude-haiku-5-5", 100_001), (0.50, 2.50, 0.05))

    def test_current_models_use_their_list_prices(self):
        expected_prices = {
            "claude-fable-5-2": (8.0, 40.0, 0.20),
            "claude-fable-5-1": (10.0, 50.0, 0.25),
            "claude-fable-5": (10.0, 50.0, 1.0),
            "claude-opus-5-6": (4.0, 20.0, 0.20),
            "claude-opus-5-6[1m]": (4.0, 20.0, 0.20),
            "claude-opus-4-5-20251101": (5.0, 25.0, 0.50),
            "claude-sonnet-5-6": (2.0, 10.0, 0.10),
            "claude-haiku-4-5-20251001": (1.0, 5.0, 0.10),
        }
        for model, prices in expected_prices.items():
            with self.subTest(model=model):
                self.assertEqual(measure.model_price(model), prices)


if __name__ == "__main__":
    unittest.main()
