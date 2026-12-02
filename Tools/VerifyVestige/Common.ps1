# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: printing, the two ways a run ends early, and the switch checks.
# Dot-sourced by Tools\Verify-Vestige.ps1; not meant to be run on its own.

# Prints a title and up to MaxShown lines, then how many more are in the log.
function Write-Lines([string]$Title, $Lines, [int]$MaxShown = 15)
{
	$Lines = @($Lines)
	if ($Lines.Count -eq 0)
	{
		return
	}
	Write-Output "${Title}:"
	$Lines | Select-Object -First $MaxShown | ForEach-Object { Write-Output "  $($_.ToString().Trim())" }
	if ($Lines.Count -gt $MaxShown)
	{
		Write-Output "  ... and $($Lines.Count - $MaxShown) more in the log"
	}
}

# Ends the run as stopped (exit code 2): the run couldn't start, for example no engine or an open editor.
function Stop-Verify([string]$Reason)
{
	$Exception = [System.InvalidOperationException]::new($Reason)
	$Exception.Data['VerifyStatus'] = 'Stopped'
	$Exception.Data['VerifyReason'] = $Reason
	throw $Exception
}

# Ends the run as failed (exit code 1): a build or a test didn't pass.
function Fail-Verify([string]$Summary)
{
	$Exception = [System.InvalidOperationException]::new($Summary)
	$Exception.Data['VerifyStatus'] = 'Failure'
	$Exception.Data['VerifySummary'] = $Summary
	throw $Exception
}

# Returns why the switches can't be combined, or $null. -Brief gives the shorter text -EvidenceOnly prints.
function Get-SwitchProblem($RunParameters, [bool]$HasGameConfiguration, [switch]$Brief)
{
	if ($RunParameters.Game -and $RunParameters.Filter -eq 'Vestige')
	{
		if ($Brief)
		{
			return '-Game needs -Filter Vestige.<Area> (for example Vestige.BagInput).'
		}
		return '-Game needs -Filter Vestige.<Area> (for example Vestige.BagInput): an unfiltered game run would run every editor-suite test in the live game.'
	}
	if ($HasGameConfiguration -and -not $RunParameters.GameTarget)
	{
		return '-GameConfiguration needs -GameTarget.'
	}
	return $null
}
