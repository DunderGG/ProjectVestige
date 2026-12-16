# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

<#
.SYNOPSIS
Builds Vestige, runs the requested automation tests and writes revision-specific evidence.

.DESCRIPTION
Run it from PowerShell with the Unreal editor closed. Each verification run gets a unique directory
under Saved\AgentWork\<Task>\, with its logs and a structured manifest. The manifest ties success
to the relevant working-tree and index inputs, not just HEAD.

Normal runs check docs before starting Unreal. Python 3.9 or later must be on PATH.
Docs findings fail the run. The full report is in docs-check.log.

-RepoChecksOnly runs the GitHub repository checks locally without starting Unreal.

-EvidenceOnly is a read-only lookup: it never starts Unreal, a build or a test process. It returns
success only when a previous successful run matches the current Unreal inputs and requested gates.
Run Tools/check_docs.py for a current docs report.

The last line starts with VERIFY:. The exit code is 0 for successful verification (or matching
evidence), 1 for failed verification/no matching evidence, and 2 when verification is stopped.

This file holds the switches and the order of the steps. The steps live in modules it dot-sources from
Tools\VerifyVestige\, which count as verification inputs like this file:
  Common.ps1    printing, Stop-Verify (exit 2) and Fail-Verify (exit 1), the switch and docs checks
  Engine.ps1    finding the engine install and hashing its Build.version
  Evidence.ps1  the input fingerprint, the gates, the run manifest and the evidence lookup
  Build.ps1     building one target with Build.bat and summarizing its log
  Tests.ps1     running the editor or game tests and summarizing their log

.PARAMETER Task
A short name used as the parent folder for run evidence (letters, digits, - and _).

.PARAMETER Filter
Which tests to run: Vestige for the whole suite, or Vestige.<Area> for one area. With -Game it must name an area.

.PARAMETER BuildOnly
Build without running the tests.

.PARAMETER Game
Run the tests in an off-screen game instead of the editor suite. -Filter must name an area.

.PARAMETER GameTarget
Also build the Vestige game target after the editor.

.PARAMETER NoUBA
Disable UnrealBuildTool's UBA detouring for this run's target builds. UBA storage and session servers still run;
for denied writes, set UBA_ROOT in the same shell to a writable task-local folder. Default detouring is unchanged.

.PARAMETER GameConfiguration
The game target's configuration with -GameTarget: Development (the default) or Shipping.

.PARAMETER EngineRoot
The Unreal Engine install folder. When omitted, the script tries UE_ROOT, the Epic launcher install list,
the registry, then C:\Program Files\Epic Games\UE_<version>.

.PARAMETER TestTimeoutMinutes
Stops the test run after this many minutes and counts it as a failure.

.PARAMETER EvidenceOnly
Look for matching successful evidence without changing files or starting Unreal. Use the same gate
switches, filter and -Task value as the run being checked.

.PARAMETER RepoChecksOnly
Run the documentation, standalone Python, C++ formatting and Git LFS pointer checks without Unreal.

.PARAMETER RepoBase
Compare with this Git ref in -RepoChecksOnly. The default is the merge base of origin/main and HEAD.

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -Task crops-stage-days

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -EvidenceOnly

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -EvidenceOnly -Game -Filter Vestige.BagInput
#>

# PowerShell notes for C++ readers (Tools\VerifyVestige\README.md has the full walkthrough):
# - The <# ... #> block above is comment-based help: `Get-Help .\Tools\Verify-Vestige.ps1 -Full` prints it.
# - Variables start with $ and are not declared; their type comes from the value. Names are case-insensitive.
# - Comparisons are operators, not symbols: -eq, -ne, -gt, -lt, -and, -or, -not, -like (wildcards),
#   -match (regex). `$a = 1` assigns; `$a -eq 1` compares.
# - Anything a statement produces and nobody assigns is *output*: it goes down the pipeline to the
#   console. Write-Output does that explicitly; `| Out-Null` or `$null = ...` throws a value away.
# - `@(...)` makes an array, `@{...}` a hashtable (a dictionary), `[ordered]@{...}` one that keeps its
#   key order, which matters here because it decides the field order in the JSON manifest.
# - "Text $Name $($Object.Field)" expands variables inside double quotes; 'single quotes' don't.
# - A backtick ` at the end of a line continues the statement on the next line.

