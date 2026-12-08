**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (normal) · `ps5120hz-debug.elf` (debug) — abajo / below.

---

## Español

### Novedades en v1.5.1
- **Nuevo aviso** en `ps5120hz.elf`, una vez por juego, cuando no se pueden
  activar los 120 Hz: `No se pudo activar 120Hz: el sistema no lo admite ahora en
  este juego (revisa TV, cable y ajustes de video).` Sale cuando el juego registra sus
  buffers de vídeo, si los 120 Hz siguen sin activarse y el sistema responde que
  esa salida no los admite (si se activan después, sale también `120Hz activado
  en este juego.`); un error no cuenta, así que no vuelve el aviso falso que arregló la v1.4.1.
- **Comprobación de ps-patch-system más segura.** El lanzador valida el listado
  de hilos que lee del sistema y, si alguna comprobación falla, se cierra sin
  tocar nada en vez de seguir a ciegas. El aviso dice ahora qué encontró: si solo
  ve ocupado el puerto 23900 o 23916, dice que el puerto está en uso (puede ser
  ps-patch-system u otro programa) en vez de afirmar que es ps-patch-system.
- Nuevo [CHANGELOG.md](https://github.com/dsancalm/ps5-force-120hz/blob/main/CHANGELOG.md)
  con los commits de cada versión. Nota: los arreglos de revisión de la v1.4.0
  (`804409f`: README y una comprobación en compilación, sin cambio de
  comportamiento) se subieron después de publicarla y quedaron dentro de la
  v1.4.1. No se ha reescrito el historial para no mover tags ya publicados.
- Incluye también los arreglos de revisión de la v1.5 (`6536ef9`): la debug deja
  en el log cuándo salta un juego de PS4 y el README explica los title ID no
  estándar.
- El parche de 120 Hz no cambia.

### Novedades en v1.5.0
- **Los juegos de PS4 no se tocan.** Si el juego que lanzas es de PS4 (title ID
  `CUSA`, `PCJS`, `PLJM`, `PLJS`, `PCAS`, `PLAS`, `PCKS` o `PLKS`), ps5120hz no
  activa HFR/VRR en sus atributos ni inyecta el parche de vídeo: arranca como
  sin el payload. Los juegos de PS5 siguen igual.
- Por eso deja de aplicarse el caso especial heredado para la colección de
  Uncharted de PS4.

### Novedades en v1.4.1
- **Arreglado** un aviso que podía salir en falso en `ps5120hz.elf`: «Tu
  pantalla no admite 120Hz» aparecía a veces aunque los 120 Hz se activaran
  después. Ahora la versión normal solo avisa `120Hz activado en este juego.`
  cuando los 120 Hz están activos de verdad; si no aparece, la versión debug
  muestra el motivo.
- Aclaración: desde la v1.2 los avisos y el log de `ps5120hz-debug.elf` empiezan
  por `ps5120hz-debug.elf:` en lugar de `ps5120hz.elf:`.
- El parche de 120 Hz no cambia.

### Novedades en v1.4.0
- **Se cierra si ps-patch-system ya está activo.** Al cargarlo, `ps5120hz.elf`
  comprueba si [ps-patch-system](https://github.com/illusionyy/ps-patch-system)
  (o algo que lo incluya) está en marcha. Si lo está, muestra
  `ps-patch-system (o ps5120hz <= v1.2) ya está activo (…). No se aplica nada y se cierra.`
  y termina **sin tocar nada**. Este aviso sale en las dos versiones (normal y debug).
- Para no confundirlo con nuestra propia instancia, el servidor de ps5120hz
  lleva ahora una marca propia (un hilo llamado `ps5120hz-srv`).
- Las versiones hasta la v1.2 no llevan esa marca: si cargaste una en esta
  sesión, reinicia la consola antes de cargar la v1.4.
- No hay v1.3. El parche de 120 Hz no cambia respecto a la v1.2.0.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader (o `ps5120hz-debug.elf` si quieres diagnosticar un problema; no cargues las dos).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata (en v1.0.0). Otros 13.xx sin confirmar.
- La v1.5.1 no se ha probado aún en hardware real; si algo falla, carga `ps5120hz-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.5.1
- **New notice** in `ps5120hz.elf`, once per game, when 120 Hz cannot be turned
  on: `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego
  (revisa TV, cable y ajustes de video).` ("could not turn on 120 Hz: the system
  does not support it in this game right now; check TV, cable and video
  settings"). It shows when the game registers its video buffers, if 120 Hz is
  still off and the system answers that this output cannot do it (if it turns on
  later, `120Hz activado en este juego.` is shown too); an error does not count, so the false notice
  fixed in v1.4.1 does not come back.
- **Safer ps-patch-system check.** The launcher validates the thread listing it
  reads from the system and, if any check fails, exits touching nothing instead
  of carrying on blindly. The notice now says what it found: if it only sees port
  23900 or 23916 taken, it says the port is in use (ps-patch-system or another
  program) rather than claiming it is ps-patch-system.
- New [CHANGELOG.md](https://github.com/dsancalm/ps5-force-120hz/blob/main/CHANGELOG.md)
  listing the commits of each version. Note: the v1.4.0 review fixes (`804409f`:
  README and a compile-time check, no behaviour change) were pushed after v1.4.0
  was published and ended up in v1.4.1. History was not rewritten so published
  tags stay where they are.
- Also ships the v1.5 review fixes (`6536ef9`): the debug build logs when a PS4
  game is skipped and the README explains non-standard title IDs.
- The 120 Hz patch is unchanged.

### What's new in v1.5.0
- **PS4 games are left alone.** If the game you launch is a PS4 title (title ID
  `CUSA`, `PCJS`, `PLJM`, `PLJS`, `PCAS`, `PLAS`, `PCKS` or `PLKS`), ps5120hz
  neither sets HFR/VRR in its attributes nor injects the video patch: it starts
  as it would without the payload. PS5 games are unchanged.
- So the special case inherited for the PS4 Uncharted collection no longer
  applies.

### What's new in v1.4.1
- **Fixed** a message that could be wrong in `ps5120hz.elf`: "your display does
  not support 120 Hz" sometimes appeared even when 120 Hz was enabled right
  after. The normal build now only says `120Hz activado en este juego.` (120 Hz
  on) once 120 Hz is really on; if it doesn't appear, the debug build shows why.
- Note: since v1.2, `ps5120hz-debug.elf` notifications and log lines start with
  `ps5120hz-debug.elf:` instead of `ps5120hz.elf:`.
- The 120 Hz patch is unchanged.

### What's new in v1.4.0
- **Exits if ps-patch-system is already running.** On load, `ps5120hz.elf`
  checks whether [ps-patch-system](https://github.com/illusionyy/ps-patch-system)
  (or something bundling it) is running. If so, it shows "ps-patch-system (or
  ps5120hz <= v1.2) is already running (…). Nothing applied, exiting." (in
  Spanish) and exits **without touching anything**. Shown in both builds.
- So it isn't mistaken for our own instance, the ps5120hz server now carries its
  own mark (a thread named `ps5120hz-srv`).
- Versions up to v1.2 lack that mark: if you loaded one this session, reboot the
  console before loading v1.4.
- There is no v1.3. The 120 Hz patch is unchanged from v1.2.0.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader (or `ps5120hz-debug.elf` to troubleshoot; don't load both).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata (on v1.0.0). Other 13.xx unconfirmed.
- v1.5.1 has not been tested on real hardware yet; if something fails, load `ps5120hz-debug.elf` and attach its log to an issue.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
