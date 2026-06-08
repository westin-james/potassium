param(
    [string]$ExePath = ""
)

$ErrorActionPreference = "Stop"

function Resolve-PotassiumExe {
    param([string]$ProvidedPath)

    if ($ProvidedPath) {
        if (-not (Test-Path $ProvidedPath)) {
            throw "Executable not found at '$ProvidedPath'."
        }
        return (Resolve-Path $ProvidedPath).Path
    }

    $candidates = @(
        ".\build\Debug\potassium.exe",
        ".\build\potassium.exe",
        ".\build\Release\potassium.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) {
            return (Resolve-Path $candidate).Path
        }
    }

    throw "Could not find potassium.exe. Build the project first or pass -ExePath."
}

function Assert-CommandSucceeded {
    param(
        [int]$ExitCode,
        [string]$Context
    )

    if ($ExitCode -ne 0) {
        throw "$Context failed with exit code $ExitCode."
    }
}

$exe = Resolve-PotassiumExe -ProvidedPath $ExePath

$textReport = & $exe scan tests/sample_projects/boost_string | Out-String
Assert-CommandSucceeded -ExitCode $LASTEXITCODE -Context "Text scan"
if ($textReport -notmatch "boost") {
    throw "Text scan did not mention boost."
}

$jsonReport = & $exe scan tests/sample_projects/boost_string --json | Out-String
Assert-CommandSucceeded -ExitCode $LASTEXITCODE -Context "JSON scan"
$json = $jsonReport | ConvertFrom-Json
if (-not $json.dependencies) {
    throw "JSON scan did not return dependencies."
}
if (-not ($json.dependencies.name -contains "boost")) {
    throw "JSON scan did not contain the boost dependency."
}

$ignoreReport = & $exe scan . --ignore build | Out-String
Assert-CommandSucceeded -ExitCode $LASTEXITCODE -Context "Ignore scan"
if ($ignoreReport -match "build/") {
    throw "Ignore scan still reported build paths."
}

Write-Host "Smoke tests passed"
