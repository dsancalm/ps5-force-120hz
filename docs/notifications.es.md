# Avisos en pantalla

**🌐 [English](notifications.md) · Español**

[← README](../README.es.md)

Qué significa cada mensaje que sale en pantalla.

## Prefijo

Las notificaciones de la versión normal empiezan todas por `120hz-force.elf:`. En
la debug, las del payload residente empiezan por `120hz-force-debug.elf:` y las
técnicas que aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo,
porque vienen del código inyectado. 

## Mensajes de la versión normal

Desde la v1.6.3, los mensajes de `120hz-force.elf` salen en el idioma de la
consola si es español (de España o de Latinoamérica) y en inglés si es
cualquier otro. Los que salen dentro de un juego toman el idioma que tenía la
consola cuando se metió el parche (al cargarlo, en el de «Sin respuesta»). Los
mensajes, en castellano / inglés:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.` — al cargarlo, si el parche se instaló bien.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).` — si no se pudo parchear el sistema.
- Al arrancar cada juego, una sola vez: `120Hz activado en este juego.` /
  `120Hz on in this game.`
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.` —
  unos segundos (normalmente menos de 5) después de cerrar un juego que tenía los
  120 Hz activos (desde la v1.6.4). 120hz-force no deshace nada: la consola deja
  los 120 Hz por sí sola al cerrarse el juego; este aviso solo te lo dice. No
  sale si en ese juego no llegaron a activarse los 120 Hz, si el juego se cierra
  a los pocos segundos (unos 5) de activarlos, o si se paró o se volvió a cargar
  120hz-force con el juego abierto. Sin probar: un juego que se reinicia en un
  proceso nuevo podría mostrarlo aunque siga abierto.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).` — una
  sola vez por juego, cuando el juego registra sus buffers de vídeo
  (`sceVideoOutRegisterBuffers`), los 120 Hz siguen sin activarse y el sistema
  responde que esa salida de vídeo no los admite. Si más tarde se activan, sale
  también el aviso de «120Hz activado». Si no sale ninguno de los dos, no se
  pudo activar por otro motivo (un error del sistema al consultarlo o al
  aplicarlo); la versión debug muestra el motivo.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.` — al
  pararlo, ver [Cómo pararlo](../README.es.md#cómo-pararlo).
- `No se pudo activar (error al iniciar patch-server.elf).` / `Could not be
  activated (failed to start patch-server.elf).`, o lo mismo con `patch.elf` — uno
  de los dos componentes internos no se pudo iniciar.
- Errores raros: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.` /
  `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- Un aviso que acaba en `No se aplica nada y se cierra.` / `Nothing is applied
  and it closes.` — ver
  [Si ps-patch-system ya está en marcha](ps-patch-system.es.md#si-ps-patch-system-ya-está-en-marcha).
- Un aviso que empieza por `ps-patch-system se ha activado` / `ps-patch-system
  has started` — ver
  [Si ps-patch-system arranca después](ps-patch-system.es.md#si-ps-patch-system-arranca-después).

## Si ya estaba cargado

Cárgalo una sola vez por arranque. Para actualizarlo (también desde ps5120hz,
el nombre anterior) o cargarlo otra vez, reinicia la PS5 y carga solo el
`120hz-force.elf` nuevo: el parche de `SceShellCore` de la carga anterior sigue
ahí hasta reiniciar. Si `120hz-force.elf` encuentra su propio servidor en marcha
(marca `120hz-force-srv`, o `ps5120hz-srv` de la v1.4 a la v1.6.2), no toca nada
y avisa con `120hz-force ya se cargó desde que se encendió la consola…` /
`120hz-force was already loaded since the console was turned on…`. Si el
servidor ya no está pero `SceShellCore` sigue parcheado, `patch.elf` avisa con
`SceShellCore ya está parcheado por una carga anterior…` /
`SceShellCore is already patched by an earlier load…` en lugar del aviso de
siempre. Los dos piden reiniciar.