# [CmdletBinding()] and param(...) declare the script's command-line switches, like main()'s arguments.
# PowerShell parses them, so `-Filter Vestige.Bag` sets $Filter. [switch] is a flag that is $true when
# given. The [Validate...] attributes reject a bad value before the script starts, with PowerShell's
# own error and no VERIFY: line (exit code 1 when run through `powershell -File`).
[CmdletBinding(DefaultParameterSetName = 'Unreal')]
param(
	[Parameter(ParameterSetName = 'Unreal')]
	[ValidatePattern('^[A-Za-z0-9_-]+$')]
	[string]$Task = 'verify',

	[Parameter(ParameterSetName = 'Unreal')]
	[ValidatePattern('^[A-Za-z0-9_.]+$')]
	[string]$Filter = 'Vestige',

	[Parameter(ParameterSetName = 'Unreal')]
	[switch]$BuildOnly,

	[Parameter(ParameterSetName = 'Unreal')]
	[switch]$Game,

	[Parameter(ParameterSetName = 'Unreal')]
	[switch]$GameTarget,

	[Parameter(ParameterSetName = 'Unreal')]
	[switch]$NoUBA,

	[Parameter(ParameterSetName = 'Unreal')]
	[ValidateSet('Development', 'Shipping')]
	[string]$GameConfiguration = 'Development',

	[Parameter(ParameterSetName = 'Unreal')]
	[string]$EngineRoot,

	[Parameter(ParameterSetName = 'Unreal')]
	[ValidateRange(1, 120)]
	[int]$TestTimeoutMinutes = 30,

	[Parameter(ParameterSetName = 'Unreal')]
	[switch]$EvidenceOnly,

	[Parameter(Mandatory, ParameterSetName = 'Repository')]
	[switch]$RepoChecksOnly,

	[Parameter(ParameterSetName = 'Repository')]
	[ValidateNotNullOrEmpty()]
	[string]$RepoBase
)

# Step 1: load the modules. `. <path>` ("dot-sourcing") runs a file inside this script's own scope, like
# a textual #include: the functions it defines become callable here. The order doesn't matter, since a
# function is looked up only when it's called. $PSScriptRoot is the folder this script is in (Tools).
foreach ($ModuleName in @('Common', 'Engine', 'Evidence', 'Build', 'Tests'))
{
	$ModulePath = Join-Path $PSScriptRoot "VerifyVestige\$ModuleName.ps1"
	if (-not (Test-Path -LiteralPath $ModulePath -PathType Leaf))
	{
		Write-Output "VERIFY: stopped, module not found: $ModulePath"
		exit 2
	}
	try
	{
		. $ModulePath
	}
	catch
	{
		# Inside catch, $_ is the error record and $_.Exception the .NET exception. A parse error's
		# message spans several lines; -replace (a regex replace) joins them, so VERIFY: stays the last line.
		Write-Output "VERIFY: stopped, could not load module ${ModulePath}: $($_.Exception.Message -replace '\s*\r?\n\s*', ' ')"
		exit 2
	}
}

# Step 2: work out the paths and gather the switches into one record. Functions in the modules get
# what they need as arguments, never by reading these variables directly.
$ProjectRoot = Split-Path -Parent $PSScriptRoot
if ($PSCmdlet.ParameterSetName -eq 'Repository')
{
	if (-not $RepoChecksOnly)
	{
		Write-Output 'VERIFY: stopped, -RepoBase needs -RepoChecksOnly.'
		exit 2
	}
	try
	{
		$Python = Find-DocsPython
		$Arguments = @('-B', (Join-Path $PSScriptRoot 'check_repo.py'), 'all')
		if ($RepoBase)
		{
			$Arguments += "--base=$RepoBase"
		}
		& $Python @Arguments
		$RepoExitCode = $LASTEXITCODE
		if ($RepoExitCode -eq 0)
		{
			Write-Output 'VERIFY: OK, repository checks passed.'
			exit 0
		}
		if ($RepoExitCode -eq 1)
		{
			Write-Output 'VERIFY: FAILED, repository checks found problems.'
			exit 1
		}
		Write-Output "VERIFY: stopped, could not run repository checks (exit code $RepoExitCode)."
		exit 2
	}
	catch
	{
		Write-Output "VERIFY: stopped, could not run repository checks: $($_.Exception.Message)"
		exit 2
	}
}

