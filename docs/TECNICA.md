# Chaos GTA SA: documentación técnica

Estado descripto: versión 0.1.0. La instalación y el uso están en
[`README.md`](../README.md) y [`LEEME.txt`](../LEEME.txt); acá se explica cómo está hecho.

Lo que pasa dentro del juego está **no verificado**: la votación ya se jugó desde Streamer Hub, pero esta app y su edición del mod todavía no.

## 1. Qué resuelve

Un streamer juega GTA San Andreas 1.0 US (el mod usa direcciones de memoria fijas de esa versión) y su chat
vota qué le pasa: escribe `1`, `2` o `3` y el efecto ganador se aplica en la partida. Funciona con Kick, Twitch, YouTube y TikTok a la vez, sin iniciar sesión
en ninguna.

Son dos programas que corren en la misma PC:

- **`ChaosGTASA.exe`** (Rust, x64): lee los chats, maneja las rondas, cuenta los votos y decide.
- **`TrilogyChaosMod.SA.asi`** (C++23, Win32): se carga dentro de `gta_sa.exe`, ejecuta los efectos y dibuja
  la votación. Es una edición de [Trilogy-ASI-Script](https://github.com/gta-chaos-mod/Trilogy-ASI-Script);
  las diferencias están en [`mod/CAMBIOS.md`](../mod/CAMBIOS.md).

Se hablan por un WebSocket local. La app sabe de votos y reglas; el mod sabe de memoria del juego. El
contrato entre los dos son los ids de efecto (`effect_...`) y unos pocos mensajes JSON.

## 2. Mapa de componentes

```mermaid
flowchart TB
    subgraph NET["Servicios externos"]
        K["Kick (HTTP + Pusher)"]
        T["Twitch (IRC por WebSocket)"]
        Y["YouTube (página + innertube)"]
        TT["TikTok (WebSocket protobuf)"]
        E["Euler Stream (firma)"]
        GH["GitHub (última release)"]
    end
    subgraph APP["ChaosGTASA.exe"]
        CON["Conectores: kick, twitch, youtube, tiktok"]
        BUS["bus.rs (canal HubEvent)"]
        RT["runtime.rs (hilo chaos-motor)"]
        ENG["engine.rs: Chaos (reglas)"]
        LINK["engine/link.rs (servidor WebSocket)"]
        UI["ui.rs (egui, hilo principal)"]
        CFG["settings.rs y logfile.rs"]
    end
    subgraph GAME["gta_sa.exe"]
        WS["Websocket.cpp"]
        EH["EffectHandler (cola)"]
        DB["EffectDatabase (id a efecto)"]
        DR["DrawHelper y DrawVoting"]
        KC["KickClient (opcional)"]
    end
    K --> CON
    T --> CON
    Y --> CON
    TT --> CON
    E --> CON
    GH --> RT
    CON --> BUS --> RT
    RT <--> ENG
    UI <-->|"Mutex + Command"| ENG
    UI --> CFG
    RT --> CFG
    RT <--> LINK
    LINK <-->|"ws://127.0.0.1:42069, JSON"| WS
    WS --> DB
    WS --> EH
    WS --> DR
    K -.->|"si ChatroomId > 0"| KC
    KC -.-> DR
```

| Pieza | Responsabilidad |
|---|---|
| [`GTA SA/src/main.rs`](../GTA%20SA/src/main.rs) | Arma un `GameSpec` (juego, título, catálogo, ícono, repo) y llama a `chaos_core::run`. No tiene lógica |
| [`core/src/engine.rs`](../core/src/engine.rs) | `Chaos`: fases, votos, sorteos, metaefectos, eventos. La conexión con el juego está en [`engine/link.rs`](../core/src/engine/link.rs), igual a la de StreamerHub |
| [`core/src/runtime.rs`](../core/src/runtime.rs) | Hilo con tokio: une chat, reloj, juego y comandos de la ventana |
| [`core/src/ui.rs`](../core/src/ui.rs) | Ventana con cinco pestañas, una por archivo en `core/src/ui/`: Ronda, Chat, Reglas, Efectos y Juego |
| [`core/src/tour.rs`](../core/src/tour.rs) | Visita guiada del primer arranque: señala qué tocar y avanza sola |
| [`core/src/bus.rs`](../core/src/bus.rs), [`events.rs`](../core/src/events.rs), [`alerts.rs`](../core/src/alerts.rs) | Formato común de mensajes, estados y eventos del stream |
| [`core/src/mods.rs`](../core/src/mods.rs) | Lee y modifica el `.toml` del mod |

`core/` está pensado para dos juegos: tiene `Game::Sa` y `Game::Rdr2`, y código de instalación y revisión
para Red Dead Redemption 2. Este repo solo genera el binario de GTA SA, así que esa rama no se ejecuta acá.
El motor y los conectores vienen de otro proyecto, StreamerHub, según los comentarios del código.

### `Chaos` no hace entrada ni salida

Es la idea que conviene tener clara antes de tocar nada. El motor no abre sockets ni escribe archivos:
acumula lo que quiere hacer y el `runtime` lo retira después de cada evento.

| Método | Qué entrega |
|---|---|
| `take_outgoing()` | Mensajes JSON para el juego |
| `take_link()` | Órdenes `LinkOrder::Start` o `Stop` para la conexión |
| `take_logs()` | Líneas del historial |
| `take_changed()` | Si hay que redibujar la ventana |

Por eso los tests del motor lo hacen avanzar llamando a `tick()` en un bucle, sin red y sin esperar.

## 3. Flujos principales

### 3.1 De un mensaje del chat a un efecto en el juego

1. Un conector recibe el mensaje y lo normaliza a `ChatMessage` (`core/src/events.rs`). Lo publica con
   `Bus::chat`.
2. El bucle de `runtime.rs` lo guarda entre los últimos 80 y llama a `Chaos::handle_chat`.
3. `parse_vote` acepta `1`, `#1` u `opción 1` como mensaje completo. `voto 1` no cuenta.
4. El votante se identifica como `plataforma:usuario` en minúsculas. Vale el **primer** voto de cada uno por
   ronda; cambiar de idea no lo mueve.
5. El `runtime` llama a `tick()` cada 250 ms. Si hubo votos nuevos, sale un mensaje `votes` hacia el juego:
   a lo sumo cuatro por segundo, sin importar cuánta gente escriba.
6. Cuando el tiempo llega a cero, `finish_vote` elige con `winners()`, manda `votes` con el ganador marcado
   y después `effect`. Los empates se resuelven al azar, y sin votos también se elige al azar.
7. En el mod, `Websocket::CallFunction` lee el JSON y pasa el efecto a `EffectHandler::HandleFunction`, que
   busca el id en `EffectDatabase` y lo encola.
8. En el siguiente `gameProcessEvent`, `EffectHandler::Tick` saca **uno** de la cola, desactiva los efectos
   incompatibles y lo arranca.

Archivos del lado del mod: [`Websocket.cpp`](../mod/src/shared/util/Websocket.cpp),
[`EffectHandler.cpp`](../mod/src/shared/util/EffectHandler.cpp) y
[`EffectInstance.cpp`](../mod/src/shared/util/EffectInstance.cpp).

Las fases del motor:

```mermaid
stateDiagram-v2
    [*] --> idle
    idle --> voting: start()
    voting --> cooldown: fin de ronda (3 s en una fase, o espera en dos fases)
    voting --> rapid_fire: canje, evento o botón
    rapid_fire --> cooldown: se acaba el tiempo
    cooldown --> voting: se acaba la espera
    voting --> idle: stop()
    cooldown --> idle: stop()
    rapid_fire --> idle: stop()
```

El fuego rápido **corta** la votación en curso: esos votos se descartan y no hay ganador. Lanza un efecto de
5 segundos cada medio segundo, evita los que figuran en `SA_RAPID_EXCLUDED` (teletransportes, vehículos y
otros). Dura `rapid_fire_seconds` (15 por defecto, mínimo 5) y después hay 15 segundos de espera (`RAPID_FIRE_COOLDOWN`).

**Cómo se arma una ronda** (`start_round` y `pick`): sorteo sin repetición, con peso 10 para los efectos
comunes, 3 para los raros y 1 para los muy raros. Se evitan los que aparecieron como opción en las últimas 4
rondas, salvo que no alcancen. Con 15 % de probabilidad, una opción se reemplaza por un metaefecto que
cambia la ronda siguiente (votos ocultos, gana el menos votado, doble, relámpago) o lanza tres efectos en el
momento. Solo entran si los votos los cuenta la app y la ronda no trae ya una regla de un metaefecto anterior.

### 3.2 Conexión con el juego

1. «Iniciar Chaos» llama a `Chaos::start`, que pide al menos 3 efectos habilitados y deja una orden
   `LinkOrder::Start`.
2. El `runtime` lanza `link::serve`, que escucha en `127.0.0.1:<puerto>`. Si el puerto está ocupado,
   `link_failed` detiene el Chaos y avisa en el Historial.
3. El mod se conecta como **cliente** a `ws://localhost:<GUIWebsocketPort>`
   (`Websocket::GetGUIWebsocketURL`).
4. `link::accept` controla la cabecera `Origin` y el tiempo del handshake (5 s).
5. `on_connection(true)` manda la votación y el tiempo actuales si hay una votación en curso, para que entrar o
   reconectarse a mitad de ronda no deje la pantalla vacía. En la espera o el fuego rápido no manda nada hasta
   el próximo `time`.
6. Al detener, `stop` manda una votación vacía y tiempo cero, porque el mod deja dibujado lo último que
   recibió. El `runtime` envía eso antes de soltar el canal, y soltar el canal cierra la conexión.

El puerto está abierto solo mientras el Chaos está iniciado.

### 3.3 Eventos del stream

Subs, regalos, bits, raids y donaciones llegan como `Alert` a `handle_alert`. La regla de cada tipo tiene una
acción (`none`, `suave`, `random`, `heavy`, `rapid_fire`) y un mínimo; los regalos de TikTok usan su propia
regla (`tiktok_gift`), separada de las subs regaladas (`gift`). Los aceptados van a una cola de hasta
10; si está llena, se descarta el nuevo y queda anotado. `run_events` los saca de a uno, con 8 segundos de
separación por defecto. El fuego rápido espera a que haya una votación en curso.

El canje de puntos sigue otro camino: solo el conector de Kick genera mensajes de tipo `reward`. Si el título
coincide con `rapid_fire_reward`, `handle_chat` dispara el fuego rápido; si llega entre votaciones, espera en la cola a la próxima.

## 4. Datos y dónde se guardan

| Dato | Dónde | Notas |
|---|---|---|
| Ajustes | `%APPDATA%\Chaos GTA SA\settings.json` | Los valores por defecto están en `default_settings` (`engine.rs`) |
| Historial | `%APPDATA%\Chaos GTA SA\chaos.log` | Al pasar 1 MB se renombra a `chaos.log.1` |
| Catálogo | [`GTA SA/assets/chaos_effects.json`](../GTA%20SA/assets/chaos_effects.json) | Incluido en el `.exe`: 372 efectos, 6 apagados de entrada |
| Configuración del mod | `scripts\TrilogyChaosMod.SA.toml` en la carpeta del juego | La crea el mod si no existe; la plantilla está en [`Config.h`](../mod/src/shared/util/Config.h) |
| Registro de Kick del mod | `kick_log.txt` | Solo con `ChatroomId` mayor que 0; al pasar 1 MB empieza de nuevo |

Rondas, votos, votantes y chat viven en memoria y se pierden al cerrar. No hay base de datos.

**Ajustes.** Se manejan como `serde_json::Value`, sin una estructura tipada. `settings::merge` completa lo que
falta y descarta los valores de un tipo equivocado, así que agregar una clave nueva no necesita migración. Al
leer, se tolera BOM UTF-8; si el archivo está dañado se aparta como `settings.json.roto` (o `settings.json.roto-2`,
etc.), se usan los valores de fábrica y se avisa en el Historial. `Chaos::port()` además valida el rango
`1025..=65535` y vuelve al puerto de fábrica si el guardado no es válido. El guardado escribe `settings.json.tmp`
y lo renombra; si Windows no deja renombrar, escribe directo.

Dos claves con reglas propias:

- `disabled_effects` nace en `null`. En el primer arranque se llena con los que el catálogo trae apagados.
- `effect_overrides` guarda solo lo que difiere del valor por defecto (gravedad y frecuencia).

**Gravedad, frecuencia e instantáneos.** El catálogo casi no los define: salen de las listas `SUAVE`,
`FUERTE`, `EXTREMO`, `RARO`, `MUY_RARO` e `INSTANT` de `engine.rs`. Además, los ids que contienen `size_`, `rotation_`, `font_`, `textures_`, `_theme`, `_traffic` o `radar_` son
suaves. Un id que no está en ninguna lista ni tiene esas partes es de gravedad normal, común y con duración. La gravedad determina los segundos: 60, 45, 30 y 20, de suave a extremo.

## 5. Protocolos y contratos

### 5.1 App y mod

Texto JSON con la forma `{"type": ..., "data": {...}}`. De la app al mod:

| `type` | `data` | Efecto |
|---|---|---|
| `votes` | `effects[3]`, `effectIDs[3]`, `votes[3]`, `pickedChoice`, `countKick` | Dibuja la votación |
| `time` | `remaining` (ms), `cooldown` (ms), `mode`, `rapidFire` | Barra de tiempo superior; se manda una vez por segundo |
| `effect` | `effectID`, `displayName`, `duration` (ms), `subtext` | Encola el efecto |
| `pick_winner` | `duration` (ms), `durations` (ms por opción) | El mod elige el ganador con los votos que contó él |

Detalles que no se ven a simple vista:

- `pickedChoice` vale `-1` mientras se vota. Después es una **máscara de bits** (1, 2, 4), porque con «doble
  caos» ganan dos.
- `votes` en `[-1,-1,-1]` significa votos ocultos: el mod dibuja `?%`.
- Una opción con texto vacío no se dibuja. Así funciona el ajuste «Mostrar la votación en el juego».
- Siempre van tres opciones, aunque haya menos efectos habilitados.
- Los textos pasan por `game_text`: sin tildes, `ñ` como `ni` y sin `~`, que el juego toma como código de color.
- `countKick: false` le dice al mod que no sume sus propios votos de Kick.

Del mod a la app:

| Mensaje | Cuándo | Qué hace la app |
|---|---|---|
| `{"type":"rapid_fire"}` | Canje «Rapid Fire» leído por `KickClient`, solo si el mod cuenta los votos (`countKick` verdadero; con la app contando, que es lo de fábrica, no lo manda) | `trigger_rapid_fire` |
| `{"type":"ChaosMod","state":"auto_start"}` | Al empezar una partida en el primer minuto del juego | Nada: `on_game_message` ignora ese tipo |

El motor también entiende `hello`, `status` y `request_viewer_name`, que corresponden al mod de RDR2; en el
código de este mod no hay nada que los envíe.

**Otras entradas del mod**, heredadas del original: la función exportada `QueueEffect`
([`TrilogyChaosMod.cpp`](../mod/src/TrilogyChaosMod.cpp)), una cola de memoria compartida llamada
`ChaosModEffect` ([`IPC.cpp`](../mod/src/shared/util/IPC.cpp)) y Crowd Control. Con `CrowdControl.Enabled =
true`, el mod se conecta a `ws://localhost:42070` **en lugar de** a esta app.

### 5.2 Plataformas

| Plataforma | Cómo se lee | Reintento |
|---|---|---|
| Kick | `kick.com/api/v1/channels/<canal>`, clave vigente de Pusher (con una de respaldo) y WebSocket | 5 s, duplica hasta 60 s |
| Twitch | `irc-ws.chat.twitch.tv` como `justinfan<número>`; sin tráfico por 6 min, reconecta | 5 s, duplica hasta 60 s |
| YouTube | Página `/live` del canal y luego `get_live_chat` cada 1,5 s | 30 s, duplica hasta 5 min |
| TikTok | Sala por `api-live/user/room`, firma de `api.eulerstream.com` y WebSocket protobuf | 30 s, duplica hasta 5 min |

Kick no reintenta si el canal no existe (404). La espera vuelve al mínimo al lograr una conexión. En Kick y
Twitch el canal se puede pegar como enlace, con `@` o con `#` (`channel_name` en `events.rs`), la apertura del
WebSocket tiene timeout de 20 s y un corte avisa en el estado antes de reintentar. Los mensajes protobuf de
TikTok están definidos a mano en [`tiktok_proto.rs`](../core/src/tiktok_proto.rs), y la traducción de eventos
de Kick en [`kick_events.rs`](../core/src/kick_events.rs).

## 6. Concurrencia

**En la app** hay dos partes: el hilo principal, con la ventana, y el hilo `chaos-motor`, con un runtime de
tokio de 2 workers. Comparten `Arc<Mutex<Chaos>>` y `Arc<Mutex<Shared>>`; la ventana avisa con `Command`.

- Todo cambio hecho desde la ventana que genere mensajes para el juego necesita `Command::Sync` (o usar
  `Service::act`, que lo manda solo). Sin eso salen recién en el siguiente evento o `tick`, hasta 250 ms después.
- La ventana retiene el mutex del motor mientras dibuja las pestañas. Un cálculo lento ahí frena las rondas.
- `lock()` recupera un mutex envenenado: un panic en un hilo no tira al otro por ese motivo.
- Cada conector es una tarea; «Guardar y conectar» aborta las anteriores y crea nuevas.
- Cada handshake va en su propia tarea (`JoinSet`). Una conexión muda al puerto no frena los mensajes.

**En el mod**, el WebSocket, la memoria compartida, el vigilante del `.toml` y el cliente de Kick corren fuera
del hilo del juego. `DrawVoting`, `KickClient`, `EffectHandler` (`queueMutex`), `DrawHelper` (`cooldownMutex`)
y `Config` (`configMutex`) sincronizan el acceso compartido con mutex, y el aviso sonoro de recarga del `.toml`
(`FileUpdateListener`) se marca con `EffectHandler::soundPending` (atómico) para reproducirse en el hilo del
juego.

**Errores.** El criterio general es seguir andando y dejar rastro:

- Los conectores muestran el motivo y el próximo reintento al lado de cada plataforma.
- Los panics van a `chaos.log`, porque la versión final no tiene consola. Si la ventana no abre, aparece un
  cuadro de diálogo.
- El mod descarta en silencio el JSON que no puede leer. Un id de efecto desconocido tampoco avisa: por eso
  hay un test que compara el catálogo con el código.
- La consulta de versión nueva no dice nada si falla.

## 7. Seguridad y privacidad

- **Puerto solo local.** Se escucha en `127.0.0.1`, no en la red.
- **Páginas web afuera.** Un sitio abierto en el navegador podría intentar conectarse a `localhost`.
  `allowed_origin` acepta únicamente `ws://localhost:<puerto>` y `ws://127.0.0.1:<puerto>`; el resto recibe 403.
- **Límite de esa protección:** una conexión sin `Origin` entra. Cualquier programa de la misma PC puede hacerse
  pasar por el mod. No hay token.
- **Sin cuentas.** No se piden ni se guardan contraseñas o tokens de las plataformas.
- **Registro.** `chaos.log` puede tener nombres de usuarios y de canales, no los mensajes del chat. De los
  eventos de Kick desconocidos se anota solo el nombre.
- **Terceros.** Euler Stream recibe el id de la sala de TikTok y, como cualquier servidor, la IP. GitHub recibe
  la consulta de versión, que se puede apagar.
- **Publicación.** El trabajo que compila código de terceros no ve secretos ni puede escribir en el repo; el
  que firma recibe solo el zip ([`release.yml`](../.github/workflows/release.yml)). Las acciones están fijadas
  por commit.

## 8. Decisiones técnicas

| Decisión | Alternativa | Costo de lo elegido |
|---|---|---|
| El mod es cliente y la app abre el puerto, como en el protocolo original | Que el mod abra el servidor (el modo previsto para RDR2) | Choca con KickChaosGUI o StreamerHub si usan el mismo puerto |
| Motor en un hilo aparte | Avanzar las rondas al dibujar la ventana | Hay que sincronizar con mutex y `Sync`; a cambio, el juego puede taparla |
| Leer el chat público sin sesión | APIs oficiales con cuenta | Depende de interfaces no oficiales que pueden cambiar sin aviso |
| Firma de TikTok con Euler Stream | Resolver la firma en la app | Un tercero puede limitar o cobrar el servicio |
| Ajustes como JSON libre con `merge` | Estructura tipada | Un nombre de clave mal escrito no lo detecta el compilador |
| Runtime de VC++ dentro del `.exe` ([`config.toml`](../.cargo/config.toml)) | Pedir el Redistributable | Ejecutable más grande |
| BASS y `ChaosMod/` se bajan del commit base ([`upstream.cmake`](../mod/cmake/upstream.cmake)) | Copiarlos al repo | Compilar el mod necesita internet la primera vez |
| Mod en proceso y archivo separados | Un solo binario | Dos compilaciones (x64 y Win32); la app queda en MIT y el mod en GPL-3.0 |

## 9. Rendimiento

No hay mediciones de FPS, memoria, uso de CPU ni latencia en el repo. Lo que sí se puede afirmar:

| Dato | Valor | Origen |
|---|---|---|
| Tamaño del `.exe`, el `.asi` y el zip | 21,1, 3,1 y 11,9 MB | Archivos locales en `dist/`, 22/12/2026 |
| Actualizaciones de votos al juego | Hasta 4 por segundo | `runtime.rs` y `Chaos::tick` |
| Efectos que arranca el mod | Hasta 1 por pasada del juego | `EffectHandler::EmptyQueue` |
| Memoria acotada por diseño | 80 mensajes, 300 líneas, 60 nombres, 10 eventos | Constantes de `runtime.rs` y `engine.rs` |

Los canales internos no tienen límite (`unbounded_channel`): un pico muy grande de chat se acumularía en
memoria. No se midió.

## 10. Pruebas

`cargo test --workspace` corre 87 tests, todos en `core/`.

| Área | Tests | Qué comprueban |
|---|---|---|
| `engine.rs` y `engine/link.rs` | 32 | Rondas, votos, ganadores, eventos, fuego rápido, textos ASCII, catálogo y conexión |
| `tiktok.rs`, `twitch.rs`, `kick.rs`, `kick_events.rs`, `youtube.rs` | 39 | Traducción de mensajes de ejemplo |
| `mods.rs` | 7 | Edición del `.toml` e instalación de RDR2 (con vuelta atrás si falla a la mitad) |
| `settings.rs`, `events.rs`, `alerts.rs`, `logfile.rs`, `update.rs` | 11 | Ajustes, respaldo de archivo dañado, formatos, rotación y comparación de versiones |
| `tour.rs` | 4 | Avance de la visita guiada, foco en pestañas y ubicación de la tarjeta |

Dos conviene conocerlos:

- `el_catalogo_coincide_con_los_efectos_del_mod` busca los `DEFINE_EFFECT` en el C++ y exige el mismo conjunto
  de ids que el JSON. Falla si se agrega un efecto de un solo lado.
- Los cinco de `link_tests` abren un servidor real por TCP y prueban el ida y vuelta, el rechazo por `Origin`,
  la conexión muda, el aviso al reconectarse el juego y el reintento si el mod no contesta.

**Sin cubrir:** la ventana, el bucle de `runtime.rs`, las plataformas reales, todo el C++ (se compila, pero no
tiene tests) y el comportamiento dentro del juego.

## 11. Compilar, empaquetar y publicar

La app necesita Rust estable y Visual Studio 2022 con C++. El mod, además, CMake y Git.

```powershell
cargo build --release
cargo test --workspace

.\scripts\preparar-plugin-sdk.ps1 -Carpeta C:\plugin-sdk   # una vez
.\scripts\compilar-mod.ps1 -PluginSdk C:\plugin-sdk        # target\asi\Release
.\scripts\empaquetar.ps1 -PluginSdk C:\plugin-sdk          # dist\
```

[`empaquetar.ps1`](../scripts/empaquetar.ps1) va con Windows PowerShell, no con `pwsh`. Corre los tests,
compila las dos partes, junta las licencias, agrega el código fuente del mod (lo pide la GPL) y genera el zip
con su SHA-256. Se corta si:

- la etiqueta no coincide con la versión de [`Cargo.toml`](../Cargo.toml);
- [`CHANGELOG.md`](../CHANGELOG.md) no tiene esa versión;
- aparece una ruta de la PC dentro del `.exe` o el `.asi`.

La versión se escribe una sola vez, en `Cargo.toml`; `build.rs` y CMake la leen de ahí.

[`ci.yml`](../.github/workflows/ci.yml) corre clippy sin advertencias, tests y las dos compilaciones en `main` y
en los pull requests. Una etiqueta `vX.Y.Z` arma la release **en borrador**: se publica a mano. Sin
certificado, el paquete sale sin firmar.

### Agregar un efecto

1. Crear un `.cpp` en `mod/src/gtasa/effects/custom/<grupo>/`.
   [`MateEffect.cpp`](../mod/src/gtasa/effects/custom/argentina/MateEffect.cpp) es un ejemplo corto. Se hereda
   de `EffectBase`, o de `OneTimeEffect` si pasa una sola vez.
2. Registrarlo con `DEFINE_EFFECT (Clase, "effect_nombre", GRUPO)`. El id tiene que empezar con `effect_`:
   `EffectInstance` le saca los primeros 7 caracteres. Los efectos que comparten grupo se cancelan entre sí.
3. Deshacer en `OnEnd` lo que se haya cambiado en el juego.
4. Agregar el id y el nombre visible a `chaos_effects.json`.
5. Si no es normal, común y con duración, sumarlo a las listas de `engine.rs`.
6. Correr los tests y recompilar **las dos partes**: el catálogo va dentro del `.exe`.

CMake encuentra el archivo solo (`GLOB_RECURSE` en [`gtaSA.cmake`](../mod/cmake/gtaSA.cmake)).

## 12. Limitaciones y deuda conocida

**Modo «El mod cuenta los votos»** (solo Kick):

- La clave de Pusher está escrita en [`KickClient.cpp`](../mod/src/shared/util/KickClient.cpp); la app, en
  cambio, pide la vigente. Si Kick la cambia, este modo deja de recibir votos.
- No hay metaefectos.

**En la app:**

- La pestaña Juego dice que el `.toml` se lee solo al arrancar. El mod lo vigila y lo recarga
  ([`FileUpdateListener.h`](../mod/src/shared/util/FileUpdateListener.h)); lo que sí requiere reiniciar es
  `ChatroomId`.

## 13. Mapa del repo

```text
Cargo.toml                 Workspace y versión única
.cargo/config.toml         Runtime de VC++ estático
GTA SA/                    Binario ChaosGTASA
  src/main.rs              Datos propios del juego
  build.rs, app.rc         Ícono y versión del .exe
  assets/                  Catálogo de efectos e ícono
core/                      Biblioteca chaos_core
  src/engine.rs            Reglas del Chaos
  src/engine/link.rs       Conexión con el juego
  src/ui/                  Una pestaña por archivo
  src/runtime.rs           Hilo del motor
  src/ui.rs, theme.rs, tour.rs   Ventana, aspecto y visita guiada
  src/kick.rs, kick_events.rs, twitch.rs, youtube.rs, tiktok.rs, tiktok_proto.rs
  src/bus.rs, events.rs, alerts.rs, settings.rs, logfile.rs, mods.rs, update.rs
  assets/fonts/            Tipografías y sus licencias
mod/                       TrilogyChaosMod, edición propia (GPL-3.0)
  CMakeLists.txt, cmake/   Compilación y dependencias fijadas
  src/TrilogyChaosMod.cpp  Arranque y enganche a los eventos del juego
  src/shared/              WebSocket, cola, dibujo, configuración y clases base
  src/gtasa/util/          Hooks y utilidades de San Andreas
  src/gtasa/effects/       Un archivo por efecto o familia
scripts/                   Preparar plugin-sdk, compilar, juntar licencias y empaquetar
.github/workflows/         CI y release
```

Por dónde empezar según lo que haya que tocar:

| Quiero cambiar… | Archivo |
|---|---|
| Una regla de votación | `core/src/engine.rs` (`start_round`, `winners`, `finish_vote`) |
| Un ajuste nuevo | `default_settings` en `engine.rs` y el control en la pestaña, en `core/src/ui/` |
| Un conector que dejó de andar | El archivo de esa plataforma en `core/src/` |
| Un mensaje del protocolo | `core/src/engine.rs` y `mod/src/shared/util/Websocket.cpp`, los dos juntos |
| Cómo se dibuja la votación | `mod/src/shared/util/DrawVoting.cpp` |
