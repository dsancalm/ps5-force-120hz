# ps5-force-120hz

**🌐 English · [Español](README.es.md)**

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

## How it works

Forcing 120 Hz is two patches working together, exactly as in the original
project:

1. **Unlocking the HFR app attribute in `SceShellCore`.**
   A hook is installed on `GetAppInfo` that, for every PS5 game that launches, turns
   on the `kHFR` and `kVRR` bits of its application attributes, so the system
   accepts high refresh rate / VRR for that title.

2. **Reconfiguring video output inside the game.**
   `SceShellCore` notifies the resident payload each time a game starts. The
   payload injects into the game process a hook on `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` that calls `sceVideoOutConfigureOutput` with the
   120 Hz mode when the TV supports it (`sceVideoOutIsOutputSupported`).

The deployable payload (`120hz-force.elf`) is a *bundle*: when it runs it
spawns its two internal components through the Prospero elfldr:

- `patch-server.elf` — resident; receives the notifications and injects the video
  patch.
- `patch.elf` — runs once; patches `SceShellCore` (HFR attribute hook and
  new-process notification hook).

`120hz-force.elf` then stays as a watcher in case ps-patch-system starts (since
v1.6, see [If ps-patch-system starts later](#if-ps-patch-system-starts-later)).

## PS4 games are left alone

Since v1.5, if the game being launched is a **PS4** title, 120hz-force **does
nothing** to it: it neither sets `kHFR`/`kVRR` in its attributes nor injects the
`sceVideoOut` patch. The game starts exactly as it would without the payload.

PS4 titles are recognised by their *title ID* prefix: `CUSA`, `PCJS`, `PLJM` and
`PLJS` (per the [PS4 dev wiki](https://www.psdevwiki.com/ps4/Game_ID)), plus
`PCAS`, `PLAS`, `PCKS` and `PLKS` (PS4 Asia/Korea prefixes that page does not
list; unverified). None of them is a PS5 prefix (`PPSA`, `ECAS`, `ELAS`, `ELJM`,
per the [PS5 dev wiki](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)).
As a result, the special case inherited for the PS4 Uncharted collection no
longer applies. A PS4 game whose title ID is outside that list (for example
homebrew or an fPKG with a made-up ID) is not recognised as PS4 and is treated
as a PS5 game.

Since v1.6.1, system apps (title ID `NPXS`) don't get the `sceVideoOut` patch
or the 120 Hz notice either.

## Builds: normal and debug

Every version ships **two ELFs** with the same 120 Hz patch; only what they
tell you differs:

| File | For | On-screen notifications | Log file |
|------|-----|-------------------------|----------|
| **`120hz-force.elf`** | Normal use (recommended) | Few and simple | Writes none |
| `120hz-force-debug.elf` | Troubleshooting | Detailed technical messages | `/data/user/patch_backup/120hz-force.log` |

The messages `120hz-force.elf` can show are in Spanish:

- `Activo. 120Hz forzado en los juegos compatibles.` — "Active, 120 Hz forced
  in supported games", after loading, when the patch was installed.
- `No se pudo activar (¿firmware no compatible?).` — "Could not activate
  (unsupported firmware?)".
- Once per game launch: `120Hz activado en este juego.` (120 Hz on).
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` — "Could not turn on 120 Hz: the system does
  not support it in this game right now (check TV, cable and video settings)".
  Once per game, when the game registers its video buffers
  (`sceVideoOutRegisterBuffers`), 120 Hz is still off and the system answers that
  this video output cannot do it. If it turns on later, `120Hz activado en este
  juego.` is shown too. If neither notice appears, it failed for another reason
  (a system error while checking or applying it); the debug build shows why.
- Rare errors: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.`
  (no answer, reload the payload), `El juego no se pudo reanudar y se ha
  cerrado.` (the game could not be resumed and was closed), `Error interno, el
  payload se ha detenido.` (internal error, the payload stopped).
- A notice ending in `No se aplica nada y se cierra.` ("nothing applied,
  exiting") — see [If ps-patch-system is already running](#if-ps-patch-system-is-already-running).
- A notice starting with `ps-patch-system se ha activado` ("ps-patch-system has
  started") — see [If ps-patch-system starts later](#if-ps-patch-system-starts-later).

If something does not work, load `120hz-force-debug.elf` instead (not both) and
attach its log when you open an issue.

## Supported firmwares

Inherited from ps-patch-system:

- **PS5 3.00 – 12.70**: confirmed by the original project.

The code also includes offsets for newer firmwares (13.xx). It has been
tested successfully on **13.60** (see the compatibility table); other 13.xx
firmwares are not confirmed yet.

## Compatibility table

Results on real consoles. If you try it, open an issue or a pull request with
your result so it can be added.

| Game | Firmware | Result | Tested by |
|------|----------|--------|-----------|
| Pragmata | 13.60 | ✅ Works | [@dsancalm](https://github.com/dsancalm) |

## Building

The binary is built automatically by **GitHub Actions**
(`.github/workflows/build.yml`) on every push; the ELF is uploaded as an artifact.
Versions (`vX.Y.Z`) are published as a release with `120hz-force.elf` and
`120hz-force-debug.elf` attached.

To build locally you need:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (only the *shellcode* generator uses it; the payload itself is PS5-only)
- `keystone` and `zydis` installed (the generator links `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/path/to/ps4-payload-sdk
./build.sh
# output: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

Or let `setup-local.sh` build all of that inside `.local/` (git-ignored, nothing
installed outside the repo) with pinned versions. It needs git, curl, make,
python3 and clang. Supported hosts: macOS arm64 and Linux x86_64. The CI runs the same
script on Ubuntu 26.04, so local and CI builds use the same versions.

```bash
bash setup-local.sh
source .local/env.sh && bash build.sh
```

The variant is chosen when configuring CMake: the normal one by default, the
debug one with `-DFORCE120HZ_DEBUG=ON` (use one build directory per variant).
`host/shellcode_build.sh` generates the shellcode of both into
`host/generated/{release,debug}/`.

## Usage

1. Run your kernel exploit and start an `elfldr` listening on port **9021**
   ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Load your `kstuff` as usual.
3. Send `120hz-force.elf` to the loader (or `120hz-force-debug.elf` to troubleshoot).
4. Launch a game: it should output at 120 Hz if your TV and the game allow it.

All notifications of the normal build start with `120hz-force.elf:`. In the debug
build, the resident payload's ones start with `120hz-force-debug.elf:` and the
technical in-game ones (`sceVideoOut…`) have no prefix, because they come from
the injected code. Only the debug build writes the event log to
`/data/user/patch_backup/120hz-force.log`. Both keep a small cache of patched
offsets in that folder (inherited from the original project) to speed up
relaunches; it is not a log.

## If ps-patch-system is already running

`120hz-force.elf` does not run alongside
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): both hook the
same functions in `SceShellCore` and in games. So on start-up `120hz-force.elf` checks whether it is
running and, if it is (or it cannot rule it out), shows a notification and
exits **without touching anything**. It is shown in both builds (the debug one
prefixes it with `120hz-force-debug.elf:`) and says what was found. The notices are
in Spanish and, except for the `patch-web.elf` one, end in "No se aplica nada y se
cierra." (nothing applied, exiting):

| What is found | Notice |
|---|---|
| the `patch-web.elf` process (ps-patch-system's web UI; 120hz-force doesn't use it) | the same notice as in [If ps-patch-system starts later](#if-ps-patch-system-starts-later), depending on its 120 Hz setting (since v1.6) |
| a `patch-server.elf` process **without** 120hz-force's own mark (a thread named `120hz-force-srv` since v1.6.3, `ps5120hz-srv` from v1.4 to v1.6.2) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)…` — ps-patch-system (or ps5120hz <= v1.2) is running |
| something listening on port **23900** (ps-patch-system's web UI port) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa…` — the port is taken, by ps-patch-system or another program |
| something listening on **23916** (its server) with no `patch-server.elf` around | the same, for `El puerto 23916…` |
| one of these checks fails, so it cannot tell | `No se pudo comprobar …` — could not check |

The ports are checked in case ps-patch-system runs under another name, e.g.
inside another HEN that bundles it; since any program could use them, the
notice then only says the port is taken.

If the notice is about a port in use or a failed check, close the program using
it or reboot the console and load only `120hz-force.elf`. If it names
ps-patch-system, you have two options: use ps-patch-system's own 120 Hz
(the "Patch VideoOut for 120hz" option in its web UI, **off** by default), or
reboot the console and load only `120hz-force.elf`. Note that versions **up to v1.2** (then called ps5120hz) don't carry the
mark, so if you loaded one of them in this session, v1.4 takes it for
ps-patch-system: reboot in that case too.

## If ps-patch-system starts later

Since v1.6, `120hz-force.elf` no longer exits after spawning its processes: it
stays as a watcher and checks every 2 seconds for `patch-web.elf`. If you load
ps-patch-system while 120hz-force is running, ps-patch-system closes our server (it
has the same name as theirs) and patches `SceShellCore` again, so 120hz-force
**turns itself off** and tells you. The notice depends on the "Patch VideoOut
for 120hz" option of its web UI, read from `/data/user/patches/!_settings.xml`
(read only; a missing or broken file, or one without the option, counts as off,
as it does for ps-patch-system):

| Its 120 Hz option | Notice (in Spanish) |
|---|---|
| off | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` — 120hz-force turns off for safety; turn that option on to get 120 Hz |
| on | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` — ps-patch-system already forces 120 Hz; 120hz-force steps aside |

It then checks that our server is gone; if it were still running and carries
our mark, it closes it so ps-patch-system can use its port. Nothing of
ps-patch-system and no running game is touched. If you load 120hz-force again,
the new watcher replaces the old one (tracked in
`/data/user/patch_backup/120hz-force-watch.pid`; if that file can't be written,
both keep running and the notice may show twice).

## Limitations

- Tested on real hardware only for the entries in the *Compatibility table*;
  other game and firmware combinations are unverified.
- Whether a game actually reaches 120 Hz depends on the game itself, the TV and
  the firmware.
- No exploit included: it requires an already-jailbroken PS5.
- If the system refuses one of the ps-patch-system checks (reading a process's
  threads or probing a port), 120hz-force exits touching nothing, to be safe; the
  debug build writes the error code to its log.
- ps-patch-system is detected through its processes and ports. If its server is
  no longer running but left `SceShellCore` patched, it is not detected; reboot
  before loading 120hz-force in that case.
- (v1.6) If ps-patch-system failed to close our server, 120hz-force closes it. If
  that happens while the server is patching a game that is starting, that game
  may stay frozen: close it and open it again. ps-patch-system's own kill has
  the same risk.

## Changes per version

See [CHANGELOG.md](CHANGELOG.md) and the [releases](https://github.com/dsancalm/ps5-force-120hz/releases).

## Credits

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  original source of the 120 Hz patch; this project is a reduction of it.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularized the forced
  120 Hz option and credits ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr and
  the `sigqueue` implementation.
- [idlesauce](https://github.com/idlesauce) — the `proc_rw` memory-write technique
  on firmware 8.20+.
- [pugixml](https://github.com/zeux/pugixml) (MIT) — reads ps-patch-system's
  setting (v1.6).

## License

The source code is [Apache-2.0](LICENSE), same as the project it derives from,
except `shared/sigqueue.c`/`.h` and the [elfldr](https://github.com/ps5-payload-dev/elfldr)
submodule, which are GPLv3. The compiled ELF files (`120hz-force.elf` and
`120hz-force-debug.elf`) contain that GPLv3 code, so they are distributed under the
[GPLv3](COPYING); their full source is this repository with its submodules. See
[`NOTICE`](NOTICE) for attribution.
