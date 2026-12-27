# CLAUDE.md

Guía para trabajar en este repositorio con Claude Code.

## Qué es

`ps5-force-120hz` genera un payload ELF para PS5 con jailbreak que solo fuerza la
salida a 120 Hz en los juegos de PS5. Es un fork mínimo de
[illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0): se quitó todo lo que no es el camino de 120 Hz. Mantener la licencia
Apache-2.0 y los créditos de `LICENSE` y `NOTICE`. Excepción: `shared/sigqueue.*`
(con `shared/sigqueue.c` modificado en 2026 para `ps5-force-120hz`; mantener el
aviso fechado GPLv3 §5(a) en su cabecera), el elfldr y el arranque y la libc del
SDK de PS5 son GPLv3 y van enlazados en el ELF, así que los ELF compilados se
distribuyen bajo GPLv3 (`COPYING`, que se publica con cada release) y no pueden
pasar a otra licencia. Si se añade más código GPL, reflejarlo en `NOTICE` y en los
dos README.

El 120 Hz son dos parches que trabajan juntos:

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
  `shellcode/*.cpp`) que se ejecuta en el PC. Sus cabeceras salen en
  `host/generated/{release,debug}/` (no versionado).
- `shared/`: librería común (proc, memoria, tablas de importación
  (`import_slots.*`), `backup_path`, notificaciones, log, símbolos).
- `extern/`: submódulos `prospero-elfldr` (GPLv3: submódulo para no copiar su
  fuente, pero se enlaza en el ELF) y `pugixml`.
- `tests/`: tests en el PC (detección, escaneo de memoria, tablas de importación,
  título PS4, idioma, helpers de `shared/`/`host/` y `sigqueue`, con ASan/UBSan
  en `tests/run.sh`, y `release.sh`).
- `cmake/`, `build.sh`, `.github/workflows/build.yml`.
- `release.sh` y `changes/`: versión, texto de la release y changelog a partir de
  notas bilingües (ver «Versiones y releases»). `changes/` solo existe si hay
  notas.
- `.github/assets/`: banner de los README. Es una imagen que el dueño generó con
  IA, metida en un SVG y animada con CSS, sin JavaScript; sirve para los modos
  claro y oscuro porque lleva su propio fondo. `banner-static.svg` es la versión
  sin animar. No hay logo aparte: el dueño lo quitó (23-12-2026).
- `gen-notices.sh`: genera `THIRD-PARTY-NOTICES.md` (código de terceros que va en
  los ELF o copiado en el repo) desde los submódulos y `setup-local.sh`. No
  editar el `.md` a mano: relanzar el script al cambiar una versión fijada (el CI
  falla si no coincide) y añadirle a mano los componentes nuevos.
- `.github/dependabot.yml`: acciones y submódulos, cada lunes y agrupados; una
  versión mayor de una acción sale en su propio PR. Las versiones de
  `setup-local.sh` no las ve Dependabot: se revisan a mano.
- `.github/ISSUE_TEMPLATE/compatibility-report.yml`: formulario de *issue* para
  reportar juegos probados (juego e ID PPSA, firmware, versión del ELF,
  estabilidad). La tabla de compatibilidad de los README solo recoge lo
  reportado; si se cambian los campos, actualizar los dos README.

## Compilar y probar

- El ELF lo compila GitHub Actions (`.github/workflows/build.yml`) en
  `ubuntu-26.04`: ejecuta `setup-local.sh` y después `build.sh`, igual que en
  local. Por defecto no compiles el ELF completo en local: lo hace el CI.
- Si el usuario lo pide, sí se puede compilar en local. Todo va dentro de `.local/`
  (ignorado por git), nunca con instalaciones globales. `bash setup-local.sh`
  monta la toolchain con versiones fijas y escribe `.local/env.sh`. Después,
  `source .local/env.sh && bash build.sh`.
- `setup-local.sh` es la única lista de versiones (LLVM, cmake, keystone, zydis y
  los dos SDK), para el CI y para local. Una versión se cambia solo ahí. El hash
  del script es la clave de caché del CI, así que cambiarlo monta una toolchain
  nueva. LLVM se queda en 21: con 20 o más, `prospero-clang++` toma otro camino,
  y las releases probadas en una PS5 salieron de ese camino. Si el sistema ya
  tiene `llvm-config-21` con la versión exacta (la imagen del CI lo trae), el
  script lo enlaza en vez de bajarlo: el `ld.lld` del paquete de llvm.org para
  Linux necesita `libxml2.so.2`, que Ubuntu 26.04 no trae.
