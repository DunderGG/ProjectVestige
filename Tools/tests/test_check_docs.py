# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


CHECKER = Path(__file__).resolve().parents[1] / "check_docs.py"


class DocsCheckerTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name) / "repository"
        self.root.mkdir()
        subprocess.run(["git", "init", "--quiet"], cwd=self.root, check=True)

        self.checker = self.root / "Tools" / "check_docs.py"
        self.checker.parent.mkdir()
        shutil.copyfile(CHECKER, self.checker)

    def write(self, name, contents, *, tracked=True):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents, encoding="utf-8")
        if tracked:
            subprocess.run(
                ["git", "-c", "core.autocrlf=false", "add", "--", name],
                cwd=self.root, check=True,
            )

    def check_docs(self, *args):
        # Invoke the checker from outside the fixture checkout.
        return subprocess.run(
            [sys.executable, str(self.checker), *args], cwd=self.root.parent,
            capture_output=True, text=True, encoding="utf-8", timeout=20,
        )

    def assert_passes(self):
        result = self.check_docs()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def assert_reports(self, *expected, absent=()):
        result = self.check_docs()
        output = result.stdout + result.stderr
        self.assertEqual(result.returncode, 1, output)
        for location, destination in expected:
            with self.subTest(location=location):
                self.assertTrue(
                    any(location in line and destination in line for line in output.splitlines()),
                    output,
                )
        for destination in absent:
            self.assertNotIn(destination, output)

    def test_resolves_relative_root_and_directory_links(self):
        self.write(
            "Docs/Guide.md",
            '[root](../README.md) [docs](/Docs/) [code](../Tools/example.py "Code")\n',
        )
        self.write("README.md", '[guide](Docs/Guide.md?plain=1)\n')
        self.write("Tools/example.py", "pass\n")
        self.assert_passes()

    def test_resolves_markdown_headings_and_explicit_anchor_ids(self):
        self.write(
            "Docs/Field Notes.md",
            "## Récolte: **Crops**\n\n## Récolte: **Crops**\n\n"
            "`C++` project\n-------------\n\n<a id='Custom.Point'></a>\n"
            "[local heading](#c-project)\n",
        )
        self.write(
            "README.md",
            "[heading](Docs/Field%20Notes.md#r%C3%A9colte-crops)\n"
            "[duplicate](<Docs/Field Notes.md#r%C3%A9colte-crops-1>)\n"
            "[custom anchor](<Docs/Field Notes.md#Custom.Point>)\n",
        )
        self.assert_passes()

    def test_resolves_reference_links_images_and_parentheses_in_paths(self):
        self.write(
            "README.md",
            r"[guide](Docs/Notes\(2026\).md) [same](Docs/Notes(2026).md)" "\n"
            "![image][map]\n\n[map]: <Art/Farm Map.png> \"Farm map\"\n",
        )
        self.write("Docs/Notes(2026).md", "# Notes\n")
        self.write("Art/Farm Map.png", "placeholder\n")
        self.assert_passes()

    def test_reports_broken_paths_and_fragments_with_source_lines(self):
        self.write(
            "Docs/Guide.md",
            "# Guide\n\n[missing](Missing.md)\n[absent heading](#obsolete)\n"
            "[wrong file case](../readme.md)\n[stale heading](../README.md#gone)\n"
            "[broken title link][ref]\n\n[ref]: ../README.md#bad-title\n\n"
            '[wrong anchor case](</README.md#status>)\n<a href="/Absent.md">Missing HTML link</a>\n\n'
            '- Parent\n  - [broken nested link](/NotThere.md "A title with parentheses (here)")\n',
        )
        self.write("README.md", '# Overview\n\n<a id="Status"></a>\n')
        self.assert_reports(
            ("Docs/Guide.md:3:", "Missing.md"),
            ("Docs/Guide.md:4:", "#obsolete"),
            ("Docs/Guide.md:5:", "../readme.md"),
            ("Docs/Guide.md:6:", "../README.md#gone"),
            ("Docs/Guide.md:9:", "../README.md#bad-title"),
            ("Docs/Guide.md:11:", "/README.md#status"),
            ("Docs/Guide.md:12:", "/Absent.md"),
            ("Docs/Guide.md:15:", "/NotThere.md"),
        )

    def test_ignores_code_comments_and_external_links(self):
        markdown = (
            "````md\n```\n<!--\n[code](missing.md)\n## False heading\n````\n\n"
            "~~~md\n[tilde code](missing.md)\n~~~\n\n"
            "`[inline code](missing.md)`\n<!-- [comment](missing.md) -->\n"
            "[remote](https://example.invalid/missing.md#section)\n"
            "[network path](//example.invalid/missing.md) [mail](mailto:dev@example.invalid)\n"
        )
        self.write("README.md", markdown)
        self.assert_passes()
        self.write("README.md", markdown + "\n[heading inside code](#false-heading)\n", tracked=False)
        link_line = len(markdown.splitlines()) + 2
        self.assert_reports((f"README.md:{link_line}:", "#false-heading"))

    def test_detects_link_after_comment_containing_fence_example(self):
        self.write("README.md", "<!--\n```md\n-->\n\n[missing](Missing.md)\n")
        self.assert_reports(("README.md:5:", "Missing.md"))

    def test_real_fence_interrupts_unfinished_inline_comment(self):
        self.write("README.md", "Text <!--\n```md\n-->\n\n[ignored](Example.md)\n```\n\n[missing](Missing.md)\n")
        self.assert_reports(("README.md:8:", "Missing.md"), absent=("Example.md",))

    def test_discards_inline_comment_text_when_building_heading_anchor(self):
        self.write("README.md", "# Intro <!-- note --> Guide\n\n[heading](#intro--guide)\n")
        self.assert_passes()

    def test_detects_link_after_unclosed_fence_in_block_quote(self):
        self.write("README.md", "> ```md\n> [ignored](Example.md)\n\n[missing](Missing.md)\n")
        self.assert_reports(("README.md:4:", "Missing.md"), absent=("Example.md",))

    def test_detects_link_after_unclosed_fence_in_list_item(self):
        self.write("README.md", "- ```md\n  [ignored](Example.md)\n\n[missing](Missing.md)\n")
        self.assert_reports(("README.md:4:", "Missing.md"), absent=("Example.md",))

    def test_fence_stays_open_at_four_space_indented_marker(self):
        self.write("README.md", "```md\n    ```\n[ignored](Example.md)\n```\n")
        self.assert_passes()

    def test_rejects_nested_directory_as_repository_root(self):
        self.write("README.md", "[missing](Missing.md)\n")
        (self.root / "Docs").mkdir()
        result = self.check_docs("--root", str(self.root / "Docs"))
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)

    def test_reads_working_tree_content_of_tracked_markdown_only(self):
        self.write("README.md", "# Overview\n")
        self.write("Docs/Untracked.md", "[broken](missing.md)\n", tracked=False)
        self.write("Docs/CodingGuidelinesAudit.md", "[historical](../FarmSim.uproject)\n")
        self.assert_passes()
        self.write("README.md", "[local draft](Docs/Untracked.md)\n", tracked=False)
        self.assert_reports(("README.md:1:", "Docs/Untracked.md"))


if __name__ == "__main__":
    unittest.main()
