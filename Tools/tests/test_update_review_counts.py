# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from xml.etree import ElementTree


TOOLS = Path(__file__).resolve().parents[1]
OPEN, PARTIAL, DEFERRED, DONE = "🔴 Open", "⚠️ Partial", "⏸️ Deferred", "✅ Done"
SVG_TEXT = "{http://www.w3.org/2000/svg}text"
CHART_MARKERS = (
    "<!-- Written by Tools/update_review_counts.py: start -->\n"
    "<!-- Written by Tools/update_review_counts.py: end -->\n"
)


def review(*statuses):
    rows = "".join(f"| Finding {number} | {status} | Follow-up. |\n" for number, status in enumerate(statuses))
    return (
        "# Review\n\n## Finding status\n\n| Finding | Status | Follow-up |\n| --- | --- | --- |\n"
        + rows + "\n## Details\n\n| Finding | Status | Follow-up |\n| --- | --- | --- |\n| Other | Old | - |\n"
    )


def index(*rows):
    return (
        "# Reviews\n\n| Review | Open | Partial | Deferred | Done | What remains |\n"
        "| --- | ---: | ---: | ---: | ---: | --- |\n"
        + "".join(f"| {row} |\n" for row in rows) + "\n" + CHART_MARKERS
    )


class ReviewCountTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        subprocess.run(["git", "init", "--quiet"], cwd=self.root, check=True)
        (self.root / "Tools").mkdir()
        for tool in ("check_docs.py", "update_review_counts.py"):
            shutil.copyfile(TOOLS / tool, self.root / "Tools" / tool)
        self.readme = self.root / "Docs/Reviews/README.md"
        self.write("Docs/Reviews/Code.md", review(OPEN, DONE, PARTIAL, DONE, DEFERRED, DONE))
        self.write("Docs/Spoilers/Lore.md", review(OPEN, OPEN, DONE))
        self.write("Docs/Reviews/README.md", index(
            "[Code review](Code.md#finding-status) | 9 | 9 | 9 | 9 | Two things.",
            "[Lore audit (spoilers)](../Spoilers/Lore.md#finding-status) | 0 | 0 | 0 | 0 | The rest.",
        ))

    def write(self, name, contents):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(contents.encode("utf-8"))
        subprocess.run(["git", "-c", "core.autocrlf=false", "add", "--", name], cwd=self.root, check=True)

    def run_tool(self, name):
        return subprocess.run(
            [sys.executable, "-B", str(self.root / "Tools" / name)], capture_output=True, text=True, encoding="utf-8",
        )

    def test_writes_the_counts_and_the_chart_and_keeps_the_text(self):
        result = self.run_tool("update_review_counts.py")

        self.assertEqual(result.returncode, 0, result.stderr)
        text = self.readme.read_text(encoding="utf-8")
        self.assertIn("| [Code review](Code.md#finding-status) | 1 | 1 | 1 | 3 | Two things. |", text)
        self.assertIn("(../Spoilers/Lore.md#finding-status) | 2 | 0 | 0 | 1 | The rest. |", text)
        self.assertIn('alt="4 of 9 findings done, 5 left.', text)
        for name in ("ReviewFindings-Light.svg", "ReviewFindings-Dark.svg"):
            self.assertIn(name, text)
            picture = ElementTree.parse(self.readme.with_name(name))
            words = ["".join(element.itertext()) for element in picture.iter(SVG_TEXT)]
            self.assertIn("44%", words)
            self.assertIn("5 left, in 2 of 2 reviews", words)
            self.assertEqual(words[-4:], ["Code", "3 left", "Lore", "2 left"])

    def test_a_finished_review_is_not_counted_as_having_findings_left(self):
        self.write("Docs/Spoilers/Lore.md", review(DONE, DONE))

        self.run_tool("update_review_counts.py")

        picture = self.readme.with_name("ReviewFindings-Light.svg").read_text(encoding="utf-8")
        self.assertIn(">3 left, in 1 of 2 reviews<", picture)
        self.assertIn(">All done<", picture)

    def test_a_second_run_changes_nothing_and_line_endings_stay(self):
        self.readme.write_bytes(self.readme.read_bytes().replace(b"\n", b"\r\n"))
        self.run_tool("update_review_counts.py")
        first = self.readme.read_bytes()

        result = self.run_tool("update_review_counts.py")

        self.assertIn("up to date", result.stdout)
        self.assertEqual(self.readme.read_bytes(), first)
        self.assertEqual(first.count(b"\n"), first.count(b"\r\n"))

    def test_an_unknown_status_stops_the_update(self):
        self.write("Docs/Reviews/Code.md", review(OPEN, "Finished"))
        before = self.readme.read_bytes()

        result = self.run_tool("update_review_counts.py")

        self.assertEqual(result.returncode, 1)
        self.assertIn("Code.md:8: unknown finding status 'Finished'", result.stderr)
        self.assertEqual(self.readme.read_bytes(), before)

    def test_the_docs_check_fails_until_the_counts_are_updated(self):
        stale = self.run_tool("check_docs.py")
        self.assertEqual(stale.returncode, 1)
        self.assertIn("run python Tools/update_review_counts.py", stale.stdout)

        self.run_tool("update_review_counts.py")
        subprocess.run(["git", "add", "Docs"], cwd=self.root, check=True)
        current = self.run_tool("check_docs.py")
        self.assertEqual(current.returncode, 0, current.stdout + current.stderr)

        self.readme.with_name("ReviewFindings-Dark.svg").write_text("<svg/>", encoding="utf-8")
        self.assertEqual(self.run_tool("check_docs.py").returncode, 1)

    def test_the_docs_check_reports_a_review_without_a_row(self):
        self.run_tool("update_review_counts.py")
        self.write("Docs/Reviews/Sound.md", review(OPEN))

        result = self.run_tool("check_docs.py")

        self.assertEqual(result.returncode, 1)
        self.assertIn("no table row for Docs/Reviews/Sound.md", result.stdout)


if __name__ == "__main__":
    unittest.main()
