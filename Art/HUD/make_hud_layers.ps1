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

function Draw-HudLine([string]$Color, [single]$Width, [single]$X1, [single]$Y1, [single]$X2, [single]$Y2, [int]$Alpha = 255)
{
    $pen = [Drawing.Pen]::new((Get-HudColor $Color $Alpha), $Width)
    $pen.StartCap = [Drawing.Drawing2D.LineCap]::Round
    $pen.EndCap = [Drawing.Drawing2D.LineCap]::Round
    $script:graphics.DrawLine($pen, $X1, $Y1, $X2, $Y2)
    $pen.Dispose()
}

function Fill-HudEllipse([string]$Color, [single]$X, [single]$Y, [single]$Width, [single]$Height, [int]$Alpha = 255)
{
    $brush = [Drawing.SolidBrush]::new((Get-HudColor $Color $Alpha))
    $script:graphics.FillEllipse($brush, $X, $Y, $Width, $Height)
    $brush.Dispose()
}

function Draw-HudEllipse([string]$Color, [single]$Width, [single]$X, [single]$Y, [single]$EllipseWidth, [single]$EllipseHeight, [int]$Alpha = 255)
{
    $pen = [Drawing.Pen]::new((Get-HudColor $Color $Alpha), $Width)
    $script:graphics.DrawEllipse($pen, $X, $Y, $EllipseWidth, $EllipseHeight)
    $pen.Dispose()
}

function Fill-HudGradientRoundRect([string]$TopHex, [string]$BottomHex, [int]$X, [int]$Y, [int]$Width, [int]$Height, [int]$Radius)
{
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $diameter = 2 * $Radius
    $path.AddArc($X, $Y, $diameter, $diameter, 180, 90)
    $path.AddArc(($X+$Width-$diameter), $Y, $diameter, $diameter, 270, 90)
    $path.AddArc(($X+$Width-$diameter), ($Y+$Height-$diameter), $diameter, $diameter, 0, 90)
    $path.AddArc($X, ($Y+$Height-$diameter), $diameter, $diameter, 90, 90)
    $path.CloseFigure()
    $bounds = [Drawing.Rectangle]::new($X, $Y, $Width, $Height)
    $brush = [Drawing.Drawing2D.LinearGradientBrush]::new($bounds, (Get-HudColor $TopHex), (Get-HudColor $BottomHex), [single]90)
    $script:graphics.FillPath($brush, $path)
    $brush.Dispose()
    $path.Dispose()
}

function Draw-HudRoundRect([string]$Color, [single]$Width, [int]$X, [int]$Y, [int]$RectangleWidth, [int]$RectangleHeight, [int]$Radius, [int]$Alpha = 255)
{
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $diameter = 2 * $Radius
    $path.AddArc($X, $Y, $diameter, $diameter, 180, 90)
    $path.AddArc(($X+$RectangleWidth-$diameter), $Y, $diameter, $diameter, 270, 90)
    $path.AddArc(($X+$RectangleWidth-$diameter), ($Y+$RectangleHeight-$diameter), $diameter, $diameter, 0, 90)
    $path.AddArc($X, ($Y+$RectangleHeight-$diameter), $diameter, $diameter, 90, 90)
    $path.CloseFigure()
    $pen = [Drawing.Pen]::new((Get-HudColor $Color $Alpha), $Width)
    $script:graphics.DrawPath($pen, $path)
    $pen.Dispose()
    $path.Dispose()
}

function Save-HudCanvas([string]$Name)
{
    $script:graphics.Dispose()
    $script:bitmap.Save((Join-Path $output $Name), [Drawing.Imaging.ImageFormat]::Png)
    $script:bitmap.Dispose()
}

