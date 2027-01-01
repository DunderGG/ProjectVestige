# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


LICENSING_RECORDS = "Docs/LicensingRecords.md"
CHECKER = Path(__file__).resolve().parents[1] / "check_docs.py"
PLAIN_SPDX = "GPL-3.0-or-later"
UNREAL_SPDX = f"{PLAIN_SPDX} WITH AdditionRef-Vestige-Unreal-Exception"


def notice(comment, expression):
    return (
        f"{comment} Copyright (C) 2026 Example Contributor.\n"
        f"{comment} SPDX-License-Identifier: {expression}\n"
    )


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
        shutil.copyfile(CHECKER.with_name("update_review_counts.py"), self.checker.with_name("update_review_counts.py"))

    def write_license_table(self, *rows, tracked=True, suffix=""):
        self.write(
            LICENSING_RECORDS,
            "## Records\n\n"
            "| Path | Copyright holder | License | Origin | In sold builds |\n"
            "|---|---|---|---|---|\n"
            + "".join(f"| {row} |\n" for row in rows)
            + suffix,
            tracked=tracked,
        )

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
        self.write("Tools/example.py", notice("#", PLAIN_SPDX) + "pass\n")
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
        self.write_license_table("`Art/Farm Map.png` | Author | License | Origin | No")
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
        self.write("Docs/Reviews/CodingGuidelinesAudit.md", "[historical](../FarmSim.uproject)\n")
        self.assert_passes()
        self.write("README.md", "[local draft](Docs/Untracked.md)\n", tracked=False)
        self.assert_reports(("README.md:1:", "Docs/Untracked.md"))

    def test_reports_agent_instructions_over_the_size_limit(self):
        self.write("AGENTS.md", "x" * 11998 + "\n")
        self.assert_passes()
        self.write("AGENTS.md", "x" * 11999 + "\n")
        self.assert_reports(("AGENTS.md:", "over the limit of 12000"))

    def test_scopes_coverage_to_case_sensitive_paths_in_the_path_column(self):
        self.write_license_table(
            "`Art/Export/*.png`, `Content/Vestige/` | Author | License | `Art/origin.png` | No",
            suffix="\n## Other records\n\n"
            "| Path | Copyright holder | License | Origin | In sold builds |\n"
            "|---|---|---|---|---|\n"
            "| `Art/elsewhere.png` | Author | License | Origin | No |\n",
        )
        for path in (
            "Art/Export/covered.png", "Content/Vestige/Nested/mesh.uasset",
            "Content/Template/asset.uasset", "Art/Export/case.PNG",
            "Art/Export/Nested/deep.png", "Art/origin.png", "Art/elsewhere.png",
        ):
            self.write(path, "asset\n")
        self.write("Art/untracked.png", "asset\n", tracked=False)

        self.assert_reports(
            ("Art/Export/case.PNG:", LICENSING_RECORDS),
            ("Art/Export/Nested/deep.png:", LICENSING_RECORDS),
            ("Art/origin.png:", LICENSING_RECORDS),
            ("Art/elsewhere.png:", LICENSING_RECORDS),
            absent=("covered.png:", "mesh.uasset:", "asset.uasset:", "untracked.png:"),
        )

    def test_reads_every_path_table_under_the_records_heading(self):
        header = "| Path | Copyright holder |\n|---|---|\n"
        self.write(
            LICENSING_RECORDS,
            "## Records\n\n### Sounds\n\n" + header + "| `Art/first.wav` | Author |\n\n"
            "### Meshes\n\nSome text.\n\n" + header + "| `Art/second.fbx` | Author |\n\n"
            "| Term | Meaning |\n|---|---|\n| `Art/third.png` | Not a record |\n",
        )
        for path in ("Art/first.wav", "Art/second.fbx", "Art/third.png"):
            self.write(path, "asset\n")

        self.assert_reports(
            ("Art/third.png:", LICENSING_RECORDS), absent=("first.wav:", "second.fbx:"),
        )

    def test_covers_padded_ranges_including_shorthand_endpoints(self):
        self.write_license_table(
            "`Art/Export/Wind_01.wav` through `Art/Export/Wind_03.wav` and "
            "`Art/Export/Owl_04.wav` through `_06.wav` | Author | License | Origin | No"
        )
        for path in (
            "Wind_01.wav", "Wind_02.wav", "Wind_03.wav", "Wind_04.wav", "Wind_2.wav",
            "Owl_04.wav", "Owl_05.wav", "Owl_06.wav",
        ):
            self.write(f"Art/Export/{path}", "asset\n")
        self.assert_reports(
            ("Art/Export/Wind_04.wav:", LICENSING_RECORDS),
            ("Art/Export/Wind_2.wav:", LICENSING_RECORDS),
            absent=("Wind_01.wav:", "Wind_02.wav:", "Wind_03.wav:",
                    "Owl_04.wav:", "Owl_05.wav:", "Owl_06.wav:"),
        )

    def test_excluded_blueprint_requires_its_own_row(self):
        generic_row = (
            "`Content/Vestige/` (except `BP_PlayerCharacter`, below) "
            "| Author | License | Origin | Yes"
        )
        blueprint = "Content/Vestige/Blueprints/BP_PlayerCharacter.uasset"
        self.write_license_table(generic_row)
        self.write(blueprint, "asset\n")
        self.write("Content/Vestige/Blueprints/BP_PlayerCharacterPreview.uasset", "asset\n")
        self.assert_reports(
            (f"{blueprint}:", LICENSING_RECORDS),
            absent=("BP_PlayerCharacterPreview.uasset:",),
        )

        self.write_license_table(
            generic_row, f"`{blueprint}` | Epic Games | License | Origin | Yes", tracked=False,
        )
        self.assert_passes()

    def test_asset_coverage_requires_a_tracked_license_table(self):
        self.write("Art/example.png", "asset\n")
        self.write_license_table("`Art/` | Author | License | Origin | No", tracked=False)
        result = self.check_docs()
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
        self.assertIn(LICENSING_RECORDS, result.stdout + result.stderr)

    def test_checks_required_spdx_expressions_and_exact_epic_exemptions(self):
        self.write_license_table("`Art/` | Author | License | Origin | No")
        for path, comment, expression in (
            ("Source/Vestige/Feature.cpp", "//", UNREAL_SPDX),
            ("Source/Vestige/Feature.h", "//", UNREAL_SPDX),
            ("Source/Vestige/Feature.Build.cs", "//", UNREAL_SPDX),
            ("EditorScripts/Fixture.py", "#", UNREAL_SPDX),
            ("Art/Blender/Fixture.py", "#", PLAIN_SPDX),
            ("Tools/Fixture.ps1", "#", PLAIN_SPDX),
            ("Tools/tests/test_fixture.py", "#", PLAIN_SPDX),
        ):
            self.write(path, notice(comment, expression))
        epic_header = "// Copyright Epic Games, Inc. All Rights Reserved.\n"
        self.write("Source/Vestige/Core/Vestige.cpp", epic_header)
        self.write("Source/Vestige/Template/VestigeCharacter.cpp", epic_header)
        self.assert_passes()

        self.write("Source/Vestige/Feature.h", notice("//", PLAIN_SPDX), tracked=False)
        self.write("Tools/Fixture.ps1", notice("#", UNREAL_SPDX), tracked=False)
        self.write("Source/Vestige/Template/NewFixture.cpp", epic_header)
        self.assert_reports(
            ("Source/Vestige/Feature.h:", UNREAL_SPDX),
            ("Tools/Fixture.ps1:", "SPDX-License-Identifier"),
            ("Source/Vestige/Template/NewFixture.cpp:", "SPDX-License-Identifier"),
            absent=("Source/Vestige/Core/Vestige.cpp:", "Source/Vestige/Template/VestigeCharacter.cpp:"),
        )

    def test_requires_the_art_readme_record_and_both_python_test_notices(self):
        self.write_license_table("`Art/Export/` | Author | License | Origin | No")
        self.write("Art/README.md", "Project art\n")
        test_paths = (
            "Tools/tests/test_measure_agent_tokens.py", "Tools/tests/test_verify_vestige.py",
        )
        for path in test_paths:
            self.write(path, "pass\n")

        self.assert_reports(
            ("Art/README.md:", LICENSING_RECORDS),
            ("Tools/tests/test_measure_agent_tokens.py:", "SPDX-License-Identifier"),
            ("Tools/tests/test_verify_vestige.py:", "SPDX-License-Identifier"),
            absent=("WARNING:",),
        )

        self.write_license_table(
            "`Art/README.md` | Author | License | Origin | No", tracked=False,
        )
        for path in test_paths:
            self.write(path, notice("#", PLAIN_SPDX) + "pass\n", tracked=False)
        self.assert_passes()

        self.write("Art/README.md", "[broken](Missing.md)\n", tracked=False)
        self.assert_reports(("Art/README.md:", "Missing.md"))


if __name__ == "__main__":
    unittest.main()
