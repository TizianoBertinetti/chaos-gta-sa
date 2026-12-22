# Avisos de terceros

La licencia MIT de este repositorio cubre la app (`core/`, `GTA SA/`, `scripts/`). Lo siguiente tiene
su propia licencia. En el zip de la release los textos están en `licencias/`.

| Componente | Licencia | Dónde va |
|---|---|---|
| `TrilogyChaosMod.SA.asi`, edición de [Trilogy-ASI-Script](https://github.com/gta-chaos-mod/Trilogy-ASI-Script) de gta-chaos-mod | GPL-3.0 (código en `mod/`; en el zip, `mod-codigo-fuente.zip`) | Archivo aparte, se comunica con la app por WebSocket |
| [BASS](https://www.un4seen.com/) (`bass.dll`), de Un4seen Developments | Propia: gratis solo para uso no comercial | Al lado del mod |
| Sonidos, texturas, fuentes y `fonts.dat` de `ChaosMod/`, del proyecto original | Los distribuye ese proyecto; pueden incluir material de terceros | Carpeta `mod/ChaosMod/` |
| [plugin-sdk](https://github.com/DK22Pac/plugin-sdk) | Zlib | Dentro del `.asi` |
| [IXWebSocket](https://github.com/machinezone/IXWebSocket) | BSD de 3 cláusulas | Dentro del `.asi` |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) | Apache 2.0 | Dentro del `.asi` |
| [MinHook](https://github.com/TsudaKageyu/minhook) | BSD de 2 cláusulas | Dentro del `.asi` |
| [efsw](https://github.com/SpartanJ/efsw), [libsharedmemory](https://github.com/kyr0/libsharedmemory), [nlohmann/json](https://github.com/nlohmann/json), [cpptoml](https://github.com/skystrife/cpptoml) | MIT | Dentro del `.asi` |
| Bibliotecas de DirectX 9 de Microsoft (vía [minidx9](https://github.com/hrydgard/minidx9)) | Licencia del SDK de DirectX | Dentro del `.asi` |
| Tipografías Rye, IM Fell English y Grenze Gotisch | SIL OFL 1.1 | Dentro del `.exe` |
| Tipografías por defecto de egui (Ubuntu, Hack, Noto Emoji, íconos) | Ubuntu Font Licence, MIT/Bitstream, OFL 1.1 | Dentro del `.exe`, textos en `dependencias-rust.txt` |
| Dependencias Rust | Ver `licencias/dependencias-rust.txt` en el zip | Dentro del `.exe` |

El ejecutable de GTA San Andreas y el ASI loader **no se redistribuyen**. `ChaosMod/fonts.dat` sigue el
formato y las tablas del `data/fonts.dat` del juego (no se comparó contra una instalación).

BASS no es software libre: es gratis solo para uso no comercial y el `.asi` (GPL-3.0) se enlaza con ella,
como en el proyecto original, sin una excepción de enlace declarada.

Chaos GTA SA no está afiliado ni avalado por Rockstar Games, Take-Two Interactive, el equipo de
gta-chaos-mod, Kick, Twitch, YouTube, TikTok ni Euler Stream. Los nombres y marcas son de sus dueños.