- Lo único que se compila sin SDK son los tests: `sh tests/run.sh` (g++). Antes,
  `git submodule update --init --depth 1`: usan el pugixml de `extern/`. El CI
  los corre en el job `host-tests` antes del build.
- No se puede probar en una PS5 desde aquí: cualquier cambio de comportamiento
  queda sin probar en hardware y hay que decirlo.

## Variantes, logs y notificaciones

- `120hz-force.elf` (por defecto, define `FORCE120HZ_RELEASE`): avisos cortos con
  `notify_release()`, sin fichero de log.
- Avisos para el usuario en el idioma de la consola: castellano si es español
  (3 o 20), inglés con cualquier otro valor o si no se puede leer
  (`shared/lang.h`: `L10N(es, en)`). Todo aviso nuevo lleva los dos textos. Los
  técnicos (debug, `evlog`) van en inglés.
- El shellcode no puede llamar a SystemService: su idioma es el stub de valor
  `shellcode_lang` (`movabs rax, -1` + `ret`) de los preludes de SceShellCore y de
  VideoOut, que `patch.elf` y `patch-server` escriben antes de copiar el
  shellcode (`L10N_BY(shellcode_lang(), es, en)`); sin escribir (-1) es inglés.
  No meter stubs antes de `__export_handshake` en el prelude de `build_usercode`.
  Igual llega el firmware al de SceShellCore: `shellcode_fw`, que escribe
  `patch.elf` con `kernel_get_fw_version()`.
- Aviso al cerrar (v1.6.4): el shellcode de VideoOut exporta su indicador
  `__export_g_120hz_on`; `patch-server` lo lee en el juego (`watch_120hz_games`,
  cada vez que despierta el hilo principal, cada 5 s o antes) y, si estaba
  activo, avisa cuando el juego ya no existe (o su pid es de otro título, otro
  `title_id`). Los avisos salen después de soltar `g_prx_load_patch_mtx`. No se
  desaplica nada: lo hace el sistema al cerrarse el juego.
- `120hz-force-debug.elf` (`-DFORCE120HZ_DEBUG=ON`): avisos técnicos y log en
  `patch_backup/120hz-force.log` (`shared/evlog.h`). Un directorio de build por
  variante.
- `PAYLOAD_NAME` (CMake raíz) es el nombre del ELF; `shared/notify.c` prefija
  `"<PAYLOAD_NAME>: "` solo cuando está definido. El shellcode no lo define: sus
  avisos llevan `120hz-force.elf: ` escrito en el propio texto.
- La versión normal solo avisa cuando los 120 Hz están activos de verdad. No
  añadir avisos que puedan salir en falso.

## Reglas de seguridad

- No tocar el ajuste de ps-patch-system: `!_settings.xml` se lee y nunca se
  escribe.
- No renombrar `patch-server.elf` (ni `patch.elf`) sin revisar el shellcode: el
  hook de `SceShellCore` busca el servidor por `ki_comm` `"patch-server.elf"`.
- El servidor propio se distingue del de ps-patch-system por el nombre de su hilo,
  `OWN_SERVER_MARK` (`"120hz-force-srv"`, máximo 16 caracteres, definido en
  `shared/server_data.h`). Si se cambia, se
  rompe la detección. El lanzador reconoce también `OLD_OWN_SERVER_MARK`
  (`"ps5120hz-srv"`, v1.4–v1.6.2, cuando se llamaba ps5120hz, también en
  `shared/server_data.h`): no cambiarla.
- Reiniciar la PS5 es obligatorio para actualizar o recargar (decisión del
  dueño, 15-12-2026): la caché de offsets cambió de nombre y el parche de
  `SceShellCore` de la carga anterior sigue ahí. Si el lanzador ve un servidor
  con la marca propia (actual o antigua), avisa de reiniciar y sale sin tocar
  nada; si no, `patch.elf` detecta que la llamada a GetAppInfo ya salta a
  `eh_frame`, no escribe nada (ni la copia de la caché) y avisa de reiniciar.
  No volver a «sustituir el servidor sin reiniciar».
- Si ps-patch-system está activo o arranca después, 120hz-force avisa y se
  desactiva; no conviven, porque los dos inyectan en el mismo sitio.
- El vigilante solo para procesos `patch-server.elf` que tienen la marca propia.
- Cierre limpio: el servidor hace cada parche entero (de la primera lectura del
  juego a su SIGCONT) con `g_prx_load_patch_mtx` tomado, y con SIGTERM sale por
  `exit_when_idle()` con ese mutex tomado. Toda lectura o escritura nueva en
  otro proceso va bajo ese mutex. Para cerrar un servidor: SIGTERM, y SIGKILL
  solo si sigue vivo tras la espera (`kill_last_marked_pid`, `stop_own_server`).
