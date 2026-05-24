Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$RepoRoot = Split-Path -Parent (Split-Path -Parent $ProjectRoot)
$ThirdPartyRoot = Join-Path $RepoRoot "Samples/OpenGL/thirdParty"

Write-Host "[prepare] Project root: $ProjectRoot"

python -m pip install pybind11 scikit-build-core cmake

if (-not (Test-Path (Join-Path $ThirdPartyRoot "glew/build/cmake/CMakeLists.txt"))) {
    Write-Host "[prepare] Downloading GLEW and GLFW..."
    Push-Location $ThirdPartyRoot
    try {
        $ProgressPreference = 'SilentlyContinue'

        Invoke-WebRequest -Uri "https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.zip" -OutFile glew.zip
        Expand-Archive -Force glew.zip .
        if (Test-Path glew) { Remove-Item -Recurse -Force glew }
        Rename-Item glew-2.2.0 glew
        Remove-Item glew.zip

        Invoke-WebRequest -Uri "https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip" -OutFile glfw.zip
        Expand-Archive -Force glfw.zip .
        if (Test-Path glfw) { Remove-Item -Recurse -Force glfw }
        Rename-Item glfw-3.4 glfw
        Remove-Item glfw.zip
    }
    finally {
        Pop-Location
    }
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    throw "Visual Studio Installer was not found. Install Visual Studio Build Tools with the MSVC C++ workload."
}

$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw "No Visual Studio installation with MSVC x64 tools was found."
}

$devCmd = Join-Path $vsPath "Common7\Tools\VsDevCmd.bat"
if (-not (Test-Path $devCmd)) {
    throw "VsDevCmd.bat was not found under $vsPath."
}

Write-Host "[prepare] Visual Studio tools found at: $vsPath"
Write-Host "[prepare] Dependency preparation complete."
