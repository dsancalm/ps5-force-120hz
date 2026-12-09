**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`120hz-force.elf`** (normal) · `120hz-force-debug.elf` (debug) — abajo / below. `NOTICE`: atribuciones y licencias de terceros / third-party attributions and licenses. `COPYING`: GPLv3.

---

## Español

### Novedades en v1.6.3
- **Nuevo nombre: `120hz-force`.** El ELF pasa a ser `120hz-force.elf` (y
  `120hz-force-debug.elf`), igual que su proceso, el log y los avisos.
  `patch.elf` y `patch-server.elf` mantienen su nombre. Si tienes cargada una
  versión anterior, puedes cargar esta sin reiniciar: reconoce y sustituye a
  la anterior.
- **Avisos en el idioma de la consola**: en castellano si la consola está en
  español; en cualquier otro idioma, en inglés.
- El aviso al cargar dice «120 Hz forzado en los juegos de PS5» (antes decía
  «juegos compatibles», que no era cierto).
- **Parada limpia**: al cerrar `120hz-force.elf` con `SIGTERM` (lo que hace el
  ps5-payload-manager actual), se para también `patch-server.elf` sin dejar a
  medias el parche de un juego, y sale el aviso «Detenido». Cerrar
  `patch-server.elf` con `SIGKILL` mientras arranca un juego puede colgar el
  juego o la consola; el README explica cómo pararlo bien.
- README: se puede cargar con un elfldr o con
  [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager); por qué
  aparece `patch-server.elf`; y la tabla de compatibilidad solo incluye lo
  probado de verdad.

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
- Los cambios de la v1.6.3 no se han probado aún en una PS5; si algo falla,
  carga `120hz-force-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.6.3
- **New name: `120hz-force`.** The ELF is now `120hz-force.elf` (and
  `120hz-force-debug.elf`), and so are its process, log and notices.
  `patch.elf` and `patch-server.elf` keep their names. If an older version is
  loaded, you can load this one without rebooting: it recognises and replaces
  the old one.
- **Notices in the console's language**: Spanish if the console is set to
  Spanish; English for any other language.
- The load notice says "120 Hz forced in PS5 games" (it used to say
  "compatible games", which was not true).
- **Clean stop**: closing `120hz-force.elf` with `SIGTERM` (what the current
  ps5-payload-manager does) also stops `patch-server.elf` without leaving a
  game's patch half done, and shows the "Stopped" notice. Closing
  `patch-server.elf` with `SIGKILL` while a game starts can freeze the game or
  the console; the README explains how to stop it safely.
- README: it can be loaded with an elfldr or with
  [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager); why
  `patch-server.elf` shows up; and the compatibility table only lists what was
  really tested.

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
- The v1.6.3 changes have not been tested on a PS5 yet; if something fails,
  load `120hz-force-debug.elf` and attach its log to an issue.

---

Licencia / License: ELF bajo [GPLv3](https://github.com/dsancalm/ps5-force-120hz/blob/main/COPYING) (incluye código GPLv3 / contains GPLv3 code); código fuente / source code [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE) salvo / except `sigqueue` y / and elfldr. Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
