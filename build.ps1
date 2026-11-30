param(
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Definition
$src  = Join-Path $root "src"
$res  = Join-Path $root "res"
$bin  = Join-Path $root "bin"
$obj  = Join-Path $root "obj"

foreach ($dir in @($src, $res)) {
    if (-not (Test-Path $dir)) {
        throw "Expected directory is missing: $dir"
    }
}
foreach ($dir in @($bin, $obj)) {
    if (-not (Test-Path $dir)) {
        New-Item -ItemType Directory -Path $dir | Out-Null
    }
}

$cl = Get-Command cl.exe -ErrorAction SilentlyContinue
$rc = Get-Command rc.exe -ErrorAction SilentlyContinue

if (-not $cl -or -not $rc) {
    throw @"
MSVC tools not found on PATH.

Run this script from a 'Developer Command Prompt for VS 2022',
or let .github/workflows/build.yml do it on windows-latest.
"@
}

Write-Host "==> Generating icon"
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root "tools\make_icon.ps1")
if ($LASTEXITCODE -ne 0) { throw "Icon generation failed" }

Write-Host "==> Compiling resources"
& $rc.Source /nologo /fo (Join-Path $obj "app.res") (Join-Path $res "app.rc")
if ($LASTEXITCODE -ne 0) { throw "Resource compilation failed" }

$sources = @(Get-ChildItem -Path $src -Filter *.c | ForEach-Object { $_.FullName })
if ($sources.Count -eq 0) {
    throw "No C sources found in $src"
}

$optimization = @(if ($Configuration -eq "Debug") { @("/Od", "/Zi") } else { @("/O2") })
$define       = @(if ($Configuration -eq "Debug") { @("/D_DEBUG") } else { @("/DNDEBUG") })

Write-Host "==> Compiling C sources"
& $cl.Source /nologo /W4 @optimization @define `
    /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS /D_CRT_SECURE_NO_WARNINGS `
    /I (Join-Path $root "res") `
    @sources `
    "/Fe:$(Join-Path $bin 'kitties.exe')" `
    /link /SUBSYSTEM:WINDOWS `
          (Join-Path $obj "app.res") `
          user32.lib gdi32.lib winhttp.lib windowscodecs.lib comctl32.lib ole32.lib
if ($LASTEXITCODE -ne 0) { throw "Compilation failed" }

Write-Host "==> Built $(Join-Path $bin 'kitties.exe')"
