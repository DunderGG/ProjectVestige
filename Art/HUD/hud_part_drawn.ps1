# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later
# Part of make_hud_layers.ps1: drawn pieces with no AI source (Hob vignette, compass ticks, soil mound, thin rule, music note).
param([Parameter(Mandatory)][string]$Out)
Add-Type -AssemblyName System.Drawing
Add-Type -Path (Join-Path $PSScriptRoot "HudShading.cs") -ReferencedAssemblies System.Drawing

function New-Canvas($w,$h){ $script:bmp=[Drawing.Bitmap]::new($w,$h,[Drawing.Imaging.PixelFormat]::Format32bppArgb); $script:g=[Drawing.Graphics]::FromImage($script:bmp); $script:g.SmoothingMode='AntiAlias'; $script:g.Clear([Drawing.Color]::Transparent) }
function C($hex,$a=255){ [Drawing.Color]::FromArgb($a,[Convert]::ToInt32($hex.Substring(0,2),16),[Convert]::ToInt32($hex.Substring(2,2),16),[Convert]::ToInt32($hex.Substring(4,2),16)) }
function Poly($fill,$pts,$a=255){ $p=for($i=0;$i -lt $pts.Length;$i+=2){[Drawing.PointF]::new($pts[$i],$pts[$i+1])}; $b=[Drawing.SolidBrush]::new((C $fill $a)); $script:g.FillPolygon($b,[Drawing.PointF[]]$p); $b.Dispose() }
function Ink([double[]]$pts,$w=2.0,$col="33241A",$a=255,[bool]$close=$false){ $p=for($i=0;$i -lt $pts.Length;$i+=2){[Drawing.PointF]::new($pts[$i],$pts[$i+1])}; $pen=[Drawing.Pen]::new((C $col $a),$w); $pen.LineJoin='Round'; $pen.StartCap='Round'; $pen.EndCap='Round'; if($close){$script:g.DrawPolygon($pen,[Drawing.PointF[]]$p)}else{$script:g.DrawLines($pen,[Drawing.PointF[]]$p)}; $pen.Dispose() }
function Ln($x1,$y1,$x2,$y2,$w=2.0,$col="33241A",$a=255){ Ink @([double]$x1,[double]$y1,[double]$x2,[double]$y2) $w $col $a }
function Shape($fill,$pts,$w=1.6,$a=255){ Poly $fill $pts $a; Ink $pts $w "33241A" 255 $true }
function Ell($fill,$x,$y,$w,$h,$lw=1.5,[bool]$stroke=$true){ $b=[Drawing.SolidBrush]::new((C $fill)); $script:g.FillEllipse($b,$x,$y,$w,$h); $b.Dispose(); if($stroke){ $pen=[Drawing.Pen]::new((C "33241A"),$lw); $script:g.DrawEllipse($pen,$x,$y,$w,$h); $pen.Dispose() } }
function Hatch([double]$x,[double]$y,[double]$w,[double]$h,[int]$n,$col="6E5236",$a=150){ for($i=0;$i -lt $n;$i++){ $xx=$x+($w*$i/$n); Ln $xx ($y+$h) ($xx+$h*0.45) $y 1.0 $col $a } }
$LIGHT="F1E1B8"; $MID="D2B27C"; $DARK="9C7B4F"; $DEEP="6E5236"


# ================= Ticks: same 2048 period, every 15 degrees, taller every 45 =================
New-Canvas 2048 16
for($d=0;$d -lt 360;$d+=15){ $x=1024+$d*2048/360.0; $x=$x % 2048; $big=($d % 45 -eq 0); $h= if($big){13}else{7}; foreach($o in @(0,2048,-2048)){ Ln ($x+$o) 1 ($x+$o) (1+$h) 4 "5A4630" 255 } }
$script:g.Dispose(); $script:bmp.Save("$Out/T_HUD_CompassTicks.png"); $script:bmp.Dispose()

