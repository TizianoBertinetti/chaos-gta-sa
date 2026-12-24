# Cambios

## [0.1.0] - sin publicar

Primera versión pública (beta). La votación ya se jugó desde Streamer Hub; falta probar esta app dentro del juego.

- El chat de Kick, Twitch, YouTube y TikTok vota efectos en GTA San Andreas, con metaefectos, eventos
  del stream y editor de efectos.
- El zip incluye el mod (TrilogyChaosMod en la edición de Chaos GTA SA), con su código fuente.
- La app acepta el `Origin` que manda el mod, sigue rechazando páginas web y anota en el Historial las
  conexiones rechazadas.
- El reloj de arriba del juego ya no queda en 00:00 (la app manda el tiempo en milisegundos, como espera el mod).
- Los regalos de TikTok tienen su propia regla de evento; el canal de Kick se puede pegar como enlace.
- Un `settings.json` dañado se aparta como `settings.json.roto` en vez de pisarse.
- El ganador queda marcado 3 segundos en el modo de una fase, y si el juego se reconecta recibe la votación en curso.
- Los textos que van al juego se pasan a ASCII (sin tildes; la ñ se escribe «ni»).
- Con «La app» contando, el mod del zip no suma sus propios votos de Kick. La app avisa si el `.toml`
  tiene `ChatroomId`, porque un `.asi` anterior los contaría dos veces.
- Con menos de 3 efectos habilitados en plena partida, el mod ya no lee opciones que no existen.
- Una conexión al puerto que no se presenta ya no frena los mensajes con el juego.
- `chaos.log` anota solo el nombre de los eventos de Kick sin manejar, no su contenido.
- `kick_log.txt` se escribe solo con `ChatroomId`, sin texto del chat y con tope de 1 MB.
- «Guardar en el archivo» funciona con un `.toml` sin `ChatroomId`.
- El catálogo de efectos coincide con los que registra el mod.
- Visita guiada en el primer arranque: señala en la propia ventana qué tocar para conectar el chat, poner el mod y empezar.
- Registro en `chaos.log`, aviso si la ventana no abre, versión visible y aviso de versión nueva (se
  puede apagar).