# Keep the panorama periodic at the 0/360-degree seam. North is at the centre.
# Its etched silhouettes are landscape art, not movable destination markers.
New-HudCanvas 1024 128
Fill-HudPolygon "B99B70" @(0,61,68,59,112,63,156,56,202,64,242,54,279,62,314,52,352,64,389,59,418,43,439,50,461,34,478,44,493,25,512,18,530,34,548,24,566,42,584,32,602,48,620,44,651,62,687,56,724,65,761,54,798,63,836,55,876,66,916,56,954,62,1000,58,1024,61,1024,128,0,128)
Fill-HudPolygon "916E4B" @(0,74,74,75,112,70,156,79,196,71,232,83,269,73,308,80,345,69,379,81,410,69,441,77,470,65,498,78,528,67,560,79,591,65,622,79,657,68,692,81,730,72,768,83,808,70,847,79,885,68,925,81,962,70,1001,77,1024,74,1024,128,0,128)
Fill-HudPolygon "674A30" @(0,91,44,87,81,94,119,85,160,94,198,84,239,95,278,86,318,97,360,85,401,94,440,87,478,98,516,86,555,96,596,85,633,97,671,86,710,96,750,85,790,95,829,86,868,96,908,85,947,94,986,86,1024,91,1024,128,0,128)
Fill-HudPolygon "412E20" @(0,104,53,101,91,108,129,98,170,107,211,99,250,110,291,98,331,107,371,97,411,109,451,99,492,109,531,97,572,108,612,99,653,110,692,98,733,107,774,98,815,108,855,99,896,110,936,99,976,107,1024,104,1024,128,0,128)

# Broad, stepped mountain faces give the small strip the layered engraved depth
# of the concept. Snow cuts stay large enough to survive the 32 px display.
Fill-HudPolygon "705236" @(392,59,418,43,439,50,461,34,478,44,493,25,512,18,530,34,548,24,566,42,584,32,602,48,620,44,646,61,614,59,590,52,571,63,548,54,527,64,503,53,480,65,456,54,435,66,414,57)
Fill-HudPolygon "D5B987" @(401,55,418,43,439,50,461,34,478,44,493,25,512,18,530,34,548,24,566,42,584,32,602,48,620,44,637,56,613,53,591,45,571,56,549,38,530,48,512,31,495,41,478,55,459,44,440,59,420,51)
Draw-HudLine "F5DEAD" 3 461 34 478 44
Draw-HudLine "F5DEAD" 3 493 25 512 18
Draw-HudLine "F5DEAD" 3 512 18 530 34
Draw-HudLine "F5DEAD" 3 548 24 566 42
Draw-HudLine "F5DEAD" 3 584 32 602 48
Draw-HudLine "674A30" 3 479 55 493 39
Draw-HudLine "674A30" 3 531 47 548 38
Draw-HudLine "674A30" 3 571 56 585 44
Fill-HudPolygon "9B7A50" @(82,63,111,55,133,61,157,48,183,58,207,54,232,67,205,70,181,64,157,72,131,66,108,72)
Fill-HudPolygon "D2B184" @(89,61,111,55,133,61,157,48,183,58,205,54,225,65,203,65,183,61,158,68,133,62,110,68)
Draw-HudLine "F0D6A2" 3 111 55 133 61
Draw-HudLine "F0D6A2" 3 157 48 183 58
Draw-HudLine "745638" 3 137 64 155 56
Draw-HudLine "745638" 3 181 61 199 58

# A broadcast mast sits well above the ridge, with broad braces and a clear
# crossbar silhouette; it remains a fixed landscape landmark.
Fill-HudPolygon "39291E" @(288,108,303,66,312,30,321,66,338,108,331,109,315,59,296,109)
Fill-HudPolygon "806044" @(299,101,312,51,316,38,320,64,332,105,327,105,316,61,312,81,305,104)
Draw-HudLine "E9CE9C" 4 303 79 328 79
Draw-HudLine "E9CE9C" 4 300 94 331 94
Draw-HudLine "E9CE9C" 4 297 106 335 106
Draw-HudLine "39291E" 4 308 42 326 42
Draw-HudLine "39291E" 3 317 31 317 44
Draw-HudLine "CBAA79" 3 295 70 308 76
Draw-HudLine "CBAA79" 3 329 76 342 69

