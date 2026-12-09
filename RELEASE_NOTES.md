**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (normal) · `ps5120hz-debug.elf` (debug) — abajo / below. `NOTICE`: atribuciones y licencias de terceros / third-party attributions and licenses. `COPYING`: GPLv3.

---

## Español

### Novedades en v1.6.2
Solo documentación de la licencia; el ELF hace lo mismo que en la v1.6.1.
- Los ELF llevan código GPLv3 (`sigqueue` y el elfldr de John Törnblom), así que
  se distribuyen bajo la GPLv3. Lo dicen `NOTICE` y el README, y la release
  incluye ahora `COPYING` con el texto de la GPLv3. El código fuente del repo
  sigue siendo Apache-2.0 salvo esas partes.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader (o `ps5120hz-debug.elf` si quieres diagnosticar un problema; no cargues las dos).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata (en v1.0.0). Otros 13.xx sin confirmar.
- La v1.6.1 (código igual en la v1.6.2) no se ha probado aún en hardware real; si algo falla, carga `ps5120hz-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.6.2
License documentation only; the ELF does the same as in v1.6.1.
- The ELF files contain GPLv3 code (John Törnblom's `sigqueue` and elfldr), so
  they are distributed under the GPLv3. `NOTICE` and the README say so, and the
  release now includes `COPYING` with the GPLv3 text. The repository's source
  code is still Apache-2.0 except for those parts.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader (or `ps5120hz-debug.elf` to troubleshoot; don't load both).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata (on v1.0.0). Other 13.xx unconfirmed.
- v1.6.1 (same code in v1.6.2) has not been tested on real hardware yet; if something fails, load `ps5120hz-debug.elf` and attach its log to an issue.

---

Licencia / License: ELF bajo [GPLv3](https://github.com/dsancalm/ps5-force-120hz/blob/main/COPYING) (incluye código GPLv3 / contains GPLv3 code); código fuente / source code [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE) salvo / except `sigqueue` y / and elfldr. Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
