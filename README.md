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
   Se instala un hook sobre `GetAppInfo` que, por cada juego que se lanza, activa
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
Las versiones (`vX.Y.Z`) se publican como *release* con `ps5120hz.elf` adjunto.

Para compilar en local necesitas:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (solo lo usa el generador de *shellcode*; el payload es solo PS5)
- `keystone` y `zydis` instalados (el generador enlaza `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
# salida: build_ps5/ps5120hz/ps5120hz.elf
```

### Uso

1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto
   **9021** ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía `ps5120hz.elf` al loader.
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

Las notificaciones del payload residente empiezan por `ps5120hz.elf:`; las que
aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo porque proceden del
código inyectado, que no se ha modificado. El registro de eventos se guarda en `/data/user/patch_backup/ps5120hz.log`. En esa misma
carpeta el payload guarda una pequeña caché de offsets parcheados (heredado del
proyecto original) para acelerar relanzamientos.

### Limitaciones

- Probado en hardware real solo en los casos de la *Tabla de compatibilidad*;
  el resto de combinaciones de juego y firmware no están verificadas.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor
  y del firmware.
- No incluye exploit: requiere una PS5 ya con jailbreak.

### Créditos

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  fuente original del parche de 120 Hz; este proyecto es una reducción suya.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularizó la opción de
  120 Hz forzados y acredita a ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr y la
  implementación de `sigqueue`.
- [idlesauce](https://github.com/idlesauce) — truco de escritura de memoria
  `proc_rw` en firmwares 8.20+.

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
   A hook is installed on `GetAppInfo` that, for every game that launches, turns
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
Versions (`vX.Y.Z`) are published as a release with `ps5120hz.elf` attached.

To build locally you need:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (only the *shellcode* generator uses it; the payload itself is PS5-only)
- `keystone` and `zydis` installed (the generator links `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/path/to/ps4-payload-sdk
./build.sh
# output: build_ps5/ps5120hz/ps5120hz.elf
```

### Usage

1. Run your kernel exploit and start an `elfldr` listening on port **9021**
   ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send `ps5120hz.elf` to the loader.
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

Notifications from the resident payload start with `ps5120hz.elf:`; the in-game
ones (`sceVideoOut…`) have no prefix because they come from the injected code,
which is unchanged. The event log is written to `/data/user/patch_backup/ps5120hz.log`. The same folder holds a small
cache of patched offsets (inherited from the original project) to speed up
relaunches.

### Limitations

- Tested on real hardware only for the entries in the *Compatibility table*;
  other game and firmware combinations are unverified.
- Whether a game actually reaches 120 Hz depends on the game itself, the TV and
  the firmware.
- No exploit included: it requires an already-jailbroken PS5.

### Credits

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  original source of the 120 Hz patch; this project is a reduction of it.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularized the forced
  120 Hz option and credits ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr and
  the `sigqueue` implementation.
- [idlesauce](https://github.com/idlesauce) — the `proc_rw` memory-write technique
  on firmware 8.20+.

### License

[Apache-2.0](LICENSE), same as the project it derives from. See [`NOTICE`](NOTICE)
for attribution.