- Escribir en otro proceso: siempre con `userland_copyin()` (`shared/proc_rw.c`),
  nunca con `kernel_proc_copyin()` del SDK a secas. Si `mdbg_copyin()` falla (por
  encima de 8.20), la del SDK fijado (6dfb63e, `crt/kernel_procio.c`) escribe de
  más al cruzar una página de 4 KiB; `userland_copyin()` la llama página a página.
  `kernel_proc_copyout()` tiene el mismo fallo. El SDK los arregló después
  (1af8c2c y d7782fc, 16-12-2026): al subirlo, el troceado sobra. La relectura
  del final no: `mdbg_copyin()` puede devolver 0 sin haberlo escrito todo.

## Hook de los imports de VideoOut (v2.0.0)

- El juego está parado mientras se parchea: lo que tarde `patch-server` es lo que
  tarda el juego. No recorrer la memoria de los módulos en el camino normal: el
  hueco sale de `import_slots_find()`, que lee la tabla de importaciones que
  guarda el kernel (`dynlib_dynsec_t`), y casi ningún módulo importa
  `sceVideoOut`.
- `import_slots_find()` devuelve -1 (no 0) ante cualquier tabla rara: 0 significa
  «no lo importa» y deja el módulo sin hook y sin buscar. Con -1 se usa la
  búsqueda antigua (`scan_slots`), una vez por módulo. También se usa si en la
  carga siguiente los huecos siguen sin poder engancharse.
- Un hueco solo se escribe si contiene la función real o el salto *lazy* del
  propio módulo (`import_slot_ready`). Un valor sin la base del módulo es que el
  sistema aún no lo ha enlazado y pisaría el hook; otro valor es el hook de otro.
- Los huecos se miran otra vez en cada carga de módulo: así se reintenta una
  escritura fallida y se repone un hook que el sistema haya pisado al enlazar.
- `stop_game()` manda SIGSTOP y espera a que el juego esté parado (100 ms como
  mucho): un hilo dentro del kernel, por ejemplo enlazando el juego, sigue hasta
  salir y podría pisar el hook. Usarla en todo parche nuevo, no `kill` a secas.
  Como el kernel puede dar por parado a un juego que aún está enlazando,
  `hook_module()` reintenta otros 100 ms si ningún hueco está listo la primera vez.
- La idea viene de ps5-vicefx (GPLv3), que usa direcciones fijas de un solo
  juego. No hay código suyo; si se copia algo, va a `NOTICE`.
- Para medir en una consola: el log de la debug dice en cada carga
  `N sceVideoOut import(s) hooked, stopped for X ms`.

## ps-patch-system (upstream), para la detección

Además de lo que cuenta el README (sacado del código de upstream en la
investigación de la v1.6; aquí no está ese código para comprobarlo):

- Su bundle siempre deja residente `patch-web.elf`.
- Su hook de HFR/VRR en `SceShellCore` está siempre activo; solo el de VideoOut
  depende de `apply_120hz_videoout`, que su `patch-server` relee en cada juego.
- Al arrancar, su `patch-server` hace `kill_last_pid("patch-server.elf")` y se
  queda el 23916. Nada de upstream pregunta por el nuestro: la detección es toda
  nuestra.

## Sin probar o sin arreglar a propósito

- Sin probar en una PS5: que `ki_tdname` refleje el nombre que pone
  `pthread_set_name_np` (`OWN_SERVER_MARK`). Si no lo hace, cada recarga de
  120hz-force se tomaría por ps-patch-system.
- Probado en una sola PS5 (v2.0.0, 23-12-2026, PPSA02530): el juego estuvo parado
  11 ms al arrancar y 1-5 ms por módulo, y la tele pasó a 120 Hz. Es compatible
  con que `pltrela` y `rela` de `dynlib_dynsec_t` estén donde dice el SDK, pero el
  log no dice si se usó la tabla o la búsqueda antigua. Sin probar en otros
  firmwares.
- Probado en una sola PS5 (v2.1.0, 25-12-2026, firmware 13.60, Pragmata y Crisis
  Core: Final Fantasy VII, sin log): la escritura con `kernel_proc_copyin()` del SDK
  (firmware 8.40 a 13.60), que sustituye a código sin licencia, y el firmware que
  `patch.elf` pasa al shellcode de `SceShellCore`. Sin probar en otros firmwares.
