<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset=".github/assets/banner-light.svg">
  <img src=".github/assets/banner-static.svg" alt="ps5-force-120hz banner: a slow wave that doubles its frequency" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/logo-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset=".github/assets/logo-light.svg">
  <img src=".github/assets/logo-light.svg" alt="ps5-force-120hz logo: one slow wave cycle followed by two fast ones" width="124">
</picture>

# ps5-force-120hz

**🌐 English · [Español](README.es.md)**

ELF payload that **forces 120 Hz video output in games** on a jailbroken PS5.

[![Build status](https://img.shields.io/github/actions/workflow/status/dsancalm/ps5-force-120hz/build.yml?branch=main)](https://github.com/dsancalm/ps5-force-120hz/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/dsancalm/ps5-force-120hz)](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
[![Source code license](https://img.shields.io/github/license/dsancalm/ps5-force-120hz)](LICENSE)
[![Total downloads](https://img.shields.io/github/downloads/dsancalm/ps5-force-120hz/total)](https://github.com/dsancalm/ps5-force-120hz/releases)

When loaded it applies the 120 Hz patch and nothing else: no toolbox, no web
server, no package installer, no XML patches, no update blocking.

It is a *reduced fork* of [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), keeping only its 120 Hz functionality. This is the same technique
that [onionHEN](https://github.com/aydencharles/onionHEN) credits to that project
for its "Forced 120Hz" option.

> ⚠️ For **already jailbroken** consoles only. This payload includes **no** kernel
> exploit: you load it with your usual exploit chain.

## Installation

Nothing gets installed on the console. Download **`120hz-force.elf`** from the
[latest release](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
and load it after every boot, as explained below. `120hz-force-debug.elf` is
only for troubleshooting (see [Builds](#builds-normal-and-debug)).

## Usage

1. Run your kernel exploit and load your `kstuff` as usual.
2. Load `120hz-force.elf` (or `120hz-force-debug.elf` to troubleshoot) the way
   you prefer; both work:
   - send it to an `elfldr` listening on port **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)), or
   - launch it with [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Launch a game: it should output at 120 Hz if your TV and the game allow it.

Two processes stay running afterwards, and that is normal: `120hz-force.elf`
(the watcher, see [If ps-patch-system starts later](#if-ps-patch-system-starts-later);
it has this name in the debug build too) and `patch-server.elf` (the resident
server that puts the patch into each game). `patch.elf` patches `SceShellCore`
and exits right away. A process list such as the one of ps5-payload-manager
shows those two.

Load it only once per boot. To update it (also from ps5120hz, the old name)
or to load it again, reboot the PS5 and load only the new `120hz-force.elf`:
the `SceShellCore` patch of the earlier load stays until a reboot. If
`120hz-force.elf` finds its own server still running (the `120hz-force-srv`
mark, or `ps5120hz-srv` of v1.4 to v1.6.2), it touches nothing and shows
`120hz-force ya se cargó desde que se encendió la consola…` /
`120hz-force was already loaded since the console was turned on…`. If the
server is gone but `SceShellCore` is still patched, `patch.elf` shows
`SceShellCore ya está parcheado por una carga anterior…` /
`SceShellCore is already patched by an earlier load…` instead of the usual
notice. Both ask you to reboot.

All notifications of the normal build start with `120hz-force.elf:`. In the debug
build, the resident payload's ones start with `120hz-force-debug.elf:` and the
technical in-game ones (`sceVideoOut…`) have no prefix, because they come from
the injected code. Only the debug build writes the event log to
`/data/user/patch_backup/120hz-force.log`. Both keep a small cache of patched
offsets in that folder (inherited from the original project) to speed up
relaunches; it is not a log.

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

   Since v2.0.0 the payload finds where the game calls those functions in the
   import table of each of its modules, instead of searching the game's whole
   memory while it is stopped, which was very slow in a big game. It only writes
   where the table and the current content agree; if a table can't be read, or
   what it points to can't be hooked, it falls back to the old search once. The
   debug build logs how long each game was stopped (`stopped for … ms`). On a PS5
   with v2.0.0, the game PPSA02530 went to 120 Hz and was stopped for 11 ms at
   launch and 1 to 5 ms each time it loaded a module; other firmware versions are
   untested.

The deployable payload (`120hz-force.elf`) is a *bundle*: when it runs it
spawns its two internal components through the Prospero elfldr:

- `patch-server.elf` — resident; listens on loopback only (`127.0.0.1:23916`),
  receives the notifications, and injects the video patch (including into PRXs
  loaded later by the game).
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

Since v1.6.3 the messages of `120hz-force.elf` come in the console's language
if it is Spanish (Spain or Latin America) and in English otherwise. The
messages shown inside a game take the language the console had when the patch
was put in (at load time for the "no answer" one). The messages, Spanish /
English:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.` — after loading, when the patch was installed.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).`
- Once per game launch: `120Hz activado en este juego.` / `120Hz on in this
  game.`
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.` —
  a few seconds (usually under 5) after you close a game that had 120 Hz on
  (since v1.6.4). 120hz-force undoes nothing: the console leaves 120 Hz by
  itself when the game closes; this notice only tells you. It is not shown if
  120 Hz was never on in that game, if the game closes within about 5 s of
  turning it on, or if 120hz-force was stopped or loaded again while the game
  was open. Untested: a game that restarts itself in a new process could show
  it while it stays open.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).` —
  once per game, when the game registers its video buffers
  (`sceVideoOutRegisterBuffers`), 120 Hz is still off and the system answers that
  this video output cannot do it. If it turns on later, the "120Hz on" notice
  is shown too. If neither notice appears, it failed for another reason
  (a system error while checking or applying it); the debug build shows why.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.` — when you
  stop it, see [Stopping it](#stopping-it).
- Rare errors: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.` /
  `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- A notice ending in `No se aplica nada y se cierra.` / `Nothing is applied and
  it closes.` — see [If ps-patch-system is already running](#if-ps-patch-system-is-already-running).
- A notice starting with `ps-patch-system se ha activado` / `ps-patch-system has
  started` — see [If ps-patch-system starts later](#if-ps-patch-system-starts-later).

If something does not work, load `120hz-force-debug.elf` instead (not both) and
attach its log when you open an issue.

## Compatibility table

Only what has been reported on real consoles. If you try it, report your result
with the **[compatibility report form](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)** (game and PPSA ID, firmware, ELF
version and stability) so it can be added.

| Game | PPSA | Firmware | Versions tested | Result | Tested by |
|------|------|----------|-----------------|--------|-----------|
| Pragmata | — | 13.60 | v1.0.0, v1.6.2 | ✅ Works without problems | [@dsancalm](https://github.com/dsancalm) |
| — | PPSA02530 | — | v2.0.0 (debug) | ✅ 120 Hz with VRR | [@dsancalm](https://github.com/dsancalm) |

## Building

The binary is built automatically by **GitHub Actions**
(`.github/workflows/build.yml`) on every push; the ELF is uploaded as an artifact.
Versions (`vX.Y.Z`) come out as a pre-release, which the repo owner makes final,
with `120hz-force.elf`, `120hz-force-debug.elf`, `NOTICE`, `COPYING` and
`THIRD-PARTY-NOTICES.md` attached. The CI works out the version and writes the
release text and the changelog from the notes in `changes/` (format in
`release.sh`).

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

## Stopping it

- Close **`120hz-force.elf`** with a process manager that sends SIGTERM (the
  current ps5-payload-manager does: SIGTERM, and SIGKILL about 1.5 s later).
  Since v1.6.3 it tells `patch-server.elf` to stop and exits at once; the
  server finishes the patch it may be applying to a game that is starting
  (and resumes that game), then exits. The normal build shows `Detenido…` /
  `Stopped…`; from then on the 120 Hz patch is not applied to the games you open.
- Don't close `patch-server.elf` with SIGKILL (older versions of
  ps5-payload-manager did) while a game is starting: if it is in the middle of
  patching that game, the game can freeze, or the whole console can hang. This
  can't be prevented, because SIGKILL can't be caught. Closing it with SIGTERM
  is as clean as closing `120hz-force.elf`.
- To remove it completely, reboot the console: the `SceShellCore` patch stays
  until then. Without `patch-server.elf` it no longer patches any game.

## If ps-patch-system is already running

`120hz-force.elf` does not run alongside
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): both hook the
same functions in `SceShellCore` and in games. So on start-up `120hz-force.elf` checks whether it is
running and, if it is (or it cannot rule it out), shows a notification and
exits **without touching anything**. It is shown in both builds (the debug one
prefixes it with `120hz-force-debug.elf:`) and says what was found. The notices
come in Spanish or English (see [Builds](#builds-normal-and-debug)) and, except
for the `patch-web.elf` one, end in `No se aplica nada y se cierra.` /
`Nothing is applied and it closes.`:

| What is found | Notice (Spanish / English) |
|---|---|
| the `patch-web.elf` process (ps-patch-system's web UI; 120hz-force doesn't use it) | the same notice as in [If ps-patch-system starts later](#if-ps-patch-system-starts-later), depending on its 120 Hz setting (since v1.6) |
| a `patch-server.elf` process **without** 120hz-force's own mark (a thread named `120hz-force-srv` since v1.6.3, `ps5120hz-srv` from v1.4 to v1.6.2) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)…` / `ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf)…` |
| something listening on port **23900** (ps-patch-system's web UI port) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa…` / `Port 23900 (ps-patch-system's web) is already in use: it may be ps-patch-system or another program…` |
| something listening on **23916** (its server) with no `patch-server.elf` around | the same, for `El puerto 23916…` / `Port 23916…` |
| a `patch-server.elf` **with** the mark: 120hz-force was already loaded in this boot | `120hz-force ya se cargó desde que se encendió la consola (proceso patch-server.elf). Para cargarlo otra vez o actualizarlo, reinicia la PS5 y carga solo 120hz-force.elf. No se aplica nada y se cierra.` / `120hz-force was already loaded since the console was turned on (process patch-server.elf). To load it again or update it, reboot the PS5 and load only 120hz-force.elf. Nothing is applied and it closes.` |
| one of these checks fails, so it cannot tell | `No se pudo comprobar …` / `Could not check …` |

The ports are checked in case ps-patch-system runs under another name, e.g.
inside another HEN that bundles it; since any program could use them, the
notice then only says the port is taken.

If the notice is about a port in use or a failed check, close the program using
it or reboot the console and load only `120hz-force.elf`. If it names
ps-patch-system, you have two options: use ps-patch-system's own 120 Hz
(the "Patch VideoOut for 120hz" option in its web UI, **off** by default), or
reboot the console and load only `120hz-force.elf`. Note that versions **up to
v1.2** (then called ps5120hz) don't carry the mark, so if you loaded one of them
in this session, v1.4 and later take it for ps-patch-system: reboot in that case
too.

## If ps-patch-system starts later

Since v1.6, `120hz-force.elf` no longer exits after spawning its processes: it
stays as a watcher and checks every 2 seconds for `patch-web.elf`. If you load
ps-patch-system while 120hz-force is running, ps-patch-system closes our server (it
has the same name as theirs) and patches `SceShellCore` again, so 120hz-force
**turns itself off** and tells you. The notice depends on the "Patch VideoOut
for 120hz" option of its web UI, read from `/data/user/patches/!_settings.xml`
(read only; a missing or broken file, or one without the option, counts as off,
as it does for ps-patch-system):

| Its 120 Hz option | Notice (Spanish / English) |
|---|---|
| off | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` / `ps-patch-system has started. 120hz-force turns itself off for safety. If you want 120 Hz, turn it on in ps-patch-system (setting "Patch VideoOut for 120hz").` |
| on | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` / `ps-patch-system has started and already forces 120 Hz. 120hz-force turns itself off so as not to interfere.` |

It then checks that our server is gone; if it were still running and carries
our mark, it closes it so ps-patch-system can use its port (since v1.6.3 with
SIGTERM, and SIGKILL only if it is still running 5 s later). Nothing of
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
- If the system refuses one of the ps-patch-system checks (listing processes,
  reading a process's threads or probing a port), 120hz-force exits touching
  nothing, to be safe; the debug build writes the error code to its log.
- ps-patch-system is detected through its processes and ports. If its server is
  no longer running but left `SceShellCore` patched, the launcher does not see
  it; `patch.elf` then finds the hook, patches nothing and asks you to reboot
  (`SceShellCore ya está parcheado…` / `SceShellCore is already patched…`).
- (v1.6) If ps-patch-system failed to close our server, 120hz-force closes it.
  Since v1.6.3 the server first gets SIGTERM and finishes the patch in
  progress; only if it is still running 5 s later does it get SIGKILL. If that
  SIGKILL lands while the server is patching a game that is starting, that game
  may stay frozen: close it and open it again. ps-patch-system's own kill has
  the same risk.
- A SIGKILL to `patch-server.elf` while it patches a game can't be made safe;
  see [Stopping it](#stopping-it).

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
- [windystrife / ps5-vicefx](https://github.com/windystrife/ps5-vicefx) — the idea
  of going straight to the import slot (v2.0.0; no code of theirs is used).
- [pugixml](https://github.com/zeux/pugixml) (MIT) — reads ps-patch-system's
  setting (v1.6).

## License

The source code is [Apache-2.0](LICENSE), same as the project it derives from,
except `shared/sigqueue.c`/`.h` and the [elfldr](https://github.com/ps5-payload-dev/elfldr)
submodule, which are GPLv3. The compiled ELF files (`120hz-force.elf` and
`120hz-force-debug.elf`) contain that GPLv3 code and the startup code and libc of
[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk), also GPLv3, so they are
distributed under the [GPLv3](COPYING); their full source is this repository with
its submodules, plus that SDK at the commit pinned in `setup-local.sh`. See
[`NOTICE`](NOTICE) for attribution and
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) for the version and license of
each third-party component.
