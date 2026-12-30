# Render the installer's left panel from the same game viewport and
# vector lettering as the download page. No external fonts or libraries.
param([Parameter(Mandatory)][string]$Depot, [Parameter(Mandatory)][string]$OutFile)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName WindowsBase,PresentationCore,PresentationFramework
function Get-Ink([string]$Hex) {
    [Windows.Media.SolidColorBrush]::new([Windows.Media.ColorConverter]::ConvertFromString($Hex))
}
$panel = [Windows.Media.DrawingVisual]::new()
$canvas = $panel.RenderOpen()
$canvas.PushTransform([Windows.Media.ScaleTransform]::new(3, 3))
$dark = Get-Ink '#171f20'
$cream = Get-Ink '#fff3db'
$amber = Get-Ink '#f2b459'
$canvas.DrawRectangle($dark, $null, [Windows.Rect]::new(0,0,164,314))

# The original 140.5 by 33 wordmark uses two groups and one repeated glyph.
[xml]$svg = Get-Content -LiteralPath (Join-Path $Depot 'wordmark.svg') -Raw
$canvas.PushTransform([Windows.Media.TranslateTransform]::new(12,20))
foreach ($row in $svg.svg.g) {
    $ink = Get-Ink $row.fill
    if ($row.transform) {
        if ($row.transform -notmatch '^translate\(([^ ]+) ([^)]+)\)$') { throw 'Unexpected title transform.' }
        $canvas.PushTransform([Windows.Media.TranslateTransform]::new([double]$Matches[1], [double]$Matches[2]))
    }
    foreach ($part in $row.path) {
        $canvas.DrawGeometry($ink, $null, [Windows.Media.Geometry]::Parse($part.d))
    }
    foreach ($copy in $row.use) {
        $canvas.PushTransform([Windows.Media.TranslateTransform]::new([double]$copy.x,0))
        $canvas.DrawGeometry($ink, $null, [Windows.Media.Geometry]::Parse($row.defs.path.d))
        $canvas.Pop()
    }
    if ($row.transform) { $canvas.Pop() }
}
$canvas.Pop()
$view = [Windows.Rect]::new(0,72,164,203)
$canvas.PushClip([Windows.Media.RectangleGeometry]::new($view))
$frame = [Windows.Media.Imaging.BitmapImage]::new([uri](Join-Path $Depot 'landing.jpg'))
$width = $frame.PixelWidth * $view.Height / $frame.PixelHeight
$canvas.DrawImage($frame, [Windows.Rect]::new(82-$width*.437,72,$width,203))
$canvas.Pop()
$canvas.DrawRectangle($amber, $null, [Windows.Rect]::new(12,290,8,8))
$caption = [Windows.Media.FormattedText]::new('VOLGA LANDING', [cultureinfo]'en-US', [Windows.FlowDirection]::LeftToRight,
    [Windows.Media.Typeface]::new('Consolas Bold'), 10.8, $cream, 3)
$canvas.DrawText($caption, [Windows.Point]::new(27,287))
$canvas.DrawRectangle($amber, $null, [Windows.Rect]::new(114,293,38,1))
$canvas.Pop()
$canvas.Close()
$target = [Windows.Media.Imaging.RenderTargetBitmap]::new(492,942,96,96,[Windows.Media.PixelFormats]::Pbgra32)
$target.Render($panel)
$rgb = [Windows.Media.Imaging.FormatConvertedBitmap]::new($target,[Windows.Media.PixelFormats]::Bgr24,$null,0)
$encoder = [Windows.Media.Imaging.BmpBitmapEncoder]::new()
$encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($rgb))
$out = [IO.File]::Create($OutFile)
try { $encoder.Save($out) } finally { $out.Dispose() }
