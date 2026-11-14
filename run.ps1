param([string]$SfmlRoot = $env:SFML_ROOT, [switch]$BuildOnly)
$ErrorActionPreference = 'Stop'
if (!$SfmlRoot) { $SfmlRoot = 'C:\SFML_GCC\SFML-2.6.2' }
if (!(Test-Path "$SfmlRoot/include/SFML/Graphics.hpp")) { throw 'Set SFML_ROOT to an extracted SFML 2.6 MinGW SDK.' }
$compiler = (Get-Command g++ -ErrorAction Stop).Source
$build = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force $build | Out-Null
$exe = Join-Path $build 'renderer.exe'
& $compiler -std=c++17 -O2 -Wall -Wextra "$PSScriptRoot/Engine/main.cpp" "-I$SfmlRoot/include" "-L$SfmlRoot/lib" -lsfml-graphics -lsfml-window -lsfml-system -o $exe
if ($LASTEXITCODE) { throw 'Compilation failed' }
foreach ($module in 'graphics','window','system') {
    Copy-Item "$SfmlRoot/bin/sfml-$module-2.dll" $build -Force
}
if (!$BuildOnly) {
    Push-Location $PSScriptRoot
    try { & $exe } finally { Pop-Location }
}
