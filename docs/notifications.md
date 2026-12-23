# Notifications

**🌐 English · [Español](notifications.es.md)**

[← README](../README.md)

What each on-screen message means.

## Prefix

All notifications of the normal build start with `120hz-force.elf:`. In the debug
build, the resident payload's ones start with `120hz-force-debug.elf:` and the
technical in-game ones (`sceVideoOut…`) have no prefix, because they come from
the injected code.

## Messages of the normal build

Since v1.6.3 the messages of `120hz-force.elf` come in the console's language
if it is Spanish (Spain or Latin America) and in English otherwise. The
messages shown inside a game take the language the console had when the patch
was put in (at load time for the "no answer" one). The messages, Spanish /
English:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.` — after loading, when the patch was installed.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).` — the system could not be patched.
- Once per game launch: `120Hz activado en este juego.` / `120Hz on in this
  game.`
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.` —
  a few seconds (usually under 5) after you close a game that had 120 Hz on
  (since v1.6.4). 120hz-force undoes nothing: the console leaves 120 Hz by
  itself when the game closes; this notice only tells you. It is not shown if
  120 Hz was never on in that game, if the game closes within about 5 s of
  turning it on, or if 120hz-force was stopped or loaded again while the game
  was open. Untested: a game that restarts itself in a new process could show
  it while it stays open.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).` —
  once per game, when the game registers its video buffers
  (`sceVideoOutRegisterBuffers`), 120 Hz is still off and the system answers that
  this video output cannot do it. If it turns on later, the "120Hz on" notice
  is shown too. If neither notice appears, it failed for another reason
  (a system error while checking or applying it); the debug build shows why.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.` — when you
  stop it, see [Stopping it](../README.md#stopping-it).
- `No se pudo activar (error al iniciar patch-server.elf).` / `Could not be
  activated (failed to start patch-server.elf).`, or the same with `patch.elf` —
  one of the two internal components could not be started.
- Rare errors: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.` /
  `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- A notice ending in `No se aplica nada y se cierra.` / `Nothing is applied and
  it closes.` — see [If ps-patch-system is already running](ps-patch-system.md#if-ps-patch-system-is-already-running).
- A notice starting with `ps-patch-system se ha activado` / `ps-patch-system has
  started` — see [If ps-patch-system starts later](ps-patch-system.md#if-ps-patch-system-starts-later).

## If it was already loaded

Load it only once per boot. To update it (also from ps5120hz, the old name)
or to load it again, reboot the PS5 and load only the new `120hz-force.elf`:
the `SceShellCore` patch of the earlier load stays until a reboot. If
`120hz-force.elf` finds its own server still running (the `120hz-force-srv`
mark, or `ps5120hz-srv` of v1.4 to v1.6.2), it touches nothing and shows
`120hz-force ya se cargó desde que se encendió la consola…` /
`120hz-force was already loaded since the console was turned on…`. If the
server is gone but `SceShellCore` is still patched, `patch.elf` shows
`SceShellCore ya está parcheado por una carga anterior…` /
`SceShellCore is already patched by an earlier load…` instead of the usual
notice. Both ask you to reboot.