# A wind rotor and tall farm water tank provide a second readable landmark at
# native size; they are fixed scenery, not destination or threat symbols.
Draw-HudLine "3B2B20" 6 665 52 665 109
Draw-HudLine "B08B59" 3 668 57 668 105
Draw-HudLine "3B2B20" 5 665 52 640 38
Draw-HudLine "3B2B20" 5 665 52 690 38
Draw-HudLine "3B2B20" 5 665 52 665 24
Draw-HudLine "3B2B20" 5 665 52 665 79
Fill-HudEllipse "E1BF86" 659 46 12 12
Fill-HudEllipse "3B2B20" 661 48 8 8
Draw-HudLine "D0AD78" 3 641 39 649 43
Draw-HudLine "D0AD78" 3 681 43 689 39

# Weathered service buildings, a silo roof and dark windows make the
# homestead edge distinguishable without labels or game-state meaning.
Fill-HudPolygon "493422" @(694,109,698,84,712,84,715,72,727,72,731,109)
Fill-HudPolygon "765638" @(699,106,702,87,713,87,718,77,723,77,726,106)
Fill-HudPolygon "493422" @(735,109,737,58,746,48,755,58,757,109)
Fill-HudPolygon "9B7850" @(740,106,742,60,746,54,750,60,752,106)
Fill-HudPolygon "493422" @(765,109,766,81,781,72,796,81,797,109)
Fill-HudPolygon "765638" @(770,106,771,83,781,77,792,83,793,106)
Fill-HudPolygon "493422" @(804,109,806,92,821,92,823,109)
Fill-HudPolygon "916E4B" @(739,62,746,53,753,62,750,65,746,60,742,65)
Fill-HudPolygon "E1BF86" @(703,91,712,91,712,96,703,96)
Fill-HudPolygon "E1BF86" @(743,70,747,70,747,77,743,77)
Fill-HudPolygon "E1BF86" @(778,86,783,86,783,93,778,93)
Fill-HudPolygon "E1BF86" @(810,96,816,96,816,101,810,101)
Draw-HudLine "33251B" 4 690 109 828 109
Draw-HudLine "C3A06B" 3 735 60 746 49
Draw-HudLine "C3A06B" 3 746 49 756 60
Draw-HudLine "C3A06B" 3 766 82 781 73
Draw-HudLine "C3A06B" 3 781 73 796 82

# A low solar field and a broken fence sit in the foreground as recognizable
# farm-country silhouettes. These are part of the panorama, not UI markers.
Draw-HudLine "33251B" 3 846 109 970 109
for ($panel = 0; $panel -lt 8; $panel++)
{
    $panelX = 850 + 15 * $panel
    Fill-HudPolygon "39291E" @($panelX,108,($panelX+4),77,($panelX+14),77,($panelX+11),108)
    Fill-HudPolygon "B99B70" @(($panelX+4),81,($panelX+12),81,($panelX+10),86,($panelX+3),86)
    Draw-HudLine "F0D7A5" 3 ($panelX+5) 82 ($panelX+11) 82
}
Draw-HudLine "39291E" 4 932 109 932 91
Draw-HudLine "39291E" 4 956 109 956 86
Draw-HudLine "39291E" 4 982 109 982 94
Draw-HudLine "C3A06B" 3 932 96 956 91
Draw-HudLine "C3A06B" 3 956 91 982 97

# Small contour strokes and scrub breaks add etched detail without leaving
# subpixel lines at the panorama's actual displayed size.
foreach ($stroke in @(@(33,82,61,79), @(64,84,82,82), @(191,94,218,91), @(222,96,246,94), @(388,87,412,85), @(646,91,671,88), @(817,86,839,84), @(983,91,1005,89)))
{
    Draw-HudLine "E4C58F" 3 $stroke[0] $stroke[1] $stroke[2] $stroke[3] 220
}
foreach ($grassX in @(18,86,173,256,364,402,666,684,820,840,996))
{
    Draw-HudLine "3F2D1F" 3 $grassX 113 ($grassX+4) 104 225
    Draw-HudLine "C0A17A" 2 ($grassX+4) 112 ($grassX+7) 106 210
}
# Match the horizon contour at the wrap seam; the last column is copied below.
Draw-HudLine "C7AA7E" 2 4 82 25 80 190
Draw-HudLine "C7AA7E" 2 999 82 1020 80 190
# Keep the wrap sample identical so filtering cannot reveal an alpha fringe.
for ($y = 0; $y -lt $script:bitmap.Height; $y++)
{
    $script:bitmap.SetPixel(($script:bitmap.Width-1), $y, $script:bitmap.GetPixel(0, $y))
}
Save-HudCanvas "T_HUD_Horizon.png"
if ($HorizonOnly) { return }