# ================= Status vignette 304 x 288: Hob and the homestead (after Images/ConceptArt/Hob-CGPT.png: rounded-square head, dark face screen, two upright bar eyes, side antennas, apron) =================
New-Canvas 304 288
Poly $MID @(0,176,40,150,92,160,150,134,200,158,250,140,304,156,304,226,0,226) 120
# silo and farmhouse (smaller, right)
Shape $LIGHT @(246,214,246,104,258,90,270,90,282,104,282,214) 2.0; Poly $DARK @(270,92,282,104,282,214,270,214) 120
foreach($y in 126,152,178){ Ln 246 $y 282 $y 1.2 $DEEP }
Poly $MID @(240,104,264,76,288,104) 255; Ink @(240,104,264,76,288,104) 2.0 "33241A" 255 $true
Shape $LIGHT @(166,216,166,158,232,158,232,216) 2.0; Poly $DARK @(210,158,232,158,232,216,210,216) 90
Shape $MID @(158,160,199,120,240,160) 2.0; Poly $DARK @(199,120,240,160,218,160) 110
Shape "8E7B58" @(178,170,194,170,194,186,178,186) 1.4; Ln 186 170 186 186 1.0; Shape "6E5236" @(204,216,204,188,220,188,220,216) 1.4
# furrows and fence
Poly "C2A068" @(0,230,60,218,304,218,304,288,0,288) 150
foreach($i in 0..5){ $y=236+$i*10; Ink @(0,($y+8),110,($y-2),230,($y+6),304,($y-4)) 1.5 $DEEP 170 }
foreach($i in 0..5){ $y=233+$i*10; Ink @(0,($y+8),110,($y-2),230,($y+6),304,($y-4)) 1.0 "FFF4DC" 150 }
foreach($sx in 176,198,224,250){ foreach($sy in 246,260){ Ln $sx $sy ($sx-4) ($sy-9) 1.6 "5E7A3C" 220; Ln $sx $sy ($sx+4) ($sy-10) 1.6 "7A9448" 220; Ln $sx $sy $sx ($sy-12) 1.6 "5E7A3C" 220 } }
# Hob: tall, slim caretaker
$script:g.FillEllipse([Drawing.SolidBrush]::new((C "5A4630" 90)),52,262,100,14)
# legs and feet
Shape $MID @(80,206,80,258,74,262,74,270,98,270,98,258,92,206) 1.8
Shape $MID @(108,206,108,258,102,262,102,270,126,270,126,258,120,206) 1.8
Ln 80 232 92 232 1.2 $DEEP; Ln 108 232 120 232 1.2 $DEEP
# arms (thin, jointed)
Shape $LIGHT @(48,106,60,104,62,160,60,196,48,196,46,160) 1.8; Ell $MID 44 192 18 18 1.6; Ln 46 146 62 146 1.2 $DEEP
Shape $LIGHT @(138,104,150,106,158,160,156,196,144,196,140,160) 1.8; Ell $MID 138 192 18 18 1.6; Ln 140 146 156 146 1.2 $DEEP
# torso with chest plate, shoulders
Shape $LIGHT @(64,94,136,94,142,128,134,156,66,156,58,128) 2.2
Poly $DARK @(112,96,136,94,142,128,134,156,112,156) 110
Shape $MID @(70,100,130,100,128,128,72,128) 1.6; Ln 100 100 100 128 1.2 $DEEP
Ell $LIGHT 48 94 26 24 1.8; Ell $LIGHT 126 94 26 24 1.8
# apron with pocket
Shape "B08A56" @(70,150,130,150,134,214,66,214) 2.0
Poly "8A6A40" @(100,152,130,150,134,214,100,214) 90
Ln 70 160 130 160 1.4 "33241A"; Shape "9A7646" @(82,176,118,176,118,202,82,202) 1.6; Ln 82 184 118 184 1.0 $DEEP
Ln 92 160 92 150 1.2 $DEEP; Ln 108 160 108 150 1.2 $DEEP
# neck and head
Shape $MID @(92,84,108,84,108,96,92,96) 1.4
Shape $LIGHT @(60,22,140,22,148,34,148,76,140,86,60,86,52,76,52,34) 2.4
Poly $DARK @(116,24,140,22,148,34,148,76,140,86,116,86) 110
Ln 62 28 100 26 1.6 "FFF4DC" 220
Ell $MID 40 44 16 26 1.8; Ell $MID 144 44 16 26 1.8
Shape "241A12" @(66,34,134,34,140,42,140,70,134,78,66,78,60,70,60,42) 1.8
Shape "F6E7B8" @(86,44,93,44,93,68,86,68) 1.0; Shape "F6E7B8" @(107,44,114,44,114,68,107,68) 1.0
Ln 48 44 46 16 1.4; Ell $MID 42 10 8 8 1.2; Ln 152 44 156 14 1.4; Ell $MID 152 8 8 8 1.2
$script:g.Flush(); [ArtEdge]::Fade($script:bmp, 30, 5)
$script:g.Dispose(); $script:bmp.Save("$Out/T_HUD_FarmVignette.png"); $script:bmp.Dispose()