$Uproject = Join-Path $ProjectRoot 'Vestige.uproject'
$TaskRoot = Join-Path $ProjectRoot "Saved\AgentWork\$Task"
# $PSBoundParameters holds only the switches actually typed, so this tells "-GameConfiguration
# Development" apart from the default value.
$HasGameConfiguration = $PSBoundParameters.ContainsKey('GameConfiguration')
# [bool]$Switch turns a [switch] into a plain true/false, which is what the manifest stores.
$RunParameters = [ordered]@{
	Task = $Task
	Filter = $Filter
	BuildOnly = [bool]$BuildOnly
	Game = [bool]$Game
	GameTarget = [bool]$GameTarget
	NoUBA = [bool]$NoUBA
	GameConfiguration = $GameConfiguration
	EngineRoot = $EngineRoot
	TestTimeoutMinutes = $TestTimeoutMinutes
	EvidenceOnly = [bool]$EvidenceOnly
}
# PowerShell calls functions with spaces between the arguments, no parentheses and no commas:
# `F $a $b` passes two arguments, while `F($a, $b)` would pass one array.
$Gate = New-GateDescription $RunParameters

# Step 3, -EvidenceOnly: a read-only lookup. It fingerprints the inputs, finds the engine and looks for
# an earlier successful run with the same inputs, gates, engine and timeout. It never writes a file or
# starts Unreal, and it ends the script here with `exit`.
if ($EvidenceOnly)
{
	$SwitchProblem = Get-SwitchProblem $RunParameters $HasGameConfiguration -Brief
	if ($SwitchProblem)
	{
		Write-Output "VERIFY: stopped, $SwitchProblem"
		exit 2
	}

	try
	{
		$CurrentFingerprint = Get-InputFingerprint $ProjectRoot
		$ResolvedEngineRoot = Resolve-EngineRoot $EngineRoot $Uproject
		$EngineBuildIdentity = Get-EngineBuildIdentity $ResolvedEngineRoot
		$EvidenceResult = Find-CurrentEvidence `
			$TaskRoot `
			$CurrentFingerprint `
			$Gate `
			$ResolvedEngineRoot `
			$EngineBuildIdentity `
			$RunParameters
		if ($EvidenceResult.Match)
		{
			$MatchedRunDir = Split-Path -Parent $EvidenceResult.Match.Path
			Write-Output "VERIFY: EVIDENCE, current successful run $($EvidenceResult.Match.Data.RunId) matches requested gates and current inputs. Logs: $MatchedRunDir"
			exit 0
		}

		Write-Output "VERIFY: NO CURRENT EVIDENCE, $($EvidenceResult.Reason). Requested gate: $($Gate.Type); input fingerprint: $($CurrentFingerprint.Value)."
		exit 1
	}
	catch
	{
		Write-Output "VERIFY: NO CURRENT EVIDENCE, could not verify current inputs: $($_.Exception.Message)"
		exit 1
	}
}

