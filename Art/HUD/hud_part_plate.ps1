# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later
# Part of make_hud_layers.ps1: T_HUD_CornerPlate, the green enamel plate for a card's lower left corner (UMG mirrors it for the lower right).
# Drawn here, no source image. 2 texels per layout unit. The plate is 38 x 44 units; it lies in T_HUD_CardFrame's lower left corner,
# inside the rim: frame texture units are rim 6..16 from the texture edge, inner corner radius 35 round (51, 51 up), rivet at (40.65, 29.1 up).
# Outline: a short flat top at the rim, a slanted inner edge, a short upright edge ending square on the bottom rim.
# Light is vertical only, so the mirrored plate shades the same. Write 0.0 and 1.0 in Math calls: an int first argument picks the rounding overload.
param([Parameter(Mandatory)][string]$Out)
Add-Type -AssemblyName System.Drawing
$S = 2.0; $WU = 38.0; $HU = 44.0
$W = [int]($WU * $S); $H = [int]($HU * $S)
$ArcX = 35.0; $ArcY = 9.0; $ArcR = 35.5            # inner rim corner, in plate units (origin: plate top left)
$ScrX = 24.65; $ScrY = 31.5; $ScrR = 4.6          # the frame's own rivet position and radius
$CutAX = 16.0; $CutAY = 0.0; $CutBX = 38.0; $CutBY = 28.0   # the slanted inner edge runs from A to B
$CutLen = [Math]::Sqrt(($CutBX - $CutAX) * ($CutBX - $CutAX) + ($CutBY - $CutAY) * ($CutBY - $CutAY))
function Clamp01([double]$v) { return [Math]::Max(0.0, [Math]::Min(1.0, $v)) }
function Clamp255([double]$v) { return [int][Math]::Max(0.0, [Math]::Min(255.0, $v)) }
function Mix([double]$a, [double]$b, [double]$t) { return $a + ($b - $a) * $t }
function Sd([double]$x, [double]$y) {
    # signed distance to the outline in units (negative inside): small-radius rectangle, cut by the slanted edge (softened by about 3 units) and the card's inner corner arc
    $r = 1.0
    $qx = [Math]::Abs($x - $WU / 2) - ($WU / 2 - $r); $qy = [Math]::Abs($y - $HU / 2) - ($HU / 2 - $r)
    $d = [Math]::Sqrt([Math]::Pow([Math]::Max($qx, 0.0), 2) + [Math]::Pow([Math]::Max($qy, 0.0), 2)) + [Math]::Min([Math]::Max($qx, $qy), 0.0) - $r
    $line = (($x - $CutAX) * ($CutBY - $CutAY) - ($y - $CutAY) * ($CutBX - $CutAX)) / $CutLen
    $k = 3.0; $h = Clamp01 (0.5 + 0.5 * ($line - $d) / $k)    # smooth maximum of the rectangle and the slanted edge
    $d = (Mix $d $line $h) + $k * $h * (1.0 - $h)
    if ($x -lt $ArcX -and $y -gt $ArcY) { $d = [Math]::Max($d, [Math]::Sqrt([Math]::Pow($x - $ArcX, 2) + [Math]::Pow($y - $ArcY, 2)) - $ArcR) }
    return $d
}
$bmp = [Drawing.Bitmap]::new($W, $H, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rnd = [Random]::new(23)
$noise = New-Object 'double[,]' $W, $H
for ($i = 0; $i -lt $W; $i++) { for ($j = 0; $j -lt $H; $j++) { $noise[$i, $j] = $rnd.NextDouble() } }
$clear = [Drawing.Color]::FromArgb(0, 51, 36, 26)   # transparent texels carry the edge ink, so filtering adds no halo
for ($py = 0; $py -lt $H; $py++) { for ($px = 0; $px -lt $W; $px++) {
    $x = ($px + 0.5) / $S; $y = ($py + 0.5) / $S
    $sd = Sd $x $y; $cov = Clamp01 (0.5 - $sd * $S)
    if ($cov -le 0.0) { $bmp.SetPixel($px, $py, $clear); continue }
    $gy = ((Sd $x ($y + 0.4)) - (Sd $x ($y - 0.4)))
    $depth = -$sd
    # base enamel: top lit, slow fall-off downward, a little worn variation
    $t = $y / $HU
    $r = Mix 108 78 $t; $g = Mix 124 92 $t; $b = Mix 78 54 $t
    $n = ($noise[$px, $py] - 0.5) * 6; $blot = [Math]::Sin($x * 0.37) * [Math]::Cos($y * 0.29) * 3
    $r += $n + $blot; $g += $n + $blot; $b += $n + $blot
    # bevel: the lip within 2.2 units of the edge, lit from above only
    if ($depth -lt 2.2) {
        $k = 1.0 - $depth / 2.2
        $f = [Math]::Max(-1.0, [Math]::Min(1.0, -$gy * 1.2)) * $k
        if ($f -gt 0.0) { $r = Mix $r 190 ($f * 0.5); $g = Mix $g 216 ($f * 0.5); $b = Mix $b 170 ($f * 0.5) }
        else { $r = Mix $r 42 (-$f * 0.5); $g = Mix $g 62 (-$f * 0.5); $b = Mix $b 44 (-$f * 0.5) }
    }
    # thin light line just inside the edge, then the dark ink line at the very edge
    if ($depth -gt 0.8 -and $depth -lt 1.8) { $m = 0.75 * (1.0 - [Math]::Abs($depth - 1.3) / 0.5); $m = Clamp01 $m; $r = Mix $r 224 $m; $g = Mix $g 214 $m; $b = Mix $b 160 $m }
    if ($depth -lt 0.9) { $m = 1.0 - $depth / 0.9; $r = Mix $r 51 ($m * 0.9); $g = Mix $g 36 ($m * 0.9); $b = Mix $b 26 ($m * 0.9) }
    $bmp.SetPixel($px, $py, [Drawing.Color]::FromArgb([int]($cov * 255), (Clamp255 $r), (Clamp255 $g), (Clamp255 $b)))
} }
$gr = [Drawing.Graphics]::FromImage($bmp); $gr.SmoothingMode = 'AntiAlias'
# screw: same place and size as the frame's rivet, copper, slot slanted
$cx = $ScrX * $S; $cy = $ScrY * $S; $rr = $ScrR * $S
$gr.FillEllipse([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(70, 33, 22, 12)), $cx - $rr - 1, $cy - $rr + 1.5, 2 * $rr + 2, 2 * $rr + 2)
$path = [Drawing.Drawing2D.GraphicsPath]::new(); $path.AddEllipse($cx - $rr, $cy - $rr, 2 * $rr, 2 * $rr)
$pg = [Drawing.Drawing2D.PathGradientBrush]::new($path); $pg.CenterPoint = [Drawing.PointF]::new($cx - $rr * 0.3, $cy - $rr * 0.35)
$pg.CenterColor = [Drawing.Color]::FromArgb(255, 240, 190, 120); $pg.SurroundColors = @([Drawing.Color]::FromArgb(255, 150, 90, 42))
$gr.FillPath($pg, $path)
$gr.DrawEllipse([Drawing.Pen]::new([Drawing.Color]::FromArgb(255, 51, 36, 26), 1.3), $cx - $rr, $cy - $rr, 2 * $rr, 2 * $rr)
$gr.DrawLine([Drawing.Pen]::new([Drawing.Color]::FromArgb(230, 51, 36, 26), 1.3), $cx - $rr * 0.6, $cy + $rr * 0.35, $cx + $rr * 0.6, $cy - $rr * 0.35)
$gr.Dispose(); $bmp.Save("$Out/T_HUD_CornerPlate.png"); $bmp.Dispose()
