param([string]$OutputDirectory = "$PSScriptRoot/../../docs/media/ps4")
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
[void][System.IO.Directory]::CreateDirectory($OutputDirectory)

function New-Artwork([int]$Width, [int]$Height, [string]$Name, [bool]$Banner) {
    $image = New-Object System.Drawing.Bitmap($Width, $Height, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb))
    $g = [System.Drawing.Graphics]::FromImage($image)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $rect = New-Object System.Drawing.Rectangle(0, 0, $Width, $Height)
    $gradient = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, ([System.Drawing.Color]::FromArgb(26, 34, 32)), ([System.Drawing.Color]::FromArgb(7, 10, 12)), 35)
    $g.FillRectangle($gradient, $rect)
    $grid = New-Object System.Drawing.Pen(([System.Drawing.Color]::FromArgb(22, 155, 196, 150)), 1)
    for ($x = 0; $x -lt $Width; $x += 48) { $g.DrawLine($grid, $x, 0, $x, $Height) }
    for ($y = 0; $y -lt $Height; $y += 48) { $g.DrawLine($grid, 0, $y, $Width, $y) }
    $lime = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(176, 238, 71))
    $white = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(235, 240, 232))
    $muted = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(151, 166, 155))
    $city = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(12, 18, 19))
    $outline = New-Object System.Drawing.Pen(([System.Drawing.Color]::FromArgb(43, 62, 49)), 2)
    $random = New-Object System.Random(2011)
    for ($x = 0; $x -lt $Width; $x += 34) {
        $h = $random.Next([int]($Height * 0.08), [int]($Height * 0.38))
        $g.FillRectangle($city, $x, ($Height - $h), 30, $h)
        $g.DrawLine($outline, $x, ($Height - $h), ($x + 30), ($Height - $h))
    }
    if ($Banner) { $left = 92; $top = 92; $titleSize = 168; $smallSize = 25 }
    else { $left = 43; $top = 122; $titleSize = 146; $smallSize = 20 }
    $font = New-Object System.Drawing.Font('Arial', $titleSize, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel))
    $small = New-Object System.Drawing.Font('Arial', $smallSize, ([System.Drawing.FontStyle]::Bold), ([System.Drawing.GraphicsUnit]::Pixel))
    $label = New-Object System.Drawing.Font('Arial', 15, ([System.Drawing.FontStyle]::Regular), ([System.Drawing.GraphicsUnit]::Pixel))
    $g.FillRectangle($lime, $left, ($top - 28), 56, 5)
    $g.DrawString('COD', $small, $muted, [single]($left + 72), [single]($top - 39))
    $g.DrawString('MW3', $font, $white, [single]($left - 9), [single]$top)
    $g.DrawString('RECOMPILED', $small, $lime, [single]$left, [single]($top + $titleSize + 8))
    $g.DrawString('FOR PS4', $label, $muted, [single]($left + 2), [single]($top + $titleSize + 44))
    if ($Banner) {
        $g.DrawString('CAMPAIGN  /  ALPHA 1', $small, $white, [single]($Width - 460), [single]($Height - 120))
        $g.DrawString('UNOFFICIAL COMMUNITY PORT', $label, $muted, [single]($Width - 460), [single]($Height - 79))
        $accent = New-Object System.Drawing.Pen(([System.Drawing.Color]::FromArgb(100, 176, 238, 71)), 3)
        $g.DrawLine($accent, ($Width - 520), 90, ($Width - 650), ($Height - 65))
        $accent.Dispose()
    }
    $g.FillRectangle($lime, 0, ($Height - 7), $Width, 7)
    $image.Save((Join-Path $OutputDirectory $Name), [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $image.Dispose()
    foreach ($item in @($gradient, $grid, $lime, $white, $muted, $city, $outline, $font, $small, $label)) { $item.Dispose() }
}
New-Artwork 512 512 'icon0.png' $false
New-Artwork 1440 540 'banner.png' $true
