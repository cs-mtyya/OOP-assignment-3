Add-Type -AssemblyName System.Drawing

$assetDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$outputPath = Join-Path $assetDir 'AppIcon.ico'
$sizes = @(256, 128, 64, 48, 32, 16)
$pngFrames = New-Object 'System.Collections.Generic.List[byte[]]'

foreach ($size in $sizes) {
    $bitmap = [System.Drawing.Bitmap]::new($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $graphics.Clear([System.Drawing.Color]::Black)
    $graphics.ScaleTransform($size / 768.0, $size / 768.0)

    $white = [System.Drawing.Color]::White
    $gridPen = [System.Drawing.Pen]::new($white, 22.0)
    $gridPen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $gridPen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $markPen = [System.Drawing.Pen]::new($white, 34.0)
    $markPen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $markPen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $slashPen = [System.Drawing.Pen]::new($white, 20.0)
    $slashPen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $slashPen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $ringPen = [System.Drawing.Pen]::new($white, 23.0)

    # The long, rounded 3x3 grid from the supplied image.
    $graphics.DrawLine($gridPen, 299, 151, 299, 626)
    $graphics.DrawLine($gridPen, 472, 151, 472, 626)
    $graphics.DrawLine($gridPen, 133, 312, 635, 312)
    $graphics.DrawLine($gridPen, 133, 475, 635, 475)

    # Upper-left and lower-right X marks.
    $graphics.DrawLine($markPen, 158, 178, 253, 266)
    $graphics.DrawLine($markPen, 253, 178, 158, 266)
    $graphics.DrawLine($markPen, 531, 524, 617, 611)
    $graphics.DrawLine($markPen, 617, 524, 531, 611)

    # Three slashed-circle marks, matching the distinctive supplied logo.
    $graphics.DrawEllipse($ringPen, 508, 160, 124, 124)
    $graphics.DrawLine($slashPen, 508, 285, 650, 143)
    $graphics.DrawEllipse($ringPen, 327, 337, 119, 119)
    $graphics.DrawLine($slashPen, 316, 465, 457, 324)
    $graphics.DrawEllipse($ringPen, 147, 499, 119, 119)
    $graphics.DrawLine($slashPen, 137, 640, 277, 500)

    $memory = New-Object System.IO.MemoryStream
    $bitmap.Save($memory, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngBytes = $memory.ToArray()
    $pngFrames.Add($pngBytes)
    if ($size -eq 256) {
        [System.IO.File]::WriteAllBytes((Join-Path $assetDir 'AppIcon.png'), $pngBytes)
    }

    $memory.Dispose()
    $gridPen.Dispose()
    $markPen.Dispose()
    $slashPen.Dispose()
    $ringPen.Dispose()
    $graphics.Dispose()
    $bitmap.Dispose()
}

$stream = [System.IO.File]::Open($outputPath, [System.IO.FileMode]::Create, [System.IO.FileAccess]::Write)
$writer = [System.IO.BinaryWriter]::new($stream)
$writer.Write([UInt16]0)
$writer.Write([UInt16]1)
$writer.Write([UInt16]$sizes.Count)

$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $size = $sizes[$i]
    $dimension = if ($size -eq 256) { [byte]0 } else { [byte]$size }
    $writer.Write($dimension)
    $writer.Write($dimension)
    $writer.Write([byte]0)
    $writer.Write([byte]0)
    $writer.Write([UInt16]1)
    $writer.Write([UInt16]32)
    $writer.Write([UInt32]$pngFrames[$i].Length)
    $writer.Write([UInt32]$offset)
    $offset += $pngFrames[$i].Length
}
foreach ($frame in $pngFrames) { $writer.Write($frame) }
$writer.Dispose()
$stream.Dispose()
Write-Output "Created $outputPath"
