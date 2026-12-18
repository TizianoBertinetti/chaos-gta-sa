<img src="GTA SA/assets/icon.png" alt="Logo de Chaos GTA SA" width="88">

# Chaos GTA SA

![Rust](https://img.shields.io/badge/Rust-egui-B7410E?logo=rust&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%2F11-0078D6?logo=windows&logoColor=white)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-blue)

Aplicación standalone en Rust para que el chat de Kick, Twitch, YouTube y TikTok vote efectos en GTA San Andreas en tiempo real, sin necesidad de tener StreamerHub abierto.

## Arquitectura

```mermaid
flowchart LR
    CHAT["Chat público (Kick, Twitch, YouTube, TikTok)"] -->|"Mensajes y eventos"| ENG["ChaosGTASA.exe (motor de votación)"]
    ENG -->|"Puerto 42069"| MOD["TrilogyChaosMod.SA.asi"]
    MOD -->|"Aplica efecto y dibuja votación"| GAME["GTA San Andreas"]
```

El motor corre en un hilo separado de la interfaz (`egui`), así que las rondas y el conteo de votos siguen activos aunque la ventana esté minimizada.

## Requisitos y compilación

Necesita Windows 10/11 y [Rust](https://rustup.rs) estable.

```powershell
cargo build --release          # genera target\release\ChaosGTASA.exe
cargo test --workspace         # tests del motor, conectores y ajustes
```

El ejecutable es autónomo e incluye la lista de efectos adentro. La configuración se guarda en `%APPDATA%\Chaos GTA SA\settings.json`.

## Uso

1. En Chat, escribí el canal de cada plataforma y tocá "Guardar y conectar". Se lee el chat público sin iniciar sesión, y de ahí mismo salen los eventos del stream (subs, regalos, raids, bits, Super Chats y regalos de TikTok).
2. Abrí "Iniciar Chaos" y ejecutá el juego. El chat vota escribiendo `1`, `2` o `3`.
3. En Reglas y Efectos podés ajustar la duración por gravedad, metaefectos, eventos del stream y qué efectos pueden salir.
4. En Juego configurás el dibujado de la votación y la ruta de `TrilogyChaosMod.SA.toml`.

Requiere `TrilogyChaosMod` (`TrilogyChaosMod.SA.asi`) instalado en el juego. Cerrá `KickChaosGUI` y el módulo de Chaos de StreamerHub si los estabas usando, porque escuchan en el mismo puerto (`42069`).

## Estructura y créditos

| Carpeta | Contenido |
|---|---|
| `GTA SA/` | Binario `ChaosGTASA`, `build.rs`, ícono y configuración propia |
| `core/` | Motor de votaciones, conectores de las 4 plataformas, interfaz `egui` y tema negro/blanco con acento verde Grove Street |

La tipografía `Grenze Gotisch` (grosor 600, licencia SIL OFL 1.1) vive en `core/assets/fonts/`. El ícono de la app está en `GTA SA/assets/icon.png` e incrustado en el `.exe` desde `build.rs`.

## Licencia

[MIT](https://opensource.org/licenses/MIT) © Tiziano Bertinetti.
