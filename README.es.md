# ps5-force-120hz

**🌐 [English](README.md) · Español**

Payload ELF independiente para **PS5 con jailbreak** cuyo único propósito es
**forzar la salida a 120 Hz en los juegos**. Al cargarlo, aplica el parche de
120 Hz y nada más: no trae toolbox, ni servidor web, ni instalador de paquetes,
ni parches XML, ni bloqueo de actualizaciones.

Es un *fork reducido* de [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se ha extraído exclusivamente la funcionalidad de 120 Hz.
Esta es la misma técnica que [onionHEN](https://github.com/aydencharles/onionHEN)
acredita a ese proyecto para su opción de «Forced 120Hz».

> ⚠️ Solo para consolas que **ya tienen jailbreak**. Este payload **no** incluye
> ningún exploit de kernel: necesitas cargarlo con tu cadena de exploit habitual.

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

El payload desplegable (`120hz-force.elf`) es un *bundle*: al ejecutarse,
lanza mediante el elfldr de Prospero sus dos componentes internos:

- `patch-server.elf` — residente; recibe los avisos e inyecta el parche de vídeo.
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

Mensajes que puede mostrar `120hz-force.elf` (en castellano):

- `Activo. 120Hz forzado en los juegos compatibles.` — al cargarlo, si el
  parche se instaló bien.
- `No se pudo activar (¿firmware no compatible?).` — si no se pudo parchear el
  sistema.
- Al arrancar cada juego, una sola vez: `120Hz activado en este juego.`
- `No se pudo activar 120Hz: el sistema no lo admite ahora en este juego (revisa
  TV, cable y ajustes de video).` — una sola vez por juego, cuando el juego
  registra sus buffers de vídeo (`sceVideoOutRegisterBuffers`), los 120 Hz siguen
  sin activarse y el sistema responde que esa salida de vídeo no los admite. Si
  más tarde se activan, sale también `120Hz activado en este juego.` Si no sale
  ninguno de los dos, no se pudo activar por otro motivo (un error del sistema al
  consultarlo o al aplicarlo); la versión debug muestra el motivo.
- Errores raros: `Sin respuesta, 120Hz no aplicado. Vuelve a cargar el payload.`,
  `El juego no se pudo reanudar y se ha cerrado.`, `Error interno, el payload se
  ha detenido.`
- Un aviso que acaba en `No se aplica nada y se cierra.` — ver
  [Si ps-patch-system ya está en marcha](#si-ps-patch-system-ya-está-en-marcha).
- Un aviso que empieza por `ps-patch-system se ha activado` — ver
  [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después).

Si algo no funciona, carga `120hz-force-debug.elf` en su lugar (no los dos a la
vez) y adjunta el log al abrir un *issue*.

## Firmwares soportados

Heredados de ps-patch-system:

- **PS5 3.00 – 12.70**: confirmados por el proyecto original.

El código incluye además offsets para firmwares más nuevos (13.xx). Se ha
probado con éxito en **13.60** (ver la tabla de compatibilidad); el resto de
firmwares 13.xx no están confirmados todavía.

## Tabla de compatibilidad

Resultados en consolas reales. Si lo pruebas, abre un *issue* o un *pull
request* con tu resultado para añadirlo.

| Juego | Firmware | Resultado | Probado por |
|-------|----------|-----------|-------------|
| Pragmata | 13.60 | ✅ Funciona | [@dsancalm](https://github.com/dsancalm) |

## Compilar

El binario lo compila automáticamente **GitHub Actions**
(`.github/workflows/build.yml`) en cada *push*; el ELF queda como *artifact*.
Las versiones (`vX.Y.Z`) se publican como *release* con `120hz-force.elf` y
`120hz-force-debug.elf` adjuntos.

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

## Uso

1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto
   **9021** ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía `120hz-force.elf` al loader (o `120hz-force-debug.elf` para diagnosticar).
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

Las notificaciones de la versión normal empiezan todas por `120hz-force.elf:`. En
la debug, las del payload residente empiezan por `120hz-force-debug.elf:` y las
técnicas que aparecen dentro del juego (`sceVideoOut…`) salen sin prefijo,
porque vienen del código inyectado. Solo la versión debug escribe el registro
de eventos en `/data/user/patch_backup/120hz-force.log`. En esa carpeta ambas
versiones guardan una pequeña caché de offsets parcheados (heredado del
proyecto original) para acelerar relanzamientos; no es un log.

## Si ps-patch-system ya está en marcha

`120hz-force.elf` no convive con
[ps-patch-system](https://github.com/illusionyy/ps-patch-system): los dos
enganchan las mismas funciones de `SceShellCore` y de los juegos. Por eso, al arrancar,
`120hz-force.elf` comprueba si está activo y, si lo está (o no puede descartarlo),
muestra una notificación y se cierra **sin tocar nada**. Sale en las dos
variantes (en la debug empieza por `120hz-force-debug.elf:`) y dice qué ha
encontrado:

| Qué encuentra | Aviso (tras `120hz-force.elf: `) |
|---|---|
| el proceso `patch-web.elf` (la web de ps-patch-system; 120hz-force no la usa) | el mismo aviso que en [Si ps-patch-system arranca después](#si-ps-patch-system-arranca-después), según su ajuste de 120 Hz (desde la v1.6) |
| un proceso `patch-server.elf` **sin** la marca propia de 120hz-force (un hilo llamado `120hz-force-srv` desde la v1.6.3, `ps5120hz-srv` de la v1.4 a la v1.6.2) | `ps-patch-system (o ps5120hz <= v1.2) ya está activo (proceso patch-server.elf). No se aplica nada y se cierra.` |
| algo escuchando en el puerto **23900** (el de la web de ps-patch-system) | `El puerto 23900 (el de la web de ps-patch-system) ya está en uso: puede ser ps-patch-system u otro programa. No se aplica nada y se cierra.` |
| algo escuchando en el **23916** (su servidor) sin que haya un `patch-server.elf` | igual, con `El puerto 23916 (el del servidor de ps-patch-system)…` |
| una de esas comprobaciones falla y no se puede saber | `No se pudo comprobar … No se aplica nada y se cierra.` |

Los puertos se miran por si ps-patch-system corre con otro nombre, por ejemplo
dentro de otro HEN que lo incluya; como cualquier programa podría usarlos, en
ese caso el aviso solo dice que el puerto está ocupado.

Si el aviso habla de un puerto en uso o de que no se pudo comprobar, cierra el
programa que lo use o reinicia la consola y carga solo `120hz-force.elf`. Si habla
de ps-patch-system, tienes dos opciones: usar el 120 Hz del propio
ps-patch-system (la opción «Patch VideoOut for 120hz» de su web, que viene
**desactivada** por defecto), o reiniciar la consola y cargar solo
`120hz-force.elf`. Ten en cuenta que las versiones **hasta la v1.2** (entonces ps5120hz)
no llevan la marca, así que si cargaste una de ellas en esta sesión, la v1.4
la toma por ps-patch-system: reinicia también en ese caso.

## Si ps-patch-system arranca después

Desde la v1.6, `120hz-force.elf` no termina tras lanzar sus procesos: se queda
vigilando y cada 2 segundos mira si ha aparecido `patch-web.elf`. Si cargas
ps-patch-system con 120hz-force activo, ps-patch-system cierra nuestro servidor
(se llama igual que el suyo) y vuelve a parchear `SceShellCore`, así que
120hz-force **se desactiva** y te avisa. El aviso depende de la opción «Patch
VideoOut for 120hz» de su web, que se lee de `/data/user/patches/!_settings.xml`
(solo lectura; si el fichero falta, está roto o no tiene la opción, cuenta como
desactivada, igual que para ps-patch-system):

| Su opción de 120 Hz | Aviso (tras `120hz-force.elf: `) |
|---|---|
| desactivada | `ps-patch-system se ha activado. 120hz-force se desactiva por seguridad. Si quieres 120 Hz, actívalos en ps-patch-system (ajuste «Patch VideoOut for 120hz»).` |
| activada | `ps-patch-system se ha activado y ya fuerza los 120 Hz. 120hz-force se desactiva para no interferir.` |

Después comprueba que nuestro servidor ya no está; si siguiera vivo y lleva
nuestra marca, lo cierra para que ps-patch-system pueda usar su puerto. No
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
  (leer los hilos de un proceso o probar un puerto), 120hz-force se cierra sin tocar
  nada por precaución; la versión debug deja el código de error en su log.
- La detección de ps-patch-system se basa en sus procesos y puertos. Si su
  servidor ya no está en marcha pero dejó `SceShellCore` parcheado, no se
  detecta; en ese caso reinicia antes de cargar 120hz-force.
- (v1.6) Si ps-patch-system no consiguiera cerrar nuestro servidor, 120hz-force lo
  cierra. Si eso coincide con el momento en que el servidor está parcheando un
  juego que arranca, ese juego podría quedarse parado: ciérralo y vuelve a
  abrirlo. ps-patch-system tiene el mismo riesgo al cerrarlo.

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
- [pugixml](https://github.com/zeux/pugixml) (MIT) — lectura del ajuste de
  ps-patch-system (v1.6).

## Licencia

El código fuente es [Apache-2.0](LICENSE), igual que el proyecto del que
deriva, salvo `shared/sigqueue.c`/`.h` y el submódulo
[elfldr](https://github.com/ps5-payload-dev/elfldr), que son GPLv3. Los ELF
compilados (`120hz-force.elf` y `120hz-force-debug.elf`) llevan ese código GPLv3, así
que se distribuyen bajo la [GPLv3](COPYING); su código fuente completo es este
repositorio con sus submódulos. Consulta [`NOTICE`](NOTICE) para la atribución.

