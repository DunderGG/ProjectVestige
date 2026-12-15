# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

param([string]$PreviewDirectory = "", [switch]$HorizonOnly)

Add-Type -AssemblyName System.Drawing
$root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$output = Join-Path $root "Art/Export/HUD"
New-Item -ItemType Directory -Force $output | Out-Null

function New-HudCanvas([int]$Width, [int]$Height)
{
    $script:bitmap = [Drawing.Bitmap]::new($Width, $Height, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $script:graphics = [Drawing.Graphics]::FromImage($script:bitmap)
    $script:graphics.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $script:graphics.Clear([Drawing.Color]::Transparent)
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
for ($layer = 0; $layer -lt 3; $layer++)
{
    $coordinates = [Collections.Generic.List[single]]::new()
    for ($x = 0; $x -le 1024; $x += 2)
    {
        $angle = 2 * [Math]::PI * ($x / 1024 - 0.5)
        $height = switch ($layer)
        {
            0 { 53 + 15 * [Math]::Cos(3 * $angle) + 8 * [Math]::Cos(7 * $angle) + 4 * [Math]::Cos(13 * $angle) }
            1 { 79 + 8 * [Math]::Cos(4 * $angle) + 4 * [Math]::Cos(9 * $angle) }
            2 { 103 + 4 * [Math]::Cos(5 * $angle) + 2 * [Math]::Cos(12 * $angle) }
        }
        $coordinates.Add([single]$x)
        $coordinates.Add([single]$height)
    }
    $coordinates.Add(1024)
    $coordinates.Add(128)
    $coordinates.Add(0)
    $coordinates.Add(128)
    $colors = @("A78D76", "806A55", "5C4B3D")
    Fill-HudPolygon $colors[$layer] $coordinates.ToArray()
}
# Dam in the northern valley, broadcast tower west-northwest, town east,
# solar field southeast and a distant broken skyline at the southern seam.
Fill-HudPolygon "B5A38A" @(496,87,499,53,524,53,529,87)
Fill-HudPolygon "D2BE9D" @(499,55,524,55,525,59,499,59)
Fill-HudPolygon "574333" @(307,108,316,52,324,52,334,108,328,108,321,64,313,108)
Fill-HudPolygon "574333" @(316,47,324,47,324,55,316,55)
Fill-HudPolygon "A78D76" @(314,89,327,76,328,79,314,93)
Fill-HudPolygon "574333" @(741,107,741,88,750,88,750,80,759,80,759,107)
Fill-HudPolygon "574333" @(761,107,763,72,772,72,774,107)
Fill-HudPolygon "574333" @(759,73,760,67,773,67,776,73,773,78,762,78)
Fill-HudPolygon "574333" @(780,107,781,62,787,62,790,107)
Fill-HudPolygon "574333" @(792,107,792,85,803,85,803,107)
for ($panel = 0; $panel -lt 6; $panel++)
{
    $panelX = 870 + 9 * $panel
    Fill-HudPolygon "574333" @($panelX,108,($panelX+3),87,($panelX+11),87,($panelX+8),108)
    Fill-HudPolygon "A78D76" @(($panelX+3),89,($panelX+9),89,($panelX+7),92,($panelX+2),92)
}
# Repeat the skyline at both ends so the southern seam remains continuous.
Fill-HudPolygon "76634E" @(0,100,0,65,3,65,3,100)
Fill-HudPolygon "76634E" @(1021,100,1021,65,1024,65,1024,100)
foreach ($cityX in @(8, 17, 1002, 1011))
{
    $cityHeight = 61 + ($cityX % 4) * 4
    Fill-HudPolygon "76634E" @($cityX,100,$cityX,$cityHeight,($cityX+5),$cityHeight,($cityX+5),100)
}
Save-HudCanvas "T_HUD_Horizon.png"
if ($HorizonOnly) { return }

New-HudCanvas 192 128
Fill-HudPolygon "8D775F" @(7,105,38,86,73,91,110,81,153,90,185,103,158,115,31,116)
Fill-HudPolygon "B99B73" @(18,105,72,93,127,99,177,106,144,114,42,115)
Fill-HudPolygon "D3AE79" @(47,91,47,55,80,40,112,54,112,92,80,100)
Fill-HudPolygon "A48763" @(80,52,112,54,112,92,80,100)
Fill-HudPolygon "574C41" @(40,58,77,32,118,53,112,59,80,44,47,64)
Fill-HudPolygon "76634E" @(48,55,77,34,81,44,50,62)
Fill-HudPolygon "5C5141" @(61,96,61,73,73,69,73,99)
Fill-HudPolygon "67563E" @(51,68,51,59,59,56,59,65)
Fill-HudPolygon "67563E" @(91,68,91,59,101,61,101,70)
Fill-HudPolygon "74573E" @(99,46,99,34,105,37,105,49)
for ($row = 0; $row -lt 4; $row++)
{
    $left = 112 + 8 * $row
    Fill-HudPolygon "82694C" @($left,100,($left+4),99,($left+24),108,($left+19),110)
}
Save-HudCanvas "T_HUD_FarmVignette.png"

New-HudCanvas 48 32
Fill-HudPolygon "503F2C" @(3,3,45,3,24,30)
Fill-HudPolygon "F4CA78" @(8,5,40,5,24,25)
Fill-HudPolygon "AB7941" @(18,7,30,7,24,17)
Save-HudCanvas "T_HUD_Heading.png"

New-HudCanvas 48 48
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
        New-HudCanvas $width $height
        $script:graphics.Clear((Get-HudColor "635C4B"))
        $script:graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
        $script:graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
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
        Draw-HudFrame "T_HUD_StatusFrame.png" $margin $bottom $cardWidth $cardHeight
        $right = $width-$margin-$cardWidth
        Draw-HudFrame "T_HUD_StatusFrame.png" $right $bottom $cardWidth $cardHeight
        $inset = [int]($width / 80)
        Draw-HudText "Spring, Day 28   21:30" ($margin+$inset) ($bottom+$inset) ($cardWidth-2*$inset) ([int]($cardHeight*0.3))
        Draw-HudText "No stamina  0" ($margin+$inset) ($bottom+[int]($cardHeight*0.32)) ([int]($cardWidth*0.65)) ([int]($cardHeight*0.25))
        Draw-HudText "Coins  1,250" ($margin+$inset) ($bottom+[int]($cardHeight*0.57)) ([int]($cardWidth*0.65)) ([int]($cardHeight*0.25))
        Draw-HudPreview "T_HUD_AmberLight.png" ($margin+[int]($cardWidth*0.65)) ($bottom+[int]($cardHeight*0.32)) ([int]($width*0.025)) ([int]($width*0.025))
        Draw-HudText "A very long crop name" ($right+$inset) ($bottom+$inset) ($cardWidth-2*$inset) ([int]($cardHeight*0.25))
        Draw-HudText "Growth 2/3 - No growth tonight, needs 1 more watered night." ($right+$inset) ($bottom+[int]($cardHeight*0.30)) ($cardWidth-2*$inset) ([int]($cardHeight*0.65))
        Draw-HudPreview "T_HUD_FarmVignette.png" ($margin+[int]($cardWidth*0.69)) ($bottom+[int]($cardHeight*0.52)) ([int]($cardWidth*0.26)) ([int]($cardHeight*0.38))
        $compassX = [int]($width*0.25)
        $compassW = [int]($width*0.5)
        $compassH = [int]($height*0.09)
        Draw-HudFrame "T_HUD_CompassFrame.png" $compassX $margin $compassW $compassH
        Draw-HudPreview "T_HUD_Horizon.png" ($compassX+$inset) ($margin+[int]($compassH*0.36)) ($compassW-2*$inset) ([int]($compassH*0.50))
        Draw-HudText "NW                 N                 NE                 E" ($compassX+$inset) ($margin+2) ($compassW-2*$inset) ([int]($compassH*0.45))
        Draw-HudPreview "T_HUD_Heading.png" ([int]($width*0.5)-8) ($margin+[int]($compassH*0.22)) 16 12
        $hotbarW = [int]($width*0.425)
        $hotbarH = [int]($width*0.05)
        $hotbarX = [int](($width-$hotbarW)/2)
        $hotbarY = $height-$margin-$hotbarH
        Draw-HudFrame "T_HUD_HotbarFrame.png" $hotbarX $hotbarY $hotbarW $hotbarH
        for ($slot = 0; $slot -lt 9; $slot++)
        {
            $slotW = [int](($hotbarW-2*$inset)/9)
            Draw-HudText "[$($slot+1)]" ($hotbarX+$inset+$slot*$slotW) ($hotbarY+[int]($hotbarH*0.25)) $slotW $hotbarH
        }
        $script:graphics.Dispose()
        $script:bitmap.Save((Join-Path $PreviewDirectory "HUD_Art_${width}x${height}.png"), [Drawing.Imaging.ImageFormat]::Png)
        $script:bitmap.Dispose()
    }
}
