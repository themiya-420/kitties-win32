$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$toolsDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$root     = Split-Path -Parent $toolsDir
$out      = Join-Path $root "res\app.ico"

$size = 64
$bitmap = New-Object System.Drawing.Bitmap($size, $size)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality

$background = [System.Drawing.Color]::FromArgb(255, 24, 26, 32)
$accent     = [System.Drawing.Color]::FromArgb(255, 255, 190, 111)
$fur        = [System.Drawing.Color]::FromArgb(255, 255, 222, 176)
$ink        = [System.Drawing.Color]::FromArgb(255, 30, 30, 36)
$nose       = [System.Drawing.Color]::FromArgb(255, 225, 138, 106)

$graphics.Clear($background)

# Rounded dark tile.
$path = New-Object System.Drawing.Drawing2D.GraphicsPath
$radius = 14
$rect = New-Object System.Drawing.Rectangle(2, 2, ($size - 4), ($size - 4))
$path.AddArc($rect.X, $rect.Y, $radius, $radius, 180, 90)
$path.AddArc($rect.Right - $radius, $rect.Y, $radius, $radius, 270, 90)
$path.AddArc($rect.Right - $radius, $rect.Bottom - $radius, $radius, $radius, 0, 90)
$path.AddArc($rect.X, $rect.Bottom - $radius, $radius, $radius, 90, 90)
$path.CloseFigure()
$bgBrush = New-Object System.Drawing.SolidBrush($background)
$graphics.FillPath($bgBrush, $path)

# Ears.
$earBrush = New-Object System.Drawing.SolidBrush($accent)
$leftEar = @(
    (New-Object System.Drawing.Point(14, 30)),
    (New-Object System.Drawing.Point(20, 12)),
    (New-Object System.Drawing.Point(31, 23))
)
$rightEar = @(
    (New-Object System.Drawing.Point(50, 30)),
    (New-Object System.Drawing.Point(44, 12)),
    (New-Object System.Drawing.Point(33, 23))
)
$graphics.FillPolygon($earBrush, $leftEar)
$graphics.FillPolygon($earBrush, $rightEar)

# Head.
$furBrush = New-Object System.Drawing.SolidBrush($fur)
$graphics.FillEllipse($furBrush, 13, 20, 38, 34)

# Eyes.
$inkBrush = New-Object System.Drawing.SolidBrush($ink)
$graphics.FillEllipse($inkBrush, 24, 34, 4, 6)
$graphics.FillEllipse($inkBrush, 38, 34, 4, 6)

# Nose.
$noseBrush = New-Object System.Drawing.SolidBrush($nose)
$graphics.FillPolygon($noseBrush, @(
    (New-Object System.Drawing.Point(29, 44)),
    (New-Object System.Drawing.Point(35, 44)),
    (New-Object System.Drawing.Point(32, 48))
))

# Whiskers.
$whiskerPen = New-Object System.Drawing.Pen($accent, 1.5)
$graphics.DrawLine($whiskerPen, 11, 42, 23, 44)
$graphics.DrawLine($whiskerPen, 11, 48, 23, 47)
$graphics.DrawLine($whiskerPen, 53, 42, 41, 44)
$graphics.DrawLine($whiskerPen, 53, 48, 41, 47)

# Save as an ICO container holding a PNG payload (supported since Vista).
$pngStream = New-Object System.IO.MemoryStream
$bitmap.Save($pngStream, [System.Drawing.Imaging.ImageFormat]::Png)
$png = $pngStream.ToArray()

$icoStream = New-Object System.IO.MemoryStream
$writer = New-Object System.IO.BinaryWriter($icoStream)
$writer.Write([UInt16]0)      # reserved
$writer.Write([UInt16]1)      # type: icon
$writer.Write([UInt16]1)      # image count
$writer.Write([Byte]$size)    # width
$writer.Write([Byte]$size)    # height
$writer.Write([Byte]0)        # palette size
$writer.Write([Byte]0)        # reserved
$writer.Write([UInt16]1)      # color planes
$writer.Write([UInt16]32)     # bits per pixel
$writer.Write([UInt32]$png.Length)
$writer.Write([UInt32]22)     # offset of image data
$writer.Write($png)
$writer.Flush()

[System.IO.File]::WriteAllBytes($out, $icoStream.ToArray())

$bgBrush.Dispose()
$earBrush.Dispose()
$furBrush.Dispose()
$inkBrush.Dispose()
$noseBrush.Dispose()
$whiskerPen.Dispose()
$path.Dispose()
$graphics.Dispose()
$bitmap.Dispose()
$pngStream.Dispose()
$icoStream.Dispose()

Write-Host "Generated $out"
