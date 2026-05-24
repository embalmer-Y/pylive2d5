param(
    [Parameter(Mandatory = $true)]
    [string]$Patch,

    [ValidateSet("apply", "revert", "check", "check-revert")]
    [string]$Action = "apply",

    [string]$RepoRoot = ""
)

$ErrorActionPreference = "Stop"

function Resolve-RepositoryRoot {
    param(
        [string]$ExplicitRepoRoot,
        [string]$ScriptRoot
    )

    if ($ExplicitRepoRoot -and $ExplicitRepoRoot.Trim() -ne "") {
        return (Resolve-Path -Path $ExplicitRepoRoot).Path
    }

    # bindings/python/scripts -> repository root
    return (Resolve-Path -Path (Join-Path $ScriptRoot "../../..")).Path
}

function Resolve-PatchPath {
    param(
        [string]$PatchArgument,
        [string]$ResolvedRepoRoot
    )

    $candidates = @()

    # 1) As-is (absolute or relative to current directory).
    $candidates += $PatchArgument

    # 2) Relative to repository root.
    $candidates += (Join-Path $ResolvedRepoRoot $PatchArgument)

    # 3) Relative to default patch directory under bindings/python/patches.
    $candidates += (Join-Path $ResolvedRepoRoot (Join-Path "bindings/python/patches" $PatchArgument))

    # 4) If extension omitted, try .patch variants.
    if (-not $PatchArgument.EndsWith(".patch", [System.StringComparison]::OrdinalIgnoreCase)) {
        $candidates += "$PatchArgument.patch"
        $candidates += (Join-Path $ResolvedRepoRoot "$PatchArgument.patch")
        $candidates += (Join-Path $ResolvedRepoRoot (Join-Path "bindings/python/patches" "$PatchArgument.patch"))
    }

    foreach ($candidate in $candidates) {
        if (Test-Path -Path $candidate) {
            return (Resolve-Path -Path $candidate).Path
        }
    }

    throw "Patch file not found. Tried: $($candidates -join '; ')"
}

$repoRootPath = Resolve-RepositoryRoot -ExplicitRepoRoot $RepoRoot -ScriptRoot $PSScriptRoot
$patchPath = Resolve-PatchPath -PatchArgument $Patch -ResolvedRepoRoot $repoRootPath

Write-Host "[patch] repo: $repoRootPath"
Write-Host "[patch] file: $patchPath"
Write-Host "[patch] action: $Action"

switch ($Action) {
    "apply" {
        git -C $repoRootPath apply $patchPath
    }
    "revert" {
        git -C $repoRootPath apply -R $patchPath
    }
    "check" {
        git -C $repoRootPath apply --check $patchPath
    }
    "check-revert" {
        git -C $repoRootPath apply --check -R $patchPath
    }
}

if ($LASTEXITCODE -ne 0) {
    throw "git apply failed with exit code $LASTEXITCODE"
}

Write-Host "[patch] done"
