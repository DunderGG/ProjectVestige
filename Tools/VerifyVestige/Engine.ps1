# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: finding the Unreal Engine install and fingerprinting its build.
# Dot-sourced by Tools\Verify-Vestige.ps1 after Common.ps1; not meant to be run on its own.

function Test-EngineRoot([string]$Candidate)
{
	return (-not [string]::IsNullOrWhiteSpace($Candidate)) -and
		(Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Build\BatchFiles\Build.bat'))
}

# Full path without a trailing separator, so evidence from the same engine compares equal.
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

# Finds the engine: -EngineRoot, UE_ROOT, the launcher's install list, the registry, the default folder.
# Returns the normalized folder that contains Engine, or stops the run naming what it tried.
function Resolve-EngineRoot([string]$Explicit, [string]$Uproject)
{
	if ($Explicit)
	{
		if (Test-EngineRoot $Explicit)
		{
			return Get-NormalizedEngineRoot $Explicit
		}
		Stop-Verify "-EngineRoot '$Explicit' has no Engine\Build\BatchFiles\Build.bat. Pass the folder that contains Engine."
	}

	# The engine version comes from the .uproject's EngineAssociation. ConvertFrom-Json turns the JSON
	# text into an object whose fields read like properties. -LiteralPath takes the path as written,
	# with no wildcard meaning for [ or *.
	$Version = '5.8'
	if (Test-Path -LiteralPath $Uproject)
	{
		$Association = (Get-Content -LiteralPath $Uproject -Raw | ConvertFrom-Json).EngineAssociation
		if ($Association -match '^\d+\.\d+$')
		{
			$Version = $Association
		}
	}

	# Every place the engine might be, in the order they're tried, keyed by a description for the
	# error message. $env:NAME reads an environment variable.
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

	# HKCU: and HKLM: are the registry, browsed like drives. -ErrorAction SilentlyContinue makes a
	# missing key give $null instead of an error.
	$Candidates['registry engine list'] = (Get-ItemProperty -Path 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -Name $Version -ErrorAction SilentlyContinue).$Version
	$Candidates['registry install entry'] = (Get-ItemProperty -Path "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version" -Name InstalledDirectory -ErrorAction SilentlyContinue).InstalledDirectory
	$Candidates['default install folder'] = "C:\Program Files\Epic Games\UE_$Version"

	# The first candidate that has Build.bat wins. `return` inside a loop leaves the function.
	foreach ($Source in $Candidates.Keys)
	{
		if (Test-EngineRoot $Candidates[$Source])
		{
			return Get-NormalizedEngineRoot $Candidates[$Source]
		}
		$Tried += "$Source ($(if ($Candidates[$Source]) { $Candidates[$Source] } else { 'not set' }))"
	}
	Stop-Verify "Unreal Engine $Version not found. Tried: $($Tried -join '; '). Pass -EngineRoot <folder that contains Engine> or set UE_ROOT."
}

# A hash of Engine\Build\Build.version, so evidence from another engine build never counts.
function Get-EngineBuildIdentity([string]$Path)
{
	$BuildVersionPath = Join-Path $Path 'Engine\Build\Build.version'
	if (-not (Test-Path -LiteralPath $BuildVersionPath -PathType Leaf))
	{
		Stop-Verify "Engine build identity not found: $BuildVersionPath"
	}

	# -ErrorAction Stop makes a failed read throw, so the catch sees it. Many commands only print a
	# warning-like error and carry on unless told to stop.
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
