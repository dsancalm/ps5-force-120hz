# How it works

**🌐 English · [Español](how-it-works.es.md)**

[← README](../README.md)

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
v1.6, see [If ps-patch-system starts later](ps-patch-system.md#if-ps-patch-system-starts-later)).

## Processes that stay running

Two processes stay running afterwards, and that is normal: `120hz-force.elf`
(the watcher, see [If ps-patch-system starts later](ps-patch-system.md#if-ps-patch-system-starts-later);
it has this name in the debug build too) and `patch-server.elf` (the resident
server that puts the patch into each game). `patch.elf` patches `SceShellCore`
and exits right away. A process list such as the one of ps5-payload-manager
shows those two.

## Files it writes

Everything goes in `/data/user/patch_backup/`:

- A small cache of patched offsets (inherited from the original project), to
  speed up relaunches. Both builds write it.
- `120hz-force-watch.pid`, the watcher's process ID. Both builds write it.
- `120hz-force.log`, the event log. Only the debug build writes it.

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
