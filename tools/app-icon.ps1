$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
Add-Type -AssemblyName System.Drawing
# Original rook with a chessboard cutout. Render both Homebrew Launcher sizes.
foreach($size in 48,24){
    $bmp=[Drawing.Bitmap]::new($size,$size)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode='AntiAlias'
    $g.Clear([Drawing.ColorTranslator]::FromHtml('#1b201d'))
    $g.ScaleTransform($size/48,$size/48)
    $lime=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#a9df70'))
    $cream=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#f4f5ee'))
    $ink=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#1b201d'))
    function Fill-PathShape($brush,$coords){
        $points=for($k=0;$k -lt $coords.Length;$k+=2){[Drawing.Point]::new($coords[$k],$coords[$k+1])}
        $g.FillPolygon($brush,[Drawing.Point[]]$points)
    }
    Fill-PathShape $cream @(10,7,16,7,16,13,21,13,21,7,27,7,27,13,32,13,32,7,38,7,38,18,33,22,15,22,10,18)
    Fill-PathShape $lime @(15,24,33,24,34,32,39,36,39,40,9,40,9,36,14,32)
    $g.FillRectangle($ink,20,24,4,4)
    $g.FillRectangle($ink,24,28,4,4)
    $g.FillRectangle($ink,20,32,4,4)
    $g.Dispose()
    foreach($brush in $lime,$cream,$ink){$brush.Dispose()}
    $bmp.Save((Join-Path $PWD "assets/Chess3DS-$size.png"),[Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}
