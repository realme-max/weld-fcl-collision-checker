$ErrorActionPreference = "Stop"

$ProjectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
Set-Location $ProjectRoot

$BuildDir = Join-Path $ProjectRoot "build_step6"
if (Test-Path -LiteralPath $BuildDir) {
    Remove-Item -LiteralPath $BuildDir -Recurse -Force
}

function Invoke-Step {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Name,
        [Parameter(Mandatory = $true)]
        [scriptblock]$Command
    )

    Write-Host "==> $Name"
    & $Command
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed: $Name"
    }
}

function Assert-FileContains {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,
        [Parameter(Mandatory = $true)]
        [string]$Pattern
    )

    if (!(Test-Path -LiteralPath $Path)) {
        throw "Expected report not found: $Path"
    }
    if (!(Select-String -LiteralPath $Path -Pattern $Pattern -Quiet)) {
        throw "Expected pattern '$Pattern' not found in $Path"
    }
}

Invoke-Step "Configure Step 6" {
    cmake -S . -B build_step6 `
        -DCMAKE_TOOLCHAIN_FILE="C:\Users\wlj\vcpkg\scripts\buildsystems\vcpkg.cmake" `
        -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
}

Invoke-Step "Build Step 6" {
    cmake --build build_step6 --config Release
}

$Exe = ".\build_step6\Release\fcl_step6_demo.exe"

Invoke-Step "Run primitive safe sample" {
    & $Exe --tool config/samples/safe/tool_model.json --trajectory config/samples/safe/trajectory.json --scene config/samples/safe/scene_objects.json --safety-margin 5.0 --output output/smoke_safe_report.json
}
Assert-FileContains "output/smoke_safe_report.json" '"safe": true'

Invoke-Step "Run primitive warning sample" {
    & $Exe --tool config/samples/warning/tool_model.json --trajectory config/samples/warning/trajectory.json --scene config/samples/warning/scene_objects.json --safety-margin 5.0 --output output/smoke_warning_report.json
}
Assert-FileContains "output/smoke_warning_report.json" '"warning_points": 1'

Invoke-Step "Run primitive collision sample" {
    & $Exe --tool config/samples/collision/tool_model.json --trajectory config/samples/collision/trajectory.json --scene config/samples/collision/scene_objects.json --safety-margin 5.0 --output output/smoke_collision_report.json
}
Assert-FileContains "output/smoke_collision_report.json" '"collision_points": 1'

Invoke-Step "Run mesh collision sample" {
    & $Exe --tool config/samples/mesh/tool_model.json --trajectory config/samples/mesh/trajectory.json --scene config/samples/mesh/scene_objects.json --safety-margin 5.0 --output output/smoke_mesh_step6_report.json --verbose
}
Assert-FileContains "output/smoke_mesh_step6_report.json" '"diagnostics"'
Assert-FileContains "output/smoke_mesh_step6_report.json" '"workpiece_mesh"'
Assert-FileContains "output/smoke_mesh_step6_report.json" '"mesh_loader": "assimp"'

Invoke-Step "Inspect mesh scene" {
    & $Exe --tool config/samples/mesh/tool_model.json --trajectory config/samples/mesh/trajectory.json --scene config/samples/mesh/scene_objects.json --inspect-scene --diagnostics-output output/scene_diagnostics.json --verbose
}
Assert-FileContains "output/scene_diagnostics.json" '"metadata"'
Assert-FileContains "output/scene_diagnostics.json" '"trajectory"'
Assert-FileContains "output/scene_diagnostics.json" '"scene_objects"'
Assert-FileContains "output/scene_diagnostics.json" '"warnings"'

Write-Host "Step 6 smoke test passed."
