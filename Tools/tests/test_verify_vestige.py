# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
VERIFY_SCRIPT = ROOT / "Tools" / "Verify-Vestige.ps1"
POWERSHELL = shutil.which("powershell") or shutil.which("powershell.exe")


@unittest.skipUnless(os.name == "nt" and POWERSHELL, "Windows PowerShell is required")
class VerifyVestigeEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.project_root = Path(self.temporary_directory.name)
        self.script = self.project_root / "Tools" / "Verify-Vestige.ps1"
        self.script.parent.mkdir()
        shutil.copyfile(VERIFY_SCRIPT, self.script)
        for tool in ("check_docs.py", "update_review_counts.py"):
            shutil.copyfile(VERIFY_SCRIPT.parent / tool, self.script.parent / tool)
        shutil.copytree(
            VERIFY_SCRIPT.parent / "VerifyVestige",
            self.script.parent / "VerifyVestige",
            ignore=shutil.ignore_patterns("*.md"),
        )
        for directory in ("Source", "Config", "Content", "Build", "Docs", "Art"):
            (self.project_root / directory).mkdir()
        (self.project_root / "Art" / "README.md").write_text("Project art.\n", encoding="utf-8")
        (self.project_root / "Docs" / "LicensingRecords.md").write_text(
            "## Records\n\n"
            "| Path | Copyright holder | License | Origin | In sold builds |\n"
            "|---|---|---|---|---|\n"
            "| `Art/README.md` | Author | License | Origin | No |\n"
            "| `Art/Export/` | Author | License | Origin | No |\n",
            encoding="utf-8",
        )
        (self.project_root / "Vestige.uproject").write_text(
            '{"EngineAssociation":"5.8"}\n', encoding="utf-8"
        )
        (self.project_root / "Source" / "Example.cpp").write_text(
            "// Copyright (C) 2026 Example Contributor.\n"
            "// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception\n"
            "int original;\n",
            encoding="utf-8",
        )
        (self.project_root / "Docs" / "Guide.md").write_text(
            "Original documentation.\n", encoding="utf-8"
        )
        (self.project_root / ".gitignore").write_text(
            "Source/IgnoredInput.h\nSource/Intermediate/\n", encoding="utf-8"
        )
        self.git("init", "--quiet")
        self.git("config", "user.email", "verify-test@example.invalid")
        self.git("config", "user.name", "Verification test")
        self.git("add", ".")
        self.git("commit", "--quiet", "-m", "fixture")

    def tearDown(self):
        self.temporary_directory.cleanup()

    def git(self, *arguments):
        return subprocess.run(
            ["git", "-C", str(self.project_root), *arguments],
            check=True,
            capture_output=True,
            text=True,
        )

    def run_verify(self, *arguments):
        environment = os.environ.copy()
        environment["PATH"] = os.pathsep.join(
            (str(Path(sys.executable).parent), environment.get("PATH", ""))
        )
        system_powershell_modules = (
            Path(os.environ["SystemRoot"])
            / "System32"
            / "WindowsPowerShell"
            / "v1.0"
            / "Modules"
        )
        environment["PSMODULEPATH"] = os.pathsep.join(
            (
                str(system_powershell_modules),
                os.environ.get("PSModulePath", ""),
            )
        )
        return subprocess.run(
            [
                POWERSHELL,
                "-NoProfile",
                "-NonInteractive",
                "-ExecutionPolicy",
                "Bypass",
                "-File",
                str(self.script),
                "-Task",
                "evidence-test",
                *arguments,
            ],
            cwd=self.project_root,
            env=environment,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=30,
        )

    def create_fake_engine(
        self, build_result, engine_name="fake-engine", build_identity="fixture-build"
    ):
        engine_root = self.project_root / engine_name
        build_version = engine_root / "Engine" / "Build" / "Build.version"
        build_version.parent.mkdir(parents=True, exist_ok=True)
        build_version.write_text(
            json.dumps({"BuildId": build_identity}), encoding="utf-8"
        )
        build_script = engine_root / "Engine" / "Build" / "BatchFiles" / "Build.bat"
        build_script.parent.mkdir(parents=True, exist_ok=True)
        build_arguments_log = build_script.parent / "build-arguments.txt"
        build_script.write_text(
            "@echo off\r\n"
            f'echo started>>"{build_script.parent / "build-started.txt"}"\r\n'
            f'echo %*>>"{build_arguments_log}"\r\n'
            f"echo Result: {build_result}\r\n"
            f"exit /b {0 if build_result == 'Succeeded' else 1}\r\n",
            encoding="ascii",
        )
        binaries = engine_root / "Engine" / "Binaries" / "Win64"
        binaries.mkdir(parents=True)
        (binaries / "UnrealEditor-Cmd.exe").touch()
        (binaries / "UnrealEditor.exe").touch()
        return engine_root, build_script

    def make_success_manifest(self, fingerprint, engine_root):
        run_directory = (
            self.project_root
            / "Saved"
            / "AgentWork"
            / "evidence-test"
            / "fixture-run"
        )
        run_directory.mkdir(parents=True)
        manifest = {
            "SchemaVersion": 1,
            "RunId": "fixture-run",
            "Status": "Success",
            "StartedAtUtc": "2026-01-01T00:00:00.0000000Z",
            "InputFingerprint": {"Algorithm": "SHA-256", "Value": fingerprint},
            "ResolvedEngineRoot": str(engine_root.resolve()),
            "EngineBuildIdentity": {
                "Algorithm": "SHA-256",
                "Value": hashlib.sha256(
                    (engine_root / "Engine" / "Build" / "Build.version").read_bytes()
                ).hexdigest(),
            },
            "Parameters": {
                "Task": "evidence-test",
                "Filter": "Vestige",
                "BuildOnly": False,
                "Game": False,
                "GameTarget": False,
                "GameConfiguration": "Development",
                "EngineRoot": str(engine_root.resolve()),
                "TestTimeoutMinutes": 30,
                "EvidenceOnly": False,
            },
            "Gates": {
                "Type": "FullSuite",
                "BuildOnly": False,
                "Filter": "Vestige",
                "Game": False,
                "GameTarget": False,
                "GameConfiguration": None,
            },
            "Counts": {
                "BuildTargetsRun": 1,
                "TestsRun": 1,
                "TestsPassed": 1,
                "TestsFailed": 0,
            },
            "Logs": {"Build": "build.log", "Tests": "tests.log"},
        }
        (run_directory / "manifest.json").write_text(
            json.dumps(manifest), encoding="utf-8"
        )
        return run_directory

    def test_lookup_matches_inputs_and_gates_without_writing_or_starting_engine(self):
        engine_root, build_script = self.create_fake_engine("Succeeded")
        ignored_input = self.project_root / "Source" / "IgnoredInput.h"
        ignored_input.write_text("int original_ignored;\n", encoding="utf-8")
        self.assertEqual(
            self.git("check-ignore", "--", "Source/IgnoredInput.h").returncode, 0
        )

        def lookup(*arguments):
            return self.run_verify(
                "-EvidenceOnly", "-EngineRoot", str(engine_root), *arguments
            )

        no_evidence = lookup()
        self.assertEqual(no_evidence.returncode, 1, no_evidence.stdout)
        self.assertIn("NO CURRENT EVIDENCE", no_evidence.stdout)
        self.assertFalse(
            (self.project_root / "Saved" / "AgentWork" / "evidence-test").exists()
        )
        fingerprint_match = re.search(
            r"input fingerprint: ([0-9a-f]{64})", no_evidence.stdout
        )
        self.assertIsNotNone(fingerprint_match, no_evidence.stdout)
        fingerprint = fingerprint_match.group(1)
        manifest_directory = self.make_success_manifest(fingerprint, engine_root)
        manifest_path = manifest_directory / "manifest.json"
        manifest_before_lookup = manifest_path.read_bytes()
        run_directories_before_lookup = sorted(
            path.name
            for path in (
                self.project_root / "Saved" / "AgentWork" / "evidence-test"
            ).iterdir()
        )

        matching = lookup()
        self.assertEqual(matching.returncode, 0, matching.stdout + matching.stderr)
        self.assertIn("fixture-run", matching.stdout)
        self.assertTrue(manifest_path.is_file())
        self.assertEqual(manifest_path.read_bytes(), manifest_before_lookup)
        self.assertEqual(
            sorted(
                path.name
                for path in (
                    self.project_root / "Saved" / "AgentWork" / "evidence-test"
                ).iterdir()
            ),
            run_directories_before_lookup,
        )
        self.assertFalse((build_script.parent / "build-started.txt").exists())

        different_timeout = lookup("-TestTimeoutMinutes", "31")
        self.assertEqual(different_timeout.returncode, 1, different_timeout.stdout)
        self.assertIn("run parameters", different_timeout.stdout)

        generated_output = self.project_root / "Source" / "Intermediate" / "Generated.cpp"
        generated_output.parent.mkdir(parents=True)
        generated_output.write_text("generated output\n", encoding="utf-8")
        generated_output_lookup = lookup()
        self.assertEqual(
            generated_output_lookup.returncode, 0, generated_output_lookup.stdout
        )

        alternate_engine, alternate_build_script = self.create_fake_engine(
            "Succeeded", "alternate-engine", "alternate-build"
        )
        run_directories_before_mismatch = sorted(
            path.name
            for path in (
                self.project_root / "Saved" / "AgentWork" / "evidence-test"
            ).iterdir()
        )
        different_engine = self.run_verify(
            "-EvidenceOnly", "-EngineRoot", str(alternate_engine)
        )
        self.assertEqual(different_engine.returncode, 1, different_engine.stdout)
        self.assertIn("different toolchain", different_engine.stdout)
        self.assertEqual(
            sorted(
                path.name
                for path in (
                    self.project_root / "Saved" / "AgentWork" / "evidence-test"
                ).iterdir()
            ),
            run_directories_before_mismatch,
        )
        original_build_version = (
            engine_root / "Engine" / "Build" / "Build.version"
        ).read_text(encoding="utf-8")
        (engine_root / "Engine" / "Build" / "Build.version").write_text(
            '{"BuildId":"changed-build"}\n', encoding="utf-8"
        )
        different_build = lookup()
        self.assertEqual(different_build.returncode, 1, different_build.stdout)
        self.assertIn("different toolchain", different_build.stdout)
        (engine_root / "Engine" / "Build" / "Build.version").write_text(
            original_build_version, encoding="utf-8"
        )
        self.assertFalse((build_script.parent / "build-started.txt").exists())
        self.assertFalse((alternate_build_script.parent / "build-started.txt").exists())

        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        full_suite_gates = manifest["Gates"]
        manifest["Gates"] = {
            "Type": "GameTests",
            "BuildOnly": False,
            "Filter": "Vestige.Area",
            "Game": True,
            "GameTarget": True,
            "GameConfiguration": "Shipping",
        }
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        manifest_before_lookup = manifest_path.read_bytes()
        run_directories_before_lookup = sorted(
            path.name
            for path in (
                self.project_root / "Saved" / "AgentWork" / "evidence-test"
            ).iterdir()
        )
        matching_game_target = lookup(
            "-Game",
            "-Filter",
            "Vestige.Area",
            "-GameTarget",
            "-GameConfiguration",
            "Shipping",
        )
        self.assertEqual(
            matching_game_target.returncode,
            0,
            matching_game_target.stdout + matching_game_target.stderr,
        )
        different_filter = lookup(
            "-Game",
            "-Filter",
            "Vestige.OtherArea",
            "-GameTarget",
            "-GameConfiguration",
            "Shipping",
        )
        self.assertEqual(different_filter.returncode, 1)
        self.assertIn("different verification gates", different_filter.stdout)
        missing_game_target = lookup("-Game", "-Filter", "Vestige.Area")
        self.assertEqual(missing_game_target.returncode, 1)
        self.assertIn(
            "different verification gates", missing_game_target.stdout
        )
        different_game_configuration = lookup(
            "-Game",
            "-Filter",
            "Vestige.Area",
            "-GameTarget",
            "-GameConfiguration",
            "Development",
        )
        self.assertEqual(different_game_configuration.returncode, 1)
        self.assertIn(
            "different verification gates", different_game_configuration.stdout
        )
        self.assertEqual(manifest_path.read_bytes(), manifest_before_lookup)
        self.assertEqual(
            sorted(
                path.name
                for path in (
                    self.project_root / "Saved" / "AgentWork" / "evidence-test"
                ).iterdir()
            ),
            run_directories_before_lookup,
        )

        manifest["Gates"] = full_suite_gates
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        mismatched_gate = lookup("-BuildOnly")
        self.assertEqual(mismatched_gate.returncode, 1)
        self.assertIn("different verification gates", mismatched_gate.stdout)

        documentation = self.project_root / "Docs" / "Guide.md"
        documentation.write_text("Unrelated documentation edit.\n", encoding="utf-8")
        unchanged_inputs = lookup()
        self.assertEqual(
            unchanged_inputs.returncode, 0, unchanged_inputs.stdout + unchanged_inputs.stderr
        )

        self.git("add", "Docs/Guide.md")
        (self.project_root / "Docs" / "UntrackedNotes.md").write_text(
            "Untracked documentation edit.\n", encoding="utf-8"
        )
        unrelated_documentation = lookup()
        self.assertEqual(
            unrelated_documentation.returncode,
            0,
            unrelated_documentation.stdout + unrelated_documentation.stderr,
        )

        ignored_input.write_text("int changed_ignored;\n", encoding="utf-8")
        ignored_change = lookup()
        self.assertEqual(ignored_change.returncode, 1, ignored_change.stdout)
        self.assertIn("inputs have changed", ignored_change.stdout)

        source = self.project_root / "Source" / "Example.cpp"
        original_source = source.read_text(encoding="utf-8")
        source.write_text("int unstaged;\n", encoding="utf-8")
        unstaged_change = lookup()
        self.assertEqual(unstaged_change.returncode, 1)
        self.assertIn("inputs have changed", unstaged_change.stdout)

        source.write_text("int staged;\n", encoding="utf-8")
        self.git("add", "Source/Example.cpp")
        source.write_text(original_source, encoding="utf-8")
        staged_change = lookup()
        self.assertEqual(staged_change.returncode, 1)
        self.assertIn("inputs have changed", staged_change.stdout)
        self.git("reset", "--", "Source/Example.cpp")

        untracked = self.project_root / "Source" / "NewInput.cpp"
        untracked.write_text("int untracked;\n", encoding="utf-8")
        untracked_change = lookup()
        self.assertEqual(untracked_change.returncode, 1)
        self.assertIn("inputs have changed", untracked_change.stdout)

    def test_ignored_input_changes_invalidate_but_documentation_does_not(self):
        engine_root, _ = self.create_fake_engine("Succeeded")
        ignored_input = self.project_root / "Source" / "IgnoredInput.h"
        ignored_input.write_text("int original_ignored;\n", encoding="utf-8")

        def lookup():
            return self.run_verify(
                "-EvidenceOnly", "-EngineRoot", str(engine_root)
            )

        initial = lookup()
        self.assertEqual(initial.returncode, 1, initial.stdout)
        fingerprint = re.search(
            r"input fingerprint: ([0-9a-f]{64})", initial.stdout
        ).group(1)
        self.make_success_manifest(fingerprint, engine_root)

        documentation = self.project_root / "Docs" / "Guide.md"
        documentation.write_text("[Broken relative link](Missing.md)\n", encoding="utf-8")
        docs_only = lookup()
        self.assertEqual(docs_only.returncode, 0, docs_only.stdout)
        self.assertNotIn("Missing.md", docs_only.stdout + docs_only.stderr)

        ignored_input.write_text("int changed_ignored;\n", encoding="utf-8")
        changed_ignored_input = lookup()
        self.assertEqual(changed_ignored_input.returncode, 1, changed_ignored_input.stdout)
        self.assertIn("inputs have changed", changed_ignored_input.stdout)

    def test_module_change_invalidates_evidence(self):
        engine_root, _ = self.create_fake_engine("Succeeded")

        def lookup():
            return self.run_verify("-EvidenceOnly", "-EngineRoot", str(engine_root))

        initial = lookup()
        fingerprint = re.search(
            r"input fingerprint: ([0-9a-f]{64})", initial.stdout
        ).group(1)
        self.make_success_manifest(fingerprint, engine_root)
        self.assertEqual(lookup().returncode, 0)

        module = self.script.parent / "VerifyVestige" / "Common.ps1"
        with module.open("a", encoding="utf-8") as module_file:
            module_file.write("# A changed module.\n")
        changed_module = lookup()
        self.assertEqual(changed_module.returncode, 1, changed_module.stdout)
        self.assertIn("inputs have changed", changed_module.stdout)

    def test_missing_module_stops(self):
        (self.script.parent / "VerifyVestige" / "Tests.ps1").unlink()
        missing = self.run_verify("-EvidenceOnly")
        self.assertEqual(missing.returncode, 2, missing.stdout + missing.stderr)
        self.assertIn("VERIFY: stopped, module not found:", missing.stdout)

    def test_module_that_cannot_load_stops(self):
        (self.script.parent / "VerifyVestige" / "Tests.ps1").write_text(
            "function Broken {\n", encoding="utf-8"
        )
        broken = self.run_verify("-EvidenceOnly")
        self.assertEqual(broken.returncode, 2, broken.stdout + broken.stderr)
        self.assertTrue(
            broken.stdout.strip().splitlines()[-1].startswith(
                "VERIFY: stopped, could not load"
            ),
            broken.stdout,
        )

    def test_evidence_lookup_fails_closed_when_input_enumeration_fails(self):
        engine_root, build_script = self.create_fake_engine("Succeeded")
        initial = self.run_verify(
            "-EvidenceOnly", "-EngineRoot", str(engine_root)
        )
        fingerprint = re.search(
            r"input fingerprint: ([0-9a-f]{64})", initial.stdout
        ).group(1)
        self.make_success_manifest(fingerprint, engine_root)

        git_directory = self.project_root / ".git"
        unavailable_git_directory = self.project_root / ".git-unavailable"
        git_directory.rename(unavailable_git_directory)
        try:
            # Keep Git from discovering an ancestor checkout if the fixture is inside one.
            git_directory.write_text("gitdir: .git-missing\n", encoding="utf-8")
            failed_enumeration = self.run_verify(
                "-EvidenceOnly", "-EngineRoot", str(engine_root)
            )
        finally:
            git_directory.unlink(missing_ok=True)
            unavailable_git_directory.rename(git_directory)

        self.assertEqual(failed_enumeration.returncode, 1, failed_enumeration.stdout)
        self.assertIn("could not verify current inputs", failed_enumeration.stdout)
        self.assertFalse((build_script.parent / "build-started.txt").exists())

    def test_build_only_success_and_failure_write_distinct_terminal_manifests(self):
        engine_root, build_script = self.create_fake_engine("Succeeded")
        success = self.run_verify(
            "-BuildOnly", "-EngineRoot", str(engine_root), "-GameTarget"
        )
        self.assertEqual(success.returncode, 0, success.stdout + success.stderr)
        self.assertIn("VERIFY: OK", success.stdout)

        build_script.write_text(
            "@echo off\r\necho Result: Failed\r\nexit /b 1\r\n",
            encoding="ascii",
        )
        failure = self.run_verify(
            "-BuildOnly", "-EngineRoot", str(engine_root), "-GameTarget"
        )
        self.assertEqual(failure.returncode, 1, failure.stdout + failure.stderr)
        self.assertIn("VERIFY: FAILED", failure.stdout)

        task_directory = self.project_root / "Saved" / "AgentWork" / "evidence-test"
        run_directories = sorted(
            path for path in task_directory.iterdir() if path.is_dir()
        )
        self.assertEqual(len(run_directories), 2)
        self.assertNotEqual(run_directories[0].name, run_directories[1].name)

        manifests = {}
        for run_directory in run_directories:
            manifest_path = run_directory / "manifest.json"
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            self.assertEqual(manifest["RunId"], run_directory.name)
            self.assertIsNotNone(manifest["StartedAtUtc"])
            self.assertIsNotNone(manifest["EndedAtUtc"])
            self.assertEqual(manifest["Gates"]["Type"], "BuildOnly")
            self.assertTrue(manifest["Gates"]["BuildOnly"])
            self.assertTrue(manifest["Gates"]["GameTarget"])
            self.assertEqual(manifest["Gates"]["GameConfiguration"], "Development")
            self.assertEqual(
                manifest["Counts"]["BuildTargetsRun"],
                2 if manifest["Status"] == "Success" else 1,
            )
            self.assertEqual(manifest["Counts"]["TestsRun"], 0)
            self.assertEqual(manifest["Logs"]["Build"], "build.log")
            self.assertTrue((run_directory / "build.log").is_file())
            self.assertEqual(manifest["Logs"]["DocsCheck"], "docs-check.log")
            docs_output = (run_directory / "docs-check.log").read_text(encoding="utf-8-sig")
            self.assertIn("SPDX notices", docs_output)
            self.assertNotIn("Art/README.md:", docs_output)
            manifests[manifest["Status"]] = (run_directory, manifest)

        success_directory, successful_manifest = manifests["Success"]
        self.assertEqual(successful_manifest["ExitCode"], 0)
        self.assertEqual(
            successful_manifest["Head"], self.git("rev-parse", "HEAD").stdout.strip()
        )
        self.assertIn("Build succeeded", successful_manifest["Result"])
        self.assertEqual(
            successful_manifest["InputFingerprint"]["Algorithm"], "SHA-256"
        )
        self.assertRegex(
            successful_manifest["InputFingerprint"]["Value"], r"^[0-9a-f]{64}$"
        )
        self.assertEqual(
            os.path.normcase(successful_manifest["ResolvedEngineRoot"]),
            os.path.normcase(str(engine_root.resolve())),
        )
        self.assertEqual(
            successful_manifest["EngineBuildIdentity"]["Algorithm"], "SHA-256"
        )
        self.assertRegex(
            successful_manifest["EngineBuildIdentity"]["Value"], r"^[0-9a-f]{64}$"
        )

        failure_directory, failed_manifest = manifests["Failure"]
        self.assertEqual(failed_manifest["Result"], "Failed")
        self.assertEqual(failed_manifest["ExitCode"], 1)
        self.assertIn("did not succeed", failed_manifest["FailureReason"])
        self.assertNotEqual(success_directory, failure_directory)

        current_evidence = self.run_verify(
            "-EvidenceOnly",
            "-BuildOnly",
            "-GameTarget",
            "-EngineRoot",
            str(engine_root),
        )
        self.assertEqual(
            current_evidence.returncode,
            0,
            current_evidence.stdout + current_evidence.stderr,
        )
        self.assertIn(success_directory.name, current_evidence.stdout)
        self.assertNotIn(failure_directory.name, current_evidence.stdout)

    def test_no_uba_detouring_is_opt_in_for_each_target_and_part_of_evidence_gates(self):
        engine_root, build_script = self.create_fake_engine("Succeeded")
        build_arguments_log = build_script.parent / "build-arguments.txt"

        default_run = self.run_verify(
            "-BuildOnly", "-EngineRoot", str(engine_root), "-GameTarget"
        )
        self.assertEqual(default_run.returncode, 0, default_run.stdout + default_run.stderr)
        default_arguments = build_arguments_log.read_text(encoding="ascii").splitlines()
        self.assertEqual(len(default_arguments), 2)
        self.assertTrue(default_arguments[0].startswith("VestigeEditor Win64 Development "))
        self.assertTrue(default_arguments[1].startswith("Vestige Win64 Development "))
        self.assertTrue(all("-NoUBA" not in line.split() for line in default_arguments))

        task_directory = self.project_root / "Saved" / "AgentWork" / "evidence-test"
        default_run_directory, = (
            path for path in task_directory.iterdir() if path.is_dir()
        )
        default_manifest = json.loads(
            (default_run_directory / "manifest.json").read_text(encoding="utf-8")
        )
        self.assertFalse(default_manifest["Parameters"]["NoUBA"])
        self.assertFalse(default_manifest["Gates"]["NoUBA"])

        no_uba_evidence_before_opt_in = self.run_verify(
            "-EvidenceOnly",
            "-BuildOnly",
            "-GameTarget",
            "-NoUBA",
            "-EngineRoot",
            str(engine_root),
        )
        self.assertEqual(no_uba_evidence_before_opt_in.returncode, 1)
        self.assertIn("different verification gates", no_uba_evidence_before_opt_in.stdout)

        build_arguments_log.write_text("", encoding="ascii")
        no_uba_run = self.run_verify(
            "-BuildOnly",
            "-EngineRoot",
            str(engine_root),
            "-GameTarget",
            "-NoUBA",
        )
        self.assertEqual(no_uba_run.returncode, 0, no_uba_run.stdout + no_uba_run.stderr)
        no_uba_arguments = build_arguments_log.read_text(encoding="ascii").splitlines()
        self.assertEqual(len(no_uba_arguments), 2)
        self.assertTrue(no_uba_arguments[0].startswith("VestigeEditor Win64 Development "))
        self.assertTrue(no_uba_arguments[1].startswith("Vestige Win64 Development "))
        self.assertTrue(all(line.split().count("-NoUBA") == 1 for line in no_uba_arguments))

        run_directories = sorted(
            path for path in task_directory.iterdir() if path.is_dir()
        )
        self.assertEqual(len(run_directories), 2)
        manifests = {}
        for run_directory in run_directories:
            manifest = json.loads(
                (run_directory / "manifest.json").read_text(encoding="utf-8")
            )
            manifests[manifest["Parameters"]["NoUBA"]] = (run_directory, manifest)
        self.assertEqual(set(manifests), {False, True})
        self.assertTrue(manifests[True][1]["Gates"]["NoUBA"])

        default_evidence = self.run_verify(
            "-EvidenceOnly",
            "-BuildOnly",
            "-GameTarget",
            "-EngineRoot",
            str(engine_root),
        )
        self.assertEqual(
            default_evidence.returncode,
            0,
            default_evidence.stdout + default_evidence.stderr,
        )
        self.assertIn(manifests[False][0].name, default_evidence.stdout)
        self.assertNotIn(manifests[True][0].name, default_evidence.stdout)

        no_uba_evidence = self.run_verify(
            "-EvidenceOnly",
            "-BuildOnly",
            "-GameTarget",
            "-NoUBA",
            "-EngineRoot",
            str(engine_root),
        )
        self.assertEqual(
            no_uba_evidence.returncode,
            0,
            no_uba_evidence.stdout + no_uba_evidence.stderr,
        )
        self.assertIn(manifests[True][0].name, no_uba_evidence.stdout)
        self.assertNotIn(manifests[False][0].name, no_uba_evidence.stdout)

    def test_missing_licensing_records_fail_verification_before_starting_the_engine(self):
        engine_root, build_script = self.create_fake_engine("Succeeded")
        licensing = self.project_root / "Docs" / "LicensingRecords.md"
        licensing.write_text(
            licensing.read_text(encoding="utf-8").replace(
                "| `Art/README.md` | Author | License | Origin | No |\n", "",
            ),
            encoding="utf-8",
        )
        tests = self.project_root / "Tools" / "tests"
        tests.mkdir()
        for name in ("test_measure_agent_tokens.py", "test_verify_vestige.py"):
            (tests / name).write_text("pass\n", encoding="utf-8")
        self.git("add", "Tools/tests")

        result = self.run_verify("-BuildOnly", "-EngineRoot", str(engine_root))

        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertTrue(result.stdout.strip().splitlines()[-1].startswith("VERIFY: FAILED"), result.stdout)
        self.assertFalse((build_script.parent / "build-started.txt").exists())
        manifest_path, = (
            self.project_root / "Saved" / "AgentWork" / "evidence-test"
        ).glob("*/manifest.json")
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        self.assertEqual(manifest["Status"], "Failure")
        self.assertEqual(manifest["Counts"]["BuildTargetsRun"], 0)
        docs_output = (manifest_path.parent / manifest["Logs"]["DocsCheck"]).read_text(
            encoding="utf-8-sig",
        )
        self.assertIn("Art/README.md:", docs_output)
        self.assertIn("Tools/tests/test_measure_agent_tokens.py:", docs_output)
        self.assertIn("Tools/tests/test_verify_vestige.py:", docs_output)
        self.assertNotIn("WARNING:", docs_output)

    def test_stopped_runs_have_unique_non_success_manifests(self):
        missing_engine = str(self.project_root / "missing-engine")
        first = self.run_verify("-EngineRoot", missing_engine)
        second = self.run_verify("-EngineRoot", missing_engine)
        self.assertEqual(first.returncode, 2, first.stdout + first.stderr)
        self.assertEqual(second.returncode, 2, second.stdout + second.stderr)
        self.assertIn("VERIFY: stopped", first.stdout)

        task_directory = (
            self.project_root / "Saved" / "AgentWork" / "evidence-test"
        )
        run_directories = sorted(path for path in task_directory.iterdir() if path.is_dir())
        self.assertEqual(len(run_directories), 2)
        self.assertNotEqual(run_directories[0].name, run_directories[1].name)
        for run_directory in run_directories:
            manifest = json.loads(
                (run_directory / "manifest.json").read_text(encoding="utf-8")
            )
            self.assertEqual(manifest["Status"], "Stopped")
            self.assertEqual(manifest["Result"], "Stopped")
            self.assertEqual(manifest["ExitCode"], 2)
            self.assertEqual(manifest["RunId"], run_directory.name)
            self.assertIsNotNone(manifest["StartedAtUtc"])
            self.assertIsNotNone(manifest["EndedAtUtc"])
            self.assertIsNotNone(manifest["InputFingerprint"]["Value"])
            self.assertEqual(manifest["Counts"]["BuildTargetsRun"], 0)


if __name__ == "__main__":
    unittest.main()
