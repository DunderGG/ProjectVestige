# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: running the automation tests, in the editor (UnrealEditor-Cmd, no renderer) or
# with -Game in an off-screen game on L_Farm, and reading the results from the test log.
# Dot-sourced by Tools\Verify-Vestige.ps1 after Common.ps1 and Evidence.ps1; not meant to be run on its own.

# Returns the executable, its arguments and the summary label for an editor or a game test run.
function Get-TestLaunch
{
	param(
		[string]$RunDir,
		[string]$Uproject,
		[string]$EditorCmd,
		[string]$EditorExe,
		[string]$Filter,
		[bool]$Game,
		[string]$TestLog
	)

	if ($Game)
	{
		# Keep the user's saves safe by placing the game's Saved folder under this unique run directory.
		$UserDir = Join-Path $RunDir 'user'
		return [pscustomobject]@{
			Executable = $EditorExe
			Arguments = "`"$Uproject`" /Game/Maps/L_Farm -game -RenderOffScreen -nosound -unattended -nopause -nosplash -userdir=`"$UserDir`" -ExecCmds=`"Automation RunTests $Filter; Quit`" -testexit=`"Automation Test Queue Empty`" -abslog=`"$TestLog`""
			Label = 'Game tests'
		}
	}
	return [pscustomobject]@{
		Executable = $EditorCmd
		Arguments = "`"$Uproject`" -ExecCmds=`"Automation RunTests $Filter; Quit`" -unattended -nopause -nullrhi -nosplash -testexit=`"Automation Test Queue Empty`" -abslog=`"$TestLog`""
		Label = 'Tests'
	}
}

# Runs the tests matching Filter, prints the counts and failed tests, and records them in the manifest.
# Fails the run on a timeout, a crash, no results, a failed test or a nonzero exit code.
function Invoke-AutomationTests
{
	param(
		$RunManifest,
		[string]$RunDir,
		[string]$Uproject,
		[string]$EditorCmd,
		[string]$EditorExe,
		[string]$Filter,
		[bool]$Game,
		[string]$TestLog,
		[int]$TimeoutMinutes
	)

	$Launch = Get-TestLaunch -RunDir $RunDir -Uproject $Uproject -EditorCmd $EditorCmd -EditorExe $EditorExe `
		-Filter $Filter -Game $Game -TestLog $TestLog
	$RunManifest.Logs.Tests = Get-RelativeRunPath $RunDir $TestLog
	# Start-Process starts the editor in the background (-PassThru returns its process object) instead of
	# waiting, so the script can give up after the timeout. Its output goes to the log given by -abslog,
	# not to this console.
	$TestProcess = Start-Process -FilePath $Launch.Executable -ArgumentList $Launch.Arguments -PassThru -WindowStyle Hidden
	# Reading the handle keeps it open, so ExitCode is still available after the process ends.
	$null = $TestProcess.Handle
	$TimedOut = $false
	if (-not $TestProcess.WaitForExit($TimeoutMinutes * 60 * 1000))
	{
		$TimedOut = $true
		Stop-Process -Id $TestProcess.Id -Force
	}

	# Read the results from the log: every test logs "Test Completed. Result={Success}" (or another
	# result), and a clean finish logs "TEST COMPLETE. EXIT CODE: <n>". No such line means a crash.
	$EditorExitCode = if ($TimedOut) { $null } else { $TestProcess.ExitCode }
	$Completed = @()
	if (Test-Path -LiteralPath $TestLog)
	{
		$Completed = @(Select-String -Path $TestLog -Pattern 'Test Completed\. Result=\{(\w+)\}')
	}
	$Failed = @($Completed | Where-Object { $_.Matches[0].Groups[1].Value -ne 'Success' })
	# After a successful -match, the automatic $Matches holds the groups; $Matches[1] is the first ( ).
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

	Write-Output "$($Launch.Label) ($Filter): $($Completed.Count) run, $Passed passed, $($Failed.Count) failed, editor exit code $ExitDisplay"
	Write-Lines 'Failed tests' $FailedNames

	# The checks run from the most basic (did it finish at all?) to the most specific, so the message
	# names the first thing that went wrong.
	if ($TimedOut)
	{
		Fail-Verify "the tests did not finish within $TimeoutMinutes minutes."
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
