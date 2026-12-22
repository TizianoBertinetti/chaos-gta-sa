# Corre los tests, compila la app y el mod y arma dist\ChaosGTASA-<versión>.zip con su SHA-256.
#   -PluginSdk  plugin-sdk ya compilado (ver preparar-plugin-sdk.ps1).
#   -Etiqueta   falla si no coincide con la versión del Cargo.toml.
# Firma opcional: CHAOS_PFX (ruta a un .pfx fuera del repo) y CHAOS_PFX_PASSWORD.
# Usa Windows PowerShell (powershell, no pwsh): avisos.ps1 depende de .NET Framework.
#Requires -PSEdition Desktop
param([string]$PluginSdk = $env:PLUGIN_SDK_DIR, [string]$Etiqueta)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
Set-Location $repo

function Correr([scriptblock]$comando) {
    & $comando
    if ($LASTEXITCODE -ne 0) { throw "Falló: $comando" }
}

$toml = Get-Content Cargo.toml -Raw
if ($toml -notmatch '(?ms)^\[workspace\.package\].*?^version\s*=\s*"([^"]+)"') { throw 'No se encontró la versión en Cargo.toml.' }
$version = $Matches[1]
if ($Etiqueta -and $Etiqueta -ne "v$version") { throw "La etiqueta $Etiqueta no coincide con la versión $version." }
if (-not (Select-String -Path CHANGELOG.md -SimpleMatch "## [$version]" -Quiet)) { throw "CHANGELOG.md no tiene la versión $version." }

Correr { cargo test --workspace --locked }
# Sin rutas de esta PC (usuario de Windows, carpeta del proyecto) adentro del .exe.
# CARGO_ENCODED_RUSTFLAGS admite rutas con espacios y pisa a .cargo/config.toml: por eso repite crt-static.
# Si hay varios prefijos que coinciden, gana el último.
$cargoHome = if ($env:CARGO_HOME) { $env:CARGO_HOME } else { Join-Path $env:USERPROFILE '.cargo' }
$flags = '-C', 'target-feature=+crt-static',
    "--remap-path-prefix=$env:USERPROFILE=~",
    "--remap-path-prefix=$cargoHome=cargo",
    "--remap-path-prefix=$repo=."
# El código C de las dependencias (aws-lc-sys) guarda sus rutas con __FILE__: /d1trimfile les saca el principio.
$antes = $env:CARGO_ENCODED_RUSTFLAGS, $env:CFLAGS, $env:CC_SHELL_ESCAPED_FLAGS
$env:CARGO_ENCODED_RUSTFLAGS = $flags -join [char]0x1f
# aws-lc-sys compila con los nombres cortos 8.3 (CARGO~1): se recortan las dos formas.
$cargoCorto = (New-Object -ComObject Scripting.FileSystemObject).GetFolder($cargoHome).ShortPath
$recortes = ($cargoHome, $cargoCorto, $repo | Select-Object -Unique | ForEach-Object { "'/d1trimfile:$_\'" }) -join ' '
$env:CFLAGS = "$($antes[1]) $recortes".Trim()
$env:CC_SHELL_ESCAPED_FLAGS = '1'
try { Correr { cargo build --release --locked } }
finally { $env:CARGO_ENCODED_RUSTFLAGS, $env:CFLAGS, $env:CC_SHELL_ESCAPED_FLAGS = $antes }
$objetivo = if ($env:CARGO_TARGET_DIR) { $env:CARGO_TARGET_DIR } else { Join-Path $repo 'target' }

$compilacion = Join-Path $repo 'target\asi'
& (Join-Path $PSScriptRoot 'compilar-mod.ps1') -PluginSdk $PluginSdk -Salida $compilacion
$original = Join-Path $compilacion '_deps\chaosmod_upstream-src'

$nombre = "ChaosGTASA-$version"
$dist = Join-Path $repo 'dist'
$carpeta = Join-Path $dist $nombre
if (Test-Path $carpeta) { Remove-Item $carpeta -Recurse -Force }
$licencias = Join-Path $carpeta 'licencias'
New-Item -ItemType Directory -Force (Join-Path $carpeta 'mod\scripts'), $licencias | Out-Null

