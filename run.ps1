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
    cmd.exe /d /c 'call "%SCENE_VC_SETUP%" >nul && cl /nologo /EHsc /MD /std:c++17 /O2 /utf-8 /I"%SCENE_SFML_SDK%\include" Engine\main.cpp /Fobuild\main.obj /Febuild\scene-editor.exe /link /LIBPATH:"%SCENE_SFML_SDK%\lib" sfml-graphics.lib sfml-window.lib sfml-system.lib user32.lib'
    if ($LASTEXITCODE) { throw 'Compilation failed' }
    foreach ($module in 'graphics','window','system') {
        $source = "$SfmlRoot/bin/sfml-$module-2.dll"
        $dest = Join-Path $build "sfml-$module-2.dll"
        if (!(Test-Path $dest) -or (Get-FileHash $source).Hash -ne (Get-FileHash $dest).Hash) {
            Copy-Item $source $dest -Force
        }
    }
    if (!$BuildOnly) {
        & "$build/scene-editor.exe"
        if ($LASTEXITCODE) { throw "Renderer exited with code $LASTEXITCODE" }
    }
} finally { Pop-Location }

