<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset=".github/assets/banner-static.svg">
  <img src=".github/assets/banner.svg" alt="ps5-force-120hz banner: a console sends a pulse to a TV split between 60 and 120, and the 120 lights up" width="100%">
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

You need:

- A PS5 that is **already jailbroken**, with your usual `kstuff`. Up to firmware
  13.60: on a later one the patch can't be applied. What has actually been tested
  is in the [compatibility table](#compatibility-table).
- A TV that supports 120 Hz.
- A way to load ELF files (see [Usage](#usage)).

Nothing gets installed on the console and there is nothing to configure: download
the file from the [latest release](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
and load it after every boot. Every version ships **two ELFs** with the same
120 Hz patch; only what they tell you differs:

| File | For | On-screen notifications | Log file |
|------|-----|-------------------------|----------|
| **`120hz-force.elf`** | Normal use (recommended) | Few and simple | Writes none |
| `120hz-force-debug.elf` | Troubleshooting | Detailed technical messages | `/data/user/patch_backup/120hz-force.log` |

## Usage

1. Run your kernel exploit and load your `kstuff` as usual.
2. Load `120hz-force.elf` (or `120hz-force-debug.elf` to troubleshoot) the way
   you prefer; both work:
   - send it to an `elfldr` listening on port **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)), or
   - launch it with [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Launch a game: it should output at 120 Hz if your TV and the game allow it.

With the normal build you should see `Active. 120 Hz forced in PS5 games.` after
loading it, and `120Hz on in this game.` when a game reaches 120 Hz. All the
messages are explained in [Notifications](docs/notifications.md).

Load it only **once per boot**. To update it (also from ps5120hz, the old name) or
to load it again, reboot the PS5 and load only the new `120hz-force.elf`.

`120hz-force.elf` and `patch-server.elf` stay running afterwards, and that is
[normal](docs/how-it-works.md#processes-that-stay-running).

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

## If something does not work

1. Look up the message you saw in [Notifications](docs/notifications.md).
2. If you use ps-patch-system, or a HEN that bundles it, load only one of the two:
   [they do not run together](docs/ps-patch-system.md).
3. Reboot, load `120hz-force-debug.elf` instead (not both) and open an
   [issue](https://github.com/dsancalm/ps5-force-120hz/issues) with its log,
   `/data/user/patch_backup/120hz-force.log`.

For a security problem, see [SECURITY.md](SECURITY.md).

## Compatibility table

Only what has been reported on real consoles. If you try it, report your result
with the **[compatibility report form](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)** (game and PPSA ID, firmware, ELF
version and stability) so it can be added.

| Game | PPSA | Firmware | Versions tested | Result | Tested by |
|------|------|----------|-----------------|--------|-----------|
| Pragmata | — | 13.60 | v1.0.0, v1.6.2 | ✅ Works without problems | [@dsancalm](https://github.com/dsancalm) |
| — | PPSA02530 | — | v2.0.0 (debug) | ✅ 120 Hz with VRR | [@dsancalm](https://github.com/dsancalm) |

## Limitations

- Tested on real hardware only for the entries in the *Compatibility table*;
  other game and firmware combinations are unverified.
- Whether a game actually reaches 120 Hz depends on the game itself, the TV and
  the firmware.
- No exploit included: it requires an already-jailbroken PS5.
- A SIGKILL to `patch-server.elf` while it patches a game can't be made safe;
  see [Stopping it](#stopping-it).
- It does not run alongside ps-patch-system: it detects it and turns itself off
  (see [its limits](docs/ps-patch-system.md#limits-of-the-detection)).
- PS4 games are [left alone](docs/how-it-works.md#ps4-games-are-left-alone).

## Documentation

| Document | What it covers |
|----------|----------------|
| [How it works](docs/how-it-works.md) | The two patches, the processes and files, PS4 games |
| [Notifications](docs/notifications.md) | Every on-screen message |
| [ps-patch-system](docs/ps-patch-system.md) | What happens when both are loaded |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Reporting, building, tests and pull requests |
| [CHANGELOG.md](CHANGELOG.md) | Changes per version |
| [SECURITY.md](SECURITY.md) | Reporting a vulnerability |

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
