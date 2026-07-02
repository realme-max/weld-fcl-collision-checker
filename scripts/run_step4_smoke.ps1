$ErrorActionPreference = "Stop"

$ProjectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
Set-Location $ProjectRoot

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

Invoke-Step "Configure Step 4" {
    cmake -S . -B build_step4 -DCMAKE_PREFIX_PATH="E:\weld_fcl_project\deps\install"
}

Invoke-Step "Build Step 4" {
    cmake --build build_step4 --config Release
}

$Exe = ".\build_step4\Release\fcl_step4_demo.exe"

Invoke-Step "Run safe sample" {
    & $Exe --tool config/samples/safe/tool_model.json --trajectory config/samples/safe/trajectory.json --scene config/samples/safe/scene_objects.json --safety-margin 5.0 --output output/smoke_safe_report.json
}
Assert-FileContains "output/smoke_safe_report.json" '"safe": true'
Assert-FileContains "output/smoke_safe_report.json" '"collision_points": 0'
Assert-FileContains "output/smoke_safe_report.json" '"warning_points": 0'

Invoke-Step "Run warning sample" {
    & $Exe --tool config/samples/warning/tool_model.json --trajectory config/samples/warning/trajectory.json --scene config/samples/warning/scene_objects.json --safety-margin 5.0 --output output/smoke_warning_report.json
}
Assert-FileContains "output/smoke_warning_report.json" '"warning_points": 1'
Assert-FileContains "output/smoke_warning_report.json" '"collision_points": 0'

Invoke-Step "Run collision sample" {
    & $Exe --tool config/samples/collision/tool_model.json --trajectory config/samples/collision/trajectory.json --scene config/samples/collision/scene_objects.json --safety-margin 5.0 --output output/smoke_collision_report.json
}
Assert-FileContains "output/smoke_collision_report.json" '"collision_points": 1'
Assert-FileContains "output/smoke_collision_report.json" '"first_collision_index": 1'

Write-Host "Step 4 smoke test passed."
