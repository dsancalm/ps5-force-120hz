**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (normal) · `ps5120hz-debug.elf` (debug) — abajo / below. `NOTICE`: atribuciones y licencias de terceros / third-party attributions and licenses.

---

## Español

### Novedades en v1.6.1
Arreglos de una revisión de código completa. No hay funciones nuevas.
- **Juegos que podían quedarse sin 120 Hz**: la búsqueda en la memoria del juego no
  miraba el final de cada módulo, y un único indicador de «ya parcheado» para
  todos los procesos podía dejar sin parche a un juego si otra app se adelantaba.
  Ahora se busca en el módulo entero y el indicador es por proceso. El parche
  también entra en cuanto el juego carga `libSceVideoOut`, sin esperar a otra
  carga de módulo.
- **Más seguro**: si una parte del parche no se puede escribir (por ejemplo, en
  un firmware no soportado), no se activa a medias. Antes eso podía cerrar
  `SceShellCore` o el juego, y `patch.elf` decía «Activo» aunque no lo estuviera.
- Las apps del sistema (title ID `NPXS`) ya no reciben el parche de VideoOut ni
  el aviso de 120 Hz.
- Ya no se toca el modo PS4 Pro de los juegos de PS4 listados en
  `disable_ps4_pro.txt` (función heredada de ps-patch-system).
- Fuera código heredado que no se usaba (ruta vdec2, consola, mount-root, código
  de PS4, volcado de procesos en cada arranque de app).
- Tests en el PC del escaneo de memoria y de los title ID.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader (o `ps5120hz-debug.elf` si quieres diagnosticar un problema; no cargues las dos).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata (en v1.0.0). Otros 13.xx sin confirmar.
- La v1.6.1 no se ha probado aún en hardware real; si algo falla, carga `ps5120hz-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.6.1
Fixes from a full code review. No new features.
- **Games that could miss 120 Hz**: the search in the game's memory skipped the end of
  each module, and a single "already patched" flag for every process could
  leave a game unpatched if another app got there first. The whole module is
  searched now and the flag is per process. The patch also goes in as soon as
  the game loads `libSceVideoOut`, without waiting for another module load.
- **Safer**: if part of the patch cannot be written (for example on an
  unsupported firmware), it is not turned on halfway. Before, that could crash
  `SceShellCore` or the game, and `patch.elf` said "Activo" when it was not.
- System apps (title ID `NPXS`) no longer get the VideoOut patch or the 120 Hz
  notice.
- The PS4 Pro mode of PS4 games listed in `disable_ps4_pro.txt` is no longer
  touched (a function inherited from ps-patch-system).
- Unused inherited code removed (vdec2 path, console, mount-root, PS4 code,
  process dump on every app start).
- PC tests for the memory scan and the title IDs.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader (or `ps5120hz-debug.elf` to troubleshoot; don't load both).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata (on v1.0.0). Other 13.xx unconfirmed.
- v1.6.1 has not been tested on real hardware yet; if something fails, load `ps5120hz-debug.elf` and attach its log to an issue.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