Copy-Item (Join-Path $objetivo 'release\ChaosGTASA.exe') $carpeta
Copy-Item (Join-Path $compilacion 'Release\TrilogyChaosMod.SA.asi') (Join-Path $carpeta 'mod\scripts')
# Lo que el mod necesita al lado, del mismo commit del original que usa CMake
Copy-Item (Join-Path $original 'lib\bass.dll') (Join-Path $carpeta 'mod')
Copy-Item (Join-Path $original 'resources\ChaosMod') (Join-Path $carpeta 'mod') -Recurse

$sdk = (Resolve-Path $PluginSdk).Path
$exe = Join-Path $carpeta 'ChaosGTASA.exe'
$asi = Join-Path $carpeta 'mod\scripts\TrilogyChaosMod.SA.asi'
# Se busca en UTF-8 y en UTF-16 (los assert de C++ guardan la ruta en UTF-16).
$latin1 = [Text.Encoding]::GetEncoding(28591)
foreach ($archivo in $exe, $asi) {
    $binario = $latin1.GetString([IO.File]::ReadAllBytes($archivo))
    foreach ($ruta in $env:USERPROFILE, $cargoHome, $cargoCorto, $repo, $compilacion, $sdk) {
        foreach ($forma in $ruta, $ruta.Replace('\', '/')) {
            foreach ($codificacion in [Text.Encoding]::UTF8, [Text.Encoding]::Unicode) {
                $buscado = $latin1.GetString($codificacion.GetBytes($forma))
                if ($binario.IndexOf($buscado, [StringComparison]::OrdinalIgnoreCase) -ge 0) { throw "$(Split-Path $archivo -Leaf) lleva adentro la ruta $forma ($($codificacion.WebName))." }
            }
        }
    }
}

Copy-Item LEEME.txt, LICENSE, THIRD-PARTY.md, CHANGELOG.md $carpeta
Copy-Item core\assets\fonts\*-OFL.txt $licencias
Copy-Item mod\LICENSE (Join-Path $licencias 'mod-GPL-3.0.txt')
Copy-Item mod\CAMBIOS.md (Join-Path $licencias 'mod-CAMBIOS.md')
Copy-Item mod\THIRD_PARTY_NOTICES.md (Join-Path $licencias 'mod-terceros.md')
Copy-Item mod\cpptoml-LICENSE.txt $licencias
Copy-Item (Join-Path $compilacion '_deps\mbedtls-src\LICENSE') (Join-Path $licencias 'mbedtls-LICENSE.txt')
Copy-Item (Join-Path $PluginSdk 'LICENSE') (Join-Path $licencias 'plugin-sdk-LICENSE.txt')
& (Join-Path $PSScriptRoot 'avisos.ps1') -Archivo (Join-Path $licencias 'dependencias-rust.txt')

# GPL-3.0: el código del .asi viaja en el mismo zip
$fuente = Join-Path $dist 'fuente-mod'
if (Test-Path $fuente) { Remove-Item $fuente -Recurse -Force }
New-Item -ItemType Directory -Force (Join-Path $fuente 'scripts') | Out-Null
Copy-Item mod $fuente -Recurse
Copy-Item Cargo.toml $fuente
Copy-Item scripts\compilar-mod.ps1, scripts\preparar-plugin-sdk.ps1 (Join-Path $fuente 'scripts')
Compress-Archive -Path "$fuente\*" -DestinationPath (Join-Path $carpeta 'mod-codigo-fuente.zip')
Remove-Item $fuente -Recurse -Force

if ($env:CHAOS_PFX -and (Test-Path $env:CHAOS_PFX)) {
    $signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" | Sort-Object FullName | Select-Object -Last 1
    if (-not $signtool) { throw 'Hay certificado pero no se encontró signtool.exe.' }
    Correr { & $signtool.FullName sign /fd SHA256 /f $env:CHAOS_PFX /p $env:CHAOS_PFX_PASSWORD /tr http://timestamp.digicert.com /td SHA256 $exe $asi }
} else {
    Write-Warning 'PAQUETE SIN FIRMAR (no hay CHAOS_PFX): Windows SmartScreen va a avisar al abrirlo.'
}

$zip = Join-Path $dist "$nombre.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $carpeta -DestinationPath $zip
$suma = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
[IO.File]::WriteAllText("$zip.sha256", "$suma  $nombre.zip`n", [Text.UTF8Encoding]::new($false))
Write-Host "$zip`nSHA-256: $suma"
