# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds every HUD layer into Art/Export/HUD. Rerunnable: the same inputs give identical PNGs.
#   powershell -NoProfile -File Art/HUD/make_hud_layers.ps1 [-OutputDirectory <dir>]
# Sources (all in the repository): Art/HUD/Source/*-Codex.png (AI-made frames) and
# Art/Icons/CompassLocations/Source/*.png (AI-made landmarks). The rest is drawn by the scripts here.
param([string]$OutputDirectory = "")
$root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $root "Art/Export/HUD" }

function Find-Source([string]$Relative)
{
    $dir = $root
    while ($dir)
    {
        $candidate = Join-Path $dir $Relative
        if (Test-Path $candidate) { return $candidate }
        if (Test-Path (Join-Path $dir ".git")) { break }
        $dir = Split-Path $dir -Parent
    }
    throw "Missing source folder $Relative"
}

function Invoke-Part([string]$Name, [string[]]$Arguments)
{
    & powershell -NoProfile -File (Join-Path $PSScriptRoot $Name) @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Name failed with exit code $LASTEXITCODE" }
}

New-Item -ItemType Directory -Force $OutputDirectory | Out-Null
$out = (Resolve-Path $OutputDirectory).Path
$frames = Find-Source "Art/HUD/Source"
$landmarks = Find-Source "Art/Icons/CompassLocations/Source"
Invoke-Part "hud_part_shaded.ps1" @("-Out", $out)
Invoke-Part "hud_part_drawn.ps1" @("-Out", $out)
Invoke-Part "hud_part_ai.ps1" @("-Out", $out, "-FrameDir", $frames, "-LandmarkDir", $landmarks)
Invoke-Part "hud_part_plate.ps1" @("-Out", $out)
