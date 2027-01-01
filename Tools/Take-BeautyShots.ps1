# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

<#
.SYNOPSIS
Takes the devlog's beauty-pass screenshots: an off-screen game run that visits each spot in a shot list.

.DESCRIPTION
Run it from PowerShell in the project folder with the Unreal editor closed. It starts the game off-screen
as Docs\CodingGuidelines.md section 13 shows ("Checking the game off-screen"), in a temporary -userdir
under Saved\AgentWork\beauty-shots\run-<stamp> so your own Saved\ is never touched, and runs
Tools\BeautyShots\drive_shots.py in it. The driver reads Tools\BeautyShots\shots.json and, for each shot,
sets the day and the time, moves the farmer, turns the view and takes `HighResShot 1` (1920x1080, no HUD).

Pictures and captions go to Saved\AgentWork\beauty-shots\<yyyy-MM-dd>\ as <date>-<slug>.png and .txt.
-Inbox also copies them to the devlog repository's inbox (Docs/AgentWorkflow.md, "The devlog screenshot"); it
never commits or pushes. Run it once per milestone, before the play-test.

The last line starts with BEAUTY:. Exit codes: 0 every shot was taken, 1 the run failed or a shot is missing,
2 stopped before starting (the editor is running, or the engine, the shot list or the devlog folder is missing).

.PARAMETER ShotList
The shot list. The default is Tools\BeautyShots\shots.json.

.PARAMETER Inbox
Also copy the pictures and captions to -InboxFolder.

.PARAMETER InboxFolder
The devlog inbox, C:\Projects\vestige-devlog\inbox by default.

.PARAMETER EngineRoot
The Unreal Engine install folder. When omitted it is found as Verify-Vestige.ps1 finds it.

.PARAMETER TimeoutMinutes
Kills the game after this many minutes and counts the run as failed.

.EXAMPLE
.\Tools\Take-BeautyShots.ps1

.EXAMPLE
.\Tools\Take-BeautyShots.ps1 -Inbox
#>

[CmdletBinding()]
param(
	[string]$ShotList,
	[switch]$Inbox,
	[string]$InboxFolder = 'C:\Projects\vestige-devlog\inbox',
	[string]$EngineRoot,
	[int]$TimeoutMinutes = 8
)

$ErrorActionPreference = 'Stop'

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Uproject = Join-Path $ProjectRoot 'Vestige.uproject'
$Driver = Join-Path $PSScriptRoot 'BeautyShots\drive_shots.py'
if (-not $ShotList)
{
	$ShotList = Join-Path $PSScriptRoot 'BeautyShots\shots.json'
}

. (Join-Path $PSScriptRoot 'VerifyVestige\Common.ps1')
. (Join-Path $PSScriptRoot 'VerifyVestige\Engine.ps1')

function Stop-Beauty([string]$Reason)
{
	Write-Output "BEAUTY: stopped. $Reason"
	exit 2
}

function Fail-Beauty([string]$Reason)
{
	Write-Output "BEAUTY: failed. $Reason"
	exit 1
}

# Without this check a devlog clone under another name would go unnoticed: the copy below creates the inbox.
if ($Inbox)
{
	$DevlogFolder = Split-Path -Parent $InboxFolder
	if ($DevlogFolder -and -not (Test-Path -LiteralPath $DevlogFolder -PathType Container))
	{
		Stop-Beauty "Devlog folder not found: $DevlogFolder. If it is still called VestigeDevlog on this PC, rename it to vestige-devlog, or pass -InboxFolder."
	}
}

if (-not (Test-Path -LiteralPath $ShotList -PathType Leaf))
{
	Stop-Beauty "Shot list not found: $ShotList"
}

$RunningEditors = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -like 'UnrealEditor*' })
if ($RunningEditors.Count -gt 0)
{
	Stop-Beauty "UnrealEditor is running (process $($RunningEditors[0].Id)). Close it first: the game can't share the project with an open editor."
}

try
{
	$ResolvedEngineRoot = Resolve-EngineRoot $EngineRoot $Uproject
}
catch
{
	Stop-Beauty $_.Exception.Message
}
$EditorExe = Join-Path $ResolvedEngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'

# Python for the shot list's checks and captions: the engine's own first (it ships Python 3.11,
# and the game run needs its PythonScriptPlugin anyway), else one on PATH.
$Python = $null
$EnginePython = Join-Path $ResolvedEngineRoot 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
if (Test-Path -LiteralPath $EnginePython -PathType Leaf)
{
	$Python = $EnginePython
}
else
{
	try
	{
		$Python = Find-DocsPython
	}
	catch
	{
		# Find-DocsPython stops the run when no usable Python is on PATH; the message below says so.
		$Python = $null
	}
}
if (-not $Python)
{
	Stop-Beauty "No Python found: put Python 3.9 or later on PATH, or use an engine install with its Python3 folder."
}

