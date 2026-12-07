# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Run repository checks without Unreal. See Tools/README.md."""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
CLANG_FORMAT_VERSION = "22.1.3"
CPP_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl",
                ".ipp", ".tpp", ".ixx", ".cppm", ".c++", ".h++"}
HUNK = re.compile(rb"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")


class CheckError(Exception):
    """A check could not run."""


def git(root, *arguments, input_data=None):
    return subprocess.run(
        ["git", "-c", "core.fsmonitor=false", *arguments],
        cwd=root,
        env={**os.environ, "GIT_OPTIONAL_LOCKS": "0"},
        input=input_data,
        capture_output=True,
    )


def git_output(root, *arguments, input_data=None):
    result = git(root, *arguments, input_data=input_data)
    if result.returncode:
        detail = os.fsdecode(result.stderr).strip()
        raise CheckError(f"git {' '.join(arguments)} failed: {detail}")
    return result.stdout


def resolve_base(root, base):
    # GitHub uses an all-zero before SHA for a newly created branch.
    if re.fullmatch(r"0{40}|0{64}", base):
        return None
    result = git(root, "rev-parse", "--verify", "--end-of-options", f"{base}^{{commit}}")
    if result.returncode:
        raise CheckError(f"Base {base!r} is unavailable. Fetch its history or specify a valid base.")
    return result.stdout.decode("ascii").strip()


def find_formatter(root, executable):
    if not executable:
        executable = shutil.which("clang-format")
    if not executable and os.name == "nt":
        vswhere = (
            Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
            / "Microsoft Visual Studio/Installer/vswhere.exe"
        )
        if vswhere.is_file():
            result = subprocess.run(
                [vswhere, "-latest", "-products", "*", "-find",
                 r"VC\Tools\Llvm\x64\bin\clang-format.exe"],
                check=True, capture_output=True, text=True,
            )
            executable = next(iter(result.stdout.splitlines()), None)
    if not executable:
        raise CheckError(f"Install clang-format {CLANG_FORMAT_VERSION} or set CLANG_FORMAT to its path.")

    version = subprocess.run([executable, "--version"], cwd=root, check=True,
                             capture_output=True, text=True).stdout.strip()
    if not re.search(rf"\bclang-format version {re.escape(CLANG_FORMAT_VERSION)}(?=\s|$|\()", version):
        raise CheckError(f"Expected clang-format {CLANG_FORMAT_VERSION}; {executable} reports {version}.")
    return executable


def changed_sources(root, base, index):
    entries = git_output(
        root, "diff", "--name-status", "-z", "--diff-filter=AMRT", "--find-renames",
        *index, base, "--", "Source", ":(exclude)Source/Vestige/Template",
    ).split(b"\0")
    pending = iter(entries[:-1])
    for status in pending:
        paths = [os.fsdecode(next(pending))]
        if status.startswith(b"R"):
            paths.append(os.fsdecode(next(pending)))
        if Path(paths[-1]).suffix.lower() in CPP_SUFFIXES:
            yield paths


def check_format(root, base, executable, staged=False):
    compare_tree = base or git_output(
        root, "hash-object", "-t", "tree", "--stdin", input_data=b"",
    ).decode("ascii").strip()
    style = root / ".clang-format"
    index = ["--cached"] if staged else []
    checked = 0
    passed = True
    for paths in changed_sources(root, compare_tree, index):
        path = paths[-1]
        # A symlink has no C++ source. Inspect the index mode in a staged pass.
        if staged:
            entry = git_output(root, "--literal-pathspecs", "ls-files", "-s", "--", path)
            if entry.startswith(b"120000 "):
                continue
        elif (root / path).is_symlink():
            continue
        diff = git_output(
            root, "--literal-pathspecs", "diff", "--no-ext-diff", "--no-textconv",
            "--no-color", "--text", "--unified=0", "--inter-hunk-context=0", "--find-renames",
            *index, compare_tree, "--", *paths,
        )
        ranges = []
        for line in diff.split(b"\n"):
            match = HUNK.match(line)
            if match:
                start = int(match[1])
                count = int(match[2]) if match[2] is not None else 1
                if count:
                    ranges.append(f"--lines={start}:{start + count - 1}")
        if not ranges:
            continue
        if checked == 0:
            if not style.is_file():
                raise CheckError(f"Missing repository format style: {style}")
            executable = find_formatter(root, executable)
        checked += 1
        command = [executable, f"--style=file:{style.as_posix()}", "--dry-run",
                   "--Werror", "--fail-on-incomplete-format", *ranges]
        if staged:
            source = git_output(root, "show", f":{path}")
            result = subprocess.run([*command, f"--assume-filename={path}"], cwd=root, input=source)
        else:
            result = subprocess.run([*command, "--", path], cwd=root)
        passed &= result.returncode == 0
    label = "index" if staged else "working tree"
    print(f"Changed-line C++ format ({label}): {'passed' if passed else 'failed'} ({checked} files).")
    return passed


def check_lfs(root, base):
    # The tip catches new attribute rules affecting files that did not change.
    # The range also catches a raw blob added and fixed in separate commits.
    revisions = ["HEAD"] if base is None else ["HEAD", f"{base}..HEAD"]
    passed = True
    for revision in revisions:
        print(f"Git LFS pointers ({revision}):", flush=True)
        result = subprocess.run(["git", "lfs", "fsck", "--pointers", revision], cwd=root)
        passed &= result.returncode == 0
    return passed


def check_python_tests(root):
    environment = os.environ.copy()
    if os.name == "nt":
        # Windows PowerShell fixtures need their own modules when launched from PowerShell 7.
        environment.pop("PSMODULEPATH", None)
    passed = True
    for directory in ("EditorScripts/Tests", "Tools/tests"):
        print(f"Python tests ({directory}):", flush=True)
        result = subprocess.run(
            [sys.executable, "-B", "-m", "unittest", "discover", "-s", directory],
            cwd=root, env=environment,
        )
        passed &= result.returncode == 0
    return passed


def check_docs(root):
    print("Strict Markdown, licensing and SPDX:", flush=True)
    result = subprocess.run(
        [sys.executable, "-B", str(ROOT / "Tools/check_docs.py"), "--root", str(root)], cwd=root,
    )
    return result.returncode == 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    commands = parser.add_subparsers(dest="check", required=True)
    commands.add_parser("tests")
    format_check = commands.add_parser("format")
    format_check.add_argument("--base", required=True)
    lfs_check = commands.add_parser("lfs")
    lfs_check.add_argument("--base")
    all_checks = commands.add_parser("all")
    all_checks.add_argument("--base", help="Comparison ref (default: merge base of origin/main and HEAD)")
    for command in (format_check, all_checks):
        command.add_argument("--clang-format", default=os.environ.get("CLANG_FORMAT"))
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        if args.check == "tests":
            return int(not check_python_tests(root))
        if args.base is not None:
            base = resolve_base(root, args.base)
        elif args.check == "all":
            upstream = resolve_base(root, "origin/main")
            base = git_output(root, "merge-base", upstream, "HEAD").decode("ascii").strip()
        else:
            base = None

        if args.check == "format":
            return int(not check_format(root, base, args.clang_format))
        if args.check == "lfs":
            return int(not check_lfs(root, base))
        results = (
            check_docs(root),
            check_python_tests(root),
            check_format(root, base, args.clang_format, staged=True),
            check_format(root, base, args.clang_format),
            check_lfs(root, base),
        )
        return int(not all(results))
    except (CheckError, OSError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
