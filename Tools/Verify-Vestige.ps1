# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

<#
.SYNOPSIS
Builds Vestige, runs the requested automation tests and writes revision-specific evidence.

.DESCRIPTION
Run it from PowerShell with the Unreal editor closed. Each verification run gets a unique directory
under Saved\AgentWork\<Task>\, with its logs and a structured manifest. The manifest ties success
to the relevant working-tree and index inputs, not just HEAD.

-EvidenceOnly is a read-only lookup: it never starts Unreal, a build or a test process. It returns
success only when a previous successful run matches the current relevant inputs and requested gates.

The last line starts with VERIFY:. The exit code is 0 for successful verification (or matching
evidence), 1 for failed verification/no matching evidence, and 2 when verification is stopped.

This file holds the switches and the order of the steps. The steps live in modules beside it that
it dot-sources, which count as verification inputs like this file:
  Verify-Vestige.Common.ps1    printing, Stop-Verify (exit 2) and Fail-Verify (exit 1), the switch checks
  Verify-Vestige.Engine.ps1    finding the engine install and hashing its Build.version
  Verify-Vestige.Evidence.ps1  the input fingerprint, the gates, the run manifest and the evidence lookup
  Verify-Vestige.Build.ps1     building one target with Build.bat and summarizing its log
  Verify-Vestige.Tests.ps1     running the editor or game tests and summarizing their log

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

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -Task crops-stage-days

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -EvidenceOnly

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -EvidenceOnly -Game -Filter Vestige.BagInput
#>
[CmdletBinding()]
param(
	[ValidatePattern('^[A-Za-z0-9_-]+$')]
	[string]$Task = 'verify',

	[ValidatePattern('^[A-Za-z0-9_.]+$')]
	[string]$Filter = 'Vestige',

	[switch]$BuildOnly,

	[switch]$Game,

	[switch]$GameTarget,

	[ValidateSet('Development', 'Shipping')]
	[string]$GameConfiguration = 'Development',

	[string]$EngineRoot,

	[ValidateRange(1, 120)]
	[int]$TestTimeoutMinutes = 30,

	[switch]$EvidenceOnly
)

foreach ($ModuleName in @('Common', 'Engine', 'Evidence', 'Build', 'Tests'))
{
	$ModulePath = Join-Path $PSScriptRoot "Verify-Vestige.$ModuleName.ps1"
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
		Write-Output "VERIFY: stopped, could not load module ${ModulePath}: $($_.Exception.Message -replace '\s*\r?\n\s*', ' ')"
		exit 2
	}
}

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Uproject = Join-Path $ProjectRoot 'Vestige.uproject'
$TaskRoot = Join-Path $ProjectRoot "Saved\AgentWork\$Task"
$HasGameConfiguration = $PSBoundParameters.ContainsKey('GameConfiguration')
$RunParameters = [ordered]@{
	Task = $Task
	Filter = $Filter
	BuildOnly = [bool]$BuildOnly
	Game = [bool]$Game
	GameTarget = [bool]$GameTarget
	GameConfiguration = $GameConfiguration
	EngineRoot = $EngineRoot
	TestTimeoutMinutes = $TestTimeoutMinutes
	EvidenceOnly = [bool]$EvidenceOnly
}
$Gate = New-GateDescription $RunParameters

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

$RunId = "$([DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))_$([guid]::NewGuid().ToString('N'))"
$RunDir = Join-Path $TaskRoot $RunId
$ManifestPath = Join-Path $RunDir 'manifest.json'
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
$ExitCode = 1

try
{
	New-Item -ItemType Directory -Force -Path $TaskRoot | Out-Null
	New-Item -ItemType Directory -Path $RunDir | Out-Null
	Save-RunManifest $RunManifest $ManifestPath

	$RunManifest.InputFingerprint = Get-InputFingerprint $ProjectRoot
	Save-RunManifest $RunManifest $ManifestPath

	$SwitchProblem = Get-SwitchProblem $RunParameters $HasGameConfiguration
	if ($SwitchProblem)
	{
		Stop-Verify $SwitchProblem
	}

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

	$RunningEditors = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -like 'UnrealEditor*' })
	if ($RunningEditors.Count -gt 0)
	{
		Stop-Verify "UnrealEditor is running (process $($RunningEditors[0].Id)). Close it first: a build and a test run can't share the project with an open editor."
	}

	Invoke-TargetBuild -RunManifest $RunManifest -RunDir $RunDir -BuildBat $BuildBat -Uproject $Uproject `
		-Label 'Build' -Target 'VestigeEditor' -Configuration 'Development' -Log $BuildLog

	# The packaged game's target has no WITH_EDITOR, so it catches editor-only code outside its guard.
	if ($GameTarget)
	{
		Invoke-TargetBuild -RunManifest $RunManifest -RunDir $RunDir -BuildBat $BuildBat -Uproject $Uproject `
			-Label "Game target ($GameConfiguration)" -Target 'Vestige' -Configuration $GameConfiguration -Log $GameTargetLog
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
		$FailureSummary = if ($CaughtError.Data['VerifySummary']) { $CaughtError.Data['VerifySummary'] } else { $CaughtError.Message }
		Write-Output "VERIFY: FAILED, $FailureSummary Logs: $RunDir"
	}
}
finally
{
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
