param([string]$Zig = "zig", [string]$Client)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
& $Zig cc -target x86_64-windows-gnu -Os -Wall -Werror -ffreestanding -nostdlib '-Wl,--entry,start' test_filter.c -lkernel32 -o build/test.exe
if ($LASTEXITCODE) { throw "Filter test build failed" }
& ./build/test.exe
if ($LASTEXITCODE) { throw "Filter test failed: $LASTEXITCODE" }
Write-Host "Filter OK"
$root = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
New-Item -ItemType Directory $root | Out-Null
function Invoke-NightTest($sourcePath, $targetPath, $expected) {
    $proc = Start-Process ./build/NightPatch.exe -ArgumentList ('"{0}" "{1}"' -f $sourcePath,$targetPath) -Wait -PassThru -WindowStyle Hidden
    if ($proc.ExitCode -ne $expected) { throw "Unexpected exit code $($proc.ExitCode)" }
}
try {
    $dest = Join-Path $root "Night test"
    Set-Content (Join-Path $root "audioplayers_windows_plugin.dll") "wrong version"
    Invoke-NightTest $root $dest 2
    if ((Test-Path $dest) -or (Get-ChildItem $root -Directory -Force)) { throw "Incomplete cleanup" }
    New-Item -ItemType Directory $dest | Out-Null
    Invoke-NightTest $root $dest 2
    if (!(Test-Path $dest)) { throw "Destination removed" }
    Write-Host "Rejection OK"
    if ($Client) {
        Add-Type -AssemblyName System.Drawing
        $copy = Join-Path $root "Dark copy"
        Invoke-NightTest $Client $copy 0
        foreach ($line in Get-Content files.txt -Encoding UTF8) {
            $before,$after,$path = $line -split ' ',3
            if ((Get-FileHash (Join-Path $Client $path)).Hash -ne $before) { throw $path }
            $file = Join-Path $copy $path
            if ($after -eq "png") {
                $img = [Drawing.Bitmap]::new($file)
                try {
                    if ($img.GetPixel(20,20).A -ne 0 -or $img.GetPixel(145,80).A -eq 0) { throw $path }
                } finally { $img.Dispose() }
            } else {
                if ($after -eq "-") { $after = $before }
                if ((Get-FileHash $file).Hash -ne $after) { throw $path }
            }
        }
        if ((Get-FileHash "$copy/WB-Night.exe").Hash -ne (Get-FileHash build/WB-Night.exe).Hash) { throw "Launcher mismatch" }
        Invoke-NightTest $Client $copy 2
        Write-Host "Client OK"
    }
} finally {
    if ((Split-Path $root -Leaf) -match '^[0-9a-f-]{36}$' -and [IO.Directory]::GetParent($root).FullName -eq [IO.Path]::GetTempPath().TrimEnd('\')) {
        Remove-Item -LiteralPath $root -Recurse -Force
    }
}