# Step 4, a real run: give it a unique folder (time plus a GUID, so two runs never share one) and
# start its manifest, the JSON record of the run. [DateTime] and [guid] are .NET types; `::` calls a
# static member, as in C++.
$RunId = "$([DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))_$([guid]::NewGuid().ToString('N'))"
$RunDir = Join-Path $TaskRoot $RunId
$ManifestPath = Join-Path $RunDir 'manifest.json'
$DocsLog = Join-Path $RunDir 'docs-check.log'
$BuildLog = Join-Path $RunDir 'build.log'
$TestLog = Join-Path $RunDir $(if ($Game) { 'game-tests.log' } else { 'tests.log' })
$GameTargetLog = Join-Path $RunDir "game-target-$GameConfiguration.log"
$RunManifest = [ordered]@{
	SchemaVersion = 1
	RunId = $RunId
	Task = $Task
	Status = 'Running'
	Result = 'Running'
	ExitCode = $null
	StartedAtUtc = [DateTime]::UtcNow.ToString('o')
	EndedAtUtc = $null
	Head = Get-CurrentHead $ProjectRoot
	Parameters = $RunParameters
	Gates = $Gate
	Counts = [ordered]@{
		BuildTargetsRun = 0
		TestsRun = 0
		TestsPassed = 0
		TestsFailed = 0
	}
	InputFingerprint = $null
	ResolvedEngineRoot = $null
	Logs = [ordered]@{}
	FailureReason = $null
}
# Assume failure until the end of the try block proves success.
$ExitCode = 1