New-HudCanvas 384 256 2

# Layered earth and planted furrows establish a small farm scene rather than a
# generic house icon. The transparent backing keeps this image independent of
# the live status-card text and enamel.
Fill-HudPolygon "8C7051" @(4,105,22,94,42,90,58,94,78,85,99,90,120,82,142,88,164,92,186,104,184,123,25,126)
Fill-HudPolygon "B39870" @(7,105,26,97,44,93,62,98,80,90,101,94,123,87,144,93,163,98,183,108,157,121,31,122)
Fill-HudPolygon "D0B184" @(5,108,29,101,50,99,72,102,94,97,116,100,139,98,162,105,184,112,157,123,32,124)
Draw-HudLine "5F4932" 4 6 110 34 101
Draw-HudLine "5F4932" 4 28 115 58 105
Draw-HudLine "5F4932" 4 108 115 137 106
Draw-HudLine "5F4932" 4 145 117 177 109
Draw-HudLine "E0C18C" 3 16 110 38 103
Draw-HudLine "E0C18C" 3 119 113 142 105

# A narrow outbuilding silhouette behind the farmhouse helps the tableau read
# as a lived-in homestead, without adding any text or state cue.
Fill-HudPolygon "5E4932" @(126,65,138,43,159,43,171,66,169,96,127,96)
Fill-HudPolygon "A88A64" @(130,67,139,47,157,47,166,68,165,92,130,92)
Draw-HudLine "E1C396" 3 137 50 137 90
Draw-HudLine "72583B" 3 149 48 149 90
Draw-HudLine "E1C396" 3 160 68 160 90
Draw-HudLine "5E4932" 4 127 72 169 72
Draw-HudLine "D2B48A" 3 134 78 163 78

# The old homestead has a heavy pitched roof, a weathered plaster front, a
# timber frame, and small divided windows that remain visible at 112x75.
Fill-HudPolygon "493727" @(47,50,83,14,125,48,120,57,84,29,54,60)
Fill-HudPolygon "8A5531" @(51,50,83,18,121,49,118,53,84,26,57,57)
Fill-HudPolygon "BE8A55" @(58,49,83,22,108,47,83,32)
Fill-HudPolygon "D6B888" @(57,55,83,30,117,57,117,96,58,96)
Fill-HudPolygon "9E7953" @(83,31,117,57,117,96,83,96)
Fill-HudPolygon "E1C698" @(61,57,82,35,82,91,61,91)
Fill-HudPolygon "6B4E32" @(55,91,120,91,120,98,55,98)
Draw-HudLine "F2D8A5" 4 59 53 82 31
Draw-HudLine "F2D8A5" 4 84 31 115 58
Draw-HudLine "5A4028" 4 58 56 58 96
Draw-HudLine "725436" 3 62 61 80 40
Draw-HudLine "725436" 3 84 36 84 91
Draw-HudLine "CBA77A" 3 87 57 113 68
Draw-HudLine "CBA77A" 3 87 74 113 84

# Roof seams, a repaired patch, chimney and eaves give the building a worn,
# pre-war farmhouse character without tiny unreadable texture noise.
Fill-HudPolygon "62452D" @(96,25,102,9,111,11,110,43)
Fill-HudPolygon "A8794B" @(98,27,103,13,108,14,107,41)
Fill-HudPolygon "4E3926" @(95,9,112,10,112,15,94,14)
Draw-HudLine "DAB786" 3 67 40 82 22
Draw-HudLine "DAB786" 3 76 34 82 25
Draw-HudLine "6F4529" 3 88 25 105 45
Draw-HudLine "E0BE8B" 3 88 28 104 47
Fill-HudPolygon "8D5D34" @(99,42,109,38,114,45,107,50)
Draw-HudLine "D3AE79" 3 101 42 109 41

