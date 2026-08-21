$ErrorActionPreference = 'Stop'
$root = Get-Location
$build = Join-Path $root 'build'
cmake -S $root -B $build
cmake --build $build --config Debug
$exe = Get-ChildItem $build -Recurse -Filter *.exe | Where-Object { $_.Name -notmatch '^(ALL_BUILD|ZERO_CHECK|INSTALL|CMake)' } | Select-Object -First 1
if (-not $exe) { throw 'EXE not found' }
& $exe.FullName
