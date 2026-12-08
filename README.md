# ps5-force-120hz

**🌐 Idioma / Language: [Español](#español) · [English](#english)**

---

## Español

Payload ELF independiente para **PS5 con jailbreak** cuyo único propósito es
**forzar la salida a 120 Hz en los juegos**. Al cargarlo, aplica el parche de
120 Hz y nada más: no trae toolbox, ni servidor web, ni instalador de paquetes,
ni parches XML, ni bloqueo de actualizaciones.

Es un *fork reducido* de [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se ha extraído exclusivamente la funcionalidad de 120 Hz.
Esta es la misma técnica que [onionHEN](https://github.com/aydencharles/onionHEN)
acredita a ese proyecto para su opción de «Forced 120Hz».

> ⚠️ Solo para consolas que **ya tienen jailbreak**. Este payload **no** incluye
> ningún exploit de kernel: necesitas cargarlo con tu cadena de exploit habitual.

### Cómo funciona

El forzado de 120 Hz son dos parches que trabajan juntos, exactamente como en el
proyecto original:

1. **Desbloqueo del atributo HFR en `SceShellCore`.**
   Se instala un hook sobre `GetAppInfo` que, por cada juego de PS5 que se lanza, activa
   los bits `kHFR` y `kVRR` de sus atributos de aplicación. Así el sistema acepta
   alta tasa de refresco / VRR para ese título.

2. **Reconfiguración de la salida de vídeo dentro del juego.**
   `SceShellCore` avisa al payload residente cada vez que arranca un juego. El
   payload inyecta en el proceso del juego un hook sobre `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` que llama a `sceVideoOutConfigureOutput` con el
   modo de 120 Hz cuando el televisor lo soporta
   (`sceVideoOutIsOutputSupported`).

El payload desplegable (`ps5120hz.elf`) es un *bundle*: al ejecutarse,
lanza mediante el elfldr de Prospero sus dos componentes internos:

- `patch-server.elf` — residente; recibe los avisos e inyecta el parche de vídeo.
- `patch.elf` — se ejecuta una vez; parchea `SceShellCore` (hooks de atributo HFR
  y de aviso de nuevos procesos).

Después, `ps5120hz.elf` se queda vigilando por si arranca ps-patch-system
(desde la v1.6, ver [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después)).

### Juegos de PS4: no se tocan

Desde la v1.5, si el juego que se lanza es de **PS4**, ps5120hz **no hace nada**
con él: no activa `kHFR`/`kVRR` en sus atributos ni inyecta el parche de
`sceVideoOut`. El juego arranca exactamente como sin el payload.

Se distingue por el prefijo del *title ID*: `CUSA`, `PCJS`, `PLJM` y `PLJS`
(según la [wiki de PS4](https://www.psdevwiki.com/ps4/Game_ID)), más `PCAS`,
`PLAS`, `PCKS` y `PLKS` (prefijos de PS4 de Asia/Corea que esa página no
recoge; no verificados). Ninguno coincide con los de PS5 (`PPSA`, `ECAS`,
`ELAS`, `ELJM`, según la [wiki de PS5](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)).
Como consecuencia, el caso especial heredado para la colección de Uncharted de
PS4 ya no se aplica. Un juego de PS4 con un title ID fuera de esa lista (por
ejemplo, homebrew o fPKG con un ID inventado) no se reconoce como PS4 y se trata
como un juego de PS5.

### Versiones: normal y debug

Cada versión publica **dos ELFs** con el mismo parche de 120 Hz; solo cambia lo
que te cuentan:

| Archivo | Para quién | Notificaciones en pantalla | Fichero de log |
|---------|------------|----------------------------|----------------|
| **`ps5120hz.elf`** | Uso normal (recomendado) | Pocas y sencillas | No escribe ninguno |
| `ps5120hz-debug.elf` | Diagnosticar problemas | Mensajes técnicos detallados | `/data/user/patch_backup/ps5120hz.log` |

Mensajes que puede mostrar `ps5120hz.elf` (en castellano):

- `Activo. 120Hz forzado en los juegos compatibles.` — al cargarlo, si el
  parche se instaló bien.
- `No se pudo activar (¿firmware no compatible?).` — si no se pudo parchear el
  sistema.
- Al arrancar cada juego, una sola vez: `120Hz activado en este juego.`
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` — una sola vez por juego, cuando el juego
  registra sus buffers de vídeo (`sceVideoOutRegisterBuffers`), los 120 Hz siguen
  sin activarse y el sistema responde que esa salida de vídeo no los admite. Si
  más tarde se activan, sale también `120Hz activado en este juego.` Si no sale
  ninguno de los dos, no se pudo activar por otro motivo (un error del sistema al
  consultarlo o al aplicarlo); la versión debug muestra el motivo.
- Errores raros: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.`,
  `El juego no se pudo reanudar y se ha cerrado.`, `Error interno, el payload se
  ha detenido.`
- Un aviso que acaba en `No se aplica nada y se cierra.` — ver
  [Si ps-patch-system ya está en marcha](#si-ps-patch-system-ya-está-en-marcha).
- Un aviso que empieza por `ps-patch-system se ha activado` — ver
  [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después).

Si algo no funciona, carga `ps5120hz-debug.elf` en su lugar (no los dos a la
vez) y adjunta el log al abrir un *issue*.

### Firmwares soportados

Heredados de ps-patch-system:

- **PS5 3.00 – 12.70**: confirmados por el proyecto original.

El código incluye además offsets para firmwares más nuevos (13.xx). Se ha
probado con éxito en **13.60** (ver la tabla de compatibilidad); el resto de
firmwares 13.xx no están confirmados todavía.

### Tabla de compatibilidad

Resultados en consolas reales. Si lo pruebas, abre un *issue* o un *pull
request* con tu resultado para añadirlo.

| Juego | Firmware | Resultado | Probado por |
|-------|----------|-----------|-------------|
| Pragmata | 13.60 | ✅ Funciona | [@dsancalm](https://github.com/dsancalm) |

### Compilar

El binario lo compila automáticamente **GitHub Actions**
(`.github/workflows/build.yml`) en cada *push*; el ELF queda como *artifact*.
Las versiones (`vX.Y.Z`) se publican como *release* con `ps5120hz.elf` y
`ps5120hz-debug.elf` adjuntos.

Para compilar en local necesitas:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (solo lo usa el generador de *shellcode*; el payload es solo PS5)
- `keystone` y `zydis` instalados (el generador enlaza `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
# salida: build_ps5/ps5120hz/ps5120hz.elf              (normal)
#         build_ps5_debug/ps5120hz/ps5120hz-debug.elf  (debug)
```

La variante se elige al configurar CMake: por defecto se compila la normal, y
con `-DPS5120HZ_DEBUG=ON` la de debug (usa un directorio de compilación para
cada una). `host/shellcode_build.sh` genera el *shellcode* de ambas en
`host/generated/{release,debug}/`.

### Uso

1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto
   **9021** ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía `ps5120hz.elf` al loader (o `ps5120hz-debug.elf` para diagnosticar).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

Las notificaciones de la versión normal empiezan todas por `ps5120hz.elf:`. En
la debug, las del payload residente empiezan por `ps5120hz-debug.elf:` y las
técnicas que aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo,
porque vienen del código inyectado. Solo la versión debug escribe el registro
de eventos en `/data/user/patch_backup/ps5120hz.log`. En esa carpeta ambas
versiones guardan una pequeña caché de offsets parcheados (heredado del
proyecto original) para acelerar relanzamientos; no es un log.

### Si ps-patch-system ya está en marcha

`ps5120hz.elf` no convive con
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): los dos
enganchan las mismas funciones de `SceShellCore` y de los juegos. Por eso, al arrancar,
`ps5120hz.elf` comprueba si está activo y, si lo está (o no puede descartarlo),
muestra una notificación y se cierra **sin tocar nada**. Sale en las dos
variantes (en la debug empieza por `ps5120hz-debug.elf:`) y dice qué ha
encontrado:

| Qué encuentra | Aviso (tras `ps5120hz.elf: `) |
|---|---|
| el proceso `patch-web.elf` (la web de ps-patch-system; ps5120hz no la usa) | el mismo aviso que en [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después), según su ajuste de 120 Hz (desde la v1.6) |
| un proceso `patch-server.elf` **sin** la marca propia de ps5120hz (un hilo llamado `ps5120hz-srv`, que tiene nuestro servidor desde la v1.4) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf). No se aplica nada y se cierra.` |
| algo escuchando en el puerto **23900** (el de la web de ps-patch-system) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa. No se aplica nada y se cierra.` |
| algo escuchando en el **23916** (su servidor) sin que haya un `patch-server.elf` | igual, con `El puerto 23916 (el del servidor de ps-patch-system)…` |
| una de esas comprobaciones falla y no se puede saber | `No se pudo comprobar … No se aplica nada y se cierra.` |

Los puertos se miran por si ps-patch-system corre con otro nombre, por ejemplo
dentro de otro HEN que lo incluya; como cualquier programa podría usarlos, en
ese caso el aviso solo dice que el puerto está ocupado.

Si el aviso habla de un puerto en uso o de que no se pudo comprobar, cierra el
programa que lo use o reinicia la consola y carga solo `ps5120hz.elf`. Si habla
de ps-patch-system, tienes dos opciones: usar el 120 Hz del propio
ps-patch-system (la opción «Patch VideoOut for 120hz» de su web, que viene
**desactivada** por defecto), o reiniciar la consola y cargar solo
`ps5120hz.elf`. Ten en cuenta que las versiones de ps5120hz **hasta la v1.2**
no llevan la marca, así que si cargaste una de ellas en esta sesión, la v1.4
la toma por ps-patch-system: reinicia también en ese caso.

### Si ps-patch-system arranca después

Desde la v1.6, `ps5120hz.elf` no termina tras lanzar sus procesos: se queda
vigilando y cada 2 segundos mira si ha aparecido `patch-web.elf`. Si cargas
ps-patch-system con ps5120hz activo, ps-patch-system cierra nuestro servidor
(se llama igual que el suyo) y vuelve a parchear `SceShellCore`, así que
ps5120hz **se desactiva** y te avisa. El aviso depende de la opción «Patch
VideoOut for 120hz» de su web, que se lee de `/data/user/patches/!_settings.xml`
(solo lectura; si el fichero falta, está roto o no tiene la opción, cuenta como
desactivada, igual que para ps-patch-system):

| Su opción de 120 Hz | Aviso (tras `ps5120hz.elf: `) |
|---|---|
| desactivada | `ps-patch-system se ha activado. ps5120hz se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` |
| activada | `ps-patch-system se ha activado y ya fuerza los 120 Hz. ps5120hz se desactiva para no interferir.` |

Después comprueba que nuestro servidor ya no está; si siguiera vivo y lleva
nuestra marca, lo cierra para que ps-patch-system pueda usar su puerto. No
toca nada de ps-patch-system ni de los juegos abiertos. Si cargas ps5120hz otra
vez, el vigilante nuevo sustituye al anterior (se apunta en
`/data/user/patch_backup/ps5120hz-watch.pid`; si ese fichero no se puede
escribir, siguen los dos y el aviso podría salir dos veces).

### Limitaciones

- Probado en hardware real solo en los casos de la *Tabla de compatibilidad*;
  el resto de combinaciones de juego y firmware no están verificadas.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor
  y del firmware.
- No incluye exploit: requiere una PS5 ya con jailbreak.
- Si el sistema no deja hacer alguna de las comprobaciones de ps-patch-system
  (leer los hilos de un proceso o probar un puerto), ps5120hz se cierra sin tocar
  nada por precaución; la versión debug deja el código de error en su log.
- La detección de ps-patch-system se basa en sus procesos y puertos. Si su
  servidor ya no está en marcha pero dejó `SceShellCore` parcheado, no se
  detecta; en ese caso reinicia antes de cargar ps5120hz.
- (v1.6) Si ps-patch-system no consiguiera cerrar nuestro servidor, ps5120hz lo
  cierra. Si eso coincide con el momento en que el servidor está parcheando un
  juego que arranca, ese juego podría quedarse parado: ciérralo y vuelve a
  abrirlo. ps-patch-system tiene el mismo riesgo al cerrarlo.

### Cambios por versión

Ver [CHANGELOG.md](CHANGELOG.md) y las [releases](https://github.com/dsancalm/ps5-force-120hz/releases).

### Créditos

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  fuente original del parche de 120 Hz; este proyecto es una reducción suya.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularizó la opción de
  120 Hz forzados y acredita a ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr y la
  implementación de `sigqueue`.
- [idlesauce](https://github.com/idlesauce) — truco de escritura de memoria
  `proc_rw` en firmwares 8.20+.
- [pugixml](https://github.com/zeux/pugixml) (MIT) — lectura del ajuste de
  ps-patch-system (v1.6).

### Licencia

[Apache-2.0](LICENSE), igual que el proyecto del que deriva. Consulta
[`NOTICE`](NOTICE) para la atribución.

---

## English

Standalone ELF payload for a **jailbroken PS5** whose only purpose is to
**force 120 Hz video output in games**. When loaded it applies the 120 Hz patch
and nothing else: no toolbox, no web server, no package installer, no XML
patches, no update blocking.

It is a *reduced fork* of [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), keeping only its 120 Hz functionality. This is the same technique
that [onionHEN](https://github.com/aydencharles/onionHEN) credits to that project
for its "Forced 120Hz" option.

> ⚠️ For **already jailbroken** consoles only. This payload includes **no** kernel
> exploit: you load it with your usual exploit chain.

### How it works

Forcing 120 Hz is two patches working together, exactly as in the original
project:

1. **Unlocking the HFR app attribute in `SceShellCore`.**
   A hook is installed on `GetAppInfo` that, for every PS5 game that launches, turns
   on the `kHFR` and `kVRR` bits of its application attributes, so the system
   accepts high refresh rate / VRR for that title.

2. **Reconfiguring video output inside the game.**
   `SceShellCore` notifies the resident payload each time a game starts. The
   payload injects into the game process a hook on `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` that calls `sceVideoOutConfigureOutput` with the
   120 Hz mode when the TV supports it (`sceVideoOutIsOutputSupported`).

The deployable payload (`ps5120hz.elf`) is a *bundle*: when it runs it
spawns its two internal components through the Prospero elfldr:

- `patch-server.elf` — resident; receives the notifications and injects the video
  patch.
- `patch.elf` — runs once; patches `SceShellCore` (HFR attribute hook and
  new-process notification hook).

`ps5120hz.elf` then stays as a watcher in case ps-patch-system starts (since
v1.6, see [If ps-patch-system starts later](#if-ps-patch-system-starts-later)).

### PS4 games are left alone

Since v1.5, if the game being launched is a **PS4** title, ps5120hz **does
nothing** to it: it neither sets `kHFR`/`kVRR` in its attributes nor injects the
`sceVideoOut` patch. The game starts exactly as it would without the payload.

PS4 titles are recognised by their *title ID* prefix: `CUSA`, `PCJS`, `PLJM` and
`PLJS` (per the [PS4 dev wiki](https://www.psdevwiki.com/ps4/Game_ID)), plus
`PCAS`, `PLAS`, `PCKS` and `PLKS` (PS4 Asia/Korea prefixes that page does not
list; unverified). None of them is a PS5 prefix (`PPSA`, `ECAS`, `ELAS`, `ELJM`,
per the [PS5 dev wiki](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)).
As a result, the special case inherited for the PS4 Uncharted collection no
longer applies. A PS4 game whose title ID is outside that list (for example
homebrew or an fPKG with a made-up ID) is not recognised as PS4 and is treated
as a PS5 game.

### Builds: normal and debug

Every version ships **two ELFs** with the same 120 Hz patch; only what they
tell you differs:

| File | For | On-screen notifications | Log file |
|------|-----|-------------------------|----------|
| **`ps5120hz.elf`** | Normal use (recommended) | Few and simple | Writes none |
| `ps5120hz-debug.elf` | Troubleshooting | Detailed technical messages | `/data/user/patch_backup/ps5120hz.log` |

The messages `ps5120hz.elf` can show are in Spanish:

- `Activo. 120Hz forzado en los juegos compatibles.` — "Active, 120 Hz forced
  in supported games", after loading, when the patch was installed.
- `No se pudo activar (¿firmware no compatible?).` — "Could not activate
  (unsupported firmware?)".
- Once per game launch: `120Hz activado en este juego.` (120 Hz on).
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` — "Could not turn on 120 Hz: the system does
  not support it in this game right now (check TV, cable and video settings)".
  Once per game, when the game registers its video buffers
  (`sceVideoOutRegisterBuffers`), 120 Hz is still off and the system answers that
  this video output cannot do it. If it turns on later, `120Hz activado en este
  juego.` is shown too. If neither notice appears, it failed for another reason
  (a system error while checking or applying it); the debug build shows why.
- Rare errors: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.`
  (no answer, reload the payload), `El juego no se pudo reanudar y se ha
  cerrado.` (the game could not be resumed and was closed), `Error interno, el
  payload se ha detenido.` (internal error, the payload stopped).
- A notice ending in `No se aplica nada y se cierra.` ("nothing applied,
  exiting") — see [If ps-patch-system is already running](#if-ps-patch-system-is-already-running).
- A notice starting with `ps-patch-system se ha activado` ("ps-patch-system has
  started") — see [If ps-patch-system starts later](#if-ps-patch-system-starts-later).

If something does not work, load `ps5120hz-debug.elf` instead (not both) and
attach its log when you open an issue.

### Supported firmwares

Inherited from ps-patch-system:

- **PS5 3.00 – 12.70**: confirmed by the original project.

The code also includes offsets for newer firmwares (13.xx). It has been
tested successfully on **13.60** (see the compatibility table); other 13.xx
firmwares are not confirmed yet.

### Compatibility table

Results on real consoles. If you try it, open an issue or a pull request with
your result so it can be added.

| Game | Firmware | Result | Tested by |
|------|----------|--------|-----------|
| Pragmata | 13.60 | ✅ Works | [@dsancalm](https://github.com/dsancalm) |

### Building

The binary is built automatically by **GitHub Actions**
(`.github/workflows/build.yml`) on every push; the ELF is uploaded as an artifact.
Versions (`vX.Y.Z`) are published as a release with `ps5120hz.elf` and
`ps5120hz-debug.elf` attached.

To build locally you need:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (only the *shellcode* generator uses it; the payload itself is PS5-only)
- `keystone` and `zydis` installed (the generator links `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/path/to/ps4-payload-sdk
./build.sh
# output: build_ps5/ps5120hz/ps5120hz.elf              (normal)
#         build_ps5_debug/ps5120hz/ps5120hz-debug.elf  (debug)
```

The variant is chosen when configuring CMake: the normal one by default, the
debug one with `-DPS5120HZ_DEBUG=ON` (use one build directory per variant).
`host/shellcode_build.sh` generates the shellcode of both into
`host/generated/{release,debug}/`.

### Usage

1. Run your kernel exploit and start an `elfldr` listening on port **9021**
   ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send `ps5120hz.elf` to the loader (or `ps5120hz-debug.elf` to troubleshoot).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

All notifications of the normal build start with `ps5120hz.elf:`. In the debug
build, the resident payload's ones start with `ps5120hz-debug.elf:` and the
technical in-game ones (`sceVideoOut…`) have no prefix, because they come from
the injected code. Only the debug build writes the event log to
`/data/user/patch_backup/ps5120hz.log`. Both keep a small cache of patched
offsets in that folder (inherited from the original project) to speed up
relaunches; it is not a log.

### If ps-patch-system is already running

`ps5120hz.elf` does not run alongside
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): both hook the
same functions in `SceShellCore` and in games. So on start-up `ps5120hz.elf` checks whether it is
running and, if it is (or it cannot rule it out), shows a notification and
exits **without touching anything**. It is shown in both builds (the debug one
prefixes it with `ps5120hz-debug.elf:`) and says what was found. The notices are
in Spanish and, except for the `patch-web.elf` one, end in "No se aplica nada y se
cierra." (nothing applied, exiting):

| What is found | Notice |
|---|---|
| the `patch-web.elf` process (ps-patch-system's web UI; ps5120hz doesn't use it) | the same notice as in [If ps-patch-system starts later](#if-ps-patch-system-starts-later), depending on its 120 Hz setting (since v1.6) |
| a `patch-server.elf` process **without** ps5120hz's own mark (a thread named `ps5120hz-srv`, which our server has since v1.4) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)…` — ps-patch-system (or ps5120hz <= v1.2) is running |
| something listening on port **23900** (ps-patch-system's web UI port) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa…` — the port is taken, by ps-patch-system or another program |
| something listening on **23916** (its server) with no `patch-server.elf` around | the same, for `El puerto 23916…` |
| one of these checks fails, so it cannot tell | `No se pudo comprobar …` — could not check |

The ports are checked in case ps-patch-system runs under another name, e.g.
inside another HEN that bundles it; since any program could use them, the
notice then only says the port is taken.

If the notice is about a port in use or a failed check, close the program using
it or reboot the console and load only `ps5120hz.elf`. If it names
ps-patch-system, you have two options: use ps-patch-system's own 120 Hz
(the "Patch VideoOut for 120hz" option in its web UI, **off** by default), or
reboot the console and load only `ps5120hz.elf`. Note that ps5120hz versions **up to v1.2** don't carry the
mark, so if you loaded one of them in this session, v1.4 takes it for
ps-patch-system: reboot in that case too.

### If ps-patch-system starts later

Since v1.6, `ps5120hz.elf` no longer exits after spawning its processes: it
stays as a watcher and checks every 2 seconds for `patch-web.elf`. If you load
ps-patch-system while ps5120hz is running, ps-patch-system closes our server (it
has the same name as theirs) and patches `SceShellCore` again, so ps5120hz
**turns itself off** and tells you. The notice depends on the "Patch VideoOut
for 120hz" option of its web UI, read from `/data/user/patches/!_settings.xml`
(read only; a missing or broken file, or one without the option, counts as off,
as it does for ps-patch-system):

| Its 120 Hz option | Notice (in Spanish) |
|---|---|
| off | `ps-patch-system se ha activado. ps5120hz se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` — ps5120hz turns off for safety; turn that option on to get 120 Hz |
| on | `ps-patch-system se ha activado y ya fuerza los 120 Hz. ps5120hz se desactiva para no interferir.` — ps-patch-system already forces 120 Hz; ps5120hz steps aside |

It then checks that our server is gone; if it were still running and carries
our mark, it closes it so ps-patch-system can use its port. Nothing of
ps-patch-system and no running game is touched. If you load ps5120hz again,
the new watcher replaces the old one (tracked in
`/data/user/patch_backup/ps5120hz-watch.pid`; if that file can't be written,
both keep running and the notice may show twice).

### Limitations

- Tested on real hardware only for the entries in the *Compatibility table*;
  other game and firmware combinations are unverified.
- Whether a game actually reaches 120 Hz depends on the game itself, the TV and
  the firmware.
- No exploit included: it requires an already-jailbroken PS5.
- If the system refuses one of the ps-patch-system checks (reading a process's
  threads or probing a port), ps5120hz exits touching nothing, to be safe; the
  debug build writes the error code to its log.
- ps-patch-system is detected through its processes and ports. If its server is
  no longer running but left `SceShellCore` patched, it is not detected; reboot
  before loading ps5120hz in that case.
- (v1.6) If ps-patch-system failed to close our server, ps5120hz closes it. If
  that happens while the server is patching a game that is starting, that game
  may stay frozen: close it and open it again. ps-patch-system's own kill has
  the same risk.

### Changes per version

See [CHANGELOG.md](CHANGELOG.md) and the [releases](https://github.com/dsancalm/ps5-force-120hz/releases).

### Credits

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  original source of the 120 Hz patch; this project is a reduction of it.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularized the forced
  120 Hz option and credits ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr and
  the `sigqueue` implementation.
- [idlesauce](https://github.com/idlesauce) — the `proc_rw` memory-write technique
  on firmware 8.20+.
- [pugixml](https://github.com/zeux/pugixml) (MIT) — reads ps-patch-system's
  setting (v1.6).

### License

[Apache-2.0](LICENSE), same as the project it derives from. See [`NOTICE`](NOTICE)
for attribution.
