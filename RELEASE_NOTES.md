**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`ps5120hz.elf`** (abajo / below).

---

## Español

### Novedades en v1.1.0
- **Renombrado**: el payload ahora se llama **`ps5120hz.elf`** (antes `force120-prospero.elf`).
- **Logs con el nuevo nombre**: las notificaciones del payload residente empiezan por `ps5120hz.elf:` y el registro de eventos pasa a `/data/user/patch_backup/ps5120hz.log` (antes `patch-server.log`, que puedes borrar). Las notificaciones dentro del juego (`sceVideoOut…`) siguen sin prefijo porque vienen del código inyectado, que no cambia.
- **Probado en hardware real**: Pragmata en firmware **13.60** funciona a 120 Hz (probado con v1.0.0; el parche de 120 Hz no cambia en v1.1.0).
- **Tabla de compatibilidad** en el README para ir recogiendo resultados (juego, firmware, resultado, probado por).
- El parche de 120 Hz no cambia respecto a v1.0.0.

### Qué hace
Payload ELF independiente para **PS5 con jailbreak** que **solo fuerza la salida a 120 Hz en los juegos**. Es un *fork reducido* de [ps-patch-system](https://github.com/illusionyy/ps-patch-system) (Apache-2.0): desbloquea los atributos **HFR/VRR** de cada juego en `SceShellCore` y reconfigura la salida de vídeo del juego a **120 Hz** cuando el televisor lo soporta.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`ps5120hz.elf`** al loader.
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- Firmwares: 3.00 – 12.70 heredados de ps-patch-system; **13.60 probado** con Pragmata. Otros 13.xx sin confirmar.

---

## English

### What's new in v1.1.0
- **Renamed**: the payload is now called **`ps5120hz.elf`** (was `force120-prospero.elf`).
- **Logs use the new name**: notifications from the resident payload start with `ps5120hz.elf:` and the event log moves to `/data/user/patch_backup/ps5120hz.log` (was `patch-server.log`, which you can delete). In-game notifications (`sceVideoOut…`) still have no prefix because they come from the injected code, which is unchanged.
- **Tested on real hardware**: Pragmata on firmware **13.60** runs at 120 Hz (tested with v1.0.0; the 120 Hz patch is unchanged in v1.1.0).
- **Compatibility table** in the README to collect results (game, firmware, result, tested by).
- The 120 Hz patch itself is unchanged from v1.0.0.

### What it does
Standalone ELF payload for a **jailbroken PS5** that **only forces 120 Hz video output in games**. It is a *reduced fork* of [ps-patch-system](https://github.com/illusionyy/ps-patch-system) (Apache-2.0): it unlocks each game's **HFR/VRR** attributes in `SceShellCore` and reconfigures the game's video output to **120 Hz** when the TV supports it.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`ps5120hz.elf`** to the loader.
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- Firmwares: 3.00 – 12.70 inherited from ps-patch-system; **13.60 tested** with Pragmata. Other 13.xx unconfirmed.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
