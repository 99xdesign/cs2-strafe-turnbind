# Build a_d_mouse.exe with MinGW-w64 (Windows only).
# Looks for a compiler on PATH first, then common MSYS2 locations.

$compiler = $null
$cmd = Get-Command g++ -ErrorAction SilentlyContinue
if ($cmd) { $compiler = $cmd.Source }

if (-not $compiler) {
    $candidates = @(
        "$env:MSYS2_MINGW\bin\g++.exe",
        'C:\msys64\mingw64\bin\g++.exe',
        'C:\msys64\mingw64\bin\c++.exe'
    )
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { $compiler = $candidate; break }
    }
}

if (-not $compiler) {
    Write-Error 'MinGW-w64 not found. Install MSYS2 + mingw-w64-x86_64-gcc, or add g++ to PATH.'
    exit 1
}

Write-Host "Using compiler: $compiler"
$compilerDir = Split-Path $compiler -Parent
if ($compilerDir) { $env:PATH = "$compilerDir;$env:PATH" }
& $compiler -O2 -std=c++20 -static -o a_d_mouse.exe a_d_mouse.cpp -lwinmm
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
Write-Host 'a_d_mouse.exe is ready.'