# The check the game's driver makes too, run first so a typo in the list costs seconds, not a game start.
$ShotListChecker = Join-Path $PSScriptRoot 'BeautyShots\shot_list.py'
# Under "Stop", Windows PowerShell 5.1 turns a native command's stderr text into a terminating error, so the
# message is read with "Continue".
$ErrorActionPreference = 'Continue'
$CheckOutput = & $Python -I $ShotListChecker check $ShotList 2>&1 | ForEach-Object { "$_" }
$CheckExit = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($CheckExit -ne 0)
{
	Stop-Beauty "The shot list is not valid: $($CheckOutput -join ' ')"
}
$Shots = @((Get-Content -LiteralPath $ShotList -Raw | ConvertFrom-Json).shots)

$Stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Date = Get-Date -Format 'yyyy-MM-dd'
$WorkRoot = Join-Path $ProjectRoot 'Saved\AgentWork\beauty-shots'
$RunFolder = Join-Path $WorkRoot "run-$Stamp"
$OutFolder = Join-Path $WorkRoot $Date
$GameLog = Join-Path $RunFolder 'game.log'
New-Item -ItemType Directory -Force -Path (Join-Path $RunFolder 'user'), $OutFolder | Out-Null

# One quoted argument string: Start-Process joins an array with spaces without quoting, and the
# -ExecCmds value holds spaces and commas.
$GameArguments = @(
	"`"$Uproject`"", '/Game/Maps/L_Farm', '-game', '-RenderOffScreen', '-nosound', '-unattended', '-nopause', '-nosplash',
	"-userdir=`"$(Join-Path $RunFolder 'user')`"", "-abslog=`"$GameLog`"",
	'-ForceRes', '-ResX=1920', '-ResY=1080', '-EnablePlugins=PythonScriptPlugin',
	"-ExecCmds=`"r.SetRes 1920x1080w,py $Driver`""
) -join ' '

function Write-DriverErrors
{
	if (Test-Path -LiteralPath $GameLog)
	{
		$Errors = @(Select-String -LiteralPath $GameLog -Pattern 'BEAUTY: (step \d+ failed|could not start)' | ForEach-Object { $_.Line })
		# Out-Host prints without becoming part of the return value.
		Write-Lines 'Driver errors' $Errors | Out-Host
		return $Errors.Count
	}
	return 0
}

# The driver reads the list's path from the environment; it is cleared afterwards so it doesn't stay set
# in the caller's PowerShell session.
$env:BEAUTY_SHOTS_LIST = (Resolve-Path -LiteralPath $ShotList).Path
Write-Output "Run folder: $RunFolder"
try
{
	$Game = Start-Process -FilePath $EditorExe -ArgumentList $GameArguments -PassThru
	$Quit = $Game.WaitForExit($TimeoutMinutes * 60 * 1000)
}
finally
{
	Remove-Item Env:\BEAUTY_SHOTS_LIST -ErrorAction SilentlyContinue
}
if (-not $Quit)
{
	Stop-Process -Id $Game.Id -Force
	$null = Write-DriverErrors
	Fail-Beauty "The game did not quit within $TimeoutMinutes minutes and was killed. Log: $GameLog"
}

if (-not (Test-Path -LiteralPath $GameLog))
{
	Fail-Beauty "The game wrote no log: $GameLog"
}

if ((Write-DriverErrors) -gt 0)
{
	Fail-Beauty "The driver stopped early. Log: $GameLog"
}

# The driver logs one "BEAUTY: shot <slug>" line per shot, in the order the screenshots were written.
$Taken = @(Select-String -LiteralPath $GameLog -Pattern 'BEAUTY: shot (\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
$Pictures = @(Get-ChildItem -LiteralPath (Join-Path $RunFolder 'user\Saved\Screenshots\WindowsEditor') -Filter '*.png' -File -ErrorAction SilentlyContinue |
	Sort-Object LastWriteTime, Name)
if ($Taken.Count -ne $Shots.Count -or $Pictures.Count -ne $Taken.Count)
{
	Fail-Beauty "Expected $($Shots.Count) shots, the driver took $($Taken.Count) and $($Pictures.Count) pictures were written. Log: $GameLog"
}

# The captions come from shot_list.caption_text, the function the unit test checks.
# Python's error output must not stop the script under 'Stop' in Windows PowerShell 5.1, as with the check above.
$ErrorActionPreference = 'Continue'
$CaptionOutput = & $Python -I $ShotListChecker captions $ShotList $OutFolder $Date 2>&1 | ForEach-Object { "$_" }
$CaptionExitCode = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($CaptionExitCode -ne 0)
{
	Fail-Beauty "Writing the captions failed: $($CaptionOutput -join ' ')"
}

if ($Inbox)
{
	New-Item -ItemType Directory -Force -Path $InboxFolder | Out-Null
}

for ($Index = 0; $Index -lt $Taken.Count; $Index++)
{
	$Slug = $Taken[$Index]
	$Name = "$Date-$Slug"
	$Png = Join-Path $OutFolder "$Name.png"
	$Caption = Join-Path $OutFolder "$Name.txt"
	Copy-Item -LiteralPath $Pictures[$Index].FullName -Destination $Png -Force

	if ($Inbox)
	{
		Copy-Item -LiteralPath $Png, $Caption -Destination $InboxFolder -Force
	}
	Write-Output "  $Png"
}

$InboxNote = if ($Inbox) { " and copied to $InboxFolder" } else { '' }
Write-Output "BEAUTY: $($Taken.Count) shots in $OutFolder$InboxNote"
exit 0
