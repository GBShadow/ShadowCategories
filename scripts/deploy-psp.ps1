param(
    [string]$Drive = "",
    [switch]$CopyLang,
    [switch]$ReadLog,
    [switch]$IncludeDebugBuild,
    [string]$Lang = "pt"
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

function Find-PspDrive {
    $drives = Get-CimInstance Win32_LogicalDisk -Filter "DriveType=2"
    foreach ($d in $drives) {
        $root = "$($d.DeviceID)\"
        if ((Test-Path (Join-Path $root "PSP")) -and (Test-Path (Join-Path $root "seplugins"))) {
            return $d.DeviceID
        }
    }
    return $null
}

if (-not $Drive) {
    $Drive = Find-PspDrive
}
if (-not $Drive) {
    Write-Error "Nenhum PSP detectado em modo USB. Conecte o PSP, ative Conexao USB e tente novamente (ou passe -Drive E:)."
    exit 1
}

$Drive = $Drive.TrimEnd('\', '/')
if ($Drive -notmatch '^[A-Za-z]:$') {
    Write-Error "Formato de drive invalido: '$Drive'. Use por exemplo -Drive E:"
    exit 1
}

$PspRoot = "$Drive\"
if (-not (Test-Path (Join-Path $PspRoot "PSP"))) {
    Write-Error "Pasta PSP nao encontrada em $PspRoot. Operacao cancelada por seguranca."
    exit 1
}

if ($ReadLog) {
    $LogPath = Join-Path $PspRoot "category_lite.log"
    if (Test-Path $LogPath) {
        Write-Host "=== $LogPath ===" -ForegroundColor Cyan
        Get-Content $LogPath
    } else {
        Write-Host "Log nao encontrado em $LogPath (use build com DEBUG=1 para gerar logs)." -ForegroundColor Yellow
    }
    exit 0
}

if ($IncludeDebugBuild) {
    & (Join-Path $PSScriptRoot "build-psp.ps1") -Lang $Lang -DebugBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$PrxSrc = Join-Path $RepoRoot "category_lite.prx"
if (-not (Test-Path $PrxSrc)) {
    Write-Error "category_lite.prx nao encontrado. Rode scripts/build-psp.ps1 primeiro."
    exit 1
}

$SepluginsDir = Join-Path $PspRoot "seplugins"
if (-not (Test-Path $SepluginsDir)) {
    New-Item -ItemType Directory -Path $SepluginsDir | Out-Null
}

Copy-Item $PrxSrc (Join-Path $SepluginsDir "category_lite.prx") -Force
Write-Host ">> Copiado: category_lite.prx -> $SepluginsDir\category_lite.prx" -ForegroundColor Green

if ($CopyLang) {
    $LangSrc = Join-Path $RepoRoot "lang\category_lite_$Lang.txt"
    if (-not (Test-Path $LangSrc)) {
        Write-Error "Arquivo de idioma nao encontrado: $LangSrc"
        exit 1
    }
    Copy-Item $LangSrc (Join-Path $SepluginsDir "category_lite_$Lang.txt") -Force
    Write-Host ">> Copiado: category_lite_$Lang.txt -> $SepluginsDir\category_lite_$Lang.txt" -ForegroundColor Green
}

$PluginsTxt = Join-Path $SepluginsDir "PLUGINS.TXT"
if (Test-Path $PluginsTxt) {
    Write-Host ">> PLUGINS.TXT encontrado:" -ForegroundColor Cyan
    Get-Content $PluginsTxt
} else {
    Write-Host ">> PLUGINS.TXT nao encontrado em $SepluginsDir." -ForegroundColor Yellow
}
Write-Host ">> Para ARK-4, garanta a linha:" -ForegroundColor Yellow
Write-Host "   vsh, ms0:/seplugins/category_lite.prx, on"
Write-Host ">> Apos testar, conecte USB e rode:" -ForegroundColor Cyan
Write-Host "   powershell -ExecutionPolicy Bypass -File scripts/deploy-psp.ps1 -ReadLog"
