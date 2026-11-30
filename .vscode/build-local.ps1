param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectDirectory
)

$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$root = (Get-Item -LiteralPath $workspace).Parent.FullName
$project = (Resolve-Path -LiteralPath $ProjectDirectory).Path
$rootPrefix = $root.TrimEnd('\') + '\'
if (-not $project.StartsWith($rootPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Project directory must be inside $root"
}

$letter = 'R','S','T','U','V','W','X','Y','Z' |
    Where-Object { -not (Test-Path "${_}:\") } |
    Select-Object -First 1
if (-not $letter) {
    throw 'No free temporary drive letter is available.'
}

$mapped = $false
try {
    & subst "${letter}:" $root
    if ($LASTEXITCODE -ne 0) { throw 'Could not create temporary drive mapping.' }
    $mapped = $true
    $driveRoot = "${letter}:\"
    $env:TEMP = Join-Path $driveRoot 'build-temp'
    $env:TMP = $env:TEMP
    New-Item -ItemType Directory -Force -Path $env:TEMP | Out-Null
    $mappedProject = Join-Path $driveRoot $project.Substring($rootPrefix.Length)
    Push-Location -LiteralPath $mappedProject
    try {
        & cmd /c build.bat
        $buildExitCode = $LASTEXITCODE
    } finally {
        Pop-Location
    }
} finally {
    if ($mapped) { & subst "${letter}:" /d }
}
exit $buildExitCode
