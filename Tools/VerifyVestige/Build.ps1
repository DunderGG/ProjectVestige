# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: building one target with the engine's Build.bat.
# Dot-sourced by Tools\Verify-Vestige.ps1 after Common.ps1 and Evidence.ps1; not meant to be run on its own.

# Builds one target and prints its summary line, errors and our warnings. Output goes to a file.
# Records the build and its log in the run's manifest; fails the run when the build doesn't succeed.
function Invoke-TargetBuild
{
	param(
		$RunManifest,
		[string]$RunDir,
		[string]$BuildBat,
		[string]$Uproject,
		[string]$Label,
		[string]$Target,
		[string]$Configuration,
		[string]$Log,
		[switch]$NoUBA
	)

	# $RunManifest is a hashtable, which is passed like a pointer: the caller sees these changes to its
	# contents (assigning a new hashtable to $RunManifest here would not reach the caller).
	$RunManifest.Counts.BuildTargetsRun++
	$RunManifest.Logs[$Label] = Get-RelativeRunPath $RunDir $Log
	# Run Build.bat (& is the call operator). `2>&1` merges its error stream into its normal output, and
	# Out-File writes all of it to the log instead of the console. $LASTEXITCODE then holds Build.bat's
	# exit code, and must be read straight away, before another program replaces it.
	$BuildArguments = @($Target, 'Win64', $Configuration, "-Project=$Uproject", '-WaitMutex')
	if ($NoUBA)
	{
		# Only disable detouring when the caller opts in; UBA's storage and session servers remain active.
		$BuildArguments += '-NoUBA'
	}
	& $BuildBat @BuildArguments 2>&1 | Out-File -FilePath $Log -Encoding utf8
	$BuildExitCode = $LASTEXITCODE

	# Select-String is grep: it returns the log lines matching a regex, each with its match groups.
	# UnrealBuildTool ends with "Result: Succeeded" or "Result: Failed". Only warnings in
	# Source\Vestige count, since the engine's own aren't ours to fix.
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
