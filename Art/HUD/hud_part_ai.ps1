# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later
# Part of make_hud_layers.ps1: frames, lamps and compass panorama from the AI-made sources.
# The sources are only cut, cleaned, recoloured and assembled here; nothing is painted over by hand.
param([Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$FrameDir, [Parameter(Mandatory)][string]$LandmarkDir)
Add-Type -AssemblyName System.Drawing
Add-Type -Path (Join-Path $PSScriptRoot "HudCut.cs") -ReferencedAssemblies System.Drawing

$st = [Drawing.Bitmap]::FromFile((Join-Path $FrameDir "StatusFrame-Codex.png"))
# Card frame: the source rim profile swept round a rounded rectangle (outer radius 45 units), rivets copied back.
$sheet = [AiArt]::CardFrame($st, 448, 192, 6, 0.42, 45)
[AiArt]::Shadow($sheet, 0.55, 3, 2).Save((Join-Path $Out "T_HUD_CardFrame.png"))
# Lamp: the status frame's own holder, scaled to match the card's rim, glass recoloured to the shared lit tube.
$sc = 0.695
$so = [AiArt]::Resize($st, [int]($st.Width * $sc), [int]($st.Height * $sc), [Drawing.Rectangle]::new(0, 0, $st.Width, $st.Height))
$bz = $null; $gl = $null; $cp = $null
[AiArt]::Lamp($so, [int](8 * $sc), [int](70 * $sc), [int](54 * $sc), [int](218 * $sc), [ref]$bz, [ref]$gl, [ref]$cp)
$gl = [AiArt3]::EdgeRamp($gl, 1, 6); $cp = [AiArt3]::EdgeRamp($cp, 1, 6)
$bz.Save((Join-Path $Out "T_HUD_FrameLampBezel.png")); $gl.Save((Join-Path $Out "T_HUD_FrameLampGlow.png")); $cp.Save((Join-Path $Out "T_HUD_FrameLamp.png"))

# Compass and hotbar frames are used at their exact size with the tubes painted lit. The compass outer rim gets a light
# warm grade; the hotbar's four rivets are painted out with its own enamel (the tab and slots cover them).
$pill = $null
foreach ($p in @(@("CompassFrame", 828, 132, @(20, 48, 46, 116), "T_HUD_PillFrame"), @("HotbarFrame", 828, 128, @(18, 40, 46, 104), "T_HUD_HotbarFrame")))
{
    $b = [Drawing.Bitmap]::FromFile((Join-Path $FrameDir ($p[0] + "-Codex.png")))
    if ($p[0] -eq "HotbarFrame") { $b = [AiArt2]::PaintOut($b, @(@(60.5, 30.5), @(60.5, 110.5), @(($b.Width - 60.5), 30.5), @(($b.Width - 60.5), 110.5)), 11, 34) } else { $b = [AiArt2]::WarmRim($b, 16, 0.7) }
    $bl = $p[3]; $br = @(($b.Width - $bl[2]), $bl[1], ($b.Width - $bl[0]), $bl[3])
    $c = [AiArt2]::LitPill($b, $bl, $br)
    $r = [AiArt]::Resize($c, 816, ($p[2] - 12), [Drawing.Rectangle]::new(0, 0, $c.Width, $c.Height))
    $canvas = [Drawing.Bitmap]::new($p[1], $p[2], [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($canvas); $g.DrawImage($r, 6, 6); $g.Dispose()
    $final = [AiArt]::Shadow($canvas, 0.55, 3, 2)
    $final.Save((Join-Path $Out ($p[4] + ".png")))
    if ($p[0] -eq "CompassFrame") { $pill = $final }
}

# Compass end covers, cut from the compass frame's own enamel at the window's exact place (x 64 to 100 and 728 to 764,
# y 25 to 107 in the 828x132 texture) with only an alpha ramp, so they cannot show a colour step. Drawn 1:1 where cut.
[AiArt3]::CoverCut($pill, 64, 25, 36, 82, $true).Save((Join-Path $Out "T_HUD_CompassFadeLeft.png"))
[AiArt3]::CoverCut($pill, 728, 25, 36, 82, $false).Save((Join-Path $Out "T_HUD_CompassFadeRight.png"))

# ===== Panorama 2048 x 88. U = bearing / 360 + 0.5 (VestigeCompassWidget: StripLeft = MarkerX - (ViewBearing / 360 + 0.5) * StripWidth),
# so north is the middle and south the seam. Bearings follow Docs/Spoilers/Region.md, "Seen from the farm". =====
$pan = [Drawing.Bitmap]::new(2048, 88, [Drawing.Imaging.PixelFormat]::Format32bppArgb); $g = [Drawing.Graphics]::FromImage($pan)
$g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
function X($bearing) { 1024 + $bearing * 2048 / 360.0 }
function Ridge($base, $amp, $cyc, $ph) { $l = [Collections.Generic.List[Drawing.PointF]]::new(); for ($x = 0; $x -le 2048; $x += 8) { $l.Add([Drawing.PointF]::new($x, $base - $amp[0] * [Math]::Sin([Math]::PI * 2 * $cyc[0] * $x / 2048 + $ph) - $amp[1] * [Math]::Sin([Math]::PI * 2 * $cyc[1] * $x / 2048))) }; $l.ToArray() }
function FillRidge($pts, $argb) { $p = [Collections.Generic.List[Drawing.PointF]]::new(); foreach ($q in $pts) { $p.Add($q) }; $p.Add([Drawing.PointF]::new(2048, 88)); $p.Add([Drawing.PointF]::new(0, 88)); $g.FillPolygon([Drawing.SolidBrush]::new($argb), $p.ToArray()) }
function Place([string]$file, [double]$bearing, [double]$h, [int]$dark, [int]$light, [double]$alpha, [bool]$flip = $false, [double]$dx = 0, [double]$by = 82, [double]$hatch = 0.3)
{
    $b = [Drawing.Bitmap]::FromFile((Join-Path $LandmarkDir $file)); $c = [AiArt3]::CropAlpha($b, 24)
    $w = [int]($c.Width * $h / $c.Height); $small = [AiArt]::Resize($c, $w, [int]$h, [Drawing.Rectangle]::new(0, 0, $c.Width, $c.Height))
    if ($by - $h -lt 1) { throw "Landmark $file at $bearing is cut off at the top (base $by, height $h)" }
    $t = [AiArt4]::Tone($small, 1.5, -0.02, $dark, $light, $alpha, $hatch)
    if ($flip) { $t.RotateFlip('RotateNoneFlipX') }
    foreach ($o in @(0, 2048, -2048)) { $g.DrawImage($t, [single]((X $bearing) + $dx + $o - $w / 2), [single]($by - $h), [single]$w, [single]$h) }
}
$farD = 0x9A8260; $farL = 0xEAD6AC; $midD = 0x5E4630; $midL = 0xEDD8AC; $nearD = 0x45321F; $nearL = 0xEFDBB2
FillRidge (Ridge 60 @(5, 3) @(4, 9) 0.4) ([Drawing.Color]::FromArgb(70, 160, 130, 90))
Place "Compass_city_skyline.png" 180 50 $farD $farL 0.62 $false 0 80 0.15
Place "Compass_mountains.png" -42 70 $farD $farL 0.85 $false 0 82 0.2
Place "Compass_mountains.png" 40 78 $farD $farL 0.85 $true 0 82 0.2
Place "Compass_mountains.png" -16 78 $farD $farL 0.85 $false 0 82 0.2
Place "Compass_mountains.png" 14 80 $farD $farL 0.85 $true 0 82 0.2
Place "Compass_dam.png" 0 28 $midD $midL 0.9 $false 0 78 0.15
FillRidge (Ridge 74 @(2.6, 1.6) @(7, 13) 1.0) ([Drawing.Color]::FromArgb(140, 190, 160, 112))
foreach ($q in @(@(20, 56), @(33, 72), @(62, 76), @(74, 60))) { Place "Compass_pylon_line.png" $q[0] $q[1] $midD $midL 0.95 $false 0 80 0.3 }
Place "Compass_farmstead_ruin.png" 47 54 $nearD $nearL 1.0 $false 0 81 0.3
Place "Compass_settlement.png" 90 70 $midD $midL 1.0 $false 0 81 0.3
Place "Compass_solar_field.png" 135 46 $nearD $nearL 1.0 $false 0 81 0.3
Place "Compass_farmstead_ruin.png" 225 50 $nearD $nearL 1.0 $true 0 81 0.3
$hx = X 292.5; $hill = [Collections.Generic.List[Drawing.PointF]]::new()
for ($k = -70; $k -le 70; $k += 7) { $hill.Add([Drawing.PointF]::new($hx + $k, 82 - 9 * [Math]::Exp(-($k * $k) / 1500.0))) }
$hill.Add([Drawing.PointF]::new($hx + 70, 88)); $hill.Add([Drawing.PointF]::new($hx - 70, 88))
$g.FillPolygon([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(230, 206, 178, 128)), $hill.ToArray())
Place "Compass_broadcast_tower.png" 292.5 72 $nearD $nearL 1.0 $false 0 76 0.3
$gp = Ridge 81 @(2.2, 1.2) @(7, 13) 0.2
FillRidge $gp ([Drawing.Color]::FromArgb(255, 218, 190, 142))
$g.DrawLines([Drawing.Pen]::new([Drawing.Color]::FromArgb(230, 80, 58, 38), 1.6), [Drawing.PointF[]]$gp)
$rnd = [Random]::new(5); foreach ($i in 0..120) { $x = $rnd.Next(0, 2048); $y = 83 + $rnd.Next(0, 4); $g.DrawLine([Drawing.Pen]::new([Drawing.Color]::FromArgb(110, 110, 84, 56), 1.0), $x, $y, ($x + $rnd.Next(5, 14)), ($y - 0.4)) }
$g.Dispose(); for ($y = 0; $y -lt 88; $y++) { $pan.SetPixel(2047, $y, $pan.GetPixel(0, $y)) }
$pan.Save((Join-Path $Out "T_HUD_Horizon.png"))
