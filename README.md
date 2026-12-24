<img src="GTA SA/assets/icon.png" alt="Logo de Chaos GTA SA" width="88">

# Chaos GTA SA

![Rust](https://img.shields.io/badge/Rust-egui-B7410E?logo=rust&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%2F11-0078D6?logo=windows&logoColor=white)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-blue)

Aplicación para Windows en la que el chat de Kick, Twitch, YouTube y TikTok vota qué le pasa a quien juega GTA San Andreas: escribe `1`, `2` o `3`, y el efecto ganador se aplica en la partida. Lee el chat público de los canales, sin iniciar sesión en ninguna plataforma.

Son dos programas en la misma PC: `ChaosGTASA.exe` (Rust) cuenta los votos y maneja las rondas, y un mod `.asi` (C++) corre dentro del juego, ejecuta los efectos y dibuja la votación. El zip trae los dos.

![Ventana principal de Chaos GTA SA](docs/capturas/app.png)

Beta 0.1.0. **Todavía no se probó dentro del juego**: la conexión con el mod está cubierta por tests que hacen el handshake real por TCP y el `.asi` compila, pero nadie jugó con este paquete. Usá una partida aparte, porque hay efectos que pueden arruinar un guardado.

## Qué hace

- El chat vota entre 3 efectos; el ganador se aplica en el juego. Vale el primer voto de cada persona por ronda.
- Metaefectos (votos ocultos, gana el menos votado, doble caos, votación relámpago, triple caos), fuego rápido por canje y eventos del stream (subs, regalos, raids, bits, donaciones).
- Editor de reglas y de efectos: el catálogo tiene 372, con duración por gravedad y rareza.

Los efectos los ejecuta [TrilogyChaosMod](https://github.com/gta-chaos-mod/Trilogy-ASI-Script), de gta-chaos-mod. El zip trae una edición propia de ese mod ([qué cambia](mod/CAMBIOS.md)), que suma 7 efectos.

## Descargar e instalar

La versión 0.1.0 todavía no está publicada en [Releases](https://github.com/TizianoBertinetti/chaos-gta-sa/releases). Hasta entonces, el paquete se arma con los pasos de [Compilar y probar](#compilar-y-probar). Cuando haya una release, el zip es `ChaosGTASA-<versión>.zip` y trae un `.sha256` al lado para comprobarlo con `Get-FileHash`.

Requisitos:

- Windows 10 u 11.
- GTA San Andreas para PC **1.0 US**. Las versiones de Steam y Rockstar Games Launcher necesitan [downgrade](https://gtaforums.com/topic/927016-san-andreas-downgrader/).
- Uso no comercial de `bass.dll` (audio del mod): [BASS](https://www.un4seen.com/) es gratis solo si no se gana dinero con el producto. Si monetizás tus streams (subs, bits, donaciones, Super Chats), puede que necesites una licencia de Un4seen.
- Un ASI loader de 32 bits, por ejemplo [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (no viene incluido).
- El runtime de DirectX 9 (`d3dx9_43.dll`), si Windows avisa que falta: [instalador de Microsoft](https://www.microsoft.com/es-ar/download/details.aspx?id=35).

Pasos:

1. Extraé el zip entero.
2. Cerrá el juego. Si ya tenías otro TrilogyChaosMod, guardá una copia de `bass.dll`, `ChaosMod/` y `scripts/`.
3. Copiá el `dinput8.dll` del ASI loader a la carpeta del juego (donde está `gta_sa.exe`). Si el mod no carga, el proyecto original recomienda renombrarlo a `vorbisFile.dll`, reemplazando el del juego (guardá el original).
4. Copiá a la carpeta del juego todo lo que hay **dentro** de `mod/` (`bass.dll`, `scripts/` y `ChaosMod/`).
5. Abrí `ChaosGTASA.exe`. Mientras no esté firmada, Windows SmartScreen puede mostrar «Windows protegió su PC»: tocá «Más información» y «Ejecutar de todas formas», solo si el zip lo bajaste de Releases.

## Primer uso

La primera vez, una visita guiada señala en la ventana qué tocar y avanza sola a medida que lo hacés. Se puede saltar y repetir desde Juego → Acerca de.

1. En Chat, escribí el canal de cada plataforma y tocá «Guardar y conectar».
2. Tocá «Iniciar Chaos» (hacen falta al menos 3 efectos habilitados), abrí el juego y cargá una partida. El chat vota `1`, `2` o `3` (también `#1` u `opción 1`).
3. En Reglas y Efectos ajustás la duración por gravedad, los metaefectos, los eventos y qué efectos pueden salir.
4. El mod crea `scripts/TrilogyChaosMod.SA.toml` la primera vez; en Juego podés elegirlo para cambiar cómo se dibuja la votación.

Si queda en «Esperando al juego»: cargá una partida, revisá la versión del juego y el ASI loader, que el puerto coincida (`42069`), cerrá `KickChaosGUI` o StreamerHub (usan el mismo puerto) y mirá el Historial, donde aparecen las conexiones rechazadas.

## Cómo funciona por dentro

```mermaid
flowchart LR
    CHAT["Chat público (Kick, Twitch, YouTube, TikTok)"] -->|"Mensajes y eventos"| APP["ChaosGTASA.exe: conectores, motor de rondas, ventana"]
    APP <-->|"WebSocket local, 127.0.0.1:42069, JSON"| MOD["TrilogyChaosMod.SA.asi"]
    MOD -->|"Aplica el efecto y dibuja la votación"| GAME["gta_sa.exe"]
```

La app abre el puerto y el mod se conecta como cliente. Cada ronda, el motor arma tres opciones, cuenta los votos y manda al mod los ids de efecto y el estado de la votación; el mod busca el id en su catálogo y arranca el efecto.

Decisiones técnicas:

- **El motor no hace entrada ni salida.** Acumula los mensajes que quiere mandar y el hilo que lo maneja los retira después de cada evento. Por eso las rondas, los votos y los eventos se prueban con tests sin red ni esperas. Costo: hay que acordarse de sincronizar cada cambio hecho desde la ventana.
- **Motor en un hilo aparte de la ventana (`egui`).** Las rondas siguen aunque la ventana esté tapada o minimizada. Costo: estado compartido con mutex.
- **Solo localhost, con control de `Origin`.** El puerto escucha en `127.0.0.1` y rechaza conexiones de páginas web abiertas en el navegador. Costo: una conexión sin `Origin` entra, así que cualquier programa de la misma PC puede hacerse pasar por el mod; no hay token.
- **Chat público sin sesión.** No se piden cuentas ni tokens a las plataformas. Costo: depende de interfaces no oficiales que pueden cambiar sin aviso.
- **App en MIT y mod en GPL-3.0, como archivos separados.** Dos compilaciones (x64 y Win32), pero la licencia de cada parte queda clara.

## Compilar y probar

Windows 10/11, [Rust](https://rustup.rs) estable y Visual Studio 2022 con C++. Para el mod, además CMake y Git (la primera vez baja dependencias de internet).

```powershell
cargo build --release          # target\release\ChaosGTASA.exe
cargo test --workspace         # 87 tests: motor, conexión con el mod, conectores y ajustes

.\scripts\preparar-plugin-sdk.ps1 -Carpeta C:\plugin-sdk   # una vez
.\scripts\empaquetar.ps1 -PluginSdk C:\plugin-sdk          # dist\ChaosGTASA-<versión>.zip y .sha256
```

`empaquetar.ps1` corre los tests, compila las dos partes y arma el zip con las licencias y el código fuente del mod. Se ejecuta con Windows PowerShell. La versión sale de `Cargo.toml`. Al subir una etiqueta `vX.Y.Z`, GitHub Actions arma el zip y deja la release en borrador. La firma es opcional (`CHAOS_PFX` y `CHAOS_PFX_PASSWORD`, o los secretos `CHAOS_PFX_BASE64` y `CHAOS_PFX_PASSWORD`).

Los tests cubren el motor, los conectores (con mensajes de ejemplo) y la conexión con el mod. No cubren la ventana, el C++ del mod ni el comportamiento dentro del juego.

## Limitaciones

- No probado dentro del juego. En un Windows 11 limpio la app abre. Los 4 conectores de chat tienen tests de lectura de mensajes, no una prueba contra los servicios reales para esta versión.
- El paquete no está firmado.
- El juego muestra los textos sin tildes y la ñ como «ni», porque su tipografía no las tiene.
- Las plataformas se leen con APIs no oficiales: un cambio de cualquiera puede cortar ese conector. TikTok además depende de un servidor de firmas de terceros (Euler Stream).
- Solo GTA San Andreas 1.0 US.

## Datos y privacidad

No hay cuentas ni telemetría. La app se conecta a:

- Kick, Twitch, YouTube y TikTok, para leer el chat público de los canales que escribas; para TikTok, también a `api.eulerstream.com`, que recibe lo necesario para firmar la conexión al directo.
- La API de GitHub, para ver si hay una versión nueva (se apaga en Juego > Acerca de).

El puerto `42069` escucha solo en esta PC. El mod se conecta por su cuenta a Kick solo si `ChatroomId` del `.toml` es mayor que 0; solo en ese caso escribe `kick_log.txt` en la carpeta del juego (estado de la conexión y nombres de canjes, sin mensajes del chat; al pasar 1 MB empieza de nuevo).

Con «La app» contando, únicamente el mod que viene en el zip deja de sumar sus propios votos de Kick. Con un `.asi` anterior y `ChatroomId` mayor que 0, esos votos se cuentan dos veces: reemplazá el archivo o poné `ChatroomId = 0`.

En `%APPDATA%\Chaos GTA SA\` quedan `settings.json` y `chaos.log` (el historial, que puede incluir nombres de usuarios y de canales; no guarda los mensajes del chat).

## Problemas y sugerencias

Abrí un [issue](https://github.com/TizianoBertinetti/chaos-gta-sa/issues) con la versión de la app, qué pasó y el `chaos.log` (revisalo antes: puede tener nombres de usuarios).

## Créditos

El mod original es de [gta-chaos-mod y sus colaboradores](https://github.com/gta-chaos-mod/Trilogy-ASI-Script). Chaos GTA SA no está afiliado a Rockstar Games, Take-Two ni a las plataformas de streaming.

| Carpeta | Contenido |
|---|---|
| `GTA SA/` | Binario `ChaosGTASA`, `build.rs`, ícono y catálogo de efectos |
| `core/` | Motor de votaciones, conectores de las 4 plataformas e interfaz `egui` |
| `mod/` | Edición de TrilogyChaosMod (C++, GPL-3.0) |

## Licencia

La app es [MIT](LICENSE) © Tiziano Bertinetti. El mod (`mod/`) es [GPL-3.0](mod/LICENSE) y usa `bass.dll`, que es propietaria y gratis solo para uso no comercial. `ChaosMod/` trae material del proyecto original que puede ser de terceros, incluido un `fonts.dat` con el formato del archivo del juego. Ver [THIRD-PARTY.md](THIRD-PARTY.md).
