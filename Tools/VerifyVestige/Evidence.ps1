# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: the evidence a run leaves. Fingerprints the build and test inputs, describes
# the requested gates, writes a run's manifest and finds an earlier successful run that still matches.
# Dot-sourced by Tools\Verify-Vestige.ps1 after Common.ps1; not meant to be run on its own.

# The files a build or test run depends on: the project file, this script and its modules, and the
# source, config, content, plugin and build folders. Documentation is not an input.
function Test-VerificationInputPath([string]$Path)
{
	$NormalizedPath = $Path.Replace('\', '/')
	return ($NormalizedPath -eq 'Vestige.uproject') -or
		($NormalizedPath -eq 'Tools/Verify-Vestige.ps1') -or
		($NormalizedPath -match '^Tools/VerifyVestige/') -or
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

# Runs git and returns its output lines as strings. `&` is the call operator: it runs a program or
# script whose name is in a variable or quoted. `@Arguments` is "splatting": it passes each array item
# as a separate argument, like expanding a parameter pack. `2>$null` discards git's error stream.
# External programs don't throw on failure; their exit code lands in the automatic $LASTEXITCODE.
function Invoke-GitLines([string]$ProjectRoot, [string[]]$Arguments)
{
	$Output = @(& git -C $ProjectRoot @Arguments 2>$null)
	if ($LASTEXITCODE -ne 0)
	{
		throw "git $($Arguments -join ' ') failed while fingerprinting verification inputs."
	}
	return @($Output | ForEach-Object { [string]$_ })
}

# One SHA-256 over the index entries and the working-tree contents of every input path, whether
# committed, staged, unstaged, untracked or ignored.
function Get-InputFingerprint([string]$ProjectRoot)
{
	$HeadPaths = @(Invoke-GitLines $ProjectRoot @('ls-tree', '-r', '--name-only', 'HEAD'))
	$IndexEntries = @(Invoke-GitLines $ProjectRoot @('ls-files', '--stage'))
	$IndexedPaths = @(Invoke-GitLines $ProjectRoot @('ls-files', '--cached'))
	$UntrackedPaths = @(Invoke-GitLines $ProjectRoot @('ls-files', '--others', '--exclude-standard'))
	$IgnoredPaths = @(Invoke-GitLines $ProjectRoot @('ls-files', '--others', '--ignored', '--exclude-standard'))

	# A hashtable used as a set: keys are the input paths, so a path listed twice counts once.
	$RelevantPaths = @{}
	foreach ($Path in @($HeadPaths) + @($IndexedPaths) + @($UntrackedPaths) + @($IgnoredPaths))
	{
		if ((Test-VerificationInputPath $Path) -and -not (Test-GeneratedVerificationPath $Path))
		{
			$RelevantPaths[$Path.Replace('\', '/')] = $true
		}
	}

	# `git ls-files --stage` lines are "<mode> <hash> <stage><TAB><path>"; the staged hash is what makes
	# a staged-but-reverted edit count. `+=` on an array copies it into a new, longer array: fine for
	# a few thousand items, slow for millions.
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

	# One text listing every input in a fixed (case-sensitive) order, then a SHA-256 of that text:
	# the same files with the same contents always give the same fingerprint.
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
			$SubmoduleHead = @(Invoke-GitLines $ProjectRoot @('-C', $FullPath, 'rev-parse', 'HEAD'))[0]
			$CanonicalParts += "worktree:$Path|directory|$SubmoduleHead"
		}
		else
		{
			$CanonicalParts += "worktree:$Path|missing"
		}
	}

	# PowerShell can call any .NET class directly; these are the same calls C# would make.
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

function Get-CurrentHead([string]$ProjectRoot)
{
	# The @(...) matters: a function returning a one-item array hands back the item itself, so without
	# it [0] would index into the hash string and give its first character.
	try
	{
		return @(Invoke-GitLines $ProjectRoot @('rev-parse', 'HEAD'))[0]
	}
	catch
	{
		return $null
	}
}

# The gates a run passes: what was built and which tests ran. Evidence counts only for the same gates.
function New-GateDescription($RunParameters)
{
	# An if/elseif chain used as an expression: its value is the branch that ran.
	$GateType = if ($RunParameters.BuildOnly) { 'BuildOnly' }
		elseif ($RunParameters.Game) { 'GameTests' }
		elseif ($RunParameters.Filter -eq 'Vestige') { 'FullSuite' }
		else { 'FilteredEditorTests' }

	return [ordered]@{
		Type = $GateType
		BuildOnly = $RunParameters.BuildOnly
		Filter = if ($RunParameters.BuildOnly) { $null } else { $RunParameters.Filter }
		Game = $RunParameters.Game
		GameTarget = $RunParameters.GameTarget
		NoUBA = $RunParameters.NoUBA
		GameConfiguration = if ($RunParameters.GameTarget) { $RunParameters.GameConfiguration } else { $null }
	}
}

function Test-GateMatch($EvidenceGate, $RequestedGate)
{
	return ($EvidenceGate.Type -eq $RequestedGate.Type) -and
		([bool]$EvidenceGate.BuildOnly -eq [bool]$RequestedGate.BuildOnly) -and
		($EvidenceGate.Filter -eq $RequestedGate.Filter) -and
		([bool]$EvidenceGate.Game -eq [bool]$RequestedGate.Game) -and
		([bool]$EvidenceGate.GameTarget -eq [bool]$RequestedGate.GameTarget) -and
		([bool]$EvidenceGate.NoUBA -eq [bool]$RequestedGate.NoUBA) -and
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

# Finds the newest successful run under TaskRoot with the same inputs, gates, engine and parameters.
# Returns Match (the manifest's Path and Data) or a Reason naming the closest thing that didn't match.
function Find-CurrentEvidence([string]$TaskRoot, $Fingerprint, $RequestedGate, $EngineRoot, $EngineBuildIdentity, $RequestedParameters)
{
	# Every <run>\manifest.json under the task folder. Only successful runs can be evidence.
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

	# Three nested filters, each kept separately so the "no match" message can say how close it came:
	# same inputs, then also the same gates, then also the same engine build and timeout.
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

	# [pscustomobject]@{...} makes a small object with named fields, like an anonymous struct.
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

# A path inside the run folder, relative and with forward slashes, as the manifest records logs.
function Get-RelativeRunPath([string]$RunDir, [string]$Path)
{
	return $Path.Substring($RunDir.Length).TrimStart('\', '/').Replace('\', '/')
}

# Writes the manifest through a temporary file, so a reader never sees half a record.
function Save-RunManifest($RunManifest, [string]$ManifestPath)
{
	$TemporaryManifest = "$ManifestPath.tmp"
	$Json = ConvertTo-Json -InputObject $RunManifest -Depth 10
	[System.IO.File]::WriteAllText($TemporaryManifest, $Json, [System.Text.UTF8Encoding]::new($false))
	Move-Item -LiteralPath $TemporaryManifest -Destination $ManifestPath -Force
}
