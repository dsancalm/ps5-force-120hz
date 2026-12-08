**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (normal) · `ps5120hz-debug.elf` (debug) — abajo / below. `NOTICE`: atribuciones y licencias de terceros / third-party attributions and licenses.

---

## Español

### Novedades en v1.6.0
- **Si ps-patch-system arranca después**, `ps5120hz.elf` se desactiva y te
  avisa. Ahora se queda vigilando tras cargarlo y, cuando aparece ps-patch-system,
  muestra uno de estos avisos según su opción «Patch VideoOut for 120hz»:
  - desactivada: `ps-patch-system se ha activado. ps5120hz se desactiva por
    seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch
    VideoOut for 120hz»).`
  - activada: `ps-patch-system se ha activado y ya fuerza los 120 Hz. ps5120hz se
    desactiva para no interferir.`
- La opción se lee de `/data/user/patches/!_settings.xml` (solo lectura; si el
  fichero falta, está roto o no tiene la opción, cuenta como desactivada, igual
  que para ps-patch-system). No se toca nada de ps-patch-system.
- Si cargas ps5120hz con ps-patch-system ya activo, sale el mismo aviso.
- El parche de 120 Hz no cambia.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader (o `ps5120hz-debug.elf` si quieres diagnosticar un problema; no cargues las dos).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata (en v1.0.0). Otros 13.xx sin confirmar.
- La v1.6.0 no se ha probado aún en hardware real; si algo falla, carga `ps5120hz-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.6.0
- **If ps-patch-system starts later**, `ps5120hz.elf` turns itself off and tells
  you. It now stays as a watcher after loading and, when ps-patch-system shows
  up, shows one of these notices (in Spanish) depending on its "Patch VideoOut
  for 120hz" option:
  - off: `ps-patch-system se ha activado. ps5120hz se desactiva por seguridad. Si
    quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for
    120hz»).` — "ps-patch-system has started. ps5120hz turns off for safety. If
    you want 120 Hz, turn them on in ps-patch-system."
  - on: `ps-patch-system se ha activado y ya fuerza los 120 Hz. ps5120hz se
    desactiva para no interferir.` — "ps-patch-system has started and already
    forces 120 Hz. ps5120hz turns off so as not to interfere."
- The option is read from `/data/user/patches/!_settings.xml` (read only; a
  missing or broken file, or one without the option, counts as off, as it does
  for ps-patch-system). Nothing of ps-patch-system is touched.
- Loading ps5120hz while ps-patch-system is already running shows the same notice.
- The 120 Hz patch is unchanged.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader (or `ps5120hz-debug.elf` to troubleshoot; don't load both).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata (on v1.0.0). Other 13.xx unconfirmed.
- v1.6.0 has not been tested on real hardware yet; if something fails, load `ps5120hz-debug.elf` and attach its log to an issue.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
