param([string]$Zig = "zig")
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
& $Zig cc -target x86_64-windows-gnu -Os -s -Wall -Werror -ffreestanding -nostdlib '-Wl,--entry,start' '-Wl,--subsystem,windows' night.c -luser32 -lgdi32 -lkernel32 -o build/WB-Night.exe
if ($LASTEXITCODE) { throw "Launcher build failed" }
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /optimize+ /platform:x64 /target:winexe /out:build/NightPatch.exe /resource:files.txt /resource:colors.txt /resource:build/WB-Night.exe,WB-Night.exe Patch.cs
if ($LASTEXITCODE) { throw "Patcher build failed" }
