param([string]$SfmlRoot = $env:SFML_ROOT, [switch]$BuildOnly)
$ErrorActionPreference = 'Stop'
if (!$SfmlRoot) { $SfmlRoot = 'C:\SFML\SFML-2.6.2' }
if (!(Test-Path "$SfmlRoot/lib/sfml-graphics.lib")) { throw 'Set SFML_ROOT to the SFML 2.6 Visual C++ x64 SDK.' }
$locator = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$install = & $locator -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$install) { throw 'Install Visual Studio with Desktop development with C++.' }
$build = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force $build | Out-Null
Push-Location $PSScriptRoot
try {
    $setup = Join-Path $install 'VC\Auxiliary\Build\vcvars64.bat'
    $env:SCENE_SFML_SDK = (Resolve-Path $SfmlRoot).Path
    $env:SCENE_VC_SETUP = $setup
    $env:SCENE_BINARY = "build\scene-editor.exe"
    $runningPaths = @(Get-Process -Name "scene-editor*" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Path)
    if ($runningPaths -contains (Join-Path $PSScriptRoot $env:SCENE_BINARY)) {
        $env:SCENE_BINARY = "build\scene-editor-$PID.exe"
    }
    cmd.exe /d /c 'call "%SCENE_VC_SETUP%" >nul && cl /nologo /EHsc /MD /std:c++17 /O2 /utf-8 /I"%SCENE_SFML_SDK%\include" Engine\main.cpp /Fobuild\main.obj /Fe"%SCENE_BINARY%" /link /LIBPATH:"%SCENE_SFML_SDK%\lib" sfml-graphics.lib sfml-window.lib sfml-system.lib user32.lib'
    if ($LASTEXITCODE) { throw 'Compilation failed' }
    foreach ($module in 'graphics','window','system') {
        $source = "$SfmlRoot/bin/sfml-$module-2.dll"
        $dest = Join-Path $build "sfml-$module-2.dll"
        if (!(Test-Path $dest) -or (Get-FileHash $source).Hash -ne (Get-FileHash $dest).Hash) {
            Copy-Item $source $dest -Force
        }
    }
    if (!$BuildOnly) {
        & (Join-Path $PSScriptRoot $env:SCENE_BINARY)
        if ($LASTEXITCODE) { throw "Renderer exited with code $LASTEXITCODE" }
    }
} finally { Pop-Location }


