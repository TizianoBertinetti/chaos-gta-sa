# Edición de TrilogyChaosMod para Chaos GTA SA

Obra derivada de [gta-chaos-mod/Trilogy-ASI-Script](https://github.com/gta-chaos-mod/Trilogy-ASI-Script),
bajo GPL-3.0 (ver [`LICENSE`](LICENSE)). Base: commit `7697f82eaf4c27705a77920493304d1c2c8b0722`.
Los efectos originales son de sus autores; no es una versión oficial ni la mantienen ellos.

Cambios hechos por Tiziano Bertinetti entre septiembre y diciembre de 2026:

## Funcionamiento

- Efectos nuevos: `effect_colectivo`, `effect_corte_de_luz`, `effect_dolar_blue`, `effect_inflacion`,
  `effect_mate`, `effect_piquete` (`src/gtasa/effects/custom/argentina/`) y `effect_ir_con_repolz`
  (`TeleportToCasinoEffect.cpp`).
- Cliente propio de Kick (`src/shared/util/KickClient.*`): cuenta los votos `1`, `2` y `3` y el canje
  «Rapid Fire». Solo se conecta si `Kick.ChatroomId` del `.toml` es mayor que 0, y solo en ese caso escribe
  `kick_log.txt` (tope de 1 MB). Las opciones compartidas entre los dos hilos se leen y escriben con mutex.
- El mensaje `votes` admite `countKick`: con `false` (la app cuenta los votos) el mod no suma los suyos
  ni avisa «Rapid Fire», así no se cuenta dos veces. Los votos se reinician cuando cambian las opciones.
- Mensaje nuevo `pick_winner`, para que el mod elija el ganador cuando cuenta él (`Websocket.cpp`).
- La votación queda visible hasta que llega otra o una vacía (`DrawVoting.*`, con un mutex).
  Admite menos de 3 opciones.
- Los efectos de ropa son de una sola vez (`ThemeEffects.cpp`).
- Las colas y valores que escribe el hilo del WebSocket y lee el juego (`EffectHandler`, `DrawHelper`, `Config`)
  tienen mutex, y el aviso sonoro de `FileUpdateListener` lo reproduce el hilo del juego.
- `pick_winner` desempata al azar, quita el número de la opción del nombre y usa la duración de cada opción
  (`durations`). Cambia la clave de Pusher de `KickClient` a la vigente.

- Los efectos dejan el juego como estaba al terminar o cuando otro los corta: controles (`ControlsLock.h`),
  clima (`CWeather::ReleaseWeather`), protecciones (`VehicleProtection.h`), gravedad, luces, colisiones,
  vida, armas y relaciones entre peatones. Los teletransportes falsos no mueven al jugador si no llegaron a empezar.
- El autoguardado ya no borra las relaciones entre peatones ni apaga los trucos activos (`GameUtil::SaveToFile`).
- Correcciones en `PedsExplodeWhenRunOver`, `InvertedWeaponDamage`, `DeadlyBullets` (solo el jugador),
  `IncreaseShootingRate`, `SwapVehiclesOnImpact`, `VehicleOneHitKO`, `DVDScreensaver` y `Buttsbot`.
- Cada dirección se engancha siempre con el mismo prototipo: con dos distintos (`0x4B5B27`, `0x58EC21`, `0x58F607`,
  `0x706B68`), activar un efecto apagaba a otro que seguía figurando activo.
- Se sacó código que no se usaba: `SpawnVehicleEffect` (intercambio de vehículos), el desvío de `GTASAsf9.b`,
  `DisabledForMissionEffect.h` y `hooks/Events.h`.

## Compilación

- Solo GTA San Andreas: se sacaron las partes de GTA III y Vice City.
- `bass.h`, `bass.lib`, `bass.dll` y la carpeta `ChaosMod/` (sonidos y texturas) se bajan del commit
  base (`cmake/upstream.cmake`).
- Los `__FILE__` se recortan con `/d1trimfile`, y `preparar-plugin-sdk.ps1` compila `Plugin.lib` con
  `NDEBUG` (sin eso, sus `assert` dejan en el `.asi` la ruta de plugin-sdk, en UTF-16).
  `empaquetar.ps1` falla si encuentra una ruta de la PC en el `.exe` o el `.asi`, en UTF-8 o UTF-16.
  Si ya tenías `Plugin.lib` compilada, volvé a correr `preparar-plugin-sdk.ps1`.
- Dependencias fijadas por commit o `URL_HASH`; `Version.h` se genera en la carpeta de compilación.
- La versión de la edición sale del `Cargo.toml` del repo, se ve en el juego y en las propiedades del
  `.asi` (`version.rc.in`).

## Compilar

Hace falta Visual Studio 2022 (C++ x86), CMake, Git e internet (CMake baja las dependencias).

```powershell
.\scripts\preparar-plugin-sdk.ps1 -Carpeta C:\plugin-sdk   # una vez
.\scripts\compilar-mod.ps1 -PluginSdk C:\plugin-sdk        # deja el .asi en target\asi\Release
```
