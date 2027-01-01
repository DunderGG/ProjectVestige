# VerifyVestige

The modules of [`Tools/Verify-Vestige.ps1`](../Verify-Vestige.ps1), the script that verifies a change: it builds Vestige, runs its automation tests and records the result as evidence. Run the entry script, never these files: each one only defines functions, and the entry script loads them all and calls them in order.

This page is the walkthrough for someone who knows C++ but not PowerShell. The code's comments explain each block and each piece of PowerShell syntax where it first matters; this page gives the big picture.

## Running it

From PowerShell in the project folder, with the Unreal Editor closed:

```powershell
.\Tools\Verify-Vestige.ps1 -Task my-change
```

Normal runs need Python 3.9 or later on PATH. The docs check runs before Unreal and fails verification on broken links, uncovered licensing paths, incorrect or missing SPDX notices, or review finding counts that are out of date. Run `python Tools/check_docs.py` to check the docs on their own.

| Switch | What it does |
|---|---|
| `-Task <name>` | Names the folder the run's evidence goes in: `Saved\AgentWork\<name>\`. Letters, digits, `-` and `_`. Default `verify`. |
| `-Filter <name>` | Which tests: `Vestige` (the default) for the whole suite, `Vestige.<Area>` for one area. |
| `-BuildOnly` | Build without running the tests. |
| `-Game` | Run the tests in an off-screen game on `L_Farm` instead of the editor. Needs `-Filter Vestige.<Area>`. |
| `-GameTarget` | Also build the `Vestige` game target, the one a package is built from, which catches editor-only code outside `WITH_EDITOR`. |
| `-NoUBA` | Disable UBA detouring for target builds. UBA storage and session servers still run; if the default session folder is inaccessible, set `UBA_ROOT` in the same shell to a writable task-local folder, as described in `Docs/Setup.md`. Default behavior is unchanged. |
| `-GameConfiguration <c>` | With `-GameTarget`: `Development` (default) or `Shipping`. |
| `-EngineRoot <folder>` | Where Unreal is installed. Without it the script tries `UE_ROOT`, the Epic launcher's list, the registry and `C:\Program Files\Epic Games\UE_<version>`. |
| `-TestTimeoutMinutes <n>` | Gives up on the tests after this long (1 to 120, default 30). |
| `-EvidenceOnly` | Looks for earlier Unreal verification evidence that matches the current build and test inputs. Use it with the same `-Task`, gate switches and filter as the run you're checking. |
| `-RepoChecksOnly` | Runs the four [pre-push repository checks](../README.md#repository-checks-before-pushing) without opening Unreal or creating an Unreal evidence manifest. |
| `-RepoBase <ref>` | Changes the comparison base for `-RepoChecksOnly`. |

`Get-Help .\Tools\Verify-Vestige.ps1 -Full` prints the same help from the script itself.

## What it prints and returns

A few summary lines (build result, warnings in our code, tests run, passed and failed, failed test names), then a last line starting with `VERIFY:`:

| Last line | Exit code | Meaning |
|---|---|---|
| `VERIFY: OK, ...` | 0 | The requested verification passed. |
| `VERIFY: EVIDENCE, ...` | 0 | `-EvidenceOnly` found a matching successful run. |
| `VERIFY: FAILED, ...` | 1 | A repository check, build or test failed, or the build and test inputs changed mid-run. |
| `VERIFY: NO CURRENT EVIDENCE, ...` | 1 | `-EvidenceOnly` found no matching run. It says the closest thing it found. |
| `VERIFY: stopped, ...` | 2 | It couldn't run at all, for example because Python or Unreal is missing, the editor is open or the switches are incompatible. |

A switch with an invalid value (for example `-GameConfiguration Debug`) is rejected by PowerShell itself before the script starts, with its own error and no `VERIFY:` line (exit code 1 when run through `powershell -File`; none is set when run from a PowerShell prompt).

## The files

| File | What it holds |
|---|---|
| [`../Verify-Vestige.ps1`](../Verify-Vestige.ps1) | The entry script: the switches, the help text, loading the modules and the order of the steps. The only file with top-level code. |
| [`Common.ps1`](Common.ps1) | `Write-Lines` (prints at most 15 lines of a list), `Stop-Verify` and `Fail-Verify` (end the run as stopped or failed), `Get-SwitchProblem` (switch combinations that can't work), and `Invoke-DocsCheck` (runs the Python checker). |
| [`Engine.ps1`](Engine.ps1) | `Resolve-EngineRoot` (finds the Unreal install), `Get-EngineBuildIdentity` (a hash of `Engine\Build\Build.version`, so evidence from another engine build never counts). |
| [`Evidence.ps1`](Evidence.ps1) | `Get-InputFingerprint` (one hash over every file a build or test depends on), `New-GateDescription` (what this run checks), `Save-RunManifest` (writes the run's record) and `Find-CurrentEvidence` (the `-EvidenceOnly` search). |
| [`Build.ps1`](Build.ps1) | `Invoke-TargetBuild`: builds one target with the engine's `Build.bat`, writes the output to a log and prints the result, errors and our warnings. |
| [`Tests.ps1`](Tests.ps1) | `Invoke-AutomationTests`: starts the editor (or the off-screen game) to run the tests, waits with a timeout, reads the results from the log and prints the counts. |

## The order of a run

1. **Load the modules.** The entry script dot-sources each file (`. path`), which runs it in the script's own scope, so the functions it defines become callable, much like a textual `#include`. The order doesn't matter, since PowerShell looks a function up only when it's called. A missing or broken module stops the run (exit 2).
2. **Gather the switches** into one ordered record, `$RunParameters`, and describe the gates (what the run checks).
3. **`-EvidenceOnly` ends here:** fingerprint the inputs, find the engine, search earlier manifests, print the answer, exit.
4. **Make the run's folder,** `Saved\AgentWork\<Task>\<time>_<guid>\`, and write a first manifest with status `Running`.
5. **Fingerprint the inputs** and save them in the manifest.
6. **Check the setup and docs.** Check the switches, run the docs checker, then check the engine, its tools and whether Unreal Editor is open. Setup problems stop the run (exit 2). New docs findings fail the run (exit 1).
7. **Build** `VestigeEditor` (Development), then, with `-GameTarget`, the `Vestige` game target. `-NoUBA` conditionally passes UnrealBuildTool's detouring switch to each target build and is recorded as a gate, so evidence from different detouring settings does not match. It does not replace setting `UBA_ROOT` in the same shell when UBA cannot write its session folder.
8. **Test,** unless `-BuildOnly`.
9. **Fingerprint again.** If a file or the engine changed during the run, the result can't be trusted, so it fails.
10. **Write the final manifest** (status `Success`, `Failure` or `Stopped`) and print the `VERIFY:` line.

Failures travel as exceptions: `Stop-Verify` and `Fail-Verify` throw, the exception unwinds to the `try/catch/finally` in the entry script, the `catch` turns it into the status and the message, and the `finally` always writes the manifest, like a scope guard in C++.

## The manifest and evidence

Each run leaves `manifest.json` in its folder, beside the logs for the steps it reached (`docs-check.log`, `build.log`, `game-target-<Configuration>.log`, `tests.log` or `game-tests.log`). It records the run id, the status and exit code, start and end times, the commit, the switches, the gates, the counts (targets built, tests run, passed, failed), the input fingerprint, the engine folder and build identity, the log paths and the failure reason.

The **input fingerprint** is one SHA-256 over every file a build or test depends on: `Vestige.uproject`, this script and its modules, and everything under `Source`, `Config`, `Content`, `Plugins` and `Build` (minus generated folders such as `Intermediate`). It covers committed, staged, unstaged, untracked and even git-ignored files, so it describes the files as they are on disk, not just the last commit. Documentation isn't an input, so editing a `.md` file doesn't make evidence stale.

**Evidence** is an earlier successful run whose fingerprint, gates, engine build and (for test runs) timeout all match the current ones. `-EvidenceOnly` finds it without starting Unreal. Run the standalone docs checker for a current docs report.

## PowerShell in five minutes

Enough to read these files:

- `$Name` is a variable, created when first assigned, typed by its value. Names are case-insensitive.
- Comparisons are words: `-eq -ne -gt -lt -and -or -not`, `-like` for wildcards, `-match` for regex (its groups land in `$Matches`).
- Functions are called with spaces, not parentheses or commas: `Get-Thing $a $b`, or named, `Get-Thing -Name $a`. `F($a, $b)` would pass one array.
- **Output is implicit.** Any value a statement produces and nobody assigns goes to the console. `Write-Output` is the explicit form; `| Out-Null` and `$null = ...` discard a value. So a function "returns" everything it outputs, not only what follows `return`.
- **Pipelines:** `A | B` hands A's items to B one at a time. In `Where-Object { ... }` and `ForEach-Object { ... }`, `$_` is the current item.
- `@(...)` makes an array, and also forces a result to be one (a single item or `$null` otherwise stays unwrapped). `@{...}` is a hashtable; `[ordered]@{...}` keeps its key order.
- `&` runs a program named in a variable; `$LASTEXITCODE` then holds its exit code, since external programs don't throw. `2>&1` merges a program's error stream into its output; `2>$null` discards it.
- `@Arguments` (with `@` instead of `$`) is splatting: an array's items passed as separate arguments.
- `[TypeName]::Member` calls a static .NET member; any .NET class is usable.
- A backtick `` ` `` at the end of a line continues the statement.
- `-ErrorAction Stop` turns a command's error into an exception a `catch` can see; `SilentlyContinue` ignores it.

## Adding a step

1. Put the function in the module whose job it is, or a new `Tools/VerifyVestige/<Name>.ps1` with the copyright and SPDX header and a comment saying what it holds. A new module is added to the list in the entry script's loading loop and to its header comment.
2. Pass everything the function needs as parameters; don't read the entry script's variables.
3. When it can't go on, call `Stop-Verify` (setup problem, exit 2) or `Fail-Verify` (the code failed, exit 1). Don't call `exit` from a module: the manifest would not be finished.
4. If it adds something to the manifest, add the field to `$RunManifest` in the entry script, or set it from the function on the `$RunManifest` it's given.
5. If it changes what a run checks, add it to the gates in `New-GateDescription`, so evidence from runs without it doesn't count.
6. Call it from the entry script's `try` block in the right place, and add a test to [`Tools/tests/test_verify_vestige.py`](../tests/test_verify_vestige.py), which runs the script against a fake engine.
7. Update the switch table here and the help at the top of the entry script.
