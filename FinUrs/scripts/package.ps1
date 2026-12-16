param(
    [Parameter(Mandatory=$true)][string]$QtPath
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "build\FinUrs.exe"
$deploy = Join-Path $QtPath "bin\windeployqt.exe"
if (!(Test-Path $exe)) { throw "Build FinUrs first." }
if (!(Test-Path $deploy)) { throw "windeployqt.exe not found." }
$stage = Join-Path ([IO.Path]::GetTempPath()) ("FinUrs-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $stage | Out-Null
try {
    Copy-Item $exe $stage
    $env:Path = "$(Join-Path $QtPath 'bin');$env:Path"
    & $deploy --release --compiler-runtime (Join-Path $stage "FinUrs.exe")
    if ($LASTEXITCODE -ne 0) { throw "windeployqt failed." }
    foreach ($plugin in @("platforms\qwindows.dll","sqldrivers\qsqlite.dll")) {
        if (!(Test-Path (Join-Path $stage $plugin))) { throw "Missing plugin: $plugin" }
    }
    $archive = Join-Path $root "FinUrs-v3.0-Windows.zip"
    Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $archive -Force
    Write-Host "Created $archive"
} finally {
    Remove-Item -LiteralPath $stage -Recurse -Force
}
