Add-Type -AssemblyName System.Drawing

function Draw-Kolovrat {
    param($g, [float]$cx, [float]$cy, [float]$r, [float]$penW)
    $white = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(245,245,245), $penW)
    $red = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(190,40,40), $penW)
    for ($i = 0; $i -lt 8; $i++) {
        $ang = $i * [Math]::PI / 4
        $cos = [Math]::Cos($ang); $sin = [Math]::Sin($ang)
        $inner = New-Object System.Drawing.PointF(($cx + $cos * $r * 0.22), ($cy + $sin * $r * 0.22))
        $outer = New-Object System.Drawing.PointF(($cx + $cos * $r), ($cy + $sin * $r))
        $bend = New-Object System.Drawing.PointF(($outer.X - $sin * $r * 0.42), ($outer.Y + $cos * $r * 0.42))
        $pen = if ($i % 2 -eq 0) { $white } else { $red }
        $g.DrawLine($pen, $inner, $outer)
        $g.DrawLine($pen, $outer, $bend)
    }
}

$dir = Join-Path $PSScriptRoot '.github\assets'
New-Item -ItemType Directory -Path $dir -Force | Out-Null

$bmp = New-Object System.Drawing.Bitmap(1600, 600)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$g.Clear([System.Drawing.Color]::FromArgb(18,22,31))
Draw-Kolovrat $g 430 300 170 14
$font = New-Object System.Drawing.Font('Segoe UI', 96, [System.Drawing.FontStyle]::Bold)
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(245,245,245))
$g.DrawString('SlavicPASTA', $font, $brush, 720, 240)
$bmp.Save((Join-Path $dir 'slavicpasta_banner.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

$bmp = New-Object System.Drawing.Bitmap(512, 512)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
$g.Clear([System.Drawing.Color]::FromArgb(18,22,31))
Draw-Kolovrat $g 256 256 170 12
$bmp.Save((Join-Path $dir 'slavicpasta_logo.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

$bmp = New-Object System.Drawing.Bitmap(800, 200)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::FromArgb(18,22,31))
$font = New-Object System.Drawing.Font('Segoe UI', 60, [System.Drawing.FontStyle]::Bold)
$g.DrawString('SlavicPASTA', $font, $brush, 20, 50)
$bmp.Save((Join-Path $dir 'slavicpasta_text.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

Get-ChildItem -LiteralPath $dir -Filter 'israelpasta_*' -File | Remove-Item -Force
'assets regenerated'
