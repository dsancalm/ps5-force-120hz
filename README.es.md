<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset=".github/assets/banner-static.svg">
  <img src=".github/assets/banner.svg" alt="Banner de ps5-force-120hz: una consola manda un pulso a una tele partida entre 60 y 120, y se enciende el 120" width="100%">
</picture>

# ps5-force-120hz

**🌐 [English](README.md) · Español**

Payload ELF que fuerza la salida a 120 Hz en los juegos en una PS5 con jailbreak.

[![Estado de la compilación](https://img.shields.io/github/actions/workflow/status/dsancalm/ps5-force-120hz/build.yml?branch=main)](https://github.com/dsancalm/ps5-force-120hz/actions/workflows/build.yml)
[![Última versión](https://img.shields.io/github/v/release/dsancalm/ps5-force-120hz)](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
[![Licencia del código fuente](https://img.shields.io/github/license/dsancalm/ps5-force-120hz)](LICENSE)
[![Descargas totales](https://img.shields.io/github/downloads/dsancalm/ps5-force-120hz/total)](https://github.com/dsancalm/ps5-force-120hz/releases)

Al cargarlo se aplica únicamente el parche de 120 Hz. No incluye toolbox, servidor
web, instalador de paquetes, parches XML ni bloqueo de actualizaciones.

Es un *fork reducido* de [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se conserva exclusivamente la funcionalidad de 120 Hz. Se
trata de la misma técnica que [onionHEN](https://github.com/aydencharles/onionHEN)
acredita a ese proyecto para su opción de «Forced 120Hz».

> ⚠️ Solo para consolas que **ya tienen jailbreak**. Este payload **no** incluye
> ningún exploit de kernel, por lo que es necesario cargarlo con la cadena de
> exploit habitual.

## Instalación

No se instala nada en la consola. Es necesario descargar **`120hz-force.elf`** de la
[última versión](https://github.com/dsancalm/ps5-force-120hz/releases/latest) y
cargarlo en cada arranque, tal como se indica en el siguiente apartado. El archivo
`120hz-force-debug.elf` se utiliza solo para diagnosticar problemas (ver
[Versiones](#versiones-normal-y-debug)).

## Uso

1. Ejecutar el exploit de kernel y cargar `kstuff` como de costumbre.
2. Cargar `120hz-force.elf` (o `120hz-force-debug.elf` para diagnosticar) mediante
   cualquiera de estas dos vías:
   - Enviarlo a un `elfldr` que escuche en el puerto **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
   - Lanzarlo con [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Lanzar un juego. Debería salir a 120 Hz si el televisor y el juego lo permiten.

Tras la carga es normal que queden dos procesos en marcha, que son los que muestra
una lista de procesos como la de ps5-payload-manager:

- `120hz-force.elf`: vigilante, descrito en
  [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después). El
  proceso se llama así también en la versión debug.
- `patch-server.elf`: servidor residente que introduce el parche en cada juego.

El tercer componente, `patch.elf`, parchea `SceShellCore` y termina enseguida.

El payload se debe cargar una sola vez por arranque. Para actualizarlo (también
desde ps5120hz, el nombre anterior) o cargarlo otra vez, es necesario reiniciar la
PS5 y cargar solo el `120hz-force.elf` nuevo, ya que el parche de `SceShellCore` de
la carga anterior permanece hasta el reinicio. Los dos avisos siguientes piden
reiniciar:

- Si `120hz-force.elf` encuentra su propio servidor en marcha (marca
  `120hz-force-srv`, o `ps5120hz-srv` de la v1.4 a la v1.6.2), no modifica nada y
  avisa con `120hz-force ya se cargó desde que se encendió la consola…` /
  `120hz-force was already loaded since the console was turned on…`.
- Si el servidor ya no está pero `SceShellCore` sigue parcheado, `patch.elf` avisa
  con `SceShellCore ya está parcheado por una carga anterior…` /
  `SceShellCore is already patched by an earlier load…` en lugar del aviso habitual.

Todas las notificaciones de la versión normal empiezan por `120hz-force.elf:`. En la
versión debug, las del payload residente empiezan por `120hz-force-debug.elf:` y las
técnicas que aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo, porque
proceden del código inyectado.

Solo la versión debug escribe el registro de eventos, en
`/data/user/patch_backup/120hz-force.log`. En esa misma carpeta ambas versiones
guardan una pequeña caché de offsets parcheados, heredada del proyecto original,
que acelera los relanzamientos y no es un log.

## Cómo funciona

El forzado de 120 Hz se realiza mediante dos parches que trabajan juntos, igual que
en el proyecto original:

1. **Desbloqueo del atributo HFR en `SceShellCore`.**
   Se instala un hook sobre `GetAppInfo` que, por cada juego de PS5 que se lanza,
   activa los bits `kHFR` y `kVRR` de sus atributos de aplicación. Con ello el
   sistema acepta alta tasa de refresco / VRR para ese título. Si el juego ya pide el
   otro tipo de VRR (tipo B), `kVRR` se deja como está.

2. **Reconfiguración de la salida de vídeo dentro del juego.**
   `SceShellCore` avisa al payload residente cada vez que arranca un juego. El
   payload inyecta en el proceso del juego un hook sobre `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` que llama a `sceVideoOutConfigureOutput` con el
   modo de 120 Hz cuando el televisor lo soporta
   (`sceVideoOutIsOutputSupported`).

   Desde la v2.0.0, el payload localiza las llamadas del juego a esas funciones en
   la tabla de importaciones de cada uno de sus módulos. Antes recorría toda la
   memoria del juego con él parado, lo que en un juego grande era muy lento. Solo
   se escribe donde la tabla y el contenido actual coinciden. Si una tabla no se
   puede leer, o lo que señala no se puede enganchar, se recorre la memoria de ese
   módulo, con menos lecturas y más grandes que antes.

   La versión debug anota en su log cuánto tiempo estuvo parado cada juego
   (`stopped for … ms`). En una PS5 con la v2.0.0, Pragmata (PPSA02530) salió a
   120 Hz y estuvo parado 11 ms al arrancar y de 1 a 5 ms en cada carga de un
   módulo. Otros firmwares están sin probar.

El payload desplegable (`120hz-force.elf`) es un *bundle* que, al ejecutarse, lanza
sus dos componentes internos mediante el elfldr de Prospero:

- `patch-server.elf`: componente residente. Escucha solo en loopback
  (`127.0.0.1:23916`), recibe los avisos e inyecta el parche de vídeo, también en
  los PRX que el juego cargue más tarde.
- `patch.elf`: componente que se ejecuta una vez y parchea `SceShellCore` (hooks de
  atributo HFR y de aviso de nuevos procesos).

Desde la v1.6, `120hz-force.elf` queda después vigilando por si arranca
ps-patch-system (ver
[Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después)).

## Juegos de PS4: no se tocan

Desde la v1.5, si el juego que se lanza es de **PS4**, 120hz-force **no hace nada**
con él: no activa `kHFR`/`kVRR` en sus atributos ni inyecta el parche de
`sceVideoOut`. El juego arranca exactamente igual que sin el payload.

Los juegos de PS4 se distinguen por el prefijo del *title ID*:

- `CUSA`, `PCJS`, `PLJM` y `PLJS`, según la
  [wiki de PS4](https://www.psdevwiki.com/ps4/Game_ID).
- `PCAS`, `PLAS`, `PCKS` y `PLKS`, prefijos de PS4 de Asia/Corea que esa página no
  recoge y que no están verificados.

Ninguno coincide con los de PS5 (`PPSA`, `ECAS`, `ELAS`, `ELJM`, según la
[wiki de PS5](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)). Como
consecuencia, el caso especial heredado para la colección de Uncharted de PS4 ya no
se aplica. Un juego de PS4 con un title ID fuera de esa lista (por ejemplo,
homebrew o fPKG con un ID inventado) no se reconoce como PS4 y se trata como un
juego de PS5.

Desde la v1.6.1, las apps del sistema (title ID `NPXS`) tampoco reciben el parche de
`sceVideoOut` ni el aviso de 120 Hz.

## Versiones: normal y debug

Cada versión publica **dos ELFs** con el mismo parche de 120 Hz, que se diferencian
solo en la información que muestran:

| Archivo | Para quién | Notificaciones en pantalla | Fichero de log |
|---------|------------|----------------------------|----------------|
| **`120hz-force.elf`** | Uso normal (recomendado) | Pocas y sencillas | No escribe ninguno |
| `120hz-force-debug.elf` | Diagnosticar problemas | Mensajes técnicos detallados | `/data/user/patch_backup/120hz-force.log` |

Desde la v1.6.3, los mensajes de `120hz-force.elf` se muestran en el idioma de la
consola si es español (de España o de Latinoamérica) y en inglés si es cualquier
otro. Los que aparecen dentro de un juego toman el idioma que tenía la consola
cuando se introdujo el parche (en el de «Sin respuesta», al cargar el payload). A
continuación se indican los mensajes, en castellano / inglés:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.`: al cargarlo, si el parche se instaló bien.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).`: si no se pudo parchear el sistema.
- `120Hz activado en este juego.` / `120Hz on in this game.`: una sola vez, al
  arrancar cada juego.
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.`: unos
  segundos (normalmente menos de 5) después de cerrar un juego que tenía los 120 Hz
  activos (desde la v1.6.4). El aviso es solo informativo: 120hz-force no deshace
  nada, ya que la consola deja los 120 Hz por sí sola al cerrarse el juego. No se
  muestra en los siguientes casos:
  - Si en ese juego no llegaron a activarse los 120 Hz.
  - Si el juego se cierra a los pocos segundos (unos 5) de activarlos.
  - Si se paró o se volvió a cargar 120hz-force con el juego abierto.

  Sin probar: un juego que se reinicia en un proceso nuevo podría mostrarlo aunque
  siga abierto.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).`: una sola
  vez por juego, cuando el juego registra sus buffers de vídeo
  (`sceVideoOutRegisterBuffers`), los 120 Hz siguen sin activarse y el sistema
  responde que esa salida de vídeo no los admite. Si más tarde se activan, se
  muestra también el aviso de «120Hz activado».
- `No se pudo activar 120Hz: la consola lo ha rechazado en este juego.` /
  `Could not turn on 120Hz: the console rejected it in this game.`: en el mismo caso
  que el aviso anterior, pero cuando la salida admite los 120 Hz y el sistema devuelve
  un error al aplicarlos. Solo se muestra uno de los dos por juego. La versión debug
  indica el código de error.

  Los dos avisos de «No se pudo activar 120Hz» necesitan que el juego llame a
  `sceVideoOutRegisterBuffers`. Un juego que registra sus buffers de otra forma, por
  ejemplo con `sceVideoOutRegisterBuffers2`, no los muestra. Por tanto, si no se muestra
  ninguno de ellos ni el de «120Hz activado», los 120 Hz no se activaron por uno de estos
  motivos: el juego es de ese tipo, el sistema devolvió un error al consultar la salida o
  el parche no llegó al juego. La versión debug muestra el código del error del sistema.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.`: al
  pararlo (ver [Cómo pararlo](#cómo-pararlo)).
- Errores poco frecuentes: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el
  payload.` / `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- Un aviso que acaba en `No se aplica nada y se cierra.` / `Nothing is applied
  and it closes.`: ver
  [Si ps-patch-system ya está en marcha](#si-ps-patch-system-ya-está-en-marcha).
- Un aviso que empieza por `ps-patch-system se ha activado` / `ps-patch-system
  has started`: ver
  [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después).

Si algo no funciona, se debe cargar `120hz-force-debug.elf` en su lugar (no los dos a
la vez) y adjuntar el log al abrir un *issue*.

## Tabla de compatibilidad

La tabla recoge solo lo que se ha reportado en consolas reales. Para añadir un
resultado se puede utilizar el
**[formulario de reporte de compatibilidad](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)**
(juego e ID PPSA, firmware, versión del ELF y estabilidad).

| Juego | PPSA | Firmware | Versiones probadas | Resultado | Probado por |
|-------|------|----------|--------------------|-----------|-------------|
| Pragmata | PPSA02530 | 13.60 | v1.0.0, v1.6.2, v2.0.0 (debug), v2.1.0 (debug), v2.2.0 (debug), v2.2.2 (debug) | ✅ Funciona sin problemas, 120 Hz con VRR | [@dsancalm](https://github.com/dsancalm) |
| Crisis Core: Final Fantasy VII | PPSA07810 | 13.60 | v2.1.0 (debug), v2.2.0 (debug), v2.2.2 (debug) | ✅ Funciona sin problemas | [@dsancalm](https://github.com/dsancalm) |
| — | — | 14.10 | v2.2.0 (debug) | ✅ Funciona | [@EvilPanda666](https://github.com/EvilPanda666) |

## Compilar

**GitHub Actions** (`.github/workflows/build.yml`) compila el binario en cada *push*
y deja el ELF como *artifact*. Las versiones (`vX.Y.Z`) se publican como
*pre-release*, que el dueño del repositorio pasa a final, con `120hz-force.elf`,
`120hz-force-debug.elf`, `NOTICE`, `COPYING` y `THIRD-PARTY-NOTICES.md` adjuntos. El
CI calcula la versión y escribe el texto de la *release* y el changelog a partir de
las notas de `changes/`, cuyo formato se describe en `release.sh`.

Para compilar en local son necesarios:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo), indicado en
  `PS5_PAYLOAD_SDK`.
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew), indicado en
  `PS4_PAYLOAD_SDK`. Solo lo utiliza el generador de *shellcode*, ya que el payload
  es solo para PS5.
- `keystone` y `zydis` instalados (el generador enlaza `-lkeystone -lZydis`).

Una vez instalados, la compilación se realiza mediante los siguientes comandos:

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
# salida: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

También se puede utilizar `setup-local.sh`, que compila todo lo anterior con
versiones fijas dentro de `.local/` (ignorado por git), sin instalar nada fuera del
repositorio. Necesita git, curl, make, python3 y clang, y admite macOS arm64 y Linux
x86_64. El CI ejecuta el mismo script en Ubuntu 26.04, por lo que local y CI usan
las mismas versiones.

```bash
bash setup-local.sh
source .local/env.sh && bash build.sh
```

La variante se elige al configurar CMake. Por defecto se compila la normal, y con
`-DFORCE120HZ_DEBUG=ON` la de debug, con un directorio de compilación para cada una.
`host/shellcode_build.sh` genera el *shellcode* de ambas en
`host/generated/{release,debug}/`.

## Cómo pararlo

- Para pararlo se debe cerrar **`120hz-force.elf`** con un gestor de procesos que
  mande SIGTERM. El ps5-payload-manager actual lo hace: manda SIGTERM y, unos 1,5 s
  después, SIGKILL. Desde la v1.6.3, `120hz-force.elf` indica a `patch-server.elf`
  que pare y termina enseguida. El servidor acaba el parche que pudiera estar
  introduciendo en un juego que arranca, reanuda ese juego y después termina. La
  versión normal muestra `Detenido…` / `Stopped…` y, a partir de entonces, el
  parche de 120 Hz no se aplica a los juegos que se abran.
- No se debe cerrar `patch-server.elf` con SIGKILL mientras arranca un juego, como
  hacían versiones antiguas de ps5-payload-manager. Si está a mitad de parchearlo,
  puede quedarse colgado el juego o la consola entera. No es posible evitarlo,
  porque SIGKILL no se puede capturar. Cerrarlo con SIGTERM es igual de limpio que
  cerrar `120hz-force.elf`.
- Para quitarlo del todo es necesario reiniciar la consola, ya que el parche de
  `SceShellCore` permanece hasta entonces. Sin `patch-server.elf` ya no parchea
  ningún juego.

## Si ps-patch-system ya está en marcha

`120hz-force.elf` no convive con
[ps-patch-system](https://github.com/illusionyy/ps-patch-system), porque los dos
enganchan las mismas funciones de `SceShellCore` y de los juegos. Por este motivo,
al arrancar comprueba si está activo y, si lo está (o no puede descartarlo), muestra
una notificación y se cierra **sin tocar nada**. La notificación aparece en las dos
variantes (en la debug empieza por `120hz-force-debug.elf:`), en castellano o en
inglés (ver [Versiones](#versiones-normal-y-debug)), e indica qué se ha encontrado:

| Qué encuentra | Aviso (tras `120hz-force.elf: `), castellano / inglés |
|---|---|
| el proceso `patch-web.elf` (la web de ps-patch-system; 120hz-force no la usa) | el mismo aviso que en [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después), según su ajuste de 120 Hz (desde la v1.6) |
| un proceso `patch-server.elf` **sin** la marca propia de 120hz-force (un hilo llamado `120hz-force-srv` desde la v1.6.3, `ps5120hz-srv` de la v1.4 a la v1.6.2; si no se pueden leer los hilos, como en los firmwares 13.60 y 14.10, cuenta como marca que lo haya iniciado un `120hz-force.elf` que sigue en marcha) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf). No se aplica nada y se cierra.` / `ps-patch-system (or ps5120hz <= v1.2) is already running (process patch-server.elf). Nothing is applied and it closes.` |
| algo escuchando en el puerto **23900** (el de la web de ps-patch-system) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa. No se aplica nada y se cierra.` / `Port 23900 (ps-patch-system's web) is already in use: it may be ps-patch-system or another program. Nothing is applied and it closes.` |
| algo escuchando en el **23916** (su servidor) sin que haya un `patch-server.elf` | igual, con `El puerto 23916 (el del servidor de ps-patch-system)…` / `Port 23916 (ps-patch-system's server)…` |
| un `patch-server.elf` **con** la marca: 120hz-force ya se cargó en este arranque | `120hz-force ya se cargó desde que se encendió la consola (proceso patch-server.elf). Para cargarlo otra vez o actualizarlo, reinicia la PS5 y carga solo 120hz-force.elf. No se aplica nada y se cierra.` / `120hz-force was already loaded since the console was turned on (process patch-server.elf). To load it again or update it, reboot the PS5 and load only 120hz-force.elf. Nothing is applied and it closes.` |
| una de esas comprobaciones falla y no se puede saber | `No se pudo comprobar … No se aplica nada y se cierra.` / `Could not check … Nothing is applied and it closes.` |

Los puertos se comprueban por si ps-patch-system se ejecuta con otro nombre, por
ejemplo dentro de otro HEN que lo incluya. Como cualquier programa podría usarlos,
en ese caso el aviso solo indica que el puerto está ocupado.

La solución depende del aviso:

- Si menciona un puerto en uso o una comprobación que no se pudo realizar, se debe
  cerrar el programa que lo use, o reiniciar la consola y cargar solo
  `120hz-force.elf`.
- Si menciona ps-patch-system, hay dos opciones: usar los 120 Hz del propio
  ps-patch-system (la opción «Patch VideoOut for 120hz» de su web, **desactivada**
  por defecto), o reiniciar la consola y cargar solo `120hz-force.elf`.

Las versiones **hasta la v1.2** (entonces ps5120hz) no llevan la marca, por lo que
la v1.4 y las siguientes las toman por ps-patch-system. Si se cargó una de ellas en
la sesión actual, también es necesario reiniciar.

## Si ps-patch-system arranca después

Desde la v1.6, `120hz-force.elf` no termina tras lanzar sus procesos: queda vigilando
y comprueba cada 2 segundos si ha aparecido `patch-web.elf`. Si se carga
ps-patch-system con 120hz-force activo, ps-patch-system cierra nuestro servidor, que
se llama igual que el suyo, y vuelve a parchear `SceShellCore`. En ese caso
120hz-force **se desactiva** y muestra un aviso.

El aviso depende de la opción «Patch VideoOut for 120hz» de su web, que se lee de
`/data/user/patches/!_settings.xml` sin modificar nunca el fichero. Si el fichero
falta, está roto o no tiene la opción, cuenta como desactivada, igual que para
ps-patch-system:

| Su opción de 120 Hz | Aviso (tras `120hz-force.elf: `), castellano / inglés |
|---|---|
| desactivada | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` / `ps-patch-system has started. 120hz-force turns itself off for safety. If you want 120 Hz, turn it on in ps-patch-system (setting "Patch VideoOut for 120hz").` |
| activada | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` / `ps-patch-system has started and already forces 120 Hz. 120hz-force turns itself off so as not to interfere.` |

Después comprueba que nuestro servidor ya no está. Si sigue vivo y lleva nuestra
marca, lo cierra para que ps-patch-system pueda usar su puerto (desde la v1.6.3 con
SIGTERM, y con SIGKILL solo si sigue vivo 5 s después). No modifica nada de
ps-patch-system ni de los juegos abiertos.

Si se carga 120hz-force otra vez, el vigilante nuevo sustituye al anterior. Para ello
se anota en `/data/user/patch_backup/120hz-force-watch.pid`. Si ese fichero no se
puede escribir, siguen los dos y el aviso podría mostrarse dos veces.

## Limitaciones

- Se ha probado en hardware real solo en los casos de la *Tabla de compatibilidad*.
  El resto de combinaciones de juego y firmware no están verificadas.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor y
  del firmware.
- No incluye exploit, por lo que requiere una PS5 que ya tenga jailbreak.
- Si el sistema no permite alguna de las comprobaciones de ps-patch-system (listar
  procesos, leer los hilos de un proceso o probar un puerto), 120hz-force se cierra
  sin tocar nada por precaución. La versión debug anota el código de error en su
  log.
- La detección de ps-patch-system se basa en sus procesos y puertos. Si su servidor
  ya no está en marcha pero dejó `SceShellCore` parcheado, el lanzador no lo ve. En
  ese caso `patch.elf` encuentra el hook, no parchea nada y pide reiniciar
  (`SceShellCore ya está parcheado…` / `SceShellCore is already patched…`).
- (v1.6) Si ps-patch-system no consigue cerrar nuestro servidor, lo cierra
  120hz-force. Desde la v1.6.3 el servidor recibe primero SIGTERM y acaba el parche
  en curso, y solo recibe SIGKILL si sigue vivo 5 s después. Si ese SIGKILL coincide
  con el momento en que el servidor está parcheando un juego que arranca, ese juego
  podría quedarse parado, y habría que cerrarlo y volver a abrirlo. ps-patch-system
  tiene el mismo riesgo al cerrarlo.
- No es posible hacer seguro un SIGKILL a `patch-server.elf` mientras parchea un
  juego (ver [Cómo pararlo](#cómo-pararlo)).

## Cambios por versión

Los cambios de cada versión se pueden consultar en [CHANGELOG.md](CHANGELOG.md) y en
las [releases](https://github.com/dsancalm/ps5-force-120hz/releases).

## Créditos

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system):
  fuente original del parche de 120 Hz. Este proyecto es una reducción suya.
- [onionHEN](https://github.com/aydencharles/onionHEN): popularizó la opción de
  120 Hz forzados y acredita a ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom): ps5-payload-sdk, elfldr y la
  implementación de `sigqueue`.
- [idlesauce](https://github.com/idlesauce): truco de escritura de memoria `proc_rw`
  en firmwares 8.20+.
- [windystrife / ps5-vicefx](https://github.com/windystrife/ps5-vicefx): idea de ir
  directamente al hueco de la importación (v2.0.0; no se usa código suyo).
- [pugixml](https://github.com/zeux/pugixml) (MIT): lectura del ajuste de
  ps-patch-system (v1.6).

## Licencia

El código fuente se distribuye con licencia [Apache-2.0](LICENSE), igual que el
proyecto del que deriva, salvo `shared/sigqueue.c`/`.h` y el submódulo
[elfldr](https://github.com/ps5-payload-dev/elfldr), que son GPLv3.

Los ELF compilados (`120hz-force.elf` y `120hz-force-debug.elf`) incluyen ese código
GPLv3 y el código de arranque y la libc de
[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk), también GPLv3, por lo que
se distribuyen bajo la [GPLv3](COPYING). Su código fuente completo es este
repositorio con sus submódulos, más ese SDK en el commit fijado en `setup-local.sh`.

La atribución se puede consultar en [`NOTICE`](NOTICE), y la versión y la licencia de
cada componente de terceros en [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).
