# CLAUDE.md

Guía para trabajar en este repositorio con Claude Code.

## Qué es

`ps5-force-120hz` genera un payload ELF para PS5 con jailbreak que solo fuerza la
salida a 120 Hz en los juegos de PS5. Es un fork mínimo de
[illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se quitó todo lo que no es el camino de 120 Hz.

Se deben mantener la licencia Apache-2.0 y los créditos de `LICENSE` y `NOTICE`, con
esta excepción: `shared/sigqueue.*`, el elfldr y el arranque y la libc del SDK de PS5
son GPLv3 y van enlazados en el ELF. Por este motivo los ELF compilados se distribuyen
bajo GPLv3 (`COPYING`, que se publica con cada release) y no pueden pasar a otra
licencia. `shared/sigqueue.c` se modificó en 2026 para `ps5-force-120hz`, y se debe
mantener el aviso fechado GPLv3 §5(a) de su cabecera. Si se añade más código GPL, se
debe reflejar en `NOTICE` y en los dos README.

El 120 Hz se consigue mediante dos parches que trabajan juntos:

1. Hook de `GetAppInfo` en `SceShellCore` que activa los bits HFR y VRR del
   atributo de cada juego de PS5.
2. Hook de `sceVideoOutOpen` / `sceVideoOutRegisterBuffers` dentro del proceso del
   juego, que llama a `sceVideoOutConfigureOutput` con el modo de 120 Hz si la
   salida lo admite.

Los juegos de PS4 se ignoran (`shared/ps4_title.h`).

## Estructura

- `120hz-force/`: lanzador desplegable (`120hz-force.elf`). Lanza `patch.elf` y
  `patch-server.elf` con el elfldr de Prospero, detecta ps-patch-system y queda
  vigilando (`pps_watch.*`). Con SIGTERM manda SIGTERM a nuestros servidores y
  sale enseguida.
- `patch/`: instala el hook en `SceShellCore` (onNewProcess y GetAppInfo/HFR).
- `patch-server/`: servidor residente que recibe los juegos nuevos e inyecta el
  hook de VideoOut (`hook_module` en `import_hooks.cpp`).
- `host/`: generador de shellcode (`shellcode_gen.cpp`, `shellcode_parse.hpp`,
  `shellcode/*.cpp`) que se ejecuta en el PC. Escribe sus cabeceras en
  `host/generated/{release,debug}/` (no versionado).
- `shared/`: librería común (proc, memoria, tablas de importación
  (`import_slots.*`), `backup_path`, notificaciones, log, símbolos).
- `extern/`: submódulos `prospero-elfldr` y `pugixml`. El primero es GPLv3 y se
  incluye como submódulo para no copiar su fuente, pero se enlaza en el ELF.
- `tests/`: tests en el PC (detección, escaneo de memoria, tablas de importación,
  búsqueda de la llamada a GetAppInfo, atributos HFR/VRR, título PS4, idioma, avisos de
  VideoOut, helpers de `shared/`/`host/` y `sigqueue`, con ASan/UBSan en
  `tests/run.sh`, y `release.sh`).
- `cmake/`, `build.sh`, `.github/workflows/build.yml`: compilación.
- `release.sh` y `changes/`: versión, texto de la release y changelog a partir de
  notas bilingües (ver «Versiones y releases»). `changes/` solo existe si hay
  notas.
- `.github/assets/`: banner de los README. Es una imagen que el dueño generó con
  IA, incluida en un SVG y animada con CSS, sin JavaScript. Sirve para los modos
  claro y oscuro porque lleva su propio fondo. `banner-static.svg` es la versión
  sin animar. No hay logo aparte, porque el dueño lo quitó (23-12-2026).
- `gen-notices.sh`: genera `THIRD-PARTY-NOTICES.md` (código de terceros que va en
  los ELF o copiado en el repo) desde los submódulos y `setup-local.sh`. El `.md`
  no se edita a mano. Al cambiar una versión fijada se debe relanzar el script (el
  CI falla si no coincide), y los componentes nuevos se le añaden a mano.
- `.github/dependabot.yml`: acciones y submódulos, cada lunes y agrupados. Una
  versión mayor de una acción sale en su propio PR. Dependabot no ve las versiones
  de `setup-local.sh`, por lo que se revisan a mano.
- `.github/ISSUE_TEMPLATE/compatibility-report.yml`: formulario de *issue* para
  reportar juegos probados (juego e ID PPSA, firmware, versión del ELF,
  estabilidad). La tabla de compatibilidad de los README solo recoge lo
  reportado. Si se cambian los campos, se deben actualizar los dos README.

## Compilar y probar

- El ELF lo compila GitHub Actions (`.github/workflows/build.yml`) en
  `ubuntu-26.04`: ejecuta `setup-local.sh` y después `build.sh`, igual que en
  local. Por defecto no se debe compilar el ELF completo en local, ya que lo hace
  el CI.
- Si el usuario lo pide, sí se puede compilar en local. Todo se instala dentro de
  `.local/` (ignorado por git), nunca de forma global. `bash setup-local.sh` monta la
  toolchain con versiones fijas y escribe `.local/env.sh`. Después se ejecuta
  `source .local/env.sh && bash build.sh`.
- `setup-local.sh` es la única lista de versiones (LLVM, cmake, keystone, zydis y
  los dos SDK), para el CI y para local, y las versiones se cambian solo ahí. El
  hash del script es la clave de caché del CI, por lo que cambiarlo monta una
  toolchain nueva.
- LLVM se queda en 21. Con 20 o más, `prospero-clang++` toma otro camino, y las
  releases probadas en una PS5 salieron de ese camino. Si el sistema ya tiene
  `llvm-config-21` con la versión exacta (la imagen del CI lo trae), el script lo
  enlaza en vez de bajarlo, porque el `ld.lld` del paquete de llvm.org para Linux
  necesita `libxml2.so.2`, que Ubuntu 26.04 no trae.
- Lo único que se compila sin SDK son los tests: `sh tests/run.sh` (g++). Antes es
  necesario ejecutar `git submodule update --init --depth 1`, porque usan el pugixml
  de `extern/`. El CI los ejecuta en el job `host-tests` antes del build.
- No se puede probar en una PS5 desde aquí. Cualquier cambio de comportamiento
  queda sin probar en hardware y hay que decirlo.

## Variantes, logs y notificaciones

- `120hz-force.elf` (por defecto, define `FORCE120HZ_RELEASE`): avisos cortos con
  `notify_release()`, sin fichero de log.
- Los avisos para el usuario se muestran en el idioma de la consola: castellano si es
  español (3 o 20), e inglés con cualquier otro valor o si no se puede leer
  (`shared/lang.h`: `L10N(es, en)`). Todo aviso nuevo lleva los dos textos. Los
  técnicos (debug, `evlog`) van en inglés.
- El shellcode no puede llamar a SystemService. Su idioma es el stub de valor
  `shellcode_lang` (`movabs rax, -1` + `ret`) de los preludes de SceShellCore y de
  VideoOut, que `patch.elf` y `patch-server` escriben antes de copiar el
  shellcode (`L10N_BY(shellcode_lang(), es, en)`). Sin escribir (-1) es inglés.
  No se deben añadir stubs antes de `__export_handshake` en el prelude de
  `build_usercode`. El firmware llega de la misma forma al shellcode de SceShellCore:
  `shellcode_fw`, que escribe `patch.elf` con `kernel_get_fw_version()`.
- Aviso al cerrar (v1.6.4): el shellcode de VideoOut exporta su indicador
  `__export_g_120hz_on`. `patch-server` lo lee en el juego (`watch_120hz_games`,
  cada vez que despierta el hilo principal, cada 5 s o antes) y, si estaba
  activo, avisa cuando el juego ya no existe (o su pid es de otro título, otro
  `title_id`). Los avisos salen después de soltar `g_prx_load_patch_mtx`. No se
  desaplica nada, ya que lo hace el sistema al cerrarse el juego.
- `120hz-force-debug.elf` (`-DFORCE120HZ_DEBUG=ON`): avisos técnicos y log en
  `patch_backup/120hz-force.log` (`shared/evlog.h`). Se usa un directorio de build
  por variante.
- `PAYLOAD_NAME` (CMake raíz) es el nombre del ELF. `shared/notify.c` prefija
  `"<PAYLOAD_NAME>: "` solo cuando está definido. El shellcode no lo define, y sus
  avisos llevan `120hz-force.elf: ` escrito en el propio texto.
- La versión normal solo avisa cuando los 120 Hz están activos de verdad, o cuando el
  sistema responde que la salida no los admite o los rechaza con un error
  (`sceVideoOutConfigureOutput`). Un error al consultarlo
  (`sceVideoOutIsOutputSupported`) no se avisa. No se deben añadir avisos que puedan
  salir en falso.

## Reglas de seguridad

- No se debe tocar el ajuste de ps-patch-system: `!_settings.xml` se lee y nunca se
  escribe.
- No se debe renombrar `patch-server.elf` (ni `patch.elf`) sin revisar el shellcode,
  porque el hook de `SceShellCore` busca el servidor por `ki_comm`
  `"patch-server.elf"`.
- El servidor propio se distingue del de ps-patch-system por el nombre de su hilo,
  `OWN_SERVER_MARK` (`"120hz-force-srv"`, máximo 16 caracteres, definido en
  `shared/server_data.h`). Si se cambia, se rompe la detección. El lanzador reconoce
  también `OLD_OWN_SERVER_MARK` (`"ps5120hz-srv"`, v1.4–v1.6.2, cuando se llamaba
  ps5120hz, también en `shared/server_data.h`), que no se debe cambiar. En la 13.60 y la
  14.10 el kernel no da los hilos de un proceso (`sysctl` con errno 2, ENOENT). Si no se
  pueden leer, el servidor es nuestro cuando su proceso padre es `120hz-force.elf` (o
  `ps5120hz.elf`), que queda en marcha como vigilante (`is_own_server`).
- Es obligatorio reiniciar la PS5 para actualizar o recargar (decisión del dueño,
  15-12-2026), porque la caché de offsets cambió de nombre y el parche de
  `SceShellCore` de la carga anterior permanece. Si el lanzador ve un servidor con la
  marca propia (actual o antigua), avisa de reiniciar y sale sin tocar nada. Si no,
  `patch.elf` detecta que la llamada a GetAppInfo ya salta a `eh_frame`, no escribe
  nada (ni la copia de la caché) y avisa de reiniciar. No se debe volver a «sustituir
  el servidor sin reiniciar».
- Si ps-patch-system está activo o arranca después, 120hz-force avisa y se
  desactiva. No conviven, porque los dos inyectan en el mismo sitio.
- El vigilante solo para procesos `patch-server.elf` que tienen la marca propia.
- Cierre limpio: el servidor hace cada parche entero (de la primera lectura del
  juego a su SIGCONT) con `g_prx_load_patch_mtx` tomado, y con SIGTERM sale por
  `exit_when_idle()` con ese mutex tomado. Toda lectura o escritura nueva en
  otro proceso va bajo ese mutex. Para cerrar un servidor se manda SIGTERM, y SIGKILL
  solo si sigue vivo tras la espera (`kill_last_marked_pid`, `stop_own_server`).
- Para escribir en otro proceso se usa siempre `userland_copyin()`
  (`shared/proc_rw.c`), nunca `kernel_proc_copyin()` del SDK directamente.
  `userland_copyin()` la llama página a página, porque la del SDK escribía de más al
  cruzar una página de 4 KiB. El SDK fijado (dfcd88c) ya lo tiene arreglado (1af8c2c y
  d7782fc), por lo que el troceado sobra y se puede quitar en un cambio aparte. La
  relectura del final sigue siendo necesaria, porque `mdbg_copyin()` puede devolver 0
  sin haberlo escrito todo.
- El tope de firmware de `userland_copyin()` (14.42) es el más nuevo que admite el SDK
  fijado (`crt/kernel.c`). Con uno que no esté en esa lista el payload no arranca. Los
  dos se suben a la vez.

## Hook de los imports de VideoOut (v2.0.0)

- El juego está parado mientras se parchea, por lo que todo lo que tarde `patch-server`
  retrasa al juego. No se debe recorrer la memoria de los módulos en el camino normal.
  El hueco se obtiene de `import_slots_find()`, que lee la tabla de importaciones que
  guarda el kernel (`dynlib_dynsec_t`), y casi ningún módulo importa `sceVideoOut`.
- `import_slots_find()` devuelve un valor negativo (`-__LINE__`, no 0) ante cualquier
  tabla rara, porque 0 significa «no lo importa» y deja el módulo sin hook y sin buscar.
  En ese caso se busca en la memoria del módulo (`scan_slots`), al cargarlo y, si no se
  encontraron las dos funciones, otra vez en la carga siguiente. Como la búsqueda es
  rápida, puede acabar antes de que el sistema enlace el juego: el primer módulo en el
  que no encuentra nada espera 100 ms y se repite. Es una sola espera por juego
  (`link_waited`), porque casi ningún módulo importa `sceVideoOut`. Un módulo en el que
  solo encuentra una de las dos funciones espera aparte, sin gastar la del juego. También
  se usa si en la carga siguiente los huecos siguen sin poder engancharse.
- `import_slots_scan()` lee el módulo una sola vez, en trozos de 1 MiB. Con los 8 KiB
  de antes y una pasada por función, dos juegos estuvieron parados 4 y 16 s en una PS5
  con 14.10. No se sabe por qué la tabla de esos módulos no valía: el log de la debug
  indica ahora el módulo, la línea que la rechazó y sus tamaños.
- Un hueco solo se escribe si contiene la función real o el salto *lazy* del
  propio módulo (`import_slot_ready`). Un valor sin la base del módulo indica que el
  sistema aún no lo ha enlazado y pisaría el hook. Cualquier otro valor es el hook de
  otro.
- Los huecos se miran otra vez en cada carga de módulo. Así se reintenta una
  escritura fallida y se repone un hook que el sistema haya pisado al enlazar.
- `stop_game()` manda SIGSTOP y espera a que el juego esté parado (100 ms como
  mucho), porque un hilo dentro del kernel, por ejemplo enlazando el juego, sigue
  hasta salir y podría pisar el hook. Se debe usar en todo parche nuevo, en lugar de
  `kill` directamente. Como el kernel puede dar por parado a un juego que aún está
  enlazando, `hook_module()` reintenta otros 100 ms si ningún hueco está listo la
  primera vez.
- La idea viene de ps5-vicefx (GPLv3), que usa direcciones fijas de un solo
  juego. No hay código suyo. Si se copia algo, se debe indicar en `NOTICE`.
- Para medir en una consola, el log de la debug indica en cada carga
  `N sceVideoOut import(s) hooked, stopped for X ms`.

## ps-patch-system (upstream), para la detección

Datos que completan lo que indica el README. Proceden del código de upstream, revisado
en la investigación de la v1.6, y aquí no está ese código para comprobarlos:

- Su bundle siempre deja residente `patch-web.elf`.
- Su hook de HFR/VRR en `SceShellCore` está siempre activo. Solo el de VideoOut
  depende de `apply_120hz_videoout`, que su `patch-server` relee en cada juego.
- Al arrancar, su `patch-server` hace `kill_last_pid("patch-server.elf")` y se
  queda el 23916. Nada de upstream pregunta por el nuestro, por lo que la detección
  es toda nuestra.

## Sin probar o sin arreglar a propósito

- Sin probar en una PS5: que `ki_tdname` refleje el nombre que pone
  `pthread_set_name_np` (`OWN_SERVER_MARK`). Si no lo hace, cada recarga de 120hz-force
  se tomaría por ps-patch-system. En la 13.60 y la 14.10 no se llega a leer.
- Probado en una sola PS5 (v2.0.0, 23-12-2026, Pragmata, PPSA02530): el juego estuvo parado
  11 ms al arrancar y 1-5 ms por módulo, y el televisor pasó a 120 Hz. Es compatible
  con que `pltrela` y `rela` de `dynlib_dynsec_t` estén donde dice el SDK. El log de la
  prueba de la v2.2.2 lo confirma en la 13.60: no hay ninguna búsqueda en memoria.
  Sin probar en otros firmwares.
- Probado en una sola PS5 (v2.1.0, 25-12-2026, firmware 13.60, Pragmata y Crisis
  Core: Final Fantasy VII, sin log): la escritura con `kernel_proc_copyin()` del SDK
  (firmware 8.40 a 13.60), que sustituye a código sin licencia, y el firmware que
  `patch.elf` pasa al shellcode de `SceShellCore`. Sin probar en otros firmwares.
- Probado en una sola PS5 (debug del PR 24, 29-12-2026, firmware 13.60, Pragmata y
  Crisis Core: Final Fantasy VII, sin log): el SDK dfcd88c.
- Firmware 14.xx (*issue* 22): la debug del PR 24 funciona en una PS5 con 14.10, según
  su autor (31-12-2026, sin indicar el juego). Las demás versiones 14.xx están sin
  probar. El patrón de `getAppInfoFromDB` de la 14.40 viene del PR 55 de
  ps-patch-system, probado allí en la 14.42.
- Probado en una sola PS5 (debug de los PR 26, 29 y 30 juntos, 02-01-2027, firmware
  13.60, Pragmata y Crisis Core: Final Fantasy VII, con log): los juegos siguen
  funcionando, Pragmata a 120 Hz con VRR, y el servidor propio se reconoce por su proceso
  padre al cargar dos veces. El log no confirma los 120 Hz en Crisis Core, porque acaba
  con el juego abierto.
- Sin probar en una PS5: la búsqueda en trozos de 1 MiB (el fallo se vio en la 14.10),
  su espera cuando solo se encuentra una de las dos funciones (posterior a esa prueba),
  el aviso de que la consola rechaza los 120 Hz (*issue* 28, 14.23) y cerrar el servidor
  propio si arranca ps-patch-system en la 13.60 o la 14.10. Si el lanzador murió por
  SIGKILL y su servidor sigue vivo, en esos firmwares sigue saliendo «No se pudo
  comprobar de quién es el proceso patch-server.elf».
- Probado en una sola PS5 (v2.2.1, 02-01-2027, firmware 13.60, sin log ni medida):
  `patch.elf` consulta la caché de todos los patrones de GetAppInfo antes de escanear, y
  la carga es casi instantánea según el dueño. Sin probar en otros firmwares. Si se
  añade un patrón para un firmware en el que ya encajaba otro, se debe subir
  `UPDATE_VER` (`shared/backup_path.h`), porque si no se sigue usando la dirección
  guardada.
- Sin probar aquí con un juego de ese tipo: no activar `kVRR` en los juegos con VRR de
  tipo B (bit 19 de `ATTRIBUTE3`), porque el sistema rechaza los dos a la vez. Viene del
  PR 61 de ps-patch-system, probado allí por su autor con Ghost of Yotei (PPSA26344) en
  una PS5 Pro con 14.00.
- ps5-vicefx engancha `sceVideoOutRegisterBuffers2` en su juego. Aquí solo se
  enganchan `sceVideoOutOpen` y `sceVideoOutRegisterBuffers`. Los avisos de que no se
  pudo activar salen del segundo, por lo que un juego que solo importa el primero no los
  muestra.
- Hallazgos que se dejaron así en las revisiones de la v1.6.1:
  - **resuelto**: el servidor escucha ahora en `INADDR_LOOPBACK` (`127.0.0.1`).
    Sigue sin `SO_RCVTIMEO` a propósito, para no cortar a un `SceShellCore`
    parado a mitad del envío;
  - **resuelto**: se comprueba que el shellcode quepa en `eh_frame` antes de
    escribir o restar `frame_size`;
  - **resuelto**: las acciones del CI van fijadas por SHA de commit y el job de
    `release` está separado con `contents: write`;
  - **pendiente**: `patch.elf` dice «Activo» según el parche de `SceShellCore`,
    sin comprobar que `patch-server.elf` siga vivo. El lanzador sí comprueba el
    retorno de `elfldr_spawn`, y `patch-server` comprueba la marca antes de
    reemplazar otra instancia.
- Hallazgos bajos que se dejaron así en la verificación de la v1.6.8:
  - si `patch.elf` pide reiniciar, el lanzador no se entera (no espera su
    resultado) y deja su `patch-server` y el vigilante en marcha hasta que se
    reinicie;
  - `patch.elf` pone `SceShellCore` en RWX (`kernel_mprotect`) antes de mirar si
    ya estaba parcheado, aunque no cambia su contenido;
  - `patch-server` ya no manda SIGCONT a un juego nuevo que llega parado por el
    sistema (antes siempre lo hacía), sin probar en una PS5.

## Versiones y releases

- Cada cambio va en su propio commit (o grupo de commits), sin mezclar, en orden.
  Para que salga en una versión propia, se fusiona cuando la anterior ya está
  publicada.
- La versión, el texto de la release, el changelog, el tag y la release los genera
  el CI (`release.sh` y el job `release` de `build.yml`). No se escriben a mano.
- Todo PR con cambios que note el usuario lleva su nota en
  `changes/<nombre>.<major|minor|patch>.md`, con la lista en inglés, la línea `---` y
  la misma lista en castellano. El nivel es `major` si rompe algo que ya funcionaba,
  `minor` si añade una función nueva y `patch` si es un arreglo. Documentación, CI y
  tests no llevan nota. Lo que quede sin probar en una PS5 se indica dentro del propio
  punto. El CI falla si el formato está mal, pero no si falta la nota.
- Fusionar en `main` un PR con nota publica la versión como pre-release, pública y
  con su tag. El número es la última versión publicada más el mayor nivel de las
  notas. Lo que se tenga que probar antes en una PS5 se prueba con el *artifact* del
  PR. Sin notas nuevas no se publica nada.
- Una versión publicada no se borra ni se rehace. Un fallo se arregla en la
  siguiente, y una errata del texto se corrige editando la release (cambiar la nota en
  `changes/` la publicaría otra vez). El dueño solo pasa pre-releases a final.
- Tras publicar, el mismo job pasa las notas a `CHANGELOG.md`, con sus commits, las
  borra de `changes/` y hace commit en `main`. Si ese push falla, lo hace la
  ejecución siguiente (o relanzar el job).
- La release se titula solo con la versión. Su texto se genera con `release.sh notes` y
  contiene únicamente «What's new in vX.Y.Z», «How to install» (`README.md#usage`),
  «Novedades en vX.Y.Z» y «Cómo instalar» (`README.es.md#uso`). Las instrucciones, los
  avisos y la licencia están en el README y en `NOTICE`/`COPYING` de la release. Si
  cambia el título de «Usage» o «Uso» en el README, se deben cambiar los enlaces en
  `release.sh`.
- El README se divide en un fichero por idioma: `README.md` (inglés, el que muestra
  GitHub) y `README.es.md` (castellano), cada uno con el enlace al otro arriba. Los dos
  se deben mantener iguales. El orden es banner, título, resumen de una línea, badges,
  instalación, uso y el resto.
- `CHANGELOG.md` es bilingüe ES/EN en un solo fichero, con el selector de idioma
  arriba. Las dos partes se deben mantener iguales.
- No se debe reescribir el historial ni mover tags publicados. Los arreglos van en
  commits nuevos.

## Flujo de trabajo (pedido por el dueño del repo)

- Antes de dar por listo un PR, un verificador Opus con contexto fresco revisa
  que cumple lo pedido. Hace falta un APTO (sin bloqueantes). Lo que encuentre se
  arregla en commits nuevos y se verifica otra vez.
- Revisiones «ponytail»: el informe va en la raíz del repo (p. ej.
  `ponytail-revision-v1.md`) y se borra cuando ya está aplicado. Se repite
  verificación Opus fresca → arreglo con un agente fresco → nueva auditoría,
  hasta que solo queden hallazgos de gravedad baja.
- Tras una serie de versiones, la verificación final comprueba que cada una
  tiene sus propios commits, sin mezclar y en orden, y busca errores lógicos
  introducidos entre versiones, no solo que se cumpla lo pedido.

## Publicar desde una sesión de Claude Code en la nube

- El proxy de esas sesiones no deja empujar tags, crear, editar ni borrar
  releases, ni cambiar la visibilidad del repo (403). La pre-release sale sola al
  fusionar en `main`. Si falló, relanzar el job o, sin un push:
  `gh api -X POST repos/dsancalm/ps5-force-120hz/actions/workflows/build.yml/dispatches -f ref=main`
- Borrar tags, ramas o releases viejas lo hace el dueño del repo a mano.
- El repo es público para que GitHub Actions sea gratis. Con el repo privado, Actions
  no arrancaba por el límite de gasto de la cuenta.