# Step 5: the run itself. Any step that can't go on throws: Stop-Verify for "couldn't start" (exit 2),
# Fail-Verify for "built or tested and it failed" (exit 1). The catch below turns that into the
# manifest's status and the VERIFY: line, and finally always writes the manifest, like a C++
# try/catch with a scope guard.
try
{
	New-Item -ItemType Directory -Force -Path $TaskRoot | Out-Null
	New-Item -ItemType Directory -Path $RunDir | Out-Null
	Save-RunManifest $RunManifest $ManifestPath

	# The fingerprint taken now is compared with one taken at the end, so a file edited mid-run fails it.
	$RunManifest.InputFingerprint = Get-InputFingerprint $ProjectRoot
	Save-RunManifest $RunManifest $ManifestPath

	# Checked after the manifest exists, so even a run stopped for bad switches leaves a record.
	$SwitchProblem = Get-SwitchProblem $RunParameters $HasGameConfiguration
	if ($SwitchProblem)
	{
		Stop-Verify $SwitchProblem
	}

	$RunManifest.Logs.DocsCheck = Get-RelativeRunPath $RunDir $DocsLog
	Invoke-DocsCheck $ProjectRoot $DocsLog

	$ResolvedEngineRoot = Resolve-EngineRoot $EngineRoot $Uproject
	$RunManifest.ResolvedEngineRoot = $ResolvedEngineRoot
	$RunManifest.EngineBuildIdentity = Get-EngineBuildIdentity $ResolvedEngineRoot
	$BuildBat = Join-Path $ResolvedEngineRoot 'Engine\Build\BatchFiles\Build.bat'
	$EditorCmd = Join-Path $ResolvedEngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
	$EditorExe = Join-Path $ResolvedEngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'

	foreach ($RequiredPath in @($Uproject, $BuildBat, $EditorCmd, $EditorExe))
	{
		if (-not (Test-Path -LiteralPath $RequiredPath))
		{
			Stop-Verify "not found: $RequiredPath"
		}
	}

	# Get-Process lists every process; `| Where-Object { ... }` keeps those for which the block is true, with
	# $_ standing for the current item (like a lambda's parameter). @(...) makes the result an array even
	# when only one or no process matches, so .Count always works.
	$RunningEditors = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -like 'UnrealEditor*' })
	if ($RunningEditors.Count -gt 0)
	{
		Stop-Verify "UnrealEditor is running (process $($RunningEditors[0].Id)). Close it first: a build and a test run can't share the project with an open editor."
	}

	# Named arguments (-Name value) can come in any order. These calls print their own summary lines:
	# nothing assigns their output, so it flows to the console.
	Invoke-TargetBuild -RunManifest $RunManifest -RunDir $RunDir -BuildBat $BuildBat -Uproject $Uproject `
		-Label 'Build' -Target 'VestigeEditor' -Configuration 'Development' -Log $BuildLog -NoUBA:$NoUBA

	# The packaged game's target has no WITH_EDITOR, so it catches editor-only code outside its guard.
	if ($GameTarget)
	{
		Invoke-TargetBuild -RunManifest $RunManifest -RunDir $RunDir -BuildBat $BuildBat -Uproject $Uproject `
			-Label "Game target ($GameConfiguration)" -Target 'Vestige' -Configuration $GameConfiguration -Log $GameTargetLog `
			-NoUBA:$NoUBA
	}
	if ($BuildOnly)
	{
		$RunManifest.Result = 'Build succeeded; tests not run (-BuildOnly)'
	}
	else
	{
		Invoke-AutomationTests -RunManifest $RunManifest -RunDir $RunDir -Uproject $Uproject `
			-EditorCmd $EditorCmd -EditorExe $EditorExe -Filter $Filter -Game ([bool]$Game) `
			-TestLog $TestLog -TimeoutMinutes $TestTimeoutMinutes
	}

	# A pass counts only if nothing it depends on changed while it ran.
	if ((Get-InputFingerprint $ProjectRoot).Value -ne $RunManifest.InputFingerprint.Value)
	{
		Fail-Verify 'verification inputs changed while the run was in progress.'
	}
	if ((Get-EngineBuildIdentity $ResolvedEngineRoot).Value -ne $RunManifest.EngineBuildIdentity.Value)
	{
		Fail-Verify 'the Unreal Engine build identity changed while verification was in progress.'
	}

	$RunManifest.Status = 'Success'
	$ExitCode = 0
}
catch
{
	# The exception's Data dictionary carries the tag Stop-Verify or Fail-Verify put on it. An error
	# with no tag (a bug, a disk error) counts as a failure.
	$CaughtError = $_.Exception
	if ($CaughtError.Data['VerifyStatus'] -eq 'Stopped')
	{
		$RunManifest.Status = 'Stopped'
		$RunManifest.Result = 'Stopped'
		$RunManifest.FailureReason = [string]$CaughtError.Data['VerifyReason']
		$ExitCode = 2
		Write-Output "VERIFY: stopped, $($RunManifest.FailureReason)"
	}
	else
	{
		$RunManifest.Status = 'Failure'
		$RunManifest.Result = 'Failed'
		$RunManifest.FailureReason = $CaughtError.Message
		$ExitCode = 1
		# `if` is an expression in PowerShell, so its result can be assigned, like C++'s ?: operator.
		$FailureSummary = if ($CaughtError.Data['VerifySummary']) { $CaughtError.Data['VerifySummary'] } else { $CaughtError.Message }
		Write-Output "VERIFY: FAILED, $FailureSummary Logs: $RunDir"
	}
}
finally
{
	# Runs whether the try block succeeded or threw. If even the manifest can't be written, the run
	# can't serve as evidence, so it fails.
	$RunManifest.ExitCode = $ExitCode
	$RunManifest.EndedAtUtc = [DateTime]::UtcNow.ToString('o')
	try
	{
		Save-RunManifest $RunManifest $ManifestPath
	}
	catch
	{
		$RunManifest.Status = 'Failure'
		$RunManifest.Result = 'Failed to write final manifest'
		$RunManifest.ExitCode = 1
		$ExitCode = 1
		Write-Output "VERIFY: FAILED, could not write the final evidence manifest: $($_.Exception.Message) Logs: $RunDir"
	}
}

# Step 6: the closing VERIFY: line for a success (failures printed theirs in catch), then the exit code
# that the calling shell sees in its own $LASTEXITCODE.
if ($ExitCode -eq 0)
{
	$GameTargetNote = if ($GameTarget) { " (with game target $GameConfiguration)" } else { '' }
	if ($BuildOnly)
	{
		Write-Output "VERIFY: OK, build succeeded$GameTargetNote, tests not run (-BuildOnly). Logs: $RunDir"
	}
	else
	{
		Write-Output "VERIFY: OK, build succeeded$GameTargetNote and $($RunManifest.Counts.TestsPassed) test(s) passed. Logs: $RunDir"
	}
}

exit $ExitCode
