param(
    [Parameter(Mandatory=$true)][string]$ZipPath,
    [string]$Repo = "https://github.com/maxold1985/vroid_huion_8192.git"
)
$ErrorActionPreference = "Stop"
if (-not (Test-Path -LiteralPath $ZipPath)) { throw "ZIP não encontrado: $ZipPath" }
$root = (Get-Location).Path
$work = Join-Path $env:TEMP ("vroid_huion_8192_import_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null
try {
    git clone $Repo (Join-Path $work "repo")
    if ($LASTEXITCODE -ne 0) { throw "Falha no git clone" }
    $unzipped = Join-Path $work "unpacked"
    Expand-Archive -LiteralPath $ZipPath -DestinationPath $unzipped
    $src = Get-ChildItem $unzipped -Directory | Select-Object -First 1
    if (-not $src -or -not (Test-Path (Join-Path $src.FullName "CMakeLists.txt"))) {
        throw "ZIP não contém a estrutura HuionInkBridge esperada"
    }
    $dest = Join-Path $work "repo"
    Get-ChildItem $src.FullName -Force | Copy-Item -Destination $dest -Recurse -Force
    @"
GameAssembly.dll
UnityPlayer.dll
global-metadata.dat
build/
.vs/
*.obj
*.pdb
*.exe
*.dll
"@ | Set-Content -Path (Join-Path $dest ".gitignore") -Encoding UTF8
    Push-Location $dest
    try {
        git add --all
        git commit -m "Import HuionInkBridge v1.00 RC source and Windows GUI"
        if ($LASTEXITCODE -ne 0) { throw "Falha no commit ou nenhuma alteração" }
        git push origin HEAD
        if ($LASTEXITCODE -ne 0) { throw "Falha no git push; verifique autenticação" }
    } finally { Pop-Location }
} finally {
    Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
}
