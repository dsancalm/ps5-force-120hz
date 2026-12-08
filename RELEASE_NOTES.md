**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (normal) · `ps5120hz-debug.elf` (debug) — abajo / below.

---

## Español

### Novedades en v1.2.0
- **Dos versiones del payload**, con el mismo parche de 120 Hz:
  - **`ps5120hz.elf`** (recomendada): **no escribe ningún fichero de log** y
    solo muestra unos pocos avisos sencillos, en castellano.
  - **`ps5120hz-debug.elf`**: igual que la v1.1.0, con los mensajes técnicos y el
    registro `/data/user/patch_backup/ps5120hz.log`. Úsala solo para diagnosticar.
- Avisos de la versión normal:
  - Al cargarla: `Activo. 120Hz forzado en los juegos compatibles.` o
    `No se pudo activar (¿firmware no compatible?).`
  - Una vez por juego: `120Hz activado en este juego.`, `No se pudo activar
    120Hz en este juego.` o `Tu pantalla no admite 120Hz.`
  - Errores poco habituales, explicados en una frase.
- Ya no aparecen varios mensajes técnicos cada vez que arranca un juego (salvo
  en la versión debug).

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader (o `ps5120hz-debug.elf` si quieres diagnosticar un problema; no cargues las dos).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata (en v1.0.0). Otros 13.xx sin confirmar.
- La v1.2.0 no se ha probado aún en hardware real; si algo falla, carga `ps5120hz-debug.elf` y adjunta su log en un *issue*.

---

## English

### What's new in v1.2.0
- **Two builds of the payload**, with the same 120 Hz patch:
  - **`ps5120hz.elf`** (recommended): **writes no log file** and shows only a
    few short messages (in Spanish).
  - **`ps5120hz-debug.elf`**: same as v1.1.0, with technical notifications and
    the `/data/user/patch_backup/ps5120hz.log` event log. Use it to troubleshoot.
- Messages of the normal build (Spanish, translated):
  - After loading: "Active, 120 Hz forced in supported games" or "Could not
    activate (unsupported firmware?)".
  - Once per game: "120 Hz on in this game", "Could not set 120 Hz in this game"
    or "Your display does not support 120 Hz".
  - Rare errors, explained in one sentence.
- No more technical pop-ups every time a game starts (except in the debug build).

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader (or `ps5120hz-debug.elf` to troubleshoot; don't load both).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata (on v1.0.0). Other 13.xx unconfirmed.
- v1.2.0 has not been tested on real hardware yet; if something fails, load `ps5120hz-debug.elf` and attach its log to an issue.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
