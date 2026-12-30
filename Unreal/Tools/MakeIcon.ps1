# Draw the shipping icon at native Windows icon sizes.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$Directory = Join-Path $PSScriptRoot '../Build/Windows'
New-Item -Type Directory -Force -Path $Directory | Out-Null
$Sizes = @(16,24,32,48,64,128,256)
$Pixels = [System.Collections.Generic.List[byte[]]]::new()
foreach ($Size in $Sizes) {
    $Image = [System.Drawing.Bitmap]::new($Size,$Size)
    $G = [System.Drawing.Graphics]::FromImage($Image)
    $G.SmoothingMode = 'AntiAlias'
    $G.ScaleTransform(($Size/256.0),($Size/256.0))
    function Draw-IconRegion([string]$Color,[int[]]$xy) {
        $Brush = [System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($Color))
        $Points = [System.Collections.Generic.List[System.Drawing.Point]]::new()
        for ($j=0;$j -lt $xy.Length;$j+=2) {
            $Points.Add([System.Drawing.Point]::new($xy[$j],$xy[$j+1]))
        }
        $G.FillPolygon($Brush,$Points.ToArray())
        $Brush.Dispose()
    }
    Draw-IconRegion '#152A36' @(32,5,224,5,251,32,251,224,224,251,32,251,5,224,5,32)
    Draw-IconRegion '#F1B74F' @(36,17,220,17,239,36,239,220,220,239,36,239,17,220,17,36)
    Draw-IconRegion '#253947' @(40,26,216,26,230,40,230,216,216,230,40,230,26,216,26,40)
    $Sun = [System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml('#FFD375'))
    $G.FillEllipse($Sun,50,43,154,154)
    $Sun.Dispose()
    Draw-IconRegion '#CF5734' @(27,132,74,102,113,129,113,105,157,135,157,104,229,155,229,216,215,229,39,229,27,216)
    Draw-IconRegion '#13232F' @(164,185,174,58,192,58,202,185)
    Draw-IconRegion '#13232F' @(170,56,195,56,195,66,170,66)
    Draw-IconRegion '#E5BC78' @(172,79,194,79,195,89,171,89)
    Draw-IconRegion '#E5BC78' @(170,102,195,102,196,112,169,112)
    Draw-IconRegion '#13232F' @(26,160,92,119,151,152,151,139,230,181,230,216,216,230,40,230,26,216)
    foreach ($X in 48,82,116,150,184) {
        Draw-IconRegion '#FCB846' @($X,174,($X+19),174,($X+19),202,$X,202)
    }
    $Stream = [IO.MemoryStream]::new()
    $Image.Save($Stream,[Drawing.Imaging.ImageFormat]::Png)
    $Pixels.Add($Stream.ToArray())
    $Stream.Dispose()
    $G.Dispose()
    $Image.Dispose()
}
$Dest = [IO.File]::Create((Join-Path $Directory 'Application.ico'))
$Write = [IO.BinaryWriter]::new($Dest)
try {
    $Write.Write([int16]0)
    $Write.Write([int16]1)
    $Write.Write([int16]$Sizes.Count)
    $Offset = 6+16*$Sizes.Count
    for ($i=0;$i -lt $Sizes.Count;$i++) {
        $Write.Write([byte]($Sizes[$i]%256))
        $Write.Write([byte]($Sizes[$i]%256))
        $Write.Write([int16]0)
        $Write.Write([int16]1)
        $Write.Write([int16]32)
        $Write.Write([int32]$Pixels[$i].Length)
        $Write.Write([int32]$Offset)
        $Offset+=$Pixels[$i].Length
    }
    foreach ($Data in $Pixels) { $Write.Write([byte[]]$Data) }
} finally {
    $Write.Dispose()
}