# Deep-set, divided windows and a plank door catch the light; every opening
# has a dark surround so it survives when reduced to the actual card size.
Fill-HudPolygon "5B432B" @(63,56,76,51,79,54,79,72,63,78)
Fill-HudPolygon "D6AE72" @(66,57,76,54,76,68,66,72)
Fill-HudPolygon "F2D39A" @(68,58,74,56,74,66,68,69)
Draw-HudLine "765637" 3 71 57 71 70
Draw-HudLine "765637" 3 65 65 78 61
Fill-HudPolygon "5B432B" @(92,65,108,71,108,84,92,78)
Fill-HudPolygon "CDA56C" @(95,67,105,71,105,79,95,75)
Draw-HudLine "765637" 3 100 69 100 77
Draw-HudLine "765637" 3 94 71 106 75
Fill-HudPolygon "503B27" @(80,63,90,68,90,92,80,91)
Fill-HudPolygon "735234" @(82,68,88,71,88,90,82,90)
Draw-HudLine "D6B77D" 3 84 72 84 88
Fill-HudEllipse "E0BE8B" 86 79 3 3
Draw-HudLine "6A4C2F" 3 57 54 82 34
Draw-HudLine "6A4C2F" 3 84 34 119 56

# The larger caretaker stands in front of the house, with a squared visor,
# layered shoulder plate and articulated legs that remain distinct at 112 px.
Fill-HudPolygon "44392D" @(14,47,19,39,39,39,46,45,45,57,41,61,20,60,15,55)
Fill-HudPolygon "8F795D" @(19,46,23,42,37,42,41,46,41,55,21,55)
Fill-HudPolygon "B69A70" @(21,45,24,43,36,43,39,46,39,53,22,53)
Fill-HudPolygon "54432E" @(22,45,25,41,36,41,39,45,37,48,24,48)
Fill-HudPolygon "2D261F" @(23,47,38,47,38,53,23,53)
Fill-HudPolygon "E6C58A" @(25,48,29,48,29,51,25,51)
Fill-HudPolygon "E6C58A" @(32,48,36,48,36,51,32,51)
Fill-HudPolygon "60482F" @(17,62,22,58,40,58,48,63,45,80,41,86,20,85,15,79)
Fill-HudPolygon "B09369" @(21,64,25,62,39,62,43,65,41,77,38,81,23,80,20,76)
Fill-HudPolygon "59452F" @(25,67,38,67,37,76,23,75)
Draw-HudLine "E3C999" 3 25 64 39 64
Draw-HudLine "624A30" 3 17 64 10 76
Draw-HudLine "D2B48A" 2 12 77 14 84
Draw-HudLine "624A30" 3 46 64 53 76
Draw-HudLine "D2B48A" 2 50 77 47 85
Fill-HudEllipse "4A3A29" 8 73 6 6
Fill-HudEllipse "4A3A29" 48 73 6 6
Draw-HudLine "55412B" 6 24 83 22 102
Draw-HudLine "55412B" 6 38 83 41 101
Fill-HudPolygon "44392D" @(16,101,28,101,29,106,26,109,13,108,11,105)
Fill-HudPolygon "44392D" @(36,100,44,100,51,105,49,109,37,108,34,105)
Draw-HudLine "D2B48A" 3 16 105 25 106
Draw-HudLine "D2B48A" 3 39 104 47 106
Draw-HudLine "60482F" 3 30 60 30 55
Fill-HudEllipse "8A6843" 27 52 6 6

