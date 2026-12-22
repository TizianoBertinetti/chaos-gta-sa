# Baja plugin-sdk (el commit que usa el mod) y compila Plugin.lib para GTA SA.
#   -Carpeta  dónde queda; si ya existe no se vuelve a bajar.
# Necesita Git y Visual Studio 2022 con las herramientas de C++ x86.
param([Parameter(Mandatory)][string]$Carpeta)
$ErrorActionPreference = 'Stop'
$commit = '15f15b60bbf74c106e1b496ff92c98764abf4605'

function Correr([scriptblock]$comando) {
    & $comando
    if ($LASTEXITCODE -ne 0) { throw "Falló: $comando" }
}

if (-not (Test-Path (Join-Path $Carpeta 'tools\premake\premake5.lua'))) {
    Correr { git clone --quiet https://github.com/DK22Pac/plugin-sdk.git $Carpeta }
    Correr { git -C $Carpeta checkout --quiet $commit }
}
$Carpeta = (Resolve-Path $Carpeta).Path
if ((git -C $Carpeta rev-parse HEAD) -ne $commit) { throw "$Carpeta no está en el commit $commit." }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'No se encontró MSBuild (instalá Visual Studio 2022 o sus Build Tools).' }

$antes = $env:PLUGIN_SDK_DIR, $env:CL
$env:PLUGIN_SDK_DIR = $Carpeta
# El Release de plugin-sdk no define NDEBUG: sus assert dejan la ruta completa de esta PC en el .asi.
# /d1trimfile recorta los demás __FILE__.
$env:CL = "$($antes[1]) /DNDEBUG `"/d1trimfile:$Carpeta`"".Trim()
try {
    Correr { & "$Carpeta\tools\premake\premake5.exe" vs2022 "--file=$Carpeta\tools\premake\premake5.lua" }
    Correr { & $msbuild "$Carpeta\plugin_sa\Plugin_SA.vcxproj" /p:Configuration=Release /p:Platform=Win32 /t:Rebuild /m /v:minimal /nologo }
}
finally { $env:PLUGIN_SDK_DIR, $env:CL = $antes }
Write-Host "Listo: $Carpeta\output\lib\Plugin.lib"
