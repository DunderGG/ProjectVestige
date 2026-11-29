# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

<#
.SYNOPSIS
Builds the VestigeEditor target and runs the Vestige automation tests, then prints a short summary.

.DESCRIPTION
Run it from PowerShell with the Unreal editor closed. It never edits code or assets: it only builds,
runs the tests and reports. The full logs go to Saved\AgentWork\<Task>\ (Saved\ is ignored by Git),
so a caller reads the summary instead of searching thousands of log lines.

The last line starts with VERIFY: and ends the output. The exit code is 0 only when the build
succeeded and, unless -BuildOnly is given, at least one test ran and none failed.

.PARAMETER Task
A short name for the task, used as the log folder name (letters, digits, - and _).

.PARAMETER Filter
Which tests to run: Vestige for the whole suite, or Vestige.<Area> for one area. With -Game it must name an area (Vestige.BagInput).

.PARAMETER BuildOnly
Build without running the tests.

.PARAMETER Game
Run the tests in an off-screen game (UnrealEditor.exe -game -RenderOffScreen, saves and config in a folder under the log folder)
instead of the editor suite, for the test classes that need a game viewport, a local player and Slate focus (the ClientContext
ones, such as Vestige.BagInput). -Filter must name the area: CQTest's default flags include ClientContext, so an unfiltered run
would run every editor-suite test in the live game. The summary line starts with "Game tests".

.PARAMETER GameTarget
Also build the Vestige game target, the one a packaged game is built from, after the editor. It has no WITH_EDITOR, so it catches
editor-only code (IsDataValid, editor-only data) used outside the guard, which the editor build and the suite can't see. Run it on
every commit that changes C++ (@DunderGG, 2026-11-29); it adds about a minute.

.PARAMETER GameConfiguration
The game target's configuration with -GameTarget: Development (the default) or Shipping, which also leaves out the automation
tests and is built before each milestone play-test.

.PARAMETER EngineRoot
The Unreal Engine install folder (the one that contains Engine). When omitted, the script tries the
UE_ROOT environment variable, then the Epic launcher's install list, then the registry (the engine list, then the install entry), then
C:\Program Files\Epic Games\UE_<version>, where <version> is the project's EngineAssociation.

.PARAMETER TestTimeoutMinutes
Stops the test run after this many minutes and counts it as a failure.

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -Task crops-stage-days

.EXAMPLE
.\Tools\Verify-Vestige.ps1 -GameTarget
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
	[int]$TestTimeoutMinutes = 30
)

$MaxLinesShown = 15
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Uproject = Join-Path $ProjectRoot 'Vestige.uproject'
$LogDir = Join-Path $ProjectRoot "Saved\AgentWork\$Task"
$BuildLog = Join-Path $LogDir 'build.log'
$TestLog = Join-Path $LogDir $(if ($Game) { 'game-tests.log' } else { 'tests.log' })

function Stop-Verify([string]$Reason)
{
	Write-Output "VERIFY: stopped, $Reason"
	exit 2
}

function Write-Lines([string]$Title, $Lines)
{
	$Lines = @($Lines)
	if ($Lines.Count -eq 0)
	{
		return
	}
	Write-Output "${Title}:"
	$Lines | Select-Object -First $MaxLinesShown | ForEach-Object { Write-Output "  $($_.ToString().Trim())" }
	if ($Lines.Count -gt $MaxLinesShown)
	{
		Write-Output "  ... and $($Lines.Count - $MaxLinesShown) more in the log"
	}
}

