**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`120hz-force.elf`** (normal) · `120hz-force-debug.elf` (debug) — abajo / below. `NOTICE`: atribuciones y licencias de terceros / third-party attributions and licenses. `COPYING`: GPLv3.

---

## Español

### Novedades en v1.6.4
- **Aviso al cerrar un juego con 120 Hz**: unos segundos (normalmente menos de 5)
  después de cerrar un juego que tenía los 120 Hz activos sale «120Hz
  desactivado al cerrar el juego.» (en inglés, «120Hz off: the game was
  closed.»). 120hz-force no deshace nada: la consola deja los 120 Hz por sí
  sola al cerrarse el juego; el aviso solo te lo dice. Si en ese juego no
  llegaron a activarse, no sale. Sin probar: un juego que se reinicia en un
  proceso nuevo podría mostrarlo aunque siga abierto.

### Instrucciones
1. Ejecuta tu exploit de kernel y carga tu `kstuff` como de costumbre.
2. Carga **`120hz-force.elf`** (o `120hz-force-debug.elf` si quieres
   diagnosticar un problema; no cargues las dos) de una de estas formas:
   - enviándolo a un `elfldr` que escuche en el puerto **9021**
     ([elfldr](https://github.com/ps5-payload-dev/elfldr)), o
   - con [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Lanza un juego de PS5: debería salir a 120 Hz si tu televisor y el juego lo
   permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Probado: Pragmata en el firmware 13.60 (v1.0.0 y v1.6.2). Los demás juegos y
  firmwares no se han probado; la tabla del README recoge lo que se vaya
  confirmando.
- Los cambios de la v1.6.3 y la v1.6.4 no se han probado aún en una PS5; si algo falla,
  carga `120hz-force-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.6.4
- **Notice when a game with 120 Hz closes**: a few seconds (usually under 5)
  after you close a game that had 120 Hz on, "120Hz off: the game was
  closed." is shown (in Spanish, «120Hz desactivado al cerrar el juego.»).
  120hz-force undoes nothing: the console leaves 120 Hz by itself when the
  game closes; the notice only tells you. If 120 Hz was never on in that
  game, it is not shown. Untested: a game that restarts itself in a new
  process could show it while it stays open.

### Instructions
1. Run your kernel exploit and load your `kstuff` as usual.
2. Load **`120hz-force.elf`** (or `120hz-force-debug.elf` to troubleshoot;
   don't load both) in one of these ways:
   - send it to an `elfldr` listening on port **9021**
     ([elfldr](https://github.com/ps5-payload-dev/elfldr)), or
   - use [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Launch a PS5 game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Tested: Pragmata on firmware 13.60 (v1.0.0 and v1.6.2). Other games and
  firmwares are untested; the README table lists what gets confirmed.
- The v1.6.3 and v1.6.4 changes have not been tested on a PS5 yet; if something fails,
  load `120hz-force-debug.elf` and attach its log to an issue.

---

Licencia / License: ELF bajo [GPLv3](https://github.com/dsancalm/ps5-force-120hz/blob/main/COPYING) (incluye código GPLv3 / contains GPLv3 code); código fuente / source code [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE) salvo / except `sigqueue` y / and elfldr. Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
