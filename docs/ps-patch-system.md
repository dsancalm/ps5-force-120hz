# 120hz-force and ps-patch-system

**🌐 English · [Español](ps-patch-system.es.md)**

[← README](../README.md)

## If ps-patch-system is already running

`120hz-force.elf` does not run alongside
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): both hook the
same functions in `SceShellCore` and in games. So on start-up `120hz-force.elf` checks whether it is
running and, if it is (or it cannot rule it out), shows a notification and
exits **without touching anything**. It is shown in both builds (the debug one
prefixes it with `120hz-force-debug.elf:`) and says what was found. The notices
come in Spanish or English (see [Notifications](notifications.md)) and, except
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

## Limits of the detection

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
