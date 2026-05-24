Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    throw "Visual Studio Installer was not found. Run scripts/prepare_windows.ps1 after installing Build Tools."
}

$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw "No Visual Studio installation with MSVC x64 tools was found."
}

$devCmd = Join-Path $vsPath "Common7\Tools\VsDevCmd.bat"
if (-not (Test-Path $devCmd)) {
    throw "VsDevCmd.bat was not found under $vsPath."
}

Push-Location $ProjectRoot
try {
    $environment = & cmd.exe /c ('call "' + $devCmd + '" -arch=x64 -host_arch=x64 >nul && set')
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to initialize the Visual Studio developer environment."
    }

    foreach ($entry in $environment) {
        $separator = $entry.IndexOf('=')
        if ($separator -lt 1) {
            continue
        }

        $name = $entry.Substring(0, $separator)
        $value = $entry.Substring($separator + 1)
        Set-Item -Path ("Env:{0}" -f $name) -Value $value
    }

    python -m pip install -v --no-build-isolation .
}
finally {
    Pop-Location
}
