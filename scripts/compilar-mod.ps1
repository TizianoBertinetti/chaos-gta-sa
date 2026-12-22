# Compila TrilogyChaosMod.SA.asi (Win32) desde mod\.
#   -PluginSdk  carpeta de plugin-sdk con output\lib\Plugin.lib (ver preparar-plugin-sdk.ps1).
#   -Salida     carpeta de compilación (por defecto target\asi).
param([string]$PluginSdk = $env:PLUGIN_SDK_DIR, [string]$Salida)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
if (-not $Salida) { $Salida = Join-Path $repo 'target\asi' }
if (-not $PluginSdk -or -not (Test-Path (Join-Path $PluginSdk 'output\lib\Plugin.lib'))) {
    throw 'Falta plugin-sdk compilado: corré scripts\preparar-plugin-sdk.ps1 y pasá -PluginSdk (o definí PLUGIN_SDK_DIR).'
}

function Correr([scriptblock]$comando) {
    & $comando
    if ($LASTEXITCODE -ne 0) { throw "Falló: $comando" }
}

$antes = $env:PLUGIN_SDK_DIR
$env:PLUGIN_SDK_DIR = (Resolve-Path $PluginSdk).Path
try {
    Correr { cmake -S (Join-Path $repo 'mod') -B $Salida -G 'Visual Studio 17 2022' -A Win32 }
    Correr { cmake --build $Salida --config Release --parallel }
}
finally { $env:PLUGIN_SDK_DIR = $antes }