# A few established crop rows and a short fence finish the foreground. Broad
# leaves, dark stems, and furrow shadows are sized to remain distinct at 112 px.
Draw-HudLine "765638" 4 49 110 79 99
Draw-HudLine "765638" 4 81 115 113 102
Draw-HudLine "765638" 4 118 115 153 104
Draw-HudLine "D9BD8E" 3 54 112 78 103
Draw-HudLine "D9BD8E" 3 87 117 112 106
Draw-HudLine "D9BD8E" 3 123 117 152 107
Fill-HudPolygon "58442D" @(69,105,72,90,74,103)
Fill-HudPolygon "7C8350" @(72,98,62,93,59,88,68,89,73,95)
Fill-HudPolygon "98A06A" @(73,99,78,88,83,86,80,94,75,101)
Fill-HudPolygon "6C7750" @(72,100,67,105,59,103,63,97,69,97)
Fill-HudPolygon "58442D" @(103,107,106,92,108,105)
Fill-HudPolygon "7C8350" @(106,99,97,94,94,89,102,91,107,97)
Fill-HudPolygon "98A06A" @(107,101,112,89,117,87,114,96,109,103)
Fill-HudPolygon "6C7750" @(106,102,101,107,94,106,97,99,103,99)
Fill-HudPolygon "58442D" @(139,108,141,95,144,107)
Fill-HudPolygon "7C8350" @(142,101,134,96,132,91,139,93,143,99)
Fill-HudPolygon "98A06A" @(143,103,148,91,153,90,150,100,145,105)
Draw-HudLine "654C31" 3 156 104 156 89
Draw-HudLine "654C31" 3 176 106 176 90
Draw-HudLine "C09D6D" 3 156 97 176 94
Draw-HudLine "C09D6D" 3 156 103 176 100
Save-HudCanvas "T_HUD_FarmVignette.png"

# The existing live heading marker is redrawn as a dimensional orange pointer.
New-HudCanvas 96 64 2
Fill-HudPolygon "503522" @(5,6,46,6,28,38,24,34)
Fill-HudPolygon "693B20" @(9,5,44,5,26,35)
Fill-HudPolygon "F07A1E" @(12,7,41,7,26,32)
Fill-HudPolygon "FFB33B" @(16,8,36,8,26,27)
Fill-HudPolygon "FFD782" @(21,9,31,9,26,20)
Draw-HudLine "FFE8AE" 2 24 11 26 18
Draw-HudLine "9E4E1D" 2 12 10 26 34
Draw-HudLine "9E4E1D" 2 40 10 26 34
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
Fill-HudPolygon "302116" @(9,5,39,5,45,13,45,83,39,91,9,91,3,83,3,13)
Fill-HudPolygon "75451F" @(11,7,37,7,42,14,42,82,37,89,11,89,6,82,6,14)
Fill-HudPolygon "D2943D" @(14,9,34,9,39,15,39,81,34,87,14,87,9,81,9,15)
Fill-HudPolygon "F1C866" @(16,11,32,11,36,16,36,80,32,85,16,85,12,80,12,16)
Fill-HudPolygon "5B371B" @(17,14,31,14,34,18,34,78,31,82,17,82,14,78,14,18)
Fill-HudPolygon "31271F" @(19,17,29,17,32,20,32,76,29,79,19,79,16,76,16,20)
Fill-HudPolygon "55402C" @(18,20,21,18,21,75,18,77)
Fill-HudPolygon "61472B" @(28,19,30,21,30,76,28,78)
Fill-HudPolygon "E7B85B" @(11,13,14,16,14,80,11,83)
Fill-HudPolygon "9B6B31" @(35,13,41,13,41,17,38,17,38,79,41,79,41,83,35,83)
Fill-HudEllipse "362418" 17 10 5 5
Fill-HudEllipse "362418" 33 10 5 5
Fill-HudEllipse "362418" 17 81 5 5
Fill-HudEllipse "362418" 33 81 5 5
Draw-HudLine "F9D98F" 1.5 18 12 20 12
Draw-HudLine "F9D98F" 1.5 34 83 36 83
Save-HudCanvas "T_HUD_FrameLampBezel.png"

New-HudCanvas 96 192 2
$outerGlowPath = [Drawing.Drawing2D.GraphicsPath]::new()
$outerGlowPath.AddEllipse(3, 5, 42, 88)
$outerGlow = [Drawing.Drawing2D.PathGradientBrush]::new($outerGlowPath)
$outerGlow.CenterColor = Get-HudColor "FF6800" 170
$outerGlow.SurroundColors = @((Get-HudColor "FF6800" 0))
$script:graphics.FillPath($outerGlow, $outerGlowPath)
$outerGlow.Dispose()
$outerGlowPath.Dispose()

