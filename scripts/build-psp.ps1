param(
    [switch]$Clean,
    [string]$Lang = "en",
    [switch]$DebugBuild,
    [switch]$Benchmark,
    [string]$Image = "pspdev/pspdev:latest"
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

# Verifica se o Docker Desktop esta rodando
$null = docker info --format '{{.ServerVersion}}' 2>$null
if ($LASTEXITCODE -ne 0) {
    Write-Error "Docker daemon nao esta em execucao. Abra o Docker Desktop e tente novamente."
    exit 1
}

$MakeArgs = @()
if ($Clean) {
    $MakeArgs += "clean"
} else {
    $MakeArgs += "CONFIG_LANG=$Lang"
    if ($DebugBuild) { $MakeArgs += "DEBUG=1" }
    if ($Benchmark) { $MakeArgs += "BENCHMARK=1" }
}

Write-Host ">> Compilando ShadowCategories via Docker ($Image): make $($MakeArgs -join ' ')..." -ForegroundColor Cyan
docker run --rm -v "${RepoRoot}:/workspace" -w /workspace $Image make @MakeArgs

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$Prx = Join-Path $RepoRoot "category_lite.prx"
if (-not $Clean -and (Test-Path $Prx)) {
    Write-Host ">> Build concluido: $Prx" -ForegroundColor Green
}
