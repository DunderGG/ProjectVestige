# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

param([string]$PreviewDirectory = "", [switch]$HorizonOnly)

Add-Type -AssemblyName System.Drawing
$root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$output = Join-Path $root "Art/Export/HUD"
New-Item -ItemType Directory -Force $output | Out-Null

function New-HudCanvas([int]$Width, [int]$Height, [single]$Scale = 1)
{
    $script:bitmap = [Drawing.Bitmap]::new($Width, $Height, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $script:graphics = [Drawing.Graphics]::FromImage($script:bitmap)
    $script:graphics.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $script:graphics.Clear([Drawing.Color]::Transparent)
    if ($Scale -ne 1)
    {
        $script:graphics.ScaleTransform($Scale, $Scale)
    }
}

function Get-HudColor([string]$Hex, [int]$Alpha = 255)
{
    return [Drawing.Color]::FromArgb($Alpha, [Convert]::ToInt32($Hex.Substring(0,2),16), [Convert]::ToInt32($Hex.Substring(2,2),16), [Convert]::ToInt32($Hex.Substring(4,2),16))
}

function Fill-HudPolygon([string]$Color, [single[]]$Coordinates, [int]$Alpha = 255)
{
    $points = for ($index = 0; $index -lt $Coordinates.Length; $index += 2)
    {
        [Drawing.PointF]::new($Coordinates[$index], $Coordinates[$index + 1])
    }
    $brush = [Drawing.SolidBrush]::new((Get-HudColor $Color $Alpha))
    $script:graphics.FillPolygon($brush, [Drawing.PointF[]]$points)
    $brush.Dispose()
}

function Save-HudCanvas([string]$Name)
{
    $script:graphics.Dispose()
    $script:bitmap.Save((Join-Path $output $Name), [Drawing.Imaging.ImageFormat]::Png)
    $script:bitmap.Dispose()
}

# Keep the panorama periodic at the 0/360-degree seam. North is at the centre.
New-HudCanvas 1024 128
$distantRidge = [Collections.Generic.List[single]]::new()
for ($x = -2; $x -le 1026; $x += 2)
{
    $angle = 2 * [Math]::PI * ($x / 1024 - 0.5)
    $height = 40 + 9 * [Math]::Cos(2 * $angle + 0.35) + 5 * [Math]::Cos(7 * $angle) + 2 * [Math]::Cos(12 * $angle)
    $distantRidge.Add([single]$x)
    $distantRidge.Add([single]$height)
}
$distantRidge.Add(1026)
$distantRidge.Add(128)
$distantRidge.Add(-2)
$distantRidge.Add(128)
Fill-HudPolygon "C1AD95" $distantRidge.ToArray()
for ($layer = 0; $layer -lt 3; $layer++)
{
    $coordinates = [Collections.Generic.List[single]]::new()
    for ($x = -2; $x -le 1026; $x += 2)
    {
        $angle = 2 * [Math]::PI * ($x / 1024 - 0.5)
        $height = switch ($layer)
        {
            0 { 53 + 14 * [Math]::Cos(2 * $angle) + 8 * [Math]::Cos(5 * $angle) + 5 * [Math]::Cos(9 * $angle) + 2 * [Math]::Cos(14 * $angle) }
            1 { 79 + 7 * [Math]::Cos(3 * $angle) + 5 * [Math]::Cos(8 * $angle) + 2 * [Math]::Cos(13 * $angle) }
            2 { 103 + 4 * [Math]::Cos(4 * $angle) + 2 * [Math]::Cos(10 * $angle) }
        }
        $coordinates.Add([single]$x)
        $coordinates.Add([single]$height)
    }
    $coordinates.Add(1026)
    $coordinates.Add(128)
    $coordinates.Add(-2)
    $coordinates.Add(128)
    $colors = @("A78D76", "806A55", "5C4B3D")
    Fill-HudPolygon $colors[$layer] $coordinates.ToArray()
}
# Keep the existing regional landmarks inside the terrain silhouette. These are
# landscape details rather than movable destination markers.
Fill-HudPolygon "B5A38A" @(492,91,493,67,499,61,506,64,511,56,518,60,524,57,531,65,534,91)
Fill-HudPolygon "D2BE9D" @(496,78,500,67,506,72,511,63,516,70,523,63,529,74,529,78)
Fill-HudPolygon "574333" @(307,108,313,71,317,52,324,52,329,72,334,108,328,108,321,64,313,108)
Fill-HudPolygon "574333" @(315,47,325,47,326,52,314,52)
Fill-HudPolygon "A78D76" @(314,89,327,76,330,79,314,94)
Fill-HudPolygon "574333" @(741,107,741,88,750,88,750,80,759,80,759,107)
Fill-HudPolygon "76634E" @(761,107,763,72,772,72,774,107)
Fill-HudPolygon "574333" @(759,73,760,67,773,67,776,73,773,78,762,78)
Fill-HudPolygon "574333" @(780,107,781,62,787,62,790,107)
Fill-HudPolygon "76634E" @(792,107,792,85,803,85,803,107)
Fill-HudPolygon "806A55" @(738,88,747,84,750,88,741,92)
Fill-HudPolygon "806A55" @(780,67,786,63,789,67,783,71)
for ($panel = 0; $panel -lt 8; $panel++)
{
    $panelX = 866 + 9 * $panel
    Fill-HudPolygon "574333" @($panelX,108,($panelX+3),91,($panelX+10),91,($panelX+8),108)
    Fill-HudPolygon "B5A38A" @(($panelX+3),94,($panelX+8),94,($panelX+7),97,($panelX+2),97)
}
# Repeat the skyline at both ends so the southern seam remains continuous.
Fill-HudPolygon "76634E" @(-5,101,-5,67,5,67,5,101)
Fill-HudPolygon "76634E" @(1019,101,1019,67,1029,67,1029,101)
foreach ($cityOffset in @(9, 21))
{
    $cityHeight = 61 + ($cityOffset % 5) * 4
    foreach ($cityX in @($cityOffset, (1024-6-$cityOffset)))
    {
        Fill-HudPolygon "76634E" @($cityX,101,$cityX,$cityHeight,($cityX+6),$cityHeight,($cityX+6),101)
        Fill-HudPolygon "A78D76" @(($cityX+2),($cityHeight+4),($cityX+4),($cityHeight+4),($cityX+4),($cityHeight+8),($cityX+2),($cityHeight+8))
    }
}
# Keep the wrap sample identical so filtering cannot reveal an alpha fringe.
for ($y = 0; $y -lt $script:bitmap.Height; $y++)
{
    $script:bitmap.SetPixel(($script:bitmap.Width-1), $y, $script:bitmap.GetPixel(0, $y))
}
Save-HudCanvas "T_HUD_Horizon.png"
if ($HorizonOnly) { return }

New-HudCanvas 384 256 2
Fill-HudPolygon "8D775F" @(6,106,24,94,38,91,57,83,73,87,89,78,108,83,124,80,141,86,155,90,176,98,186,106,158,116,31,116)
Fill-HudPolygon "B99B73" @(17,106,36,98,56,93,76,91,96,96,112,93,132,97,153,100,177,108,145,116,41,116)
Fill-HudPolygon "C6A77D" @(23,101,51,96,69,98,95,101,117,99,140,104,161,110,140,112,51,111)
Fill-HudPolygon "D3AE79" @(46,93,46,57,80,43,112,55,112,93,80,101)
Fill-HudPolygon "A48763" @(80,54,112,55,112,93,80,101)
Fill-HudPolygon "B99B73" @(48,60,78,47,78,98,69,96,69,59)
Fill-HudPolygon "937652" @(81,58,84,59,84,98,81,99)
Fill-HudPolygon "8B704E" @(105,58,108,58,108,94,105,95)
Fill-HudPolygon "574C41" @(39,59,77,31,119,51,113,60,80,44,47,65)
Fill-HudPolygon "76634E" @(45,57,77,34,82,43,50,63)
Fill-HudPolygon "594A37" @(43,59,78,39,113,55,111,59,80,47,49,66)
Fill-HudPolygon "9A7F5E" @(53,53,76,38,80,40,57,56)
Fill-HudPolygon "80694F" @(82,43,111,56,110,58,82,46)
Fill-HudPolygon "5C5141" @(60,98,60,73,73,69,73,100)
Fill-HudPolygon "473B2D" @(62,74,70,72,70,98,62,100)
Fill-HudPolygon "8D775F" @(59,71,74,67,76,70,60,76)
Fill-HudPolygon "B99B73" @(64,76,69,75,69,83,64,84)
Fill-HudPolygon "715638" @(64,79,69,79,69,82,64,82)
Fill-HudPolygon "67563E" @(49,69,49,59,60,55,60,66)
Fill-HudPolygon "E0C18C" @(51,61,58,58,58,64,51,66)
Fill-HudPolygon "8F714E" @(51,62,58,62,58,63,51,64)
Fill-HudPolygon "67563E" @(90,69,90,59,101,61,101,71)
Fill-HudPolygon "E0C18C" @(93,62,99,63,99,68,93,67)
Fill-HudPolygon "8F714E" @(93,64,99,65,99,66,93,65)
Fill-HudPolygon "74573E" @(98,47,98,32,107,34,107,50)
Fill-HudPolygon "493B2B" @(96,31,109,32,109,35,96,34)
Fill-HudPolygon "8D775F" @(117,95,119,85,129,79,138,84,139,98)
Fill-HudPolygon "B99B73" @(119,90,129,83,136,87,135,91)
Fill-HudPolygon "8D775F" @(32,101,34,92,41,86,49,91,52,103)
Fill-HudPolygon "A48763" @(35,96,41,90,47,94,46,98)
Fill-HudPolygon "D3AE79" @(42,105,63,101,76,104,76,106,52,108)
Fill-HudPolygon "8B704E" @(47,104,65,103,71,105,54,106)
Fill-HudPolygon "D3AE79" @(116,105,137,101,153,107,148,109,128,107)
Fill-HudPolygon "987A55" @(126,104,137,103,144,106,132,105)
for ($row = 0; $row -lt 7; $row++)
{
    $left = 112 + 7 * $row
    Fill-HudPolygon "82694C" @($left,101,($left+2),99,($left+25),108,($left+22),110)
    Fill-HudPolygon "C9AA78" @(($left+4),102,($left+5),101,($left+10),103,($left+9),104)
}
for ($row = 0; $row -lt 5; $row++)
{
    $rakeY = 103 + 2 * $row
    Fill-HudPolygon "E0B877" @(($rakeY+1),$rakeY,($rakeY+17),($rakeY+5),($rakeY+16),($rakeY+6),($rakeY),($rakeY+2))
}
Save-HudCanvas "T_HUD_FarmVignette.png"

New-HudCanvas 96 64 2
Fill-HudPolygon "503F2C" @(3,3,45,3,24,30)
Fill-HudPolygon "F4CA78" @(8,5,40,5,24,25)
Fill-HudPolygon "AB7941" @(18,7,30,7,24,17)
Save-HudCanvas "T_HUD_Heading.png"

New-HudCanvas 96 96 2
$glowPath = [Drawing.Drawing2D.GraphicsPath]::new()
$glowPath.AddEllipse(1, 1, 46, 46)
$glowBrush = [Drawing.Drawing2D.PathGradientBrush]::new($glowPath)
$glowBrush.CenterColor = Get-HudColor "FFB94D" 210
$glowBrush.SurroundColors = @((Get-HudColor "FFB94D" 0))
$script:graphics.FillPath($glowBrush, $glowPath)
$glowBrush.Dispose()
$glowPath.Dispose()
$lightBrush = [Drawing.SolidBrush]::new((Get-HudColor "D79B42"))
$script:graphics.FillEllipse($lightBrush, 13, 13, 22, 22)
$lightBrush.Dispose()
$lightBrush = [Drawing.SolidBrush]::new((Get-HudColor "FFE4A0"))
$script:graphics.FillEllipse($lightBrush, 18, 15, 11, 9)
$lightBrush.Dispose()
Save-HudCanvas "T_HUD_AmberLight.png"

# The lamp hardware and its state glow are separate so a dormant state keeps a
# visible dark lens without implying that the state is active.
New-HudCanvas 96 192 2
Fill-HudPolygon "49392C" @(15,5,33,5,41,13,41,83,33,91,15,91,7,83,7,13)
Fill-HudPolygon "B78B50" @(17,8,31,8,38,15,38,81,31,88,17,88,10,81,10,15)
Fill-HudPolygon "443426" @(18,11,30,11,35,16,35,80,30,85,18,85,13,80,13,16)
Fill-HudPolygon "3B3027" @(20,15,28,15,31,19,31,77,28,81,20,81,17,77,17,19)
Fill-HudPolygon "5A4735" @(19,20,21,18,22,24,22,70,20,75,19,71)
Fill-HudPolygon "59452F" @(27,19,29,22,29,74,27,77)
Fill-HudPolygon "82633E" @(8,13,12,16,12,80,8,83)
Fill-HudPolygon "82633E" @(34,13,40,13,40,17,36,17,36,79,40,79,40,83,34,83)
Fill-HudPolygon "C59655" @(19,12,21,12,21,14,19,14)
Fill-HudPolygon "C59655" @(27,82,29,82,29,84,27,84)
Save-HudCanvas "T_HUD_FrameLampBezel.png"

New-HudCanvas 96 192 2
$lampGlowPath = [Drawing.Drawing2D.GraphicsPath]::new()
$lampGlowPath.AddArc(12, 10, 10, 10, 180, 90)
$lampGlowPath.AddArc(26, 10, 10, 10, 270, 90)
$lampGlowPath.AddArc(26, 76, 10, 10, 0, 90)
$lampGlowPath.AddArc(12, 76, 10, 10, 90, 90)
$lampGlowPath.CloseFigure()
$lampGlow = [Drawing.Drawing2D.PathGradientBrush]::new($lampGlowPath)
$lampGlow.CenterColor = Get-HudColor "FFB94D" 92
$lampGlow.SurroundColors = @((Get-HudColor "FFB94D" 0))
$script:graphics.FillPath($lampGlow, $lampGlowPath)
$lampGlow.Dispose()
$lampGlowPath.Dispose()
$lampLens = [Drawing.Drawing2D.GraphicsPath]::new()
$lampLens.AddArc(17, 15, 10, 10, 180, 90)
$lampLens.AddArc(21, 15, 10, 10, 270, 90)
$lampLens.AddArc(21, 71, 10, 10, 0, 90)
$lampLens.AddArc(17, 71, 10, 10, 90, 90)
$lampLens.CloseFigure()
$lensBrush = [Drawing.Drawing2D.PathGradientBrush]::new($lampLens)
$lensBrush.CenterColor = Get-HudColor "FFE5A1" 255
$lensBrush.SurroundColors = @((Get-HudColor "E79133" 238))
$script:graphics.FillPath($lensBrush, $lampLens)
$lensBrush.Dispose()
$lampLens.Dispose()
Fill-HudPolygon "FFF5D4" @(19,22,21,18,22,22,22,68,20,73,19,69)
Save-HudCanvas "T_HUD_FrameLampGlow.png"

# Keep the assembled texture for existing references; new stateful uses layer
# the bezel and glow exports independently.
$bezelImage = [Drawing.Image]::FromFile((Join-Path $output "T_HUD_FrameLampBezel.png"))
$glowImage = [Drawing.Image]::FromFile((Join-Path $output "T_HUD_FrameLampGlow.png"))
New-HudCanvas $bezelImage.Width $bezelImage.Height
$script:graphics.DrawImageUnscaled($bezelImage, 0, 0)
$script:graphics.DrawImageUnscaled($glowImage, 0, 0)
$bezelImage.Dispose()
$glowImage.Dispose()
Save-HudCanvas "T_HUD_FrameLamp.png"

function Fill-HudRoundRect([string]$Color, [int]$X, [int]$Y, [int]$Width, [int]$Height, [int]$Radius)
{
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $diameter = 2 * $Radius
    $path.AddArc($X, $Y, $diameter, $diameter, 180, 90)
    $path.AddArc(($X+$Width-$diameter), $Y, $diameter, $diameter, 270, 90)
    $path.AddArc(($X+$Width-$diameter), ($Y+$Height-$diameter), $diameter, $diameter, 0, 90)
    $path.AddArc($X, ($Y+$Height-$diameter), $diameter, $diameter, 90, 90)
    $path.CloseFigure()
    $brush = [Drawing.SolidBrush]::new((Get-HudColor $Color))
    $script:graphics.FillPath($brush, $path)
    $brush.Dispose()
    $path.Dispose()
}

# Plain rails and a plain centre allow the frame edges to be preserved by nine-slicing.
foreach ($frame in @(@("Compass",1024,128), @("Hotbar",768,128), @("Status",768,432)))
{
    $frameWidth = [int]$frame[1]
    $frameHeight = [int]$frame[2]
    New-HudCanvas $frameWidth $frameHeight
    Fill-HudRoundRect "49392C" 1 1 ($frameWidth-2) ($frameHeight-2) 28
    Fill-HudRoundRect "B78B50" 4 4 ($frameWidth-8) ($frameHeight-8) 25
    Fill-HudRoundRect "E0B877" 7 7 ($frameWidth-14) ($frameHeight-14) 22
    Fill-HudRoundRect "70553A" 11 11 ($frameWidth-22) ($frameHeight-22) 19
    Fill-HudRoundRect "E6D1A8" 15 15 ($frameWidth-30) ($frameHeight-30) 16
    Fill-HudRoundRect "F1E2C3" 18 18 ($frameWidth-36) ($frameHeight-36) 13
    $rivetBrush = [Drawing.SolidBrush]::new((Get-HudColor "82633E"))
    foreach ($rivetX in @(30, ($frameWidth-38)))
    {
        foreach ($rivetY in @(26, ($frameHeight-34)))
        {
            $script:graphics.FillEllipse($rivetBrush, $rivetX, $rivetY, 8, 8)
        }
    }
    $rivetBrush.Dispose()
    Save-HudCanvas ("T_HUD_" + $frame[0] + "Frame.png")
}

if ($PreviewDirectory)
{
    New-Item -ItemType Directory -Force $PreviewDirectory | Out-Null
    foreach ($resolution in @(@(1280,800), @(1920,1080)))
    {
        $width = $resolution[0]
        $height = $resolution[1]
        foreach ($statusState in @("Normal", "ZeroStamina"))
        {
        New-HudCanvas $width $height
        $script:graphics.Clear((Get-HudColor "635C4B"))
        $script:graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $script:graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $margin = [int]($width * 0.01875)
        $cardWidth = [int]($width / 4)
        $cardHeight = [int]($height / 4)
        $bottom = $height - $margin - $cardHeight
        function Draw-HudPreview([string]$Name, [int]$X, [int]$Y, [int]$W, [int]$H)
        {
            $source = [Drawing.Image]::FromFile((Join-Path $output $Name))
            $script:graphics.DrawImage($source, $X, $Y, $W, $H)
            $source.Dispose()
        }
        function Draw-HudFrame([string]$Name, [int]$X, [int]$Y, [int]$W, [int]$H)
        {
            $source = [Drawing.Image]::FromFile((Join-Path $output $Name))
            $slice = 44
            $edge = [int]($width / 80)
            $sourceX = @(0, $slice, ($source.Width-$slice), $source.Width)
            $sourceY = @(0, $slice, ($source.Height-$slice), $source.Height)
            $targetX = @($X, ($X+$edge), ($X+$W-$edge), ($X+$W))
            $targetY = @($Y, ($Y+$edge), ($Y+$H-$edge), ($Y+$H))
            for ($row = 0; $row -lt 3; $row++)
            {
                for ($column = 0; $column -lt 3; $column++)
                {
                    $sourceRect = [Drawing.Rectangle]::new($sourceX[$column], $sourceY[$row], ($sourceX[$column+1]-$sourceX[$column]), ($sourceY[$row+1]-$sourceY[$row]))
                    $targetRect = [Drawing.Rectangle]::new($targetX[$column], $targetY[$row], ($targetX[$column+1]-$targetX[$column]), ($targetY[$row+1]-$targetY[$row]))
                    $script:graphics.DrawImage($source, $targetRect, $sourceRect, [Drawing.GraphicsUnit]::Pixel)
                }
            }
            $source.Dispose()
        }
        function Draw-HudText([string]$Text, [int]$X, [int]$Y, [int]$W, [int]$H)
        {
            $font = [Drawing.Font]::new("Segoe UI", [single]($width / 80), [Drawing.FontStyle]::Regular, [Drawing.GraphicsUnit]::Pixel)
            $ink = [Drawing.SolidBrush]::new((Get-HudColor "403124"))
            $rect = [Drawing.RectangleF]::new($X, $Y, $W, $H)
            $script:graphics.DrawString($Text, $font, $ink, $rect)
            $ink.Dispose()
            $font.Dispose()
        }
        function Draw-HudLamp([int]$X, [int]$Y, [int]$W, [int]$H, [bool]$IsLit)
        {
            Draw-HudPreview "T_HUD_FrameLampBezel.png" $X $Y $W $H
            if ($IsLit)
            {
                Draw-HudPreview "T_HUD_FrameLampGlow.png" $X $Y $W $H
            }
        }
        Draw-HudFrame "T_HUD_StatusFrame.png" $margin $bottom $cardWidth $cardHeight
        $lampWidth = [int]($height*(36.0/1080.0))
        $lampHeight = [int]($height*(92.0/1080.0))
        $lampEdgeInset = [int]($height*(56.0/1080.0))
        $statusLampX = $margin + [int]($height*(12.0/1080.0))
        $statusLampY = $bottom + [int](($cardHeight-$lampHeight)/2)
        Draw-HudLamp $statusLampX $statusLampY $lampWidth $lampHeight ($statusState -eq "ZeroStamina")
        $right = $width-$margin-$cardWidth
        Draw-HudFrame "T_HUD_StatusFrame.png" $right $bottom $cardWidth $cardHeight
        $targetLampX = $right + $cardWidth - [int]($height*(12.0/1080.0)) - $lampWidth
        Draw-HudLamp $targetLampX $statusLampY $lampWidth $lampHeight $true
        $inset = [int]($width / 80)
        $statusTextInset = $lampEdgeInset
        $statusTextWidth = $cardWidth - $statusTextInset - $inset
        $targetTextWidth = $cardWidth - $inset - $lampEdgeInset
        Draw-HudText "Spring, Day 28   21:30" ($margin+$statusTextInset) ($bottom+$inset) $statusTextWidth ([int]($cardHeight*0.3))
        if ($statusState -eq "ZeroStamina")
        {
            Draw-HudText "No stamina  0" ($margin+$statusTextInset) ($bottom+[int]($cardHeight*0.32)) $statusTextWidth ([int]($cardHeight*0.25))
        }
        else
        {
            Draw-HudText "Stamina  100" ($margin+$statusTextInset) ($bottom+[int]($cardHeight*0.32)) $statusTextWidth ([int]($cardHeight*0.25))
        }
        Draw-HudText "Coins  1,250" ($margin+$statusTextInset) ($bottom+[int]($cardHeight*0.57)) $statusTextWidth ([int]($cardHeight*0.25))
        Draw-HudText "A very long crop name" ($right+$inset) ($bottom+$inset) $targetTextWidth ([int]($cardHeight*0.25))
        Draw-HudText "Growth 2/3 - No growth tonight, needs 1 more watered night." ($right+$inset) ($bottom+[int]($cardHeight*0.30)) $targetTextWidth ([int]($cardHeight*0.65))
        $previewScale = $width / 1280.0
        $vignetteWidth = [int][Math]::Round(112 * $previewScale)
        $vignetteHeight = [int][Math]::Round($vignetteWidth * (2.0 / 3.0))
        $vignetteInset = [int][Math]::Round(12 * $previewScale)
        $vignetteX = $margin + $cardWidth - $vignetteInset - $vignetteWidth
        $vignetteY = $bottom + $cardHeight - $vignetteInset - $vignetteHeight
        Draw-HudPreview "T_HUD_FarmVignette.png" $vignetteX $vignetteY $vignetteWidth $vignetteHeight
        $compassX = [int]($width*0.25)
        $compassW = [int]($width*0.425)
        $compassH = [int]($height*0.09)
        Draw-HudFrame "T_HUD_CompassFrame.png" $compassX $margin $compassW $compassH
        Draw-HudPreview "T_HUD_Horizon.png" ($compassX+$inset) ($margin+[int]($compassH*0.36)) ($compassW-2*$inset) ([int]($compassH*0.50))
        $directionLabelWidth = [int]($compassW*0.09)
        Draw-HudText "NW" ($compassX+[int]($compassW*0.06)) ($margin+2) $directionLabelWidth ([int]($compassH*0.45))
        Draw-HudText "N" ($compassX+[int]($compassW*0.31)) ($margin+2) $directionLabelWidth ([int]($compassH*0.45))
        Draw-HudText "NE" ($compassX+[int]($compassW*0.62)) ($margin+2) $directionLabelWidth ([int]($compassH*0.45))
        Draw-HudText "E" ($compassX+[int]($compassW*0.84)) ($margin+2) $directionLabelWidth ([int]($compassH*0.45))
        Draw-HudPreview "T_HUD_Heading.png" ([int]($width*0.5)-8) ($margin+[int]($compassH*0.22)) 16 12
        $frameLampWidth = [int]($width*0.0125)
        $frameLampHeight = [int]($compassH*0.72)
        $compassLampY = $margin + [int](($compassH-$frameLampHeight)/2)
        Draw-HudLamp ($compassX+[int]($width*0.005)) $compassLampY $frameLampWidth $frameLampHeight $true
        Draw-HudLamp ($compassX+$compassW-[int]($width*0.005)-$frameLampWidth) $compassLampY $frameLampWidth $frameLampHeight $true
        $hotbarW = [int]($width*0.425)
        $hotbarH = [int]($width*0.05)
        $hotbarX = [int](($width-$hotbarW)/2)
        $hotbarY = $height-$margin-$hotbarH
        Draw-HudFrame "T_HUD_HotbarFrame.png" $hotbarX $hotbarY $hotbarW $hotbarH
        $hotbarLampWidth = [int]($width*0.0125)
        $hotbarLampHeight = [int]($hotbarH*0.76)
        $hotbarLampY = $hotbarY + [int](($hotbarH-$hotbarLampHeight)/2)
        # Show one occupied, selected slot in the static art review composite.
        $slotW = [int](($hotbarW-2*$inset)/9)
        $firstSlotX = $hotbarX + $inset
        $selectionPen = [Drawing.Pen]::new((Get-HudColor "D79B42"), [single]([Math]::Max(2, $width/640)))
        $script:graphics.DrawRectangle($selectionPen, ($firstSlotX+2), ($hotbarY+4), ($slotW-4), ($hotbarH-8))
        $toolPen = [Drawing.Pen]::new((Get-HudColor "574333"), [single]([Math]::Max(2, $width/480)))
        $toolCenterX = $firstSlotX + [int]($slotW/2)
        $toolCenterY = $hotbarY + [int]($hotbarH*0.65)
        $script:graphics.DrawLine($toolPen, ($toolCenterX-5), ($toolCenterY+7), ($toolCenterX+4), ($toolCenterY-8))
        $script:graphics.DrawLine($toolPen, ($toolCenterX+2), ($toolCenterY-8), ($toolCenterX+12), ($toolCenterY-8))
        $script:graphics.DrawLine($toolPen, ($toolCenterX+11), ($toolCenterY-8), ($toolCenterX+11), ($toolCenterY-3))
        $toolPen.Dispose()
        $selectionPen.Dispose()
        for ($slot = 0; $slot -lt 9; $slot++)
        {
            $slotW = [int](($hotbarW-2*$inset)/9)
            $slotLabelX = $hotbarX+$inset+$slot*$slotW
            if ($slot -eq 0)
            {
                $slotLabelX += $hotbarLampWidth
            }
            Draw-HudText "[$($slot+1)]" $slotLabelX ($hotbarY+[int]($hotbarH*0.25)) ($slotW-$hotbarLampWidth) $hotbarH
        }
        Draw-HudLamp ($hotbarX+[int]($width*0.0025)) $hotbarLampY $hotbarLampWidth $hotbarLampHeight $true
        Draw-HudLamp ($hotbarX+$hotbarW-[int]($width*0.0025)-$hotbarLampWidth) $hotbarLampY $hotbarLampWidth $hotbarLampHeight $true
        $script:graphics.Dispose()
        $previewName = if ($statusState -eq "ZeroStamina") { "HUD_Art_ZeroStamina_${width}x${height}.png" } else { "HUD_Art_${width}x${height}.png" }
        $script:bitmap.Save((Join-Path $PreviewDirectory $previewName), [Drawing.Imaging.ImageFormat]::Png)
        $script:bitmap.Dispose()
        }
    }
}