# ================= Soil mound under item icons 192 x 96 =================
New-Canvas 192 96
$p=[Drawing.Drawing2D.GraphicsPath]::new(); $p.AddEllipse(8,46,176,40)
$br=[Drawing.Drawing2D.PathGradientBrush]::new($p); $br.CenterColor=(C "3A2412" 120); $br.SurroundColors=@((C "3A2412" 0)); $script:g.FillPath($br,$p); $br.Dispose()
Poly "7A4A26" @(24,78,44,58,72,48,100,44,130,48,156,58,172,78,140,84,50,84) 255
Poly "A8693A" @(44,72,66,56,96,50,128,52,150,62,160,74,120,70,74,72) 255
Ink @(24,78,44,58,72,48,100,44,130,48,156,58,172,78) 1.8 "4B2C16" 255
$rnd=[Random]::new(11); foreach($i in 0..30){ $x=$rnd.Next(30,160); $y=$rnd.Next(56,80); Ell "6A3E1E" $x $y ($rnd.Next(7,13)) ($rnd.Next(4,7)) 1.2 }
foreach($i in 0..20){ $x=$rnd.Next(34,156); $y=$rnd.Next(52,76); Ell "C88650" $x $y 6 3 1.0 $false }
$script:g.Dispose(); $script:bmp.Save("$Out/T_HUD_IconMound.png"); $script:bmp.Dispose()

# Thin rule 256 x 4, faded ends (stretched)
New-Canvas 256 4
$b=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(0,0,256,4),(C "7A6040" 0),(C "7A6040" 0),[single]0)
$cb=[Drawing.Drawing2D.ColorBlend]::new(4); $cb.Colors=@((C "7A6040" 0),(C "7A6040" 220),(C "7A6040" 220),(C "7A6040" 0)); $cb.Positions=@(0,0.12,0.88,1)
$b.InterpolationColors=$cb; $script:g.FillRectangle($b,0,1,256,2); $b.Dispose()
$script:g.Dispose(); $script:bmp.Save("$Out/T_HUD_Rule.png"); $script:bmp.Dispose()

