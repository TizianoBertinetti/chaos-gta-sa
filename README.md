<img src="GTA%20SA/assets/icon.png" alt="" width="72">

# Chaos GTA SA

![Windows](https://img.shields.io/badge/Windows-10%2F11-0078D6?logo=windows&logoColor=white)
![Rust](https://img.shields.io/badge/Rust-egui-B7410E?logo=rust&logoColor=white)
![Licencia: MIT y GPL-3.0](https://img.shields.io/badge/licencia-MIT%20%2B%20GPL--3.0-blue)

**El chat de Kick, Twitch, YouTube y TikTok vota qué le pasa a quien juega GTA San Andreas.** La gente escribe `1`, `2` o `3`, y el efecto ganador se aplica en la partida.

[Versiones](https://github.com/TizianoBertinetti/chaos-gta-sa/releases) · [Documentación técnica](docs/TECNICA.md) · [Cambios](CHANGELOG.md) · [Reportar un problema](https://github.com/TizianoBertinetti/chaos-gta-sa/issues)

![Ventana principal de Chaos GTA SA](docs/capturas/app.png)

> [!WARNING]
> Es una **beta** (0.1.0) y la votación ya se jugó desde [Streamer Hub](https://github.com/TizianoBertinetti/streamer-hub), que usa el mismo sistema, pero **falta probar esta app dentro del juego**. Usá una partida aparte: hay efectos que pueden arruinar un guardado.
>
> Si ganás plata con tus streams, el audio del mod (`bass.dll`) puede necesitar una licencia de [Un4seen](https://www.un4seen.com/): es gratis solo para uso no comercial.

## Por qué existe

En un directo el chat mira. Acá juega: decide si te caen seis estrellas de búsqueda, si explotan todos los autos o si se te invierten los controles, y vos tenés que arreglártelas. Y si transmitís en más de un lado, votan todos juntos, porque lee las cuatro plataformas a la vez.

## Qué hace

- **El chat vota entre tres efectos** en cada ronda, con un voto por persona. Alcanza con escribir tu canal: no pide iniciar sesión.
- **372 efectos.** Apagás los que no querés y decidís cuánto duran y qué tan seguido salen.
- **Rondas que cambian las reglas,** para que no se vuelva previsible: votos ocultos, gana el menos votado, doble o triple caos.
- **Subs, regalos, raids, bits y donaciones** también disparan efectos.

Son dos programas: la app cuenta los votos y un mod aplica los efectos en el juego. El mod es una edición propia de [TrilogyChaosMod](https://github.com/gta-chaos-mod/Trilogy-ASI-Script), que [suma 7 efectos](mod/CAMBIOS.md).

## Instalar

| Necesitás | Detalle |
|---|---|
| Windows 10 u 11 | |
| GTA San Andreas **1.0 US** para PC | Las versiones de Steam y Rockstar necesitan un [downgrade](https://gtaforums.com/topic/927016-san-andreas-downgrader/) |
| Un ASI loader de 32 bits | El archivo que permite que el juego cargue mods. Por ejemplo, [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases), que no viene incluido |
| DirectX 9 | Solo si Windows avisa que falta `d3dx9_43.dll`: [instalador de Microsoft](https://www.microsoft.com/es-ar/download/details.aspx?id=35) |

**Todavía no hay una versión publicada.** Cuando salga va a estar en [Releases](https://github.com/TizianoBertinetti/chaos-gta-sa/releases); hasta entonces hay que [compilarla](#compilar).

1. Bajá `ChaosGTASA-<versión>.zip` y extraelo entero. Para comprobar que es el original, abrí PowerShell en esa carpeta, escribí `Get-FileHash .\ChaosGTASA-<versión>.zip` y compará el resultado con el archivo `.sha256`.
2. Cerrá el juego. Si ya usabas otro TrilogyChaosMod, guardá una copia de `bass.dll`, `ChaosMod/` y `scripts/`.
3. Copiá a la carpeta del juego (donde está `gta_sa.exe`) el `dinput8.dll` del ASI loader y todo lo que hay **dentro** de `mod/`.
4. Abrí `ChaosGTASA.exe`. Windows puede mostrar «Windows protegió su PC» porque el programa todavía no tiene firma digital. Si lo bajaste de acá, tocá **Más información → Ejecutar de todas formas**.
5. La visita guiada te muestra cómo cargar tus canales e iniciar la votación.

<details>
<summary><b>Si algo no anda</b></summary>

| Qué pasa | Qué revisar |
|---|---|
| Queda en «Esperando al juego» | Cargá una partida. Revisá la versión del juego, el ASI loader y que el puerto sea `42069` en los dos lados |
| El puerto está ocupado | Cerrá `KickChaosGUI` o Streamer Hub: usan el mismo |
| El mod no carga | Guardá el `vorbisFile.dll` del juego y reemplazalo por el `dinput8.dll` del loader, con ese nombre |
| Los votos de Kick cuentan doble | Pasa con un `.asi` anterior: usá el del zip, o poné `ChatroomId = 0` en su configuración |

Para reportar un problema, adjuntá `%APPDATA%\Chaos GTA SA\chaos.log`. Revisalo antes: puede tener nombres de usuarios.

</details>

## Límites conocidos

- La lectura del chat se probó con mensajes de ejemplo, no contra los servicios reales en esta versión.
- No usa APIs oficiales: si una plataforma cambia, ese chat puede dejar de leerse.
- El juego muestra los textos sin tildes y la ñ como «ni», porque su tipografía no las tiene.

## Cómo funciona

```mermaid
flowchart LR
    CHAT["Chat público de las 4 plataformas"] --> APP["App en Rust: votos y rondas"]
    APP <-->|"WebSocket local"| MOD["Mod en C++: aplica y dibuja"]
    MOD --> GAME["GTA San Andreas"]
```

- **El motor de rondas no toca la red.** Deja sus mensajes en una cola, y por eso se prueba sin el juego ni esperas. A cambio, cada ajuste hecho en la ventana hay que sincronizarlo.
- **Solo escucha en tu PC y rechaza páginas web.** A cambio, no hay clave: otro programa de la misma PC podría hacerse pasar por el mod.
- **App en MIT y mod en GPL-3.0, en archivos separados.** La licencia de cada parte queda clara. A cambio, son dos compilaciones.

El protocolo, el armado del paquete y el resto de las decisiones están en la [documentación técnica](docs/TECNICA.md).

## Compilar

Con [Rust](https://rustup.rs) estable y Visual Studio 2022 (C++); para el mod, también CMake y Git:

```powershell
cargo build --release
cargo test --workspace          # 87 pruebas

.\scripts\preparar-plugin-sdk.ps1 -Carpeta C:\plugin-sdk    # una sola vez
.\scripts\empaquetar.ps1 -PluginSdk C:\plugin-sdk           # app, mod y zip
```

Las pruebas no cubren la ventana, el C++ del mod ni lo que pasa dentro del juego.

## Privacidad y licencia

Sin cuentas ni telemetría. La app se conecta a las plataformas de los canales que cargues, a `api.eulerstream.com` para leer TikTok y a GitHub para avisar si hay una versión nueva (se apaga en Juego → Acerca de).

La app es [MIT](LICENSE) © Tiziano Bertinetti y el mod es [GPL-3.0](mod/LICENSE), basado en el trabajo de [gta-chaos-mod y sus colaboradores](https://github.com/gta-chaos-mod/Trilogy-ASI-Script). `ChaosMod/` trae material del proyecto original que puede ser de terceros: ver [THIRD-PARTY.md](THIRD-PARTY.md). Sin relación con Rockstar Games, Take-Two ni las plataformas.
