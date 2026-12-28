$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
Add-Type -AssemblyName System.Drawing
# Two native sizes. Each badge is drawn on a 32-unit grid.
$atlas=[Drawing.Bitmap]::new(256,128)
$g=[Drawing.Graphics]::FromImage($atlas)
$g.SmoothingMode='AntiAlias'
$paper=[Drawing.Brushes]::White
function Paint-Shape([float[]]$xy,$brush=$paper){
    $points=for($k=0;$k -lt $xy.Length;$k+=2){[Drawing.PointF]::new($xy[$k],$xy[$k+1])}
    $g.FillPolygon($brush,[Drawing.PointF[]]$points)
}
function Paint-Stroke([float[]]$xy,[float]$weight=3){
    $pen=[Drawing.Pen]::new([Drawing.Color]::White,$weight)
    $pen.StartCap=$pen.EndCap=$pen.LineJoin='Round'
    $points=for($k=0;$k -lt $xy.Length;$k+=2){[Drawing.PointF]::new($xy[$k],$xy[$k+1])}
    $g.DrawLines($pen,[Drawing.PointF[]]$points)
    $pen.Dispose()
}
function Paint-Bang([int]$x){
    Paint-Shape @(($x-2),7,($x+2),7,($x+1.4),18,($x-1.4),18)
    $g.FillEllipse($paper,($x-2),20,4,4)
}
function Paint-Query([int]$x){
    Paint-Stroke @(($x-4),11,($x-2),8,($x+2),8,($x+4),10,($x+4),13,$x,16,$x,18) 3.2
    $g.FillEllipse($paper,($x-2),20,4,4)
}
$palette='728191','c88a56','8792bb','79b737','32ad72','87a961','e8ae23','ef7934','e24250','d75c66','418fde','0ab6a5'
foreach($size in 32,20){
    $top=if($size -eq 20){78}else{2}
    $stride=$size+6
    for($i=0;$i -lt $palette.Count;$i++){
        $g.ResetTransform()
        $g.TranslateTransform(2+38*($i%6),$top+$stride*[math]::Floor($i/6))
        $g.ScaleTransform($size/32,$size/32)
        $base=[Drawing.ColorTranslator]::FromHtml('#'+$palette[$i])
        $fill=[Drawing.SolidBrush]::new($base)
        $shade=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(100,0,0,0))
        $g.FillEllipse($shade,0,1,32,31)
        $g.FillEllipse($fill,0,0,32,30.5)
        switch($i){
            0 { Paint-Stroke @(10,13,11,10,14,9,16,11,16,15,12,16,12,19,16,20,16,24) 2.6
                $g.FillEllipse($paper,20,11,3,3) }
            1 { Paint-Shape @(5,9,10,8,15,10,15,24,10,22,5,23)
                Paint-Shape @(17,10,22,8,27,9,27,23,22,22,17,24)
                Paint-Stroke @(20,7,20,14,22,12,24,14,24,7) 1.4 }
            2 { Paint-Stroke @(7,16,25,16,18,9)
                Paint-Stroke @(25,16,18,23) }
            3 { Paint-Shape @(16,4,19,12,28,12,21,17,23,26,16,21,9,26,11,17,4,12,13,12) }
            4 { Paint-Stroke @(6,14,10,18,18,9) 2.9
                Paint-Stroke @(11,20,15,24,26,11) 3 }
            5 { Paint-Stroke @(7,16,13,22,25,10) 4 }
            6 { Paint-Query 12
                Paint-Bang 23 }
            7 { Paint-Query 16 }
            8 { Paint-Query 10
                Paint-Query 22 }
            9 { Paint-Stroke @(10,10,22,22) 4
                Paint-Stroke @(10,22,22,10) 4 }
            10 { Paint-Bang 16 }
            11 { Paint-Bang 12
                 Paint-Bang 20 }
        }
        $fill.Dispose()
        $shade.Dispose()
    }
}
$g.Dispose()
$png=Join-Path $PWD 'assets/review.png'
$atlas.Save($png,[Drawing.Imaging.ImageFormat]::Png)
$atlas.Dispose()
& 'C:/devkitPro/tools/bin/tex3ds.exe' -f rgba8888 -o build/review.t3x $png
if($LASTEXITCODE){throw 'Review icon conversion failed'}
$bytes=[IO.File]::ReadAllBytes((Resolve-Path build/review.t3x).Path)
$header="#pragma once`nstatic const unsigned char reviewData[]={`n"+($bytes -join ',')+"};`n"
[IO.File]::WriteAllText((Join-Path $PWD 'source/ui/review_data.hpp'),$header)