$innerGlowPath = [Drawing.Drawing2D.GraphicsPath]::new()
$innerGlowPath.AddEllipse(10, 9, 28, 80)
$innerGlow = [Drawing.Drawing2D.PathGradientBrush]::new($innerGlowPath)
$innerGlow.CenterColor = Get-HudColor "FF7A0A" 236
$innerGlow.SurroundColors = @((Get-HudColor "FF7A0A" 12))
$script:graphics.FillPath($innerGlow, $innerGlowPath)
$innerGlow.Dispose()
$innerGlowPath.Dispose()

# The saturated capsule stays bright at its compressed in-game size. The hot
# core and narrow specular stroke survive downsampling as a visible orange tube.
$tubePath = [Drawing.Drawing2D.GraphicsPath]::new()
$tubePath.AddArc(16, 12, 16, 16, 180, 90)
$tubePath.AddArc(16, 12, 16, 16, 270, 90)
$tubePath.AddLine(32, 20, 32, 76)
$tubePath.AddArc(16, 68, 16, 16, 0, 90)
$tubePath.AddArc(16, 68, 16, 16, 90, 90)
$tubePath.AddLine(16, 76, 16, 20)
$tubePath.CloseFigure()
$tubeBrush = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(16, 12, 16, 72), (Get-HudColor "FFB22B"), (Get-HudColor "E64B08"), [single]0)
$script:graphics.FillPath($tubeBrush, $tubePath)
$tubeBrush.Dispose()
$tubePath.Dispose()
Draw-HudLine "FFF2BE" 2.5 21 21 21 67
Draw-HudLine "FFE092" 1.5 24 18 24 72 236
Fill-HudEllipse "FFFFFF" 19 18 1.6 1.6 250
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

function Draw-HudFrameScrew([int]$X, [int]$Y)
{
    Fill-HudEllipse "3C2919" ($X-7) ($Y-7) 14 14
    Fill-HudEllipse "E3B451" ($X-5) ($Y-5) 10 10
    Fill-HudEllipse "865020" ($X-3.5) ($Y-3.5) 7 7
    Fill-HudEllipse "F5D88F" ($X-2) ($Y-2) 2 2
    Draw-HudLine "4E321C" 1.5 ($X-2) $Y ($X+2) $Y
}

