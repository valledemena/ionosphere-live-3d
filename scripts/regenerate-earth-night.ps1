param([string]$Source, [string]$Out)
Add-Type -AssemblyName System.Drawing
$bi = [System.Drawing.Bitmap]::FromFile($Source)
$target = New-Object System.Drawing.Bitmap 2048, 1024
$g = [System.Drawing.Graphics]::FromImage($target)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.DrawImage($bi, 0, 0, 2048, 1024)
$target.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bi.Dispose(); $target.Dispose()

# Source SHA-256 assert (verified NASA source cfg)
$srcHash = (Get-FileHash $Source -Algorithm SHA256).Hash
if ($srcHash -ne "BFC05C5DE429E52DE8F6AB92FE0022DF2041F648A6983CB4FEDE68CCF05CE795") {
    throw "SOURCE HASH MISMATCH: expected BFC05... got $srcHash"
}
$actual = (Get-FileHash $Out -Algorithm SHA256).Hash
$expected = "8B29D841B4875CECF49402991A8D9E2A4C0DE80B26E70B9331894C0D9523A8B4"
if ($actual -ne $expected) { throw "TARGET HASH MISMATCH: expected $expected got $actual" } else { Write-Host "ok hash" }
Write-Host "ok: $Out"
Write-Host "target sha256: $actual"
Write-Host "source dims expected: 4096 x 2048; target dims: 2048 x 1024"
