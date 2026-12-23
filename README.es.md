<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset=".github/assets/banner-light.svg">
  <img src=".github/assets/banner-static.svg" alt="Banner de ps5-force-120hz: una onda lenta que dobla su frecuencia" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/logo-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset=".github/assets/logo-light.svg">
  <img src=".github/assets/logo-light.svg" alt="Logo de ps5-force-120hz: un ciclo lento de una onda seguido de dos rápidos" width="124">
</picture>

# ps5-force-120hz

**🌐 [English](README.md) · Español**

Payload ELF que **fuerza la salida a 120 Hz en los juegos** en una PS5 con jailbreak.

[![Estado de la compilación](https://img.shields.io/github/actions/workflow/status/dsancalm/ps5-force-120hz/build.yml?branch=main)](https://github.com/dsancalm/ps5-force-120hz/actions/workflows/build.yml)
[![Última versión](https://img.shields.io/github/v/release/dsancalm/ps5-force-120hz)](https://github.com/dsancalm/ps5-force-120hz/releases/latest)
[![Licencia del código fuente](https://img.shields.io/github/license/dsancalm/ps5-force-120hz)](LICENSE)
[![Descargas totales](https://img.shields.io/github/downloads/dsancalm/ps5-force-120hz/total)](https://github.com/dsancalm/ps5-force-120hz/releases)

Al cargarlo, aplica el parche de 120 Hz y nada más: no trae toolbox, ni servidor
web, ni instalador de paquetes, ni parches XML, ni bloqueo de actualizaciones.

Es un *fork reducido* de [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se ha extraído exclusivamente la funcionalidad de 120 Hz.
Esta es la misma técnica que [onionHEN](https://github.com/aydencharles/onionHEN)
acredita a ese proyecto para su opción de «Forced 120Hz».

> ⚠️ Solo para consolas que **ya tienen jailbreak**. Este payload **no** incluye
> ningún exploit de kernel: necesitas cargarlo con tu cadena de exploit habitual.

## Instalación

No se instala nada en la consola. Descarga **`120hz-force.elf`** de la
[última versión](https://github.com/dsancalm/ps5-force-120hz/releases/latest) y
cárgalo en cada arranque, como se explica abajo. `120hz-force-debug.elf` es solo
para diagnosticar problemas (ver [Versiones](#versiones-normal-y-debug)).

## Uso

1. Ejecuta tu exploit de kernel y carga tu `kstuff` como de costumbre.
2. Carga `120hz-force.elf` (o `120hz-force-debug.elf` para diagnosticar) como
   prefieras; valen las dos vías:
   - envíalo a un `elfldr` escuchando en el puerto **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)), o
   - lánzalo con [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

Después quedan dos procesos en marcha, y es normal: `120hz-force.elf` (el
vigilante, ver [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después);
se llama así también en la versión debug) y `patch-server.elf` (el servidor
residente que mete el parche en cada juego). `patch.elf` parchea
`SceShellCore` y termina enseguida. Una lista de procesos como la de
ps5-payload-manager muestra esos dos.

Cárgalo una sola vez por arranque. Para actualizarlo (también desde ps5120hz,
el nombre anterior) o cargarlo otra vez, reinicia la PS5 y carga solo el
`120hz-force.elf` nuevo: el parche de `SceShellCore` de la carga anterior sigue
ahí hasta reiniciar. Si `120hz-force.elf` encuentra su propio servidor en marcha
(marca `120hz-force-srv`, o `ps5120hz-srv` de la v1.4 a la v1.6.2), no toca nada
y avisa con `120hz-force ya se cargó desde que se encendió la consola…` /
`120hz-force was already loaded since the console was turned on…`. Si el
servidor ya no está pero `SceShellCore` sigue parcheado, `patch.elf` avisa con
`SceShellCore ya está parcheado por una carga anterior…` /
`SceShellCore is already patched by an earlier load…` en lugar del aviso de
siempre. Los dos piden reiniciar.

Las notificaciones de la versión normal empiezan todas por `120hz-force.elf:`. En
la debug, las del payload residente empiezan por `120hz-force-debug.elf:` y las
técnicas que aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo,
porque vienen del código inyectado. Solo la versión debug escribe el registro
de eventos en `/data/user/patch_backup/120hz-force.log`. En esa carpeta ambas
versiones guardan una pequeña caché de offsets parcheados (heredado del
proyecto original) para acelerar relanzamientos; no es un log.

## Cómo funciona

El forzado de 120 Hz son dos parches que trabajan juntos, exactamente como en el
proyecto original:

1. **Desbloqueo del atributo HFR en `SceShellCore`.**
   Se instala un hook sobre `GetAppInfo` que, por cada juego de PS5 que se lanza, activa
   los bits `kHFR` y `kVRR` de sus atributos de aplicación. Así el sistema acepta
   alta tasa de refresco / VRR para ese título.

2. **Reconfiguración de la salida de vídeo dentro del juego.**
   `SceShellCore` avisa al payload residente cada vez que arranca un juego. El
   payload inyecta en el proceso del juego un hook sobre `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` que llama a `sceVideoOutConfigureOutput` con el
   modo de 120 Hz cuando el televisor lo soporta
   (`sceVideoOutIsOutputSupported`).

   Desde la v2.0.0 el payload encuentra dónde llama el juego a esas funciones en
   la tabla de importaciones de cada uno de sus módulos, en vez de recorrer toda
   la memoria del juego con él parado, que en un juego grande era muy lento. Solo
   escribe donde la tabla y el contenido actual coinciden; si una tabla no se
   puede leer, o lo que señala no se puede enganchar, usa una vez la búsqueda
   anterior. La versión debug apunta en su log cuánto estuvo parado cada juego
   (`stopped for … ms`). En una PS5 con la v2.0.0, el juego PPSA02530 salió a
   120 Hz y estuvo parado 11 ms al arrancar y de 1 a 5 ms en cada carga de un
   módulo; otros firmwares están sin probar.

El payload desplegable (`120hz-force.elf`) es un *bundle*: al ejecutarse,
lanza mediante el elfldr de Prospero sus dos componentes internos:

- `patch-server.elf` — residente; escucha solo en loopback (`127.0.0.1:23916`),
  recibe los avisos e inyecta el parche de vídeo (también en los PRX que el
  juego cargue más tarde).
- `patch.elf` — se ejecuta una vez; parchea `SceShellCore` (hooks de atributo HFR
  y de aviso de nuevos procesos).

Después, `120hz-force.elf` se queda vigilando por si arranca ps-patch-system
(desde la v1.6, ver [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después)).

## Juegos de PS4: no se tocan

Desde la v1.5, si el juego que se lanza es de **PS4**, 120hz-force **no hace nada**
con él: no activa `kHFR`/`kVRR` en sus atributos ni inyecta el parche de
`sceVideoOut`. El juego arranca exactamente como sin el payload.

Se distingue por el prefijo del *title ID*: `CUSA`, `PCJS`, `PLJM` y `PLJS`
(según la [wiki de PS4](https://www.psdevwiki.com/ps4/Game_ID)), más `PCAS`,
`PLAS`, `PCKS` y `PLKS` (prefijos de PS4 de Asia/Corea que esa página no
recoge; no verificados). Ninguno coincide con los de PS5 (`PPSA`, `ECAS`,
`ELAS`, `ELJM`, según la [wiki de PS5](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)).
Como consecuencia, el caso especial heredado para la colección de Uncharted de
PS4 ya no se aplica. Un juego de PS4 con un title ID fuera de esa lista (por
ejemplo, homebrew o fPKG con un ID inventado) no se reconoce como PS4 y se trata
como un juego de PS5.

Desde la v1.6.1, las apps del sistema (title ID `NPXS`) tampoco reciben el
parche de `sceVideoOut` ni el aviso de 120 Hz.

## Versiones: normal y debug

Cada versión publica **dos ELFs** con el mismo parche de 120 Hz; solo cambia lo
que te cuentan:

| Archivo | Para quién | Notificaciones en pantalla | Fichero de log |
|---------|------------|----------------------------|----------------|
| **`120hz-force.elf`** | Uso normal (recomendado) | Pocas y sencillas | No escribe ninguno |
| `120hz-force-debug.elf` | Diagnosticar problemas | Mensajes técnicos detallados | `/data/user/patch_backup/120hz-force.log` |

Desde la v1.6.3, los mensajes de `120hz-force.elf` salen en el idioma de la
consola si es español (de España o de Latinoamérica) y en inglés si es
cualquier otro. Los que salen dentro de un juego toman el idioma que tenía la
consola cuando se metió el parche (al cargarlo, en el de «Sin respuesta»). Los
mensajes, en castellano / inglés:

- `Activo. 120 Hz forzado en los juegos de PS5.` / `Active. 120 Hz forced in
  PS5 games.` — al cargarlo, si el parche se instaló bien.
- `No se pudo activar (¿firmware no compatible?).` / `Could not be activated
  (unsupported firmware?).` — si no se pudo parchear el sistema.
- Al arrancar cada juego, una sola vez: `120Hz activado en este juego.` /
  `120Hz on in this game.`
- `120Hz desactivado al cerrar el juego.` / `120Hz off: the game was closed.` —
  unos segundos (normalmente menos de 5) después de cerrar un juego que tenía los
  120 Hz activos (desde la v1.6.4). 120hz-force no deshace nada: la consola deja
  los 120 Hz por sí sola al cerrarse el juego; este aviso solo te lo dice. No
  sale si en ese juego no llegaron a activarse los 120 Hz, si el juego se cierra
  a los pocos segundos (unos 5) de activarlos, o si se paró o se volvió a cargar
  120hz-force con el juego abierto. Sin probar: un juego que se reinicia en un
  proceso nuevo podría mostrarlo aunque siga abierto.
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` / `Could not turn on 120Hz: the system does
  not allow it now in this game (check TV, cable and video settings).` — una
  sola vez por juego, cuando el juego registra sus buffers de vídeo
  (`sceVideoOutRegisterBuffers`), los 120 Hz siguen sin activarse y el sistema
  responde que esa salida de vídeo no los admite. Si más tarde se activan, sale
  también el aviso de «120Hz activado». Si no sale ninguno de los dos, no se
  pudo activar por otro motivo (un error del sistema al consultarlo o al
  aplicarlo); la versión debug muestra el motivo.
- `Detenido. El parche de 120 Hz ya no se aplicará a los juegos que abras.` /
  `Stopped. The 120 Hz patch will no longer be applied to games you open.` — al
  pararlo, ver [Cómo pararlo](#cómo-pararlo).
- Errores raros: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.` /
  `No response, 120Hz not applied. Load the payload again.`,
  `El juego no se pudo reanudar y se ha cerrado.` / `The game could not be
  resumed and was closed.`, `Error interno, el payload se ha detenido.` /
  `Internal error, the payload has stopped.`
- Un aviso que acaba en `No se aplica nada y se cierra.` / `Nothing is applied
  and it closes.` — ver
  [Si ps-patch-system ya está en marcha](#si-ps-patch-system-ya-está-en-marcha).
- Un aviso que empieza por `ps-patch-system se ha activado` / `ps-patch-system
  has started` — ver
  [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después).

Si algo no funciona, carga `120hz-force-debug.elf` en su lugar (no los dos a la
vez) y adjunta el log al abrir un *issue*.

## Tabla de compatibilidad

Solo lo que se ha reportado en consolas reales. Si lo pruebas, cuenta tu
resultado con el **[formulario de reporte de compatibilidad](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)** (juego e ID
PPSA, firmware, versión del ELF y estabilidad) para añadirlo.

| Juego | PPSA | Firmware | Versiones probadas | Resultado | Probado por |
|-------|------|----------|--------------------|-----------|-------------|
| Pragmata | — | 13.60 | v1.0.0, v1.6.2 | ✅ Funciona sin problemas | [@dsancalm](https://github.com/dsancalm) |
| — | PPSA02530 | — | v2.0.0 (debug) | ✅ 120 Hz con VRR | [@dsancalm](https://github.com/dsancalm) |

## Compilar

El binario lo compila automáticamente **GitHub Actions**
(`.github/workflows/build.yml`) en cada *push*; el ELF queda como *artifact*.
Las versiones (`vX.Y.Z`) salen como *release* en borrador, que publica el dueño del
repositorio, con `120hz-force.elf`, `120hz-force-debug.elf`, `NOTICE`, `COPYING` y
`THIRD-PARTY-NOTICES.md` adjuntos. El CI calcula la versión y escribe el texto de
la *release* y el changelog a partir de las notas de `changes/` (formato en
`release.sh`).

Para compilar en local necesitas:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (solo lo usa el generador de *shellcode*; el payload es solo PS5)
- `keystone` y `zydis` instalados (el generador enlaza `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
# salida: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

O deja que `setup-local.sh` compile todo eso dentro de `.local/` (ignorado por
git, sin instalar nada fuera del repositorio) con versiones fijas. Necesita git,
curl, make, python3 y clang. Sistemas admitidos: macOS arm64 y Linux x86_64. El CI
ejecuta el mismo script en Ubuntu 26.04, así que local y CI usan las mismas
versiones.

```bash
bash setup-local.sh
source .local/env.sh && bash build.sh
```

La variante se elige al configurar CMake: por defecto se compila la normal, y
con `-DFORCE120HZ_DEBUG=ON` la de debug (usa un directorio de compilación para
cada una). `host/shellcode_build.sh` genera el *shellcode* de ambas en
`host/generated/{release,debug}/`.

## Cómo pararlo

- Cierra **`120hz-force.elf`** con un gestor de procesos que mande SIGTERM (el
  ps5-payload-manager actual lo hace: SIGTERM y, unos 1,5 s después, SIGKILL).
  Desde la v1.6.3 le dice a `patch-server.elf` que pare y termina enseguida; el
  servidor acaba el parche que pudiera estar metiendo en un juego que arranca
  (y reanuda ese juego) y después termina. La versión normal muestra
  `Detenido…` / `Stopped…`; a partir de entonces el parche de 120 Hz no se
  aplica a los juegos que abras.
- No cierres `patch-server.elf` con SIGKILL (lo hacían versiones antiguas de
  ps5-payload-manager) mientras arranca un juego: si está a mitad de parchearlo,
  el juego puede quedarse colgado, o la consola entera. Esto no se puede
  evitar, porque SIGKILL no se puede capturar. Cerrarlo con SIGTERM es igual
  de limpio que cerrar `120hz-force.elf`.
- Para quitarlo del todo, reinicia la consola: el parche de `SceShellCore` se
  queda hasta entonces. Sin `patch-server.elf` ya no parchea ningún juego.

## Si ps-patch-system ya está en marcha

`120hz-force.elf` no convive con
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): los dos
enganchan las mismas funciones de `SceShellCore` y de los juegos. Por eso, al arrancar,
`120hz-force.elf` comprueba si está activo y, si lo está (o no puede descartarlo),
muestra una notificación y se cierra **sin tocar nada**. Sale en las dos
variantes (en la debug empieza por `120hz-force-debug.elf:`), en castellano o
en inglés (ver [Versiones](#versiones-normal-y-debug)), y dice qué ha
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

## Limitaciones

- Probado en hardware real solo en los casos de la *Tabla de compatibilidad*;
  el resto de combinaciones de juego y firmware no están verificadas.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor
  y del firmware.
- No incluye exploit: requiere una PS5 ya con jailbreak.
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
- Un SIGKILL a `patch-server.elf` mientras parchea un juego no se puede hacer
  seguro; ver [Cómo pararlo](#cómo-pararlo).

## Cambios por versión

Ver [CHANGELOG.md](CHANGELOG.md) y las [releases](https://github.com/dsancalm/ps5-force-120hz/releases).

## Créditos

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  fuente original del parche de 120 Hz; este proyecto es una reducción suya.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularizó la opción de
  120 Hz forzados y acredita a ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr y la
  implementación de `sigqueue`.
- [idlesauce](https://github.com/idlesauce) — truco de escritura de memoria
  `proc_rw` en firmwares 8.20+.
- [windystrife / ps5-vicefx](https://github.com/windystrife/ps5-vicefx) — la idea
  de ir directo al hueco de la importación (v2.0.0; no se usa código suyo).
- [pugixml](https://github.com/zeux/pugixml) (MIT) — lectura del ajuste de
  ps-patch-system (v1.6).

## Licencia

El código fuente es [Apache-2.0](LICENSE), igual que el proyecto del que
deriva, salvo `shared/sigqueue.c`/`.h` y el submódulo
[elfldr](https://github.com/ps5-payload-dev/elfldr), que son GPLv3. Los ELF
compilados (`120hz-force.elf` y `120hz-force-debug.elf`) llevan ese código GPLv3 y
el código de arranque y la libc de [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk),
también GPLv3, así que se distribuyen bajo la [GPLv3](COPYING); su código fuente
completo es este repositorio con sus submódulos, más ese SDK en el commit fijado
en `setup-local.sh`. Consulta [`NOTICE`](NOTICE) para la atribución y
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) para la versión y la licencia
de cada componente de terceros.