# The corner details stay within the 44 px nine-slice caps; long rails remain
# plain enough to stretch without distorting their bevels or machining marks.
foreach ($frame in @(@("Compass",1024,128), @("Hotbar",768,128), @("Status",768,432)))
{
    $frameWidth = [int]$frame[1]
    $frameHeight = [int]$frame[2]
    New-HudCanvas $frameWidth $frameHeight
    Fill-HudRoundRect "302116" 0 0 $frameWidth $frameHeight 30
    Fill-HudGradientRoundRect "E6AF4C" "70401C" 2 2 ($frameWidth-4) ($frameHeight-4) 28
    Fill-HudRoundRect "3B2819" 5 5 ($frameWidth-10) ($frameHeight-10) 25
    Fill-HudGradientRoundRect "F4D174" "9A5E25" 7 7 ($frameWidth-14) ($frameHeight-14) 23
    Draw-HudRoundRect "F8DA92" 2 9 8 ($frameWidth-18) ($frameHeight-16) 21 240
    Fill-HudRoundRect "50371F" 13 12 ($frameWidth-26) ($frameHeight-24) 18
    Fill-HudGradientRoundRect "E9C57E" "A77C46" 15 14 ($frameWidth-30) ($frameHeight-28) 16
    Fill-HudRoundRect "765634" 18 17 ($frameWidth-36) ($frameHeight-34) 14
    Fill-HudGradientRoundRect "F8E8C3" "D6B985" 20 19 ($frameWidth-40) ($frameHeight-38) 12
    Draw-HudRoundRect "FFF1D1" 1.5 22 21 ($frameWidth-44) ($frameHeight-42) 10 225

    # A bright upper rail and a shaded lower rail create a shallow reflective
    # bevel. Both lines stop short of the non-stretching corner fittings.
    Draw-HudLine "FFF0C6" 2.5 48 10 ($frameWidth-48) 10 210
    Draw-HudLine "FFD982" 2 48 14 ($frameWidth-48) 14 200
    Draw-HudLine "694521" 2 48 ($frameHeight-12) ($frameWidth-48) ($frameHeight-12) 230
    Draw-HudLine "F1D296" 1.5 48 ($frameHeight-17) ($frameWidth-48) ($frameHeight-17) 190

    foreach ($corner in @(
        [pscustomobject]@{ X = 0; Y = 0; SignX = 1; SignY = 1 },
        [pscustomobject]@{ X = $frameWidth; Y = 0; SignX = -1; SignY = 1 },
        [pscustomobject]@{ X = 0; Y = $frameHeight; SignX = 1; SignY = -1 },
        [pscustomobject]@{ X = $frameWidth; Y = $frameHeight; SignX = -1; SignY = -1 }
    ))
    {
        $screwX = $corner.X + (28 * $corner.SignX)
        $screwY = $corner.Y + (28 * $corner.SignY)
        Draw-HudLine "5A371C" 3 ($corner.X + (8 * $corner.SignX)) ($corner.Y + (34 * $corner.SignY)) ($corner.X + (30 * $corner.SignX)) ($corner.Y + (12 * $corner.SignY))
        Draw-HudLine "F9DE9F" 2 ($corner.X + (9 * $corner.SignX)) ($corner.Y + (31 * $corner.SignY)) ($corner.X + (29 * $corner.SignX)) ($corner.Y + (11 * $corner.SignY)) 230
        Draw-HudLine "A56A2B" 1.5 ($corner.X + (13 * $corner.SignX)) ($corner.Y + (37 * $corner.SignY)) ($corner.X + (36 * $corner.SignX)) ($corner.Y + (14 * $corner.SignY))
        Draw-HudFrameScrew $screwX $screwY
    }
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
        $vignetteRightInset = [int][Math]::Round(12 * $previewScale)
        $vignetteBottomInset = [int][Math]::Round(9 * $previewScale)
        $vignetteX = $margin + $cardWidth - $vignetteRightInset - $vignetteWidth
        $vignetteY = $bottom + $cardHeight - $vignetteBottomInset - $vignetteHeight
        Draw-HudPreview "T_HUD_FarmVignette.png" $vignetteX $vignetteY $vignetteWidth $vignetteHeight
        $compassX = [int]($width*0.25)
        $compassW = [int]($width*0.425)
        $compassH = [int]($height*0.09)
        Draw-HudFrame "T_HUD_CompassFrame.png" $compassX $margin $compassW $compassH
        $horizonHeight = [int][Math]::Round(32 * $height / 800.0)
        $horizonY = $margin + $compassH - $horizonHeight - [int]($height*0.00625)
        Draw-HudPreview "T_HUD_Horizon.png" ($compassX+$inset) $horizonY ($compassW-2*$inset) $horizonHeight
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

    # Inspect the two illustrated layers at their actual 1280x800 display sizes,
    # against the same pale enamel used by the assembled HUD preview.
    foreach ($layerPreview in @(
        [pscustomobject]@{ Source = "T_HUD_FarmVignette.png"; Name = "HUD_Vignette_112x75.png"; Width = 112; Height = 75 },
        [pscustomobject]@{ Source = "T_HUD_Horizon.png"; Name = "HUD_Horizon_512x32.png"; Width = 512; Height = 32 }
    ))
    {
        $source = [Drawing.Image]::FromFile((Join-Path $output $layerPreview.Source))
        $detailBitmap = [Drawing.Bitmap]::new($layerPreview.Width, $layerPreview.Height, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $detailGraphics = [Drawing.Graphics]::FromImage($detailBitmap)
        $detailGraphics.Clear((Get-HudColor "F1E2C3"))
        $detailGraphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $detailGraphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $detailGraphics.DrawImage($source, 0, 0, $layerPreview.Width, $layerPreview.Height)
        $detailGraphics.Dispose()
        $detailBitmap.Save((Join-Path $PreviewDirectory $layerPreview.Name), [Drawing.Imaging.ImageFormat]::Png)
        $detailBitmap.Dispose()
        $source.Dispose()
    }
}
