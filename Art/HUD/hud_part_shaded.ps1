# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later
# Part of make_hud_layers.ps1: the shaded pieces with no AI source. Brass, chrome and parchment colours are sampled
# from the rim profile of Art/HUD/Source/StatusFrame-Codex.png. 9-slice layers are painted at 1 texel = 1 unit, fixed ones at 2x.
param([Parameter(Mandatory)][string]$Out)
Add-Type -AssemblyName System.Drawing
Add-Type -Path (Join-Path $PSScriptRoot "HudShading.cs") -ReferencedAssemblies System.Drawing
function Save-Layer($layer, [string]$name, [int]$ramp = 0)
{
    if ($ramp -gt 0) { $layer.EdgeRamp(1, $ramp) }
    $layer.Save((Join-Path $Out $name))
}
Save-Layer ([Art]::Well(152)) "T_HUD_SlotWell.png"
Save-Layer ([Art]::Selection(176)) "T_HUD_SlotSelection.png" 8
Save-Layer ([Art]::ClockPill(152, 64)) "T_HUD_ClockPill.png"
Save-Layer ([Art]::KeyCap(32, 28)) "T_HUD_KeyCap.png"
Save-Layer ([Art]::MeterTrack(32, 12)) "T_HUD_MeterTrack.png"
Save-Layer ([Art]::MeterFill(32, 12)) "T_HUD_MeterFill.png"
Save-Layer ([Art]::Tab(256, 56)) "T_HUD_Tab.png"
Save-Layer ([Art]::Marker(56, 64)) "T_HUD_Heading.png" 6
