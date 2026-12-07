param([Parameter(Mandatory=$true)][string]$VRoidDirectory)
$ErrorActionPreference='Stop'
$files=@{ 'GameAssembly.dll'='GameAssembly.dll'; 'UnityPlayer.dll'='UnityPlayer.dll'; 'global-metadata.dat'='VRoid Studio_Data\il2cpp_data\Metadata\global-metadata.dat' }
$ok=$true
Get-Content "$PSScriptRoot\reference-sha256.txt" | ForEach-Object {
 $hash,$name=$_ -split '\s+',2
 $path=Join-Path $VRoidDirectory $files[$name]
 if (!(Test-Path -LiteralPath $path) -or (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $hash) { Write-Host "Mismatch: $name"; $ok=$false } else { Write-Host "Match: $name" }
}
if (!$ok) { exit 1 }
