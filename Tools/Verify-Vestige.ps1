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

$MaxLinesShown = 15
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Uproject = Join-Path $ProjectRoot 'Vestige.uproject'
$TaskRoot = Join-Path $ProjectRoot "Saved\AgentWork\$Task"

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

function Test-VerificationInputPath([string]$Path)
{
	$NormalizedPath = $Path.Replace('\', '/')
	return ($NormalizedPath -eq 'Vestige.uproject') -or
		($NormalizedPath -eq 'Tools/Verify-Vestige.ps1') -or
		($NormalizedPath -match '^(Source|Config|Content|Plugins|Build)/')
}

function Test-GeneratedVerificationPath([string]$Path)
{
	$GeneratedDirectoryNames = @('Binaries', 'Intermediate', 'Saved', 'DerivedDataCache', '.git', '.vs')
	$PathParts = $Path.Replace('\', '/').Split('/')
	foreach ($PathPart in $PathParts)
	{
		if ($GeneratedDirectoryNames -contains $PathPart)
		{
			return $true
		}
	}
	return $false
}

function Invoke-GitLines([string[]]$Arguments)
{
	$Output = @(& git -C $ProjectRoot @Arguments 2>$null)
	if ($LASTEXITCODE -ne 0)
	{
		throw "git $($Arguments -join ' ') failed while fingerprinting verification inputs."
	}
	return @($Output | ForEach-Object { [string]$_ })
}

function Get-InputFingerprint
{
	$HeadPaths = @(Invoke-GitLines @('ls-tree', '-r', '--name-only', 'HEAD'))
	$IndexEntries = @(Invoke-GitLines @('ls-files', '--stage'))
	$IndexedPaths = @(Invoke-GitLines @('ls-files', '--cached'))
	$UntrackedPaths = @(Invoke-GitLines @('ls-files', '--others', '--exclude-standard'))
	$IgnoredPaths = @(Invoke-GitLines @('ls-files', '--others', '--ignored', '--exclude-standard'))

	$RelevantPaths = @{}
	foreach ($Path in @($HeadPaths) + @($IndexedPaths) + @($UntrackedPaths) + @($IgnoredPaths))
	{
		if ((Test-VerificationInputPath $Path) -and -not (Test-GeneratedVerificationPath $Path))
		{
			$RelevantPaths[$Path.Replace('\', '/')] = $true
		}
	}

	$RelevantIndexEntries = @()
	foreach ($Entry in $IndexEntries)
	{
		$TabIndex = $Entry.IndexOf("`t")
		if ($TabIndex -ge 0)
		{
			$EntryPath = $Entry.Substring($TabIndex + 1).Replace('\', '/')
			if ((Test-VerificationInputPath $EntryPath) -and -not (Test-GeneratedVerificationPath $EntryPath))
			{
				$RelevantIndexEntries += $Entry
			}
		}
	}

	$CanonicalParts = @()
	$CanonicalParts += 'index:'
	$CanonicalParts += @($RelevantIndexEntries | Sort-Object -CaseSensitive)
	foreach ($Path in @($RelevantPaths.Keys | Sort-Object -CaseSensitive))
	{
		$FullPath = Join-Path $ProjectRoot $Path.Replace('/', '\')
		if (Test-Path -LiteralPath $FullPath -PathType Leaf -ErrorAction Stop)
		{
			$FileHash = (
				Get-FileHash -LiteralPath $FullPath -Algorithm SHA256 -ErrorAction Stop
			).Hash.ToLowerInvariant()
			$CanonicalParts += "worktree:$Path|file|$FileHash"
		}
		elseif (Test-Path -LiteralPath $FullPath -PathType Container -ErrorAction Stop)
		{
			$SubmoduleHead = @(Invoke-GitLines @('-C', $FullPath, 'rev-parse', 'HEAD'))[0]
			$CanonicalParts += "worktree:$Path|directory|$SubmoduleHead"
		}
		else
		{
			$CanonicalParts += "worktree:$Path|missing"
		}
	}

	$Payload = [System.Text.Encoding]::UTF8.GetBytes(($CanonicalParts -join "`n"))
	$Sha256 = [System.Security.Cryptography.SHA256]::Create()
	try
	{
		$Digest = $Sha256.ComputeHash($Payload)
		$Fingerprint = ([System.BitConverter]::ToString($Digest)).Replace('-', '').ToLowerInvariant()
	}
	finally
	{
		$Sha256.Dispose()
	}

	return [ordered]@{
		Algorithm = 'SHA-256'
		Value = $Fingerprint
		InputCount = $RelevantPaths.Count
	}
}

function Get-CurrentHead
{
	try
	{
		return (Invoke-GitLines @('rev-parse', 'HEAD'))[0]
	}
	catch
	{
		return $null
	}
}

function New-GateDescription
{
	$GateType = if ($BuildOnly) { 'BuildOnly' }
		elseif ($Game) { 'GameTests' }
		elseif ($Filter -eq 'Vestige') { 'FullSuite' }
		else { 'FilteredEditorTests' }

	return [ordered]@{
		Type = $GateType
		BuildOnly = [bool]$BuildOnly
		Filter = if ($BuildOnly) { $null } else { $Filter }
		Game = [bool]$Game
		GameTarget = [bool]$GameTarget
		GameConfiguration = if ($GameTarget) { $GameConfiguration } else { $null }
	}
}

function Test-GateMatch($EvidenceGate, $RequestedGate)
{
	return ($EvidenceGate.Type -eq $RequestedGate.Type) -and
		([bool]$EvidenceGate.BuildOnly -eq [bool]$RequestedGate.BuildOnly) -and
		($EvidenceGate.Filter -eq $RequestedGate.Filter) -and
		([bool]$EvidenceGate.Game -eq [bool]$RequestedGate.Game) -and
		([bool]$EvidenceGate.GameTarget -eq [bool]$RequestedGate.GameTarget) -and
		($EvidenceGate.GameConfiguration -eq $RequestedGate.GameConfiguration)
}

function Test-RunParameterMatch($EvidenceParameters, $RequestedParameters, $RequestedGate)
{
	if ($null -eq $EvidenceParameters)
	{
		return $false
	}

	if (-not $RequestedGate.BuildOnly)
	{
		return [int]$EvidenceParameters.TestTimeoutMinutes -eq [int]$RequestedParameters.TestTimeoutMinutes
	}
	return $true
}

function Get-RunParameters
{
	return [ordered]@{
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
}

function Find-CurrentEvidence($Fingerprint, $RequestedGate, $EngineRoot, $EngineBuildIdentity, $RequestedParameters)
{
	$ManifestFiles = @()
	if (Test-Path -LiteralPath $TaskRoot -PathType Container)
	{
		$ManifestFiles = @(Get-ChildItem -LiteralPath $TaskRoot -Directory -ErrorAction SilentlyContinue |
			ForEach-Object { Join-Path $_.FullName 'manifest.json' } |
			Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
	}

	$SuccessfulManifests = @()
	foreach ($ManifestFile in $ManifestFiles)
	{
		try
		{
			$Manifest = Get-Content -LiteralPath $ManifestFile -Raw | ConvertFrom-Json
			if ($Manifest.Status -eq 'Success')
			{
				$SuccessfulManifests += [pscustomobject]@{
					Path = $ManifestFile
					Data = $Manifest
				}
			}
		}
		catch
		{
			# An incomplete or malformed record is not evidence.
		}
	}

	$InputMatches = @()
	$GateMatches = @()
	$ToolchainMatches = @()
	foreach ($Evidence in $SuccessfulManifests)
	{
		$EvidenceFingerprint = $Evidence.Data.InputFingerprint.Value
		if ($EvidenceFingerprint -eq $Fingerprint.Value)
		{
			$InputMatches += $Evidence
			if (Test-GateMatch $Evidence.Data.Gates $RequestedGate)
			{
				$GateMatches += $Evidence
				$EvidenceEngineRoot = [string]$Evidence.Data.ResolvedEngineRoot
				$EvidenceBuildAlgorithm = [string]$Evidence.Data.EngineBuildIdentity.Algorithm
				$EvidenceBuildIdentity = [string]$Evidence.Data.EngineBuildIdentity.Value
				if (($EvidenceEngineRoot -ieq $EngineRoot) -and
					($EvidenceBuildAlgorithm -eq $EngineBuildIdentity.Algorithm) -and
					($EvidenceBuildIdentity -eq $EngineBuildIdentity.Value) -and
					(Test-RunParameterMatch $Evidence.Data.Parameters $RequestedParameters $RequestedGate))
				{
					$ToolchainMatches += $Evidence
				}
			}
		}
	}

	if ($ToolchainMatches.Count -gt 0)
	{
		return [pscustomobject]@{
			Match = ($ToolchainMatches | Sort-Object { $_.Data.StartedAtUtc } -Descending | Select-Object -First 1)
			Reason = $null
		}
	}
	if ($SuccessfulManifests.Count -eq 0)
	{
		return [pscustomobject]@{ Match = $null; Reason = 'no successful prior evidence was found' }
	}
	if ($InputMatches.Count -eq 0)
	{
		return [pscustomobject]@{ Match = $null; Reason = 'prior successful evidence exists, but relevant verification inputs have changed' }
	}
	if ($GateMatches.Count -eq 0)
	{
		return [pscustomobject]@{ Match = $null; Reason = 'prior successful evidence exists for different verification gates' }
	}
	return [pscustomobject]@{ Match = $null; Reason = 'prior successful evidence exists for a different toolchain or run parameters' }
}

function Test-EngineRoot([string]$Candidate)
{
	return (-not [string]::IsNullOrWhiteSpace($Candidate)) -and
		(Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Build\BatchFiles\Build.bat'))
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
			$Installed = (Get-Content -LiteralPath $LauncherList -Raw | ConvertFrom-Json).InstallationList |
				Where-Object { $_.AppName -eq "UE_$Version" } | Select-Object -First 1
			$Candidates['Epic launcher install list'] = $Installed.InstallLocation
		}
		catch
		{
			$Tried += "the Epic launcher install list (unreadable: $LauncherList)"
		}
	}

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

function Get-NormalizedEngineRoot([string]$Path)
{
	$FullPath = [System.IO.Path]::GetFullPath($Path)
	$RootPath = [System.IO.Path]::GetPathRoot($FullPath)
	if ($FullPath.Length -gt $RootPath.Length)
	{
		$FullPath = $FullPath.TrimEnd('\', '/')
	}
	return $FullPath
}

function Get-EngineBuildIdentity([string]$Path)
{
	$BuildVersionPath = Join-Path $Path 'Engine\Build\Build.version'
	if (-not (Test-Path -LiteralPath $BuildVersionPath -PathType Leaf))
	{
		Stop-Verify "Engine build identity not found: $BuildVersionPath"
	}

	try
	{
		$BuildVersionHash = (Get-FileHash -LiteralPath $BuildVersionPath -Algorithm SHA256 -ErrorAction Stop).Hash.ToLowerInvariant()
	}
	catch
	{
		Stop-Verify "Could not read engine build identity '$BuildVersionPath': $($_.Exception.Message)"
	}

	return [ordered]@{
		Algorithm = 'SHA-256'
		Value = $BuildVersionHash
	}
}

function Stop-Verify([string]$Reason)
{
	$Exception = [System.InvalidOperationException]::new($Reason)
	$Exception.Data['VerifyStatus'] = 'Stopped'
	$Exception.Data['VerifyReason'] = $Reason
	throw $Exception
}

function Fail-Verify([string]$Summary)
{
	$Exception = [System.InvalidOperationException]::new($Summary)
	$Exception.Data['VerifyStatus'] = 'Failure'
	$Exception.Data['VerifySummary'] = $Summary
	throw $Exception
}

function Get-RelativeRunPath([string]$Path)
{
	return $Path.Substring($RunDir.Length).TrimStart('\', '/').Replace('\', '/')
}

function Save-RunManifest
{
	$TemporaryManifest = "$ManifestPath.tmp"
	$Json = ConvertTo-Json -InputObject $RunManifest -Depth 10
	[System.IO.File]::WriteAllText($TemporaryManifest, $Json, [System.Text.UTF8Encoding]::new($false))
	Move-Item -LiteralPath $TemporaryManifest -Destination $ManifestPath -Force
}

$Gate = New-GateDescription
if ($EvidenceOnly)
{
	if ($Game -and $Filter -eq 'Vestige')
	{
		Write-Output 'VERIFY: stopped, -Game needs -Filter Vestige.<Area> (for example Vestige.BagInput).'
		exit 2
	}
	if ($PSBoundParameters.ContainsKey('GameConfiguration') -and -not $GameTarget)
	{
		Write-Output 'VERIFY: stopped, -GameConfiguration needs -GameTarget.'
		exit 2
	}

	try
	{
		$CurrentFingerprint = Get-InputFingerprint
		$ResolvedEngineRoot = Get-NormalizedEngineRoot (Resolve-EngineRoot $EngineRoot)
		$EngineBuildIdentity = Get-EngineBuildIdentity $ResolvedEngineRoot
		$EvidenceResult = Find-CurrentEvidence `
			$CurrentFingerprint `
			$Gate `
			$ResolvedEngineRoot `
			$EngineBuildIdentity `
			(Get-RunParameters)
		if ($EvidenceResult.Match)
		{
			$MatchedManifest = $EvidenceResult.Match.Path
			$MatchedRunDir = Split-Path -Parent $MatchedManifest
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
	Head = Get-CurrentHead
	Parameters = Get-RunParameters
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
	Save-RunManifest

	$RunManifest.InputFingerprint = Get-InputFingerprint
	Save-RunManifest

	if ($Game -and $Filter -eq 'Vestige')
	{
		Stop-Verify '-Game needs -Filter Vestige.<Area> (for example Vestige.BagInput): an unfiltered game run would run every editor-suite test in the live game.'
	}
	if ($PSBoundParameters.ContainsKey('GameConfiguration') -and -not $GameTarget)
	{
		Stop-Verify '-GameConfiguration needs -GameTarget.'
	}

	$ResolvedEngineRoot = Resolve-EngineRoot $EngineRoot
	$ResolvedEngineRoot = Get-NormalizedEngineRoot $ResolvedEngineRoot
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

	# Builds one target and prints its summary line, errors and our warnings. Output goes to a file.
	function Invoke-TargetBuild([string]$Label, [string]$Target, [string]$Configuration, [string]$Log)
	{
		$RunManifest.Counts.BuildTargetsRun++
		$RunManifest.Logs[$Label] = Get-RelativeRunPath $Log
		& $BuildBat $Target Win64 $Configuration "-Project=$Uproject" -WaitMutex 2>&1 | Out-File -FilePath $Log -Encoding utf8
		$BuildExitCode = $LASTEXITCODE

		$ResultMatch = Select-String -Path $Log -Pattern '^\s*Result:\s*(\w+)' | Select-Object -Last 1
		$BuildResult = if ($ResultMatch) { $ResultMatch.Matches[0].Groups[1].Value } else { 'Unknown' }
		$Errors = @(Select-String -Path $Log -Pattern '(: (fatal )?error\b|^\s*error:)' | ForEach-Object { $_.Line } | Sort-Object -Unique)
		$OwnWarnings = @(Select-String -Path $Log -Pattern ': warning\b' |
			Where-Object { $_.Line -match 'Source[\\/]Vestige[\\/]' } |
			ForEach-Object { $_.Line } | Sort-Object -Unique)

		Write-Output "${Label}: $BuildResult (exit code $BuildExitCode), $($OwnWarnings.Count) warning(s) in Source\Vestige"
		Write-Lines "$Label errors" $Errors
		Write-Lines 'Warnings in our code' $OwnWarnings

		if (($BuildResult -ne 'Succeeded') -or ($BuildExitCode -ne 0))
		{
			Fail-Verify "the $Target $Configuration build did not succeed."
		}
	}

	$GameTargetNote = if ($GameTarget) { " (with game target $GameConfiguration)" } else { '' }
	Invoke-TargetBuild 'Build' 'VestigeEditor' 'Development' $BuildLog

	# The packaged game's target has no WITH_EDITOR, so it catches editor-only code outside its guard.
	if ($GameTarget)
	{
		Invoke-TargetBuild "Game target ($GameConfiguration)" 'Vestige' $GameConfiguration $GameTargetLog
	}
	if ($BuildOnly)
	{
		$RunManifest.Result = 'Build succeeded; tests not run (-BuildOnly)'
	}
	else
	{
		if ($Game)
		{
			# Keep the user's saves safe by placing the game's Saved folder under this unique run directory.
			$UserDir = Join-Path $RunDir 'user'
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
		$RunManifest.Logs.Tests = Get-RelativeRunPath $TestLog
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
				if ($_.Line -match 'Path=\{([^}]*)\}') { $Matches[1] }
				elseif ($_.Line -match 'Name=\{([^}]*)\}') { $Matches[1] }
				else { $_.Line }
			})
		$Passed = $Completed.Count - $Failed.Count
		$RunManifest.Counts.TestsRun = $Completed.Count
		$RunManifest.Counts.TestsPassed = $Passed
		$RunManifest.Counts.TestsFailed = $Failed.Count
		$FinishedMatch = if (Test-Path -LiteralPath $TestLog) {
			Select-String -Path $TestLog -Pattern 'TEST COMPLETE\. EXIT CODE:\s*(-?\d+)' | Select-Object -Last 1
		}
		$LoggedExitCode = if ($FinishedMatch) { [int]$FinishedMatch.Matches[0].Groups[1].Value } else { $null }
		$ExitDisplay = if ($null -ne $LoggedExitCode) { $LoggedExitCode } else { 'not logged' }

		Write-Output "$TestLabel ($Filter): $($Completed.Count) run, $Passed passed, $($Failed.Count) failed, editor exit code $ExitDisplay"
		Write-Lines 'Failed tests' $FailedNames

		if ($TimedOut)
		{
			Fail-Verify "the tests did not finish within $TestTimeoutMinutes minutes."
		}
		if ($null -eq $LoggedExitCode)
		{
			Fail-Verify 'the test run did not finish normally (no TEST COMPLETE line in the log; the editor probably crashed).'
		}
		if ($Completed.Count -eq 0)
		{
			Fail-Verify 'no test result was logged (does the filter match a test?).'
		}
		if ($Failed.Count -gt 0)
		{
			Fail-Verify "$($Failed.Count) test(s) failed."
		}
		if (($LoggedExitCode -ne 0) -or ($EditorExitCode -ne 0))
		{
			Fail-Verify "the editor ended with exit code $LoggedExitCode (process exit code $EditorExitCode)."
		}

		$RunManifest.Result = "$Passed test(s) passed"
	}

	$FinalFingerprint = Get-InputFingerprint
	if ($FinalFingerprint.Value -ne $RunManifest.InputFingerprint.Value)
	{
		Fail-Verify 'verification inputs changed while the run was in progress.'
	}
	$FinalEngineBuildIdentity = Get-EngineBuildIdentity $ResolvedEngineRoot
	if ($FinalEngineBuildIdentity.Value -ne $RunManifest.EngineBuildIdentity.Value)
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
		if ($CaughtError.Data['VerifySummary'])
		{
			Write-Output "VERIFY: FAILED, $($CaughtError.Data['VerifySummary']) Logs: $RunDir"
		}
		else
		{
			Write-Output "VERIFY: FAILED, $($CaughtError.Message) Logs: $RunDir"
		}
	}
}
finally
{
	$RunManifest.ExitCode = $ExitCode
	$RunManifest.EndedAtUtc = [DateTime]::UtcNow.ToString('o')
	try
	{
		Save-RunManifest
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
	if ($BuildOnly)
	{
		Write-Output "VERIFY: OK, build succeeded$(if ($GameTarget) { " (with game target $GameConfiguration)" } else { '' }), tests not run (-BuildOnly). Logs: $RunDir"
	}
	else
	{
		$GameTargetNote = if ($GameTarget) { " (with game target $GameConfiguration)" } else { '' }
		Write-Output "VERIFY: OK, build succeeded$GameTargetNote and $($RunManifest.Counts.TestsPassed) test(s) passed. Logs: $RunDir"
	}
}

exit $ExitCode