function Test-EngineRoot([string]$Candidate)
{
	return (-not [string]::IsNullOrWhiteSpace($Candidate)) -and (Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Build\BatchFiles\Build.bat'))
}

# Finds the engine: -EngineRoot, UE_ROOT, the launcher's install list, the registry, the default folder.
function Resolve-EngineRoot([string]$Explicit)
{
	if ($Explicit)
	{
		if (Test-EngineRoot $Explicit)
		{
			return $Explicit
		}
		Stop-Verify "-EngineRoot '$Explicit' has no Engine\Build\BatchFiles\Build.bat. Pass the folder that contains Engine."
	}

	$Version = '5.8'
	if (Test-Path -LiteralPath $Uproject)
	{
		$Association = (Get-Content -LiteralPath $Uproject -Raw | ConvertFrom-Json).EngineAssociation
		if ($Association -match '^\d+\.\d+$')
		{
			$Version = $Association
		}
	}

	$Tried = @()
	$Candidates = [ordered]@{}
	$Candidates['UE_ROOT environment variable'] = $env:UE_ROOT

	$LauncherList = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
	if (Test-Path -LiteralPath $LauncherList)
	{
		try
		{
			$Installed = (Get-Content -LiteralPath $LauncherList -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$Version" } | Select-Object -First 1
			$Candidates['Epic launcher install list'] = $Installed.InstallLocation
		}
		catch
		{
			$Tried += "the Epic launcher install list (unreadable: $LauncherList)"
		}
	}

	# The engine list Windows uses to map an EngineAssociation like "5.8" to a folder (Docs/Setup.md, troubleshooting).
	$Candidates['registry engine list'] = (Get-ItemProperty -Path 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -Name $Version -ErrorAction SilentlyContinue).$Version
	$Candidates['registry install entry'] = (Get-ItemProperty -Path "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version" -Name InstalledDirectory -ErrorAction SilentlyContinue).InstalledDirectory
	$Candidates['default install folder'] = "C:\Program Files\Epic Games\UE_$Version"

	foreach ($Source in $Candidates.Keys)
	{
		if (Test-EngineRoot $Candidates[$Source])
		{
			return $Candidates[$Source]
		}
		$Tried += "$Source ($(if ($Candidates[$Source]) { $Candidates[$Source] } else { 'not set' }))"
	}
	Stop-Verify "Unreal Engine $Version not found. Tried: $($Tried -join '; '). Pass -EngineRoot <folder that contains Engine> or set UE_ROOT."
}

$EngineRoot = Resolve-EngineRoot $EngineRoot
$BuildBat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$EditorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'

$EditorExe = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'

if ($Game -and $Filter -eq 'Vestige')
{
	Stop-Verify '-Game needs -Filter Vestige.<Area> (for example Vestige.BagInput): an unfiltered game run would run every editor-suite test in the live game.'
}
if ($PSBoundParameters.ContainsKey('GameConfiguration') -and -not $GameTarget)
{
	Stop-Verify '-GameConfiguration needs -GameTarget.'
}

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

New-Item -ItemType Directory -Force -Path $LogDir | Out-Null

# Builds one target and prints its summary line, errors and our warnings. Output goes to a file; the summary is all the caller sees.
# Stops the script when the build did not succeed.
function Invoke-TargetBuild([string]$Label, [string]$Target, [string]$Configuration, [string]$Log)
{
	& $BuildBat $Target Win64 $Configuration "-Project=$Uproject" -WaitMutex 2>&1 | Out-File -FilePath $Log -Encoding utf8
	$ExitCode = $LASTEXITCODE

	$ResultMatch = Select-String -Path $Log -Pattern '^\s*Result:\s*(\w+)' | Select-Object -Last 1
	$Result = if ($ResultMatch) { $ResultMatch.Matches[0].Groups[1].Value } else { 'Unknown' }
	$Errors = @(Select-String -Path $Log -Pattern '(: (fatal )?error\b|^\s*error:)' | ForEach-Object { $_.Line } | Sort-Object -Unique)
	$OwnWarnings = @(Select-String -Path $Log -Pattern ': warning\b' | Where-Object { $_.Line -match 'Source[\\/]Vestige[\\/]' } | ForEach-Object { $_.Line } | Sort-Object -Unique)

	Write-Output "${Label}: $Result (exit code $ExitCode), $($OwnWarnings.Count) warning(s) in Source\Vestige"
	Write-Lines "$Label errors" $Errors
	Write-Lines 'Warnings in our code' $OwnWarnings

	if (($Result -ne 'Succeeded') -or ($ExitCode -ne 0))
	{
		Write-Output "VERIFY: FAILED, the $Target $Configuration build did not succeed. Logs: $LogDir"
		exit 1
	}
}

$GameTargetNote = if ($GameTarget) { " (with game target $GameConfiguration)" } else { '' }

Invoke-TargetBuild 'Build' 'VestigeEditor' 'Development' $BuildLog

# The packaged game's target: it has no WITH_EDITOR, so editor-only code outside the guard fails here and not in the editor build.
if ($GameTarget)
{
	Invoke-TargetBuild "Game target ($GameConfiguration)" 'Vestige' $GameConfiguration (Join-Path $LogDir "game-target-$GameConfiguration.log")
}
if ($BuildOnly)
{
	Write-Output "VERIFY: OK, build succeeded$GameTargetNote, tests not run (-BuildOnly). Logs: $LogDir"
	exit 0
}

# Tests. The editor writes its own log; its console is hidden so nothing floods the caller.
if (Test-Path -LiteralPath $TestLog)
{
	Remove-Item -LiteralPath $TestLog
}
if ($Game)
{
	# An off-screen game on the farm map. -userdir moves the whole Saved folder under the log folder, so the user's saves are never touched.
	$UserDir = Join-Path $LogDir 'user'
	$TestArguments = "`"$Uproject`" /Game/Maps/L_Farm -game -RenderOffScreen -nosound -unattended -nopause -nosplash -userdir=`"$UserDir`" -ExecCmds=`"Automation RunTests $Filter; Quit`" -testexit=`"Automation Test Queue Empty`" -abslog=`"$TestLog`""
	$TestExecutable = $EditorExe
	$TestLabel = 'Game tests'
}
else
{
	$TestArguments = "`"$Uproject`" -ExecCmds=`"Automation RunTests $Filter; Quit`" -unattended -nopause -nullrhi -nosplash -testexit=`"Automation Test Queue Empty`" -abslog=`"$TestLog`""
	$TestExecutable = $EditorCmd
	$TestLabel = 'Tests'
}
$TestProcess = Start-Process -FilePath $TestExecutable -ArgumentList $TestArguments -PassThru -WindowStyle Hidden
$null = $TestProcess.Handle
$TimedOut = $false
if (-not $TestProcess.WaitForExit($TestTimeoutMinutes * 60 * 1000))
{
	$TimedOut = $true
	Stop-Process -Id $TestProcess.Id -Force
}

$EditorExitCode = if ($TimedOut) { $null } else { $TestProcess.ExitCode }
$Completed = @()
if (Test-Path -LiteralPath $TestLog)
{
	$Completed = @(Select-String -Path $TestLog -Pattern 'Test Completed\. Result=\{(\w+)\}')
}
$Failed = @($Completed | Where-Object { $_.Matches[0].Groups[1].Value -ne 'Success' })
$FailedNames = @($Failed | ForEach-Object {
		if ($_.Line -match 'Path=\{([^}]*)\}') { $Matches[1] } elseif ($_.Line -match 'Name=\{([^}]*)\}') { $Matches[1] } else { $_.Line }
	})
$Passed = $Completed.Count - $Failed.Count
$FinishedMatch = if (Test-Path -LiteralPath $TestLog) { Select-String -Path $TestLog -Pattern 'TEST COMPLETE\. EXIT CODE:\s*(-?\d+)' | Select-Object -Last 1 }
$LoggedExitCode = if ($FinishedMatch) { [int]$FinishedMatch.Matches[0].Groups[1].Value } else { $null }
$ExitDisplay = if ($null -ne $LoggedExitCode) { $LoggedExitCode } else { 'not logged' }

Write-Output "$TestLabel ($Filter): $($Completed.Count) run, $Passed passed, $($Failed.Count) failed, editor exit code $ExitDisplay"
Write-Lines 'Failed tests' $FailedNames

if ($TimedOut)
{
	Write-Output "VERIFY: FAILED, the tests did not finish within $TestTimeoutMinutes minutes. Logs: $LogDir"
	exit 1
}
if ($null -eq $LoggedExitCode)
{
	Write-Output "VERIFY: FAILED, the test run did not finish normally (no TEST COMPLETE line in the log; the editor probably crashed). Logs: $LogDir"
	exit 1
}
if ($Completed.Count -eq 0)
{
	Write-Output "VERIFY: FAILED, no test result was logged (does the filter match a test?). Logs: $LogDir"
	exit 1
}
if ($Failed.Count -gt 0)
{
	Write-Output "VERIFY: FAILED, $($Failed.Count) test(s) failed. Logs: $LogDir"
	exit 1
}

if (($LoggedExitCode -ne 0) -or ($EditorExitCode -ne 0))
{
	Write-Output "VERIFY: FAILED, the editor ended with exit code $LoggedExitCode (process exit code $EditorExitCode). Logs: $LogDir"
	exit 1
}

Write-Output "VERIFY: OK, build succeeded$GameTargetNote and $Passed test(s) passed. Logs: $LogDir"
exit 0
