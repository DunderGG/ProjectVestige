# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

# Verify-Vestige module: building one target with the engine's Build.bat.
# Dot-sourced by Verify-Vestige.ps1 after Verify-Vestige.Common.ps1 and Verify-Vestige.Evidence.ps1; not meant to be run on its own.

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
		[string]$Log
	)

	$RunManifest.Counts.BuildTargetsRun++
	$RunManifest.Logs[$Label] = Get-RelativeRunPath $RunDir $Log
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
