<img src="GTA SA/assets/icon.png" alt="Logo de Chaos GTA SA" width="88">

# Chaos GTA SA

![Rust](https://img.shields.io/badge/Rust-egui-B7410E?logo=rust&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%2F11-0078D6?logo=windows&logoColor=white)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-blue)

Aplicación standalone en Rust para que el chat de Kick, Twitch, YouTube y TikTok vote efectos en GTA San Andreas en tiempo real, sin necesidad de tener StreamerHub abierto.

![Ventana principal de Chaos GTA SA](docs/capturas/app.png)

Beta 0.1.0. **Todavía no se probó dentro del juego**: la conexión con el mod está cubierta por tests que hacen el handshake real por TCP y el `.asi` compila, pero nadie jugó con este paquete.

## Qué hace

- El chat vota entre 3 efectos escribiendo `1`, `2` o `3`; el ganador se aplica en el juego.
- Metaefectos, fuego rápido por canje y eventos del stream (subs, regalos, raids, bits, Super Chats).
- Editor de reglas y de efectos (hay más de 370).

Los efectos los ejecuta [TrilogyChaosMod](https://github.com/gta-chaos-mod/Trilogy-ASI-Script), de gta-chaos-mod. El zip trae una edición propia de ese mod ([qué cambia](mod/CAMBIOS.md)), que suma 7 efectos.

## Requisitos

- Windows 10 u 11.
- GTA San Andreas para PC **1.0 US**. Las versiones de Steam y Rockstar Games Launcher necesitan [downgrade](https://gtaforums.com/topic/927016-san-andreas-downgrader/).
- Uso no comercial de `bass.dll` (audio del mod): [BASS](https://www.un4seen.com/) es gratis solo si no se gana dinero con el producto. Si monetizás tus streams (subs, bits, donaciones, Super Chats), puede que necesites una licencia de Un4seen.
- Un ASI loader de 32 bits, por ejemplo [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (no viene incluido).
- El runtime de DirectX 9 (`d3dx9_43.dll`), si Windows avisa que falta: [instalador de Microsoft](https://www.microsoft.com/es-ar/download/details.aspx?id=35).

## Instalación

1. Bajá `ChaosGTASA-<versión>.zip` de [Releases](https://github.com/TizianoBertinetti/chaos-gta-sa/releases/latest) y extraelo entero. El `.sha256` que está al lado permite comprobarlo con `Get-FileHash`.
2. Cerrá el juego. Si ya tenías otro TrilogyChaosMod, guardá una copia de `bass.dll`, `ChaosMod/` y `scripts/`.
3. Copiá el `dinput8.dll` del ASI loader a la carpeta del juego (donde está `gta_sa.exe`). Si el mod no carga, el proyecto original recomienda renombrarlo a `vorbisFile.dll`, reemplazando el del juego (guardá el original).
4. Copiá a la carpeta del juego todo lo que hay **dentro** de `mod/` (`bass.dll`, `scripts/` y `ChaosMod/`).
5. Abrí `ChaosGTASA.exe`. Mientras no esté firmada, Windows SmartScreen puede mostrar «Windows protegió su PC»: tocá «Más información» y «Ejecutar de todas formas», solo si la bajaste de Releases.

## Primer uso

1. En Chat, escribí el canal de cada plataforma y tocá «Guardar y conectar». Se lee el chat público sin iniciar sesión.
2. Tocá «Iniciar Chaos», abrí el juego y cargá una partida. El chat vota `1`, `2` o `3`.
3. En Reglas y Efectos ajustás la duración por gravedad, los metaefectos, los eventos y qué efectos pueden salir.
4. El mod crea `scripts/TrilogyChaosMod.SA.toml` la primera vez; en Juego podés elegirlo para cambiar cómo se dibuja la votación.

Si queda en «Esperando al juego»: cargá una partida, revisá la versión del juego y el ASI loader, que el puerto coincida (`42069`), cerrá `KickChaosGUI` o StreamerHub (usan el mismo puerto) y mirá el Historial, donde aparecen las conexiones rechazadas.

## Limitaciones

- No probado dentro del juego ni en una PC limpia. Los 4 conectores de chat tienen tests de lectura de mensajes, no una prueba contra los servicios reales para esta versión.
- El paquete no está firmado.
- El juego muestra los textos sin tildes y la ñ como «ni», porque su tipografía no las tiene.
- Las plataformas se leen con APIs no oficiales: un cambio de cualquiera puede cortar ese conector. TikTok además depende de un servidor de firmas de terceros (Euler Stream).
- Solo GTA San Andreas.

## Datos y privacidad

No hay cuentas ni telemetría. La app se conecta a:

- Kick, Twitch, YouTube y TikTok, para leer el chat público de los canales que escribas; para TikTok, también a `api.eulerstream.com`, que recibe lo necesario para firmar la conexión al directo.
- La API de GitHub, para ver si hay una versión nueva (se apaga en Juego > Acerca de).

El puerto `42069` escucha solo en esta PC. El mod se conecta por su cuenta a Kick solo si `ChatroomId` del `.toml` es mayor que 0; solo en ese caso escribe `kick_log.txt` en la carpeta del juego (estado de la conexión y nombres de canjes, sin mensajes del chat; al pasar 1 MB empieza de nuevo).

Con «La app» contando, únicamente el mod que viene en el zip deja de sumar sus propios votos de Kick. Con un `.asi` anterior y `ChatroomId` mayor que 0, esos votos se cuentan dos veces: reemplazá el archivo o poné `ChatroomId = 0`.

En `%APPDATA%\Chaos GTA SA\` quedan `settings.json` y `chaos.log` (el historial, que puede incluir nombres de usuarios; no guarda los mensajes del chat).

## Problemas y sugerencias

Abrí un [issue](https://github.com/TizianoBertinetti/chaos-gta-sa/issues) con la versión de la app, qué pasó y el `chaos.log` (revisalo antes: puede tener nombres de usuarios).

## Arquitectura

```mermaid
flowchart LR
    CHAT["Chat público (Kick, Twitch, YouTube, TikTok)"] -->|"Mensajes y eventos"| ENG["ChaosGTASA.exe (motor de votación)"]
    ENG -->|"Puerto 42069"| MOD["TrilogyChaosMod.SA.asi"]
    MOD -->|"Aplica efecto y dibuja votación"| GAME["GTA San Andreas"]
```

El motor corre en un hilo separado de la interfaz (`egui`), así que las rondas y el conteo de votos siguen activos aunque la ventana esté minimizada.

## Compilar

Windows 10/11, [Rust](https://rustup.rs) estable y Visual Studio 2022 con C++. Para el mod, además CMake y Git.

```powershell
cargo build --release          # target\release\ChaosGTASA.exe
cargo test --workspace         # motor, conexión con el mod, conectores y ajustes

.\scripts\preparar-plugin-sdk.ps1 -Carpeta C:\plugin-sdk   # una vez
.\scripts\empaquetar.ps1 -PluginSdk C:\plugin-sdk          # dist\ChaosGTASA-<versión>.zip y .sha256
```

La versión sale de `Cargo.toml`. Al subir una etiqueta `vX.Y.Z`, GitHub Actions arma el zip y deja la release en borrador. La firma es opcional (`CHAOS_PFX` y `CHAOS_PFX_PASSWORD`, o los secretos `CHAOS_PFX_BASE64` y `CHAOS_PFX_PASSWORD`).

## Estructura y créditos

| Carpeta | Contenido |
|---|---|
| `GTA SA/` | Binario `ChaosGTASA`, `build.rs`, ícono y catálogo de efectos |
| `core/` | Motor de votaciones, conectores de las 4 plataformas e interfaz `egui` |
| `mod/` | Edición de TrilogyChaosMod (C++, GPL-3.0) |

El mod original es de [gta-chaos-mod y sus colaboradores](https://github.com/gta-chaos-mod/Trilogy-ASI-Script). Chaos GTA SA no está afiliado a Rockstar Games, Take-Two ni a las plataformas de streaming.

## Licencia

La app es [MIT](LICENSE) © Tiziano Bertinetti. El mod (`mod/`) es [GPL-3.0](mod/LICENSE) y usa `bass.dll`, que es propietaria y gratis solo para uso no comercial. `ChaosMod/` trae material del proyecto original que puede ser de terceros, incluido un `fonts.dat` con el formato del archivo del juego. Ver [THIRD-PARTY.md](THIRD-PARTY.md).
