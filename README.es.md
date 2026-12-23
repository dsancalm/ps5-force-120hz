<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset=".github/assets/banner-static.svg">
  <img src=".github/assets/banner.svg" alt="Banner de ps5-force-120hz: una consola manda un pulso a una tele partida entre 60 y 120, y se enciende el 120" width="100%">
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

Necesitas:

- Una PS5 que **ya tenga jailbreak**, con tu `kstuff` de siempre. Hasta el firmware
  13.60: en uno posterior el parche no se puede aplicar. Lo que se ha probado de
  verdad está en la [tabla de compatibilidad](#tabla-de-compatibilidad).
- Un televisor que admita 120 Hz.
- Una forma de cargar ficheros ELF (ver [Uso](#uso)).

No se instala nada en la consola ni hay nada que configurar: descarga el fichero de
la [última versión](https://github.com/dsancalm/ps5-force-120hz/releases/latest) y
cárgalo en cada arranque. Cada versión publica **dos ELFs** con el mismo parche de
120 Hz; solo cambia lo que te cuentan:

| Archivo | Para quién | Notificaciones en pantalla | Fichero de log |
|---------|------------|----------------------------|----------------|
| **`120hz-force.elf`** | Uso normal (recomendado) | Pocas y sencillas | No escribe ninguno |
| `120hz-force-debug.elf` | Diagnosticar problemas | Mensajes técnicos detallados | `/data/user/patch_backup/120hz-force.log` |

## Uso

1. Ejecuta tu exploit de kernel y carga tu `kstuff` como de costumbre.
2. Carga `120hz-force.elf` (o `120hz-force-debug.elf` para diagnosticar) como
   prefieras; valen las dos vías:
   - envíalo a un `elfldr` escuchando en el puerto **9021**
     ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)), o
   - lánzalo con [ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager).
3. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

Con la versión normal, al cargarla debería salir `Activo. 120 Hz forzado en los
juegos de PS5.`, y `120Hz activado en este juego.` cuando un juego llega a 120 Hz.
Todos los mensajes están explicados en [Avisos en pantalla](docs/notifications.es.md).

Cárgalo **una sola vez por arranque**. Para actualizarlo (también desde ps5120hz, el
nombre anterior) o cargarlo otra vez, reinicia la PS5 y carga solo el
`120hz-force.elf` nuevo.

Después quedan en marcha `120hz-force.elf` y `patch-server.elf`, y es
[normal](docs/how-it-works.es.md#procesos-que-quedan-en-marcha).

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

## Si algo no funciona

1. Busca el mensaje que te ha salido en [Avisos en pantalla](docs/notifications.es.md).
2. Si usas ps-patch-system, o un HEN que lo incluya, carga solo uno de los dos:
   [no conviven](docs/ps-patch-system.es.md).
3. Reinicia, carga `120hz-force-debug.elf` en su lugar (no los dos a la vez) y abre
   un [*issue*](https://github.com/dsancalm/ps5-force-120hz/issues) con su log,
   `/data/user/patch_backup/120hz-force.log`.

Si es un problema de seguridad, ver [SECURITY.md](SECURITY.md#español).

## Tabla de compatibilidad

Solo lo que se ha reportado en consolas reales. Si lo pruebas, cuenta tu
resultado con el **[formulario de reporte de compatibilidad](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml)** (juego e ID
PPSA, firmware, versión del ELF y estabilidad) para añadirlo.

| Juego | PPSA | Firmware | Versiones probadas | Resultado | Probado por |
|-------|------|----------|--------------------|-----------|-------------|
| Pragmata | — | 13.60 | v1.0.0, v1.6.2 | ✅ Funciona sin problemas | [@dsancalm](https://github.com/dsancalm) |
| — | PPSA02530 | — | v2.0.0 (debug) | ✅ 120 Hz con VRR | [@dsancalm](https://github.com/dsancalm) |

## Limitaciones

- Probado en hardware real solo en los casos de la *Tabla de compatibilidad*;
  el resto de combinaciones de juego y firmware no están verificadas.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor
  y del firmware.
- No incluye exploit: requiere una PS5 ya con jailbreak.
- Un SIGKILL a `patch-server.elf` mientras parchea un juego no se puede hacer
  seguro; ver [Cómo pararlo](#cómo-pararlo).
- No convive con ps-patch-system: lo detecta y se desactiva (ver
  [sus límites](docs/ps-patch-system.es.md#límites-de-la-detección)).
- Los juegos de PS4 [no se tocan](docs/how-it-works.es.md#juegos-de-ps4-no-se-tocan).

## Documentación

| Documento | Qué cuenta |
|-----------|------------|
| [Cómo funciona](docs/how-it-works.es.md) | Los dos parches, los procesos y ficheros, los juegos de PS4 |
| [Avisos en pantalla](docs/notifications.es.md) | Todos los mensajes que salen |
| [ps-patch-system](docs/ps-patch-system.es.md) | Qué pasa si se cargan los dos |
| [CONTRIBUTING.md](CONTRIBUTING.md#español) | Reportar, compilar, tests y *pull requests* |
| [CHANGELOG.md](CHANGELOG.md#español) | Cambios por versión |
| [SECURITY.md](SECURITY.md#español) | Avisar de una vulnerabilidad |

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