- ps5-vicefx engancha `sceVideoOutRegisterBuffers2` en su juego; aquí solo se
  enganchan `sceVideoOutOpen` y `sceVideoOutRegisterBuffers`.
- Hallazgos que se dejaron así en las revisiones de la v1.6.1:
  - **resuelto**: el servidor escucha ahora en `INADDR_LOOPBACK` (`127.0.0.1`);
    sigue sin `SO_RCVTIMEO` a propósito para no cortar a un `SceShellCore`
    parado a mitad del envío;
  - **resuelto**: se comprueba que el shellcode quepa en `eh_frame` antes de
    escribir o restar `frame_size`;
  - **resuelto**: las acciones del CI van fijadas por SHA de commit y el job de
    `release` está separado con `contents: write`;
  - **pendiente**: `patch.elf` dice «Activo» según el parche de `SceShellCore`,
    sin comprobar que `patch-server.elf` siga vivo (el lanzador sí comprueba el
    retorno de `elfldr_spawn` y `patch-server` comprueba la marca antes de
    reemplazar otra instancia).
- Hallazgos bajos que se dejaron así en la verificación de la v1.6.8:
  - si `patch.elf` pide reiniciar, el lanzador no se entera (no espera su
    resultado) y deja su `patch-server` y el vigilante en marcha hasta que se
    reinicie;
  - `patch.elf` pone `SceShellCore` en RWX (`kernel_mprotect`) antes de mirar si
    ya estaba parcheado; no cambia su contenido;
  - `patch-server` ya no manda SIGCONT a un juego nuevo que llega parado por el
    sistema (antes siempre lo hacía), sin probar en una PS5.

## Versiones y releases

- Cada cambio va en su propio commit (o grupo de commits), sin mezclar, en orden.
  Para que salga en una versión propia, se fusiona cuando la anterior ya está
  publicada.
- La versión, el texto de la release, el changelog, el tag y la release los hace
  el CI (`release.sh` y el job `release` de `build.yml`). No se escriben a mano.
- Todo PR con cambios que note el usuario lleva su nota en
  `changes/<nombre>.<major|minor|patch>.md`: lista en inglés, línea `---` y la
  misma lista en castellano. `major`: rompe algo que ya funcionaba; `minor`:
  función nueva; `patch`: arreglo. Documentación, CI y tests no llevan nota. Lo
  que quede sin probar en una PS5 se dice dentro del propio punto. El CI falla si
  el formato está mal, pero no si falta la nota.
- Fusionar en `main` un PR con nota publica la versión como pre-release, pública y
  con su tag: última versión publicada más el mayor nivel de las notas. Lo que se
  tenga que probar antes en una PS5 se prueba con el *artifact* del PR. Sin notas
  nuevas no se publica nada.
- Una versión publicada no se borra ni se rehace: un fallo se arregla en la
  siguiente, y una errata del texto, editando la release (cambiar la nota en
  `changes/` la publicaría otra vez). El dueño solo pasa pre-releases a final.
- Tras publicar, el mismo job pasa las notas a `CHANGELOG.md`, con sus commits, las
  borra de `changes/` y hace commit en `main`. Si ese push falla, lo hace la
  ejecución siguiente (o relanzar el job).
- La release se titula solo con la versión. Su texto sale de `release.sh notes`:
  «What's new in vX.Y.Z», «How to install» (`README.md#usage`), «Novedades en
  vX.Y.Z» y «Cómo instalar» (`README.es.md#uso`). Nada más: instrucciones, avisos
  y licencia están en el README y en `NOTICE`/`COPYING` de la release. Si cambia
  el título de «Usage» o «Uso» en el README, cambiar los enlaces en `release.sh`.
- El README va en un fichero por idioma: `README.md` (inglés, el que muestra
  GitHub) y `README.es.md` (castellano), cada uno con el enlace al otro arriba.
  Mantener los dos iguales. Orden: banner, título, resumen de una línea, badges,
  instalación, uso y el resto.
- `CHANGELOG.md` es bilingüe ES/EN en un solo fichero, con el selector de idioma
  arriba. Mantener iguales las dos partes.
- No reescribir historial ni mover tags publicados: los arreglos van en commits
  nuevos.

## Flujo de trabajo (pedido por el dueño del repo)

- Antes de dar por listo un PR, un verificador Opus con contexto fresco revisa
  que cumple lo pedido; hace falta un APTO (sin bloqueantes). Lo que encuentre se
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
- El repo es público para que GitHub Actions sea gratis: con el repo privado,
  Actions no arrancaba por el límite de gasto de la cuenta.
