# 120hz-force y ps-patch-system

**🌐 [English](ps-patch-system.md) · Español**

[← README](../README.es.md)

## Si ps-patch-system ya está en marcha

`120hz-force.elf` no convive con
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): los dos
enganchan las mismas funciones de `SceShellCore` y de los juegos. Por eso, al arrancar,
`120hz-force.elf` comprueba si está activo y, si lo está (o no puede descartarlo),
muestra una notificación y se cierra **sin tocar nada**. Sale en las dos
variantes (en la debug empieza por `120hz-force-debug.elf:`), en castellano o
en inglés (ver [Avisos en pantalla](notifications.es.md)), y dice qué ha
encontrado:

| Qué encuentra | Aviso (tras `120hz-force.elf: `), castellano / inglés |
|---|---|
| el proceso `patch-web.elf` (la web de ps-patch-system; 120hz-force no la usa) | el mismo aviso que en [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después), según su ajuste de 120 Hz (desde la v1.6) |
| un proceso `patch-server.elf` **sin** la marca propia de 120hz-force (un hilo llamado `120hz-force-srv` desde la v1.6.3, `ps5120hz-srv` de la v1.4 a la v1.6.2) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf). No se aplica nada y se cierra.` / `ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf). Nothing is applied and it closes.` |
| algo escuchando en el puerto **23900** (el de la web de ps-patch-system) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa. No se aplica nada y se cierra.` / `Port 23900 (ps-patch-system's web) is already in use: it may be ps-patch-system or another program. Nothing is applied and it closes.` |
| algo escuchando en el **23916** (su servidor) sin que haya un `patch-server.elf` | igual, con `El puerto 23916 (el del servidor de ps-patch-system)…` / `Port 23916 (ps-patch-system's server)…` |
| un `patch-server.elf` **con** la marca: 120hz-force ya se cargó en este arranque | `120hz-force ya se cargó desde que se encendió la consola (proceso patch-server.elf). Para cargarlo otra vez o actualizarlo, reinicia la PS5 y carga solo 120hz-force.elf. No se aplica nada y se cierra.` / `120hz-force was already loaded since the console was turned on (process patch-server.elf). To load it again or update it, reboot the PS5 and load only 120hz-force.elf. Nothing is applied and it closes.` |
| una de esas comprobaciones falla y no se puede saber | `No se pudo comprobar … No se aplica nada y se cierra.` / `Could not check … Nothing is applied and it closes.` |

Los puertos se miran por si ps-patch-system corre con otro nombre, por ejemplo
dentro de otro HEN que lo incluya; como cualquier programa podría usarlos, en
ese caso el aviso solo dice que el puerto está ocupado.

Si el aviso habla de un puerto en uso o de que no se pudo comprobar, cierra el
programa que lo use o reinicia la consola y carga solo `120hz-force.elf`. Si habla
de ps-patch-system, tienes dos opciones: usar el 120 Hz del propio
ps-patch-system (la opción «Patch VideoOut for 120hz» de su web, que viene
**desactivada** por defecto), o reiniciar la consola y cargar solo
`120hz-force.elf`. Ten en cuenta que las versiones **hasta la v1.2** (entonces
ps5120hz) no llevan la marca, así que si cargaste una de ellas en esta sesión,
la v1.4 y las siguientes la toman por ps-patch-system: reinicia también en ese
caso.

## Si ps-patch-system arranca después

Desde la v1.6, `120hz-force.elf` no termina tras lanzar sus procesos: se queda
vigilando y cada 2 segundos mira si ha aparecido `patch-web.elf`. Si cargas
ps-patch-system con 120hz-force activo, ps-patch-system cierra nuestro servidor
(se llama igual que el suyo) y vuelve a parchear `SceShellCore`, así que
120hz-force **se desactiva** y te avisa. El aviso depende de la opción «Patch
VideoOut for 120hz» de su web, que se lee de `/data/user/patches/!_settings.xml`
(solo lectura; si el fichero falta, está roto o no tiene la opción, cuenta como
desactivada, igual que para ps-patch-system):

| Su opción de 120 Hz | Aviso (tras `120hz-force.elf: `), castellano / inglés |
|---|---|
| desactivada | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` / `ps-patch-system has started. 120hz-force turns itself off for safety. If you want 120 Hz, turn it on in ps-patch-system (setting "Patch VideoOut for 120hz").` |
| activada | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` / `ps-patch-system has started and already forces 120 Hz. 120hz-force turns itself off so as not to interfere.` |

Después comprueba que nuestro servidor ya no está; si siguiera vivo y lleva
nuestra marca, lo cierra para que ps-patch-system pueda usar su puerto (desde
la v1.6.3 con SIGTERM, y con SIGKILL solo si sigue vivo 5 s después). No
toca nada de ps-patch-system ni de los juegos abiertos. Si cargas 120hz-force otra
vez, el vigilante nuevo sustituye al anterior (se apunta en
`/data/user/patch_backup/120hz-force-watch.pid`; si ese fichero no se puede
escribir, siguen los dos y el aviso podría salir dos veces).

## Límites de la detección

- Si el sistema no deja hacer alguna de las comprobaciones de ps-patch-system
  (listar procesos, leer los hilos de un proceso o probar un puerto),
  120hz-force se cierra sin tocar nada por precaución; la versión debug deja el
  código de error en su log.
- La detección de ps-patch-system se basa en sus procesos y puertos. Si su
  servidor ya no está en marcha pero dejó `SceShellCore` parcheado, el lanzador
  no lo ve; entonces `patch.elf` encuentra el hook, no parchea nada y pide
  reiniciar (`SceShellCore ya está parcheado…` / `SceShellCore is already patched…`).
- (v1.6) Si ps-patch-system no consiguiera cerrar nuestro servidor, 120hz-force
  lo cierra. Desde la v1.6.3 el servidor recibe primero SIGTERM y acaba el
  parche en curso; solo si sigue vivo 5 s después recibe SIGKILL. Si ese
  SIGKILL coincide con el momento en que el servidor está parcheando un juego
  que arranca, ese juego podría quedarse parado: ciérralo y vuelve a abrirlo.
  ps-patch-system tiene el mismo riesgo al cerrarlo.
