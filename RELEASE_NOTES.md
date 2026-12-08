**🌐 [Español](#español) · [English](#english)**

Descarga / Download: **`force120-prospero.elf`** (abajo / below).

---

## Español

### Qué hace
Payload ELF independiente para **PS5 con jailbreak** que **solo fuerza la salida a 120 Hz en los juegos**. Al cargarlo aplica el parche de 120 Hz y nada más (sin toolbox, servidor web, instalador, parches XML ni bloqueo de updates).

Es un *fork reducido* de [ps-patch-system](https://github.com/illusionyy/ps-patch-system) (Apache-2.0) que conserva únicamente esa función. Funciona con dos parches:
1. Desbloquea los atributos **HFR/VRR** de cada juego en `SceShellCore`.
2. Reconfigura la salida de vídeo del juego a **120 Hz** vía `sceVideoOutConfigureOutput` cuando el televisor lo soporta.

### Firmwares
PS5 **3.00 – 12.70** confirmados (heredados de ps-patch-system). Hay offsets para firmwares más nuevos, pero sin confirmar.

### Instrucciones
1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía **`force120-prospero.elf`** al loader.
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

El payload lanza internamente dos procesos (`patch-server.elf` residente y `patch.elf` una vez) y guarda una caché de offsets en `/data/user/patch_backup`.

### Avisos
- Solo para PS5 **ya con jailbreak**; **no** incluye exploit.
- **No probado en hardware real**; que un juego llegue a 120 Hz depende del juego, el televisor y el firmware.

---

## English

### What it does
Standalone ELF payload for a **jailbroken PS5** that **only forces 120 Hz video output in games**. On load it applies the 120 Hz patch and nothing else (no toolbox, web server, installer, XML patches or update blocking).

It is a *reduced fork* of [ps-patch-system](https://github.com/illusionyy/ps-patch-system) (Apache-2.0) keeping only that feature. It works with two patches:
1. Unlocks each game's **HFR/VRR** attributes in `SceShellCore`.
2. Reconfigures the game's video output to **120 Hz** via `sceVideoOutConfigureOutput` when the TV supports it.

### Firmwares
PS5 **3.00 – 12.70** confirmed (inherited from ps-patch-system). Offsets for newer firmwares exist but are unconfirmed.

### Instructions
1. Run your kernel exploit and start an `elfldr` listening on port **9021** ([elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send **`force120-prospero.elf`** to the loader.
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

The payload internally spawns two processes (`patch-server.elf` resident and `patch.elf` once) and caches offsets in `/data/user/patch_backup`.

### Notes
- For **already jailbroken** PS5 only; it includes **no** exploit.
- **Not tested on real hardware**; whether a game reaches 120 Hz depends on the game, TV and firmware.

---

Licencia / License: [Apache-2.0](https://github.com/dsancalm/ps5-force-120hz/blob/main/LICENSE). Créditos: illusionyy (ps-patch-system), John Törnblom (ps5-payload-sdk/elfldr), idlesauce; onionHEN acredita esta técnica a ps-patch-system.