# ================= Music note 40 x 40, drawn at 20 x 20 beside a tune's name: two beamed eighth notes, cream on its own soft dark rim and shadow, =================
# since it stands on bare sky without a box. Drawn at 8x and scaled down; 2 texels are one layout unit.
$S=8; $SIZE=40
function New-Layer { $b=[Drawing.Bitmap]::new($SIZE*$S,$SIZE*$S,[Drawing.Imaging.PixelFormat]::Format32bppPArgb); $gr=[Drawing.Graphics]::FromImage($b); $gr.SmoothingMode='AntiAlias'; $gr.ScaleTransform($S,$S); return @($b,$gr) }
function New-NotePath {
	$p=[Drawing.Drawing2D.GraphicsPath]::new([Drawing.Drawing2D.FillMode]::Winding)
	foreach($head in @(@(10.0,29.5),@(27.0,26.5))){
		$e=[Drawing.Drawing2D.GraphicsPath]::new(); $e.AddEllipse(-5.4,-4.0,10.8,8.0)
		$m=[Drawing.Drawing2D.Matrix]::new(); $m.Translate($head[0],$head[1]); $m.Rotate(-22); $e.Transform($m); $p.AddPath($e,$false); $e.Dispose(); $m.Dispose()
	}
	# Stems and the slanted beam, all wound the same way as the heads so the overlaps stay filled.
	$p.AddPolygon([Drawing.PointF[]]@([Drawing.PointF]::new(12.0,9.0),[Drawing.PointF]::new(15.2,8.4),[Drawing.PointF]::new(15.2,29.0),[Drawing.PointF]::new(12.0,29.0)))
	$p.AddPolygon([Drawing.PointF[]]@([Drawing.PointF]::new(29.0,6.0),[Drawing.PointF]::new(32.2,5.4),[Drawing.PointF]::new(32.2,26.0),[Drawing.PointF]::new(29.0,26.0)))
	$p.AddPolygon([Drawing.PointF[]]@([Drawing.PointF]::new(12.0,8.0),[Drawing.PointF]::new(32.2,4.0),[Drawing.PointF]::new(32.2,10.4),[Drawing.PointF]::new(12.0,14.4)))
	return $p
}
# The silhouette grown by $grow texels, drawn opaque on its own layer and laid down once at $alpha, so overlapping parts don't darken.
function Add-Rim($target,$path,[single]$grow,[single]$alpha,[single]$dx,[single]$dy){
	$layer,$lg=New-Layer
	$lg.TranslateTransform($dx,$dy)
	$ink=C "1E130A"; $pen=[Drawing.Pen]::new($ink,2*$grow); $pen.LineJoin='Round'; $brush=[Drawing.SolidBrush]::new($ink)
	$lg.DrawPath($pen,$path); $lg.FillPath($brush,$path)
	$matrix=[Drawing.Imaging.ColorMatrix]::new(); $matrix.Matrix33=$alpha
	$attributes=[Drawing.Imaging.ImageAttributes]::new(); $attributes.SetColorMatrix($matrix)
	$target.DrawImage($layer,[Drawing.Rectangle]::new(0,0,$SIZE,$SIZE),0,0,$layer.Width,$layer.Height,[Drawing.GraphicsUnit]::Pixel,$attributes)
	$attributes.Dispose(); $pen.Dispose(); $brush.Dispose(); $lg.Dispose(); $layer.Dispose()
}
$big,$bg=New-Layer
$note=New-NotePath
# Shadow 1 unit right and 1.5 down, in two soft steps; then the rim, a faint outer step and a firm inner one.
Add-Rim $bg $note 3.2 0.16 2 3
Add-Rim $bg $note 1.6 0.26 2 3
Add-Rim $bg $note 3.4 0.30 0 0
Add-Rim $bg $note 2.2 0.72 0 0
$cream=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.PointF]::new(0,4),[Drawing.PointF]::new(0,34),(C "FFF2D6"),(C "F4D6A4"))
$bg.FillPath($cream,$note); $cream.Dispose()
$small=[Drawing.Bitmap]::new($SIZE,$SIZE,[Drawing.Imaging.PixelFormat]::Format32bppPArgb)
$sg=[Drawing.Graphics]::FromImage($small); $sg.InterpolationMode='HighQualityBicubic'; $sg.PixelOffsetMode='HighQuality'
$wrap=[Drawing.Imaging.ImageAttributes]::new(); $wrap.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
$sg.DrawImage($big,[Drawing.Rectangle]::new(0,0,$SIZE,$SIZE),0,0,$big.Width,$big.Height,[Drawing.GraphicsUnit]::Pixel,$wrap)
$small.Save("$Out/T_HUD_MusicNote.png",[Drawing.Imaging.ImageFormat]::Png)
$wrap.Dispose(); $sg.Dispose(); $small.Dispose(); $note.Dispose(); $bg.Dispose(); $big.Dispose()
