<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset=".github/assets/banner-static.svg">
  <img src=".github/assets/banner.svg" alt="ps5-force-120hz banner: a console sends a pulse to a TV split between 60 and 120, and the 120 lights up" width="100%">
</picture>

# ps5-force-120hz

**🌐 English · [Español](README.es.md)**

ELF payload that forces 120 Hz video output in games on a jailbroken PS5.

[![Build status](https://img.shields.io/github/actions/workflow/status/dsancalm/ps5-force-120hz/build.yml?branch=main)](https://github.com/dsancalm/ps5-force-120hz/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/dsancalm/ps5-force-120hz)](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
[![Source code license](https://img.shields.io/github/license/dsancalm/ps5-force-120hz)](LICENSE)
[![Total downloads](https://img.shields.io/github/downloads/dsancalm/ps5-force-120hz/total)](https://github.com/dsancalm/ps5-force-120hz/releases)

When loaded, it applies only the 120 Hz patch. It does not include a toolbox, web
server, package installer, XML patches or update blocking.

It is a *reduced fork* of [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0) that keeps only its 120 Hz functionality. This is the same technique
that [onionHEN](https://github.com/aydencharles/onionHEN) credits to that project
for its "Forced 120Hz" option.

> ⚠️ For **already jailbroken** consoles only. This payload includes **no** kernel
> exploit, so it has to be loaded with your usual exploit chain.

## Installation

Nothing is installed on the console. Download **`120hz-force.elf`** from the
[latest release](https://github.com/dsancalm/ps5-force-120hz/releases/latest) and
load it after every boot, as described in the next section. The
`120hz-force-debug.elf` file is only for troubleshooting (see
[Builds](#builds-normal-and-debug)).

## Usage

1. Run the kernel exploit and load `kstuff` as usual.
2. Load `120hz-force.elf` (or `120hz-force-debug.elf` to troubleshoot) in either of
   these two ways:
   - Send it to an `elfldr` listening on port **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
   - Launch it with [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Launch a game. It should output at 120 Hz if the TV and the game allow it.

After loading, it is normal for two processes to stay running. They are the ones that
a process list such as the one in ps5-payload-manager shows:

- `120hz-force.elf`: the watcher, described in
  [If ps-patch-system starts later](#if-ps-patch-system-starts-later). The process
  has this name in the debug build too.
- `patch-server.elf`: the resident server that puts the patch into each game.

The third component, `patch.elf`, patches `SceShellCore` and exits right away.

The payload must be loaded only once per boot. To update it (also from ps5120hz, the
old name) or to load it again, reboot the PS5 and load only the new
`120hz-force.elf`, because the `SceShellCore` patch of the earlier load stays until a
reboot. The following two notices ask for a reboot:

- If `120hz-force.elf` finds its own server still running (the `120hz-force-srv`
  mark, or `ps5120hz-srv` from v1.4 to v1.6.2), it changes nothing and shows
  `120hz-force ya se cargó desde que se encendió la consola…` /
  `120hz-force was already loaded since the console was turned on…`.
- If the server is gone but `SceShellCore` is still patched, `patch.elf` shows
  `SceShellCore ya está parcheado por una carga anterior…` /
  `SceShellCore is already patched by an earlier load…` instead of the usual notice.

All notifications of the normal build start with `120hz-force.elf:`. In the debug
build, those of the resident payload start with `120hz-force-debug.elf:`, and the
technical ones shown inside a game (`sceVideoOut…`) have no prefix, because they come
from the injected code.

Only the debug build writes the event log, to
`/data/user/patch_backup/120hz-force.log`. In that same folder both builds keep a
small cache of patched offsets, inherited from the original project, which speeds up
relaunches and is not a log.

## How it works

120 Hz is forced by two patches that work together, as in the original project:

1. **Unlocking the HFR app attribute in `SceShellCore`.**
   A hook is installed on `GetAppInfo`. For every PS5 game that launches, it turns on
   the `kHFR` and `kVRR` bits of its application attributes, so that the system
   accepts high refresh rate / VRR for that title. If the game already asks for the
   other kind of VRR (type B), `kVRR` is left as it is.

2. **Reconfiguring video output inside the game.**
   `SceShellCore` notifies the resident payload each time a game starts. The
   payload injects into the game process a hook on `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` that calls `sceVideoOutConfigureOutput` with the
   120 Hz mode when the TV supports it (`sceVideoOutIsOutputSupported`).

   Since v2.0.0, the payload finds where the game calls those functions in the import
   table of each of its modules. It used to search the game's whole memory while the
   game was stopped, which was very slow in a big game. It only writes where the
   table and the current content agree. If a table can't be read, or what it points
   to can't be hooked, it searches that module's memory, in fewer and bigger reads than
   before.

   The debug build logs how long each game was stopped (`stopped for … ms`). On a PS5
   with v2.0.0, Pragmata (PPSA02530) went to 120 Hz and was stopped for 11 ms at launch
   and for 1 to 5 ms each time it loaded a module. Other firmware versions are
   untested.

The deployable payload (`120hz-force.elf`) is a *bundle* that, when it runs, spawns
its two internal components through the Prospero elfldr:

- `patch-server.elf`: resident component. It listens on loopback only
  (`127.0.0.1:23916`), receives the notifications and injects the video patch,
  including into PRXs that the game loads later.
- `patch.elf`: component that runs once and patches `SceShellCore` (HFR attribute
  hook and new-process notification hook).

Since v1.6, `120hz-force.elf` then stays as a watcher in case ps-patch-system starts
(see [If ps-patch-system starts later](#if-ps-patch-system-starts-later)).

## PS4 games are left alone

Since v1.5, if the game being launched is a **PS4** title, 120hz-force **does
nothing** to it: it neither sets `kHFR`/`kVRR` in its attributes nor injects the
`sceVideoOut` patch. The game starts exactly as it would without the payload.

PS4 titles are recognised by their *title ID* prefix:

- `CUSA`, `PCJS`, `PLJM` and `PLJS`, according to the
  [PS4 dev wiki](https://www.psdevwiki.com/ps4/Game_ID).
- `PCAS`, `PLAS`, `PCKS` and `PLKS`, PS4 Asia/Korea prefixes that the page does not
  list and that are unverified.

None of them is a PS5 prefix (`PPSA`, `ECAS`, `ELAS`, `ELJM`, according to the
[PS5 dev wiki](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)). As a
result, the special case inherited for the PS4 Uncharted collection no longer
applies. A PS4 game whose title ID is outside that list (for example, homebrew or an
fPKG with a made-up ID) is not recognised as PS4 and is treated as a PS5 game.

Since v1.6.1, system apps (title ID `NPXS`) don't get the `sceVideoOut` patch or the
120 Hz notice either.

## Builds: normal and debug

Every version ships **two ELFs** with the same 120 Hz patch, which differ only in the
information they show:

| File | For | On-screen notifications | Log file |
|------|-----|-------------------------|----------|
| **`120hz-force.elf`** | Normal use (recommended) | Few and simple | Writes none |
| `120hz-force-debug.elf` | Troubleshooting | Detailed technical messages | `/data/user/patch_backup/120hz-force.log` |

Since v1.6.3, the messages of `120hz-force.elf` are shown in the console's language if
it is Spanish (Spain or Latin America) and in English otherwise. Those shown inside a
game take the language the console had when the patch was put in (for the "No
response" one, when the payload was loaded). The messages are listed below, in
Spanish / English:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.`: after loading, if the patch was installed correctly.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).`: if the system could not be patched.
- `120Hz activado en este juego.` / `120Hz on in this game.`: only once, when each
  game starts.
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.`: a few
  seconds (usually less than 5) after closing a game that had 120 Hz on (since
  v1.6.4). The notice is for information only: 120hz-force undoes nothing, because
  the console leaves 120 Hz by itself when the game closes. It is not shown in these
  cases:
  - If 120 Hz was never on in that game.
  - If the game closes within a few seconds (about 5) of turning it on.
  - If 120hz-force was stopped or loaded again while the game was open.

  Untested: a game that restarts itself in a new process could show it while it is
  still open.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).`: only once per
  game, when the game registers its video buffers (`sceVideoOutRegisterBuffers`),
  120 Hz is still off and the system answers that this video output does not support
  it. If it turns on later, the "120Hz on" notice is shown too.
- `No se pudo activar 120Hz: la consola lo ha rechazado en este juego.` /
  `Could not turn on 120Hz: the console rejected it in this game.`: in the same case
  as the previous notice, but when the output supports 120 Hz and the system returns an
  error on applying it. Only one of the two is shown per game. The debug build shows the
  error code.

  The two "Could not turn on 120Hz" notices need the game to call
  `sceVideoOutRegisterBuffers`. A game that registers its buffers in another way, such as
  with `sceVideoOutRegisterBuffers2`, does not show them. So, if neither they nor "120Hz
  on" are shown, 120 Hz is off for one of these reasons: the game is of that kind, the
  system returned an error while checking the output, or the patch did not reach the game.
  The debug build shows the code of the system error.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.`: when it is
  stopped (see [Stopping it](#stopping-it)).
- Rare errors: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.` /
  `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- A notice ending in `No se aplica nada y se cierra.` / `Nothing is applied and
  it closes.`: see
  [If ps-patch-system is already running](#if-ps-patch-system-is-already-running).
- A notice starting with `ps-patch-system se ha activado` / `ps-patch-system has
  started`: see [If ps-patch-system starts later](#if-ps-patch-system-starts-later).

If something does not work, load `120hz-force-debug.elf` instead (not both at once)
and attach its log when opening an issue.

## Compatibility table

The table lists only what has been reported on real consoles. To add a result, use the
**[compatibility report form](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)**
(game and PPSA ID, firmware, ELF version and stability).

| Game | PPSA | Firmware | Versions tested | Result | Tested by |
|------|------|----------|-----------------|--------|-----------|
| Pragmata | PPSA02530 | 13.60 | v1.0.0, v1.6.2, v2.0.0 (debug), v2.1.0 (debug), v2.2.0 (debug), v2.2.2 (debug) | ✅ Works without problems, 120 Hz with VRR | [@dsancalm](https://github.com/dsancalm) |
| Crisis Core: Final Fantasy VII | PPSA07810 | 13.60 | v2.1.0 (debug), v2.2.0 (debug), v2.2.2 (debug) | ✅ Works without problems | [@dsancalm](https://github.com/dsancalm) |
| — | — | 14.10 | v2.2.0 (debug) | ✅ Works | [@EvilPanda666](https://github.com/EvilPanda666) |

## Building

**GitHub Actions** (`.github/workflows/build.yml`) builds the binary on every push and
uploads the ELF as an artifact. Versions (`vX.Y.Z`) are published as a pre-release,
which the repo owner makes final, with `120hz-force.elf`, `120hz-force-debug.elf`,
`NOTICE`, `COPYING` and `THIRD-PARTY-NOTICES.md` attached. The CI works out the
version and writes the release text and the changelog from the notes in `changes/`,
whose format is described in `release.sh`.

Building locally requires:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo), set in
  `PS5_PAYLOAD_SDK`.
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew), set in
  `PS4_PAYLOAD_SDK`. Only the *shellcode* generator uses it, because the payload
  itself is PS5-only.
- `keystone` and `zydis` installed (the generator links `-lkeystone -lZydis`).

Once they are installed, build with the following commands:

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/path/to/ps4-payload-sdk
./build.sh
# output: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

Another option is `setup-local.sh`, which builds all of the above with pinned versions
inside `.local/` (git-ignored), without installing anything outside the repo. It needs
git, curl, make, python3 and clang, and supports macOS arm64 and Linux x86_64. The CI
runs the same script on Ubuntu 26.04, so local and CI builds use the same versions.

```bash
bash setup-local.sh
source .local/env.sh && bash build.sh
```

The variant is chosen when configuring CMake. The normal one is built by default, and
the debug one with `-DFORCE120HZ_DEBUG=ON`, with one build directory for each.
`host/shellcode_build.sh` generates the shellcode of both into
`host/generated/{release,debug}/`.

## Stopping it

- To stop it, close **`120hz-force.elf`** with a process manager that sends SIGTERM.
  The current ps5-payload-manager does: it sends SIGTERM and, about 1.5 s later,
  SIGKILL. Since v1.6.3, `120hz-force.elf` tells `patch-server.elf` to stop and exits
  at once. The server finishes the patch it may be applying to a game that is
  starting, resumes that game and then exits. The normal build shows `Detenido…` /
  `Stopped…` and, from then on, the 120 Hz patch is not applied to the games you open.
- Do not close `patch-server.elf` with SIGKILL while a game is starting, as older
  versions of ps5-payload-manager did. If it is in the middle of patching that game,
  the game or the whole console can hang. This can't be prevented, because SIGKILL
  can't be caught. Closing it with SIGTERM is as clean as closing `120hz-force.elf`.
- To remove it completely, reboot the console, because the `SceShellCore` patch stays
  until then. Without `patch-server.elf` it no longer patches any game.

## If ps-patch-system is already running

`120hz-force.elf` does not run alongside
[ps-patch-system](https://github.com/illusionyy/ps-patch-system), because both hook
the same functions in `SceShellCore` and in games. For this reason, on start-up it
checks whether ps-patch-system is running and, if it is (or it cannot rule it out),
shows a notification and exits **without touching anything**. The notification is
shown in both builds (in the debug one it starts with `120hz-force-debug.elf:`), in
Spanish or English (see [Builds](#builds-normal-and-debug)), and says what was found.
Except for the `patch-web.elf` one, the notices end in `No se aplica nada y se
cierra.` / `Nothing is applied and it closes.`:

| What is found | Notice (after `120hz-force.elf: `), Spanish / English |
|---|---|
| the `patch-web.elf` process (ps-patch-system's web UI; 120hz-force doesn't use it) | the same notice as in [If ps-patch-system starts later](#if-ps-patch-system-starts-later), depending on its 120 Hz setting (since v1.6) |
| a `patch-server.elf` process **without** 120hz-force's own mark (a thread named `120hz-force-srv` since v1.6.3, `ps5120hz-srv` from v1.4 to v1.6.2; if the threads can't be read, as on firmware 13.60 and 14.10, being started by a `120hz-force.elf` that is still running counts as the mark) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf)…` / `ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf)…` |
| something listening on port **23900** (ps-patch-system's web UI port) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa…` / `Port 23900 (ps-patch-system's web) is already in use: it may be ps-patch-system or another program…` |
| something listening on **23916** (its server) with no `patch-server.elf` around | the same, for `El puerto 23916…` / `Port 23916…` |
| a `patch-server.elf` **with** the mark: 120hz-force was already loaded in this boot | `120hz-force ya se cargó desde que se encendió la consola (proceso patch-server.elf). Para cargarlo otra vez o actualizarlo, reinicia la PS5 y carga solo 120hz-force.elf. No se aplica nada y se cierra.` / `120hz-force was already loaded since the console was turned on (process patch-server.elf). To load it again or update it, reboot the PS5 and load only 120hz-force.elf. Nothing is applied and it closes.` |
| one of these checks fails, so it cannot tell | `No se pudo comprobar …` / `Could not check …` |

The ports are checked in case ps-patch-system runs under another name, for example
inside another HEN that bundles it. Since any program could use them, the notice then
only says that the port is taken.

What to do depends on the notice:

- If it mentions a port in use or a check that failed, close the program using it, or
  reboot the console and load only `120hz-force.elf`.
- If it mentions ps-patch-system, there are two options: use ps-patch-system's own
  120 Hz (the "Patch VideoOut for 120hz" option in its web UI, **off** by default), or
  reboot the console and load only `120hz-force.elf`.

Versions **up to v1.2** (then called ps5120hz) don't carry the mark, so v1.4 and later
take them for ps-patch-system. If one of them was loaded in the current session, a
reboot is needed too.

## If ps-patch-system starts later

Since v1.6, `120hz-force.elf` no longer exits after spawning its processes: it stays as
a watcher and checks every 2 seconds whether `patch-web.elf` has appeared. If
ps-patch-system is loaded while 120hz-force is running, ps-patch-system closes our
server, which has the same name as its own, and patches `SceShellCore` again. In that
case 120hz-force **turns itself off** and shows a notice.

The notice depends on the "Patch VideoOut for 120hz" option of its web UI, read from
`/data/user/patches/!_settings.xml` without ever changing the file. If the file is
missing, is broken or does not have the option, it counts as off, as it does for
ps-patch-system:

| Its 120 Hz option | Notice (after `120hz-force.elf: `), Spanish / English |
|---|---|
| off | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` / `ps-patch-system has started. 120hz-force turns itself off for safety. If you want 120 Hz, turn it on in ps-patch-system (setting "Patch VideoOut for 120hz").` |
| on | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` / `ps-patch-system has started and already forces 120 Hz. 120hz-force turns itself off so as not to interfere.` |

It then checks that our server is gone. If it is still running and carries our mark,
120hz-force closes it so that ps-patch-system can use its port (since v1.6.3 with
SIGTERM, and with SIGKILL only if it is still running 5 s later). It changes nothing in
ps-patch-system or in the games that are open.

If 120hz-force is loaded again, the new watcher replaces the old one. To do so it
records itself in `/data/user/patch_backup/120hz-force-watch.pid`. If that file can't
be written, both keep running and the notice may be shown twice.

## Limitations

- It has been tested on real hardware only for the entries in the *Compatibility
  table*. Other game and firmware combinations are unverified.
- Whether a game actually reaches 120 Hz depends on the game itself, the TV and the
  firmware.
- It does not include an exploit, so it requires an already jailbroken PS5.
- If the system does not allow one of the ps-patch-system checks (listing processes,
  reading a process's threads or probing a port), 120hz-force exits without touching
  anything, to be safe. The debug build writes the error code to its log.
- ps-patch-system is detected through its processes and ports. If its server is no
  longer running but left `SceShellCore` patched, the launcher does not see it. In
  that case `patch.elf` finds the hook, patches nothing and asks for a reboot
  (`SceShellCore ya está parcheado…` / `SceShellCore is already patched…`).
- (v1.6) If ps-patch-system fails to close our server, 120hz-force closes it. Since
  v1.6.3 the server first gets SIGTERM and finishes the patch in progress, and it gets
  SIGKILL only if it is still running 5 s later. If that SIGKILL lands while the server
  is patching a game that is starting, that game may stay frozen, and it has to be
  closed and opened again. ps-patch-system has the same risk when it closes the server.
- A SIGKILL to `patch-server.elf` while it patches a game can't be made safe (see
  [Stopping it](#stopping-it)).

## Changes per version

The changes in each version are listed in [CHANGELOG.md](CHANGELOG.md) and in the
[releases](https://github.com/dsancalm/ps5-force-120hz/releases).

## Credits

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system):
  original source of the 120 Hz patch. This project is a reduction of it.
- [onionHEN](https://github.com/aydencharles/onionHEN): popularized the forced 120 Hz
  option and credits ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom): ps5-payload-sdk, elfldr and the
  `sigqueue` implementation.
- [idlesauce](https://github.com/idlesauce): the `proc_rw` memory-write technique on
  firmware 8.20+.
- [windystrife / ps5-vicefx](https://github.com/windystrife/ps5-vicefx): the idea of
  going straight to the import slot (v2.0.0; no code of theirs is used).
- [pugixml](https://github.com/zeux/pugixml) (MIT): reads ps-patch-system's setting
  (v1.6).

## License

The source code is licensed under [Apache-2.0](LICENSE), like the project it derives
from, except `shared/sigqueue.c`/`.h` and the
[elfldr](https://github.com/ps5-payload-dev/elfldr) submodule, which are GPLv3.

The compiled ELF files (`120hz-force.elf` and `120hz-force-debug.elf`) contain that
GPLv3 code and the startup code and libc of
[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk), also GPLv3, so they are
distributed under the [GPLv3](COPYING). Their full source is this repository with its
submodules, plus that SDK at the commit pinned in `setup-local.sh`.

Attribution is in [`NOTICE`](NOTICE), and the version and license of each third-party
component are in [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).
