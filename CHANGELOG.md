**🌐 [Español](#español) · [English](#english)**

# Changelog

Las fechas sin año son de 2026. Cada versión lista los commits que entraron en su
tag. Lo que aún no se ha publicado está en `changes/`.
Dates without a year are in 2026. Each version lists the commits included in its
tag. What is not published yet is in `changes/`.

---

## Español

### v2.2.2 — 2 ene 2027
- Commits: `a08ab10` (docs: changelog of published versions), `e086d55` (fix:
  recognize our own server when its threads can't be read), `96ed1d8` (fix:
  search a game's memory in one pass of 1 MB reads), `19b3ab1` (docs: thread
  list on 14.10 and the memory search in CLAUDE.md), `29af8c8` (fix: search
  again for slots that were not linked during the first search), `b3218f6`
  (fix: wait for the game to be linked once per game, not once per module),
  `1d26721` (docs: reword the release notes of the double load and slow start
  fixes), `6b6cf6a` (fix: keep VRR type B in the games that ask for it),
  `a1c30a5` (fix: tell the user when the console rejects 120 Hz), `f5940e4`
  (docs: v2.2.1 loading change tested on a PS5), `2ce1d65` (docs: PS5 test of
  the joint debug build on firmware 13.60), `2792f3b` (fix: wait for a game
  that is linked only in part), `57fe9f3` (fix: a partly linked module does
  not use up the game's wait).
- Al cargar el payload dos veces sin reiniciar, el aviso indica ahora que ya se había
  cargado, también en los firmwares 13.60 y 14.10. Antes podía indicar que no se pudo
  comprobar de quién era el proceso `patch-server.elf` (probado en una PS5 con firmware
  13.60; sin probar en la 14.10). Con el mismo arreglo, 120hz-force ya puede cerrar su
  servidor en esos firmwares si ps-patch-system arranca después (sin probar en una PS5).
- Si la consola rechaza los 120 Hz con un error, ahora se muestra un aviso: `No se pudo
  activar 120Hz: la consola lo ha rechazado en este juego.` Antes no se mostraba nada y
  el juego se quedaba a 60 Hz. Se muestra una vez por juego, y solo en los juegos que
  registran sus buffers con `sceVideoOutRegisterBuffers`. La falta del aviso la reportó
  v0idwalker-ai855 en la issue 28 (el aviso en sí está sin probar en una PS5; en una con
  firmware 13.60, Pragmata sigue pasando a 120 Hz).
- Algunos juegos y aplicaciones ya no deberían quedarse parados varios segundos al
  arrancar (esto está sin probar en una PS5 y el tiempo que ahorra no está medido; en una
  con firmware 13.60, los juegos que no tenían el problema arrancan igual). En el firmware
  14.10, dos de ellos esperaron 4 y 16 segundos, porque no se pudo leer la lista de
  funciones que usan y se recorrió toda su memoria. Esa búsqueda hace ahora muchas menos
  lecturas. El PR 56 de ps-patch-system, de edgar1016, también lee en trozos más grandes,
  una sola vez para todas las funciones.
- La versión debug anota en su log qué parte de un juego hubo que recorrer y por qué.
- Los juegos que piden el otro tipo de VRR (tipo B), como Ghost of Yotei, lo conservan.
  Hasta ahora 120hz-force activaba también el habitual, y el sistema no reconocía los
  dos a la vez. Los demás juegos no cambian. El arreglo procede del PR 61 de
  ps-patch-system, de yogesh1239, que lo probó allí en una PS5 Pro con firmware 14.00. En
  este proyecto está sin probar con un juego de tipo B; en una PS5 con firmware 13.60,
  Pragmata sigue a 120 Hz con VRR.

### v2.2.1 — 31 dic 2026
- Commits: `8010c1d` (fix: use the cached GetAppInfo call site before scanning
  SceShellCore), `9a7b642` (docs: say which firmwares the cached call site
  helps), `0c82c7b` (docs: changelog of published versions).
- Al cargar el payload, el menú de la consola queda parado menos tiempo a partir de
  la segunda carga. Se aplica a los firmwares 9.00 y superiores y a algunos
  anteriores. Ahora se consulta primero el lugar del parche que guardó una carga
  anterior. Antes se buscaban en cada carga los patrones de otros firmwares. La idea
  procede del PR 45 de ps-patch-system, de mario-ttide (probado en una sola PS5 con
  firmware 13.60, donde la carga es casi instantánea; el tiempo que ahorra no está
  medido).

### v2.2.0 — 31 dic 2026
- Commits: `851e47b` (docs: changelog of published versions), `ad03b83` (feat: support
  firmware 14.00 to 14.42), `17b1c0d` (docs: known error on 14.10 in the
  release note, log a failed SIGSTOP), `934b0f7` (docs: PS5 test on firmware
  13.60, and Pragmata is PPSA02530), `b7d1fbb` (docs: PS5 test on firmware
  14.10).
- El firmware 14.00 a 14.42 deja de estar bloqueado: se actualiza ps5-payload-sdk y se
  añade el patrón de `SceShellCore` de la 14.40 (probado en una PS5 con 14.10 y en una con
  13.60; las demás versiones 14.xx están sin probar). Si el payload se carga dos veces sin
  reiniciar la consola, puede mostrar «No se pudo comprobar de quién es el proceso
  patch-server.elf»: se debe reiniciar la PS5 y cargarlo una sola vez.
- El log de la versión debug indica si `SceShellCore` se parcheó y por qué no se pudo
  comprobar de quién es un proceso `patch-server.elf`.

### v2.1.1 — 29 dic 2026
- Commits: `837e586` (docs: changelog of published versions), `8ea762e` (ci:
  Dependabot weekly submodules, group only minor and patch actions),
  `cebd0f0` (docs: plainer wording in both READMEs), `c50e5c8` (docs: plainer
  wording in the changelog), `0bf63a8` (docs: plainer wording in CLAUDE.md),
  `54d45e0` (docs: plainer wording in the comments, no code changes),
  `5c08f13` (fix: update pugixml to 1.16), `de62dda` (docs: PS5 test of
  pugixml 1.16).
- pugixml, la librería que lee el ajuste de ps-patch-system, pasa de la 1.15 a la
  1.16. El payload funciona igual que antes (probado en una PS5).

### v2.1.0 — 25 dic 2026
- Commits: `4b3c0f3` (ci: draft releases, Dependabot and ignore the code graph),
  `20f4a5f` (docs: third-party notices, README order and badges, v2.0.0 PS5
  test), `e9f6399` (ci: don't build again when a draft release is published;
  list all copied code), `2686e4d` (ci: version, release notes and changelog
  from the notes in changes/), `29cd521` (refactor: write into games and read
  the firmware with the PS5 SDK), `70f4658` (refactor: pass the firmware to
  the SceShellCore shellcode from patch.elf), `1f071e6` (docs: logo and
  banner in both READMEs), `851a444` (ci: drop the draft of reverted notes;
  keep the release test off the real CHANGELOG), `a76a4ad` (fix: read back
  what was written into another process above 8.20), `9ca9501` (ci: an old
  run never replaces a later draft), `4be225b` (ci: check the real tip of
  main before replacing the draft), `5aae54d` (ci: publish versions as
  pre-releases instead of drafts), `b05fafd` (docs: release note for the PS5
  SDK memory writes), `a79c2c7` (docs: animated illustration as banner and
  its 120 sign as logo), `643ddb4` (docs: remove the separate logo from both
  READMEs), `040f8f8` (docs: PS5 test of the SDK memory writes, as v2.1.0).
- Los ELF ya no incluyen las funciones basadas en código sin licencia. La escritura
  en el sistema y en los juegos y la lectura de la versión de firmware se realizan
  ahora mediante ps5-payload-sdk. Se ha probado en una PS5 con firmware 13.60
  (Pragmata y Crisis Core: Final Fantasy VII). Otros firmwares están sin probar.
- En firmwares por encima de 8.20 se relee lo escrito. Si no ha llegado, el payload
  avisa del fallo en vez de decir «Activo» (ese fallo no se ha visto en una PS5).

### v2.0.0 — 22 dic
- Commits: `41a2674` (hook por tabla de importaciones y sus tests), `2fcf4a9` y
  `ca134a2` (documentación), `ee8d94f` (primera verificación: esperar a que el
  juego esté parado de verdad antes de parchearlo y tests de `hook_module`) y un
  último commit con los de la segunda (esperar también si el sistema aún está
  enlazando el juego).
- `patch-server` ya no recorre la memoria de todos los módulos del juego, con él
  parado, para buscar `sceVideoOutOpen` y `sceVideoOutRegisterBuffers`. Ahora lee la
  tabla de importaciones de cada módulo (`shared/import_slots.c`) y va directamente
  al hueco. La idea es de ps5-vicefx, que lo hace con una dirección fija de un juego.
- Se mantienen las salvaguardas. Solo se escribe en un hueco con la función real o el
  salto *lazy* del propio módulo. Si una tabla no se puede leer o sus huecos no se
  pueden enganchar, se utiliza una vez la búsqueda anterior.
- Tras el SIGSTOP se espera (100 ms como mucho) a que el juego esté parado, ya que con
  la nueva velocidad el sistema podía estar aún enlazándolo y pisar el hook. Si los
  huecos aún no están listos, se reintenta hasta otros 100 ms.
- La lista de módulos se lee una vez por carga (antes, una vez por módulo). Los huecos
  se revisan en cada carga, por lo que una escritura fallida se reintenta (hallazgo
  del PR 10).
- El log de la debug indica cuántos imports se engancharon y cuántos milisegundos
  estuvo parado el juego.
- Sin probar en una PS5 al publicarla. Se probó el 23 dic en una, con PPSA02530:
  120 Hz y 11 ms parado al arrancar.

### v1.6.8 — 15 dic
- Commits: `f73faa7` (bugs con riesgo de cuelgue, comprobaciones y cadenas de
  formato), `51b5728` (recorrido de procesos unificado, detección *fail-closed*,
  servidor en loopback, `sigqueue`), `ea16f7f` (caché de offsets, escaneo de
  patrones, shellcode y PRX cargados tarde), `498aaf4` (código muerto, build y
  CI, tests y documentación), `2fec2f1` (SHA de `upload-artifact`), `50a5e64`
  (reiniciar es obligatorio: avisos del lanzador y de `patch.elf`), `15caada`
  (documentación del reinicio), `f582698` (estas notas) y un último commit con
  los arreglos de la verificación (`patch.elf` mira la caché antes de
  restaurarla, para no ocultar el hook de una carga anterior) y otro con la
  fecha y la redacción final de las notas.
- Es obligatorio reiniciar la PS5 para actualizar o recargar, porque la caché de
  offsets cambia de nombre y el parche de `SceShellCore` anterior permanece. El
  lanzador avisa si encuentra su propio servidor. En caso contrario, `patch.elf`
  encuentra el hook en GetAppInfo, no escribe nada y avisa.
- `patch-server.elf` escucha solo en `127.0.0.1`, mantiene parado el juego durante
  todo el parche inicial y también parchea los PRX cargados más tarde.
- Sin probar en una PS5.

### v1.6.7 — 9 dic
- Commits: `2a114cd` (formulario de *issue*
  `.github/ISSUE_TEMPLATE/compatibility-report.yml`, enlazado desde la tabla de
  compatibilidad de los dos README, y nota en CLAUDE.md), otro con estas notas y
  un último commit con los arreglos de la verificación (el ID PPSA en su propio
  campo; la tabla usa los textos de estabilidad del formulario). Sin cambios de
  código.
- Los campos obligatorios son el juego y su ID PPSA, el firmware, la versión del ELF y
  la estabilidad (desplegable: funciona sin problemas / falla al poco tiempo / no
  arranca / kernel panic). Las notas son opcionales. Los reportes llevan la etiqueta
  `compatibility`.

### v1.6.6
- No existe. Iba a quitar del repo los ficheros que se regeneran al compilar, pero no
  había ninguno versionado.

### v1.6.5 — 9 dic
- Commits: `75e112c` (título de la release solo con la versión,
  `RELEASE_NOTES.md` corto y sus reglas en CLAUDE.md), `4ff86f2` (notas del
  proyecto en CLAUDE.md), `a08395f` (este CHANGELOG), `9227b97` (arreglos de
  la verificación: sin repetir el README en CLAUDE.md) y un último commit de la
  segunda verificación. Sin cambios de código.
- El workflow crea la release con `--title "$TAG"`. `RELEASE_NOTES.md` contiene solo
  «What's new» y el enlace «How to install» a `README.md#usage` y, debajo,
  «Novedades» y «Cómo instalar» a `README.es.md#uso`.
- Se añade a CLAUDE.md lo que solo estaba en las notas del proyecto: los datos de
  ps-patch-system que usa la detección, lo que está sin probar o sin arreglar a
  propósito, el flujo de verificación y cómo publicar desde una sesión en la nube.

### v1.6.4 — 9 dic
- Commits: `f6d6f1c` (aviso al cerrar un juego con 120 Hz), `22bfe27`
  (documentación), `d9c7253` (arreglos de la verificación: los avisos salen sin
  el mutex tomado; un pid reutilizado por otra app cuenta como juego cerrado y
  no se lee su memoria) y un último commit de la segunda verificación (se
  compara el `title_id` en vez del `app_id`; no se lee un juego parado).
- El shellcode de VideoOut exporta su indicador `__export_g_120hz_on`. `patch-server`
  lo lee mientras el juego sigue abierto, cada vez que despierta su hilo principal
  (cada 5 s, o antes si llega una señal). Cuando el juego ya no existe, avisa con
  «120Hz desactivado al cerrar el juego.» / «120Hz off: the game was closed.», solo si
  los 120 Hz llegaron a activarse. No se desaplica nada, ya que lo hace el sistema.

### v1.6.3 — 9 dic
- Commits: `ec5f0a9` (avisos en castellano o inglés según el idioma de la
  consola), `532c94c` (ps5120hz pasa a llamarse 120hz-force), `b45ec15` (aviso
  de carga: «juegos de PS5»), `e537d4a` (parada limpia con SIGTERM), `5fe7649`
  (documentación y tests) y un último commit con el texto del aviso de parada,
  el borrado de `ponytail-revision-v1.md` (ya aplicado en la v1.6.1) y estas
  notas, y otro con los arreglos de la verificación (el idioma se lee antes de
  parar SceShellCore; la cola de señales no se cierra antes de esperar al
  parche en curso; el vigilante antiguo también se cierra por su pid file).
- El nombre pasa a ser `120hz-force` (ELF, proceso, log, pid file, marca del servidor
  `120hz-force-srv`). Se sigue reconociendo la marca antigua `ps5120hz-srv`, y el
  vigilante antiguo se cierra al cargar la nueva versión.
- El idioma se obtiene mediante `sceSystemServiceParamGetInt` (castellano con 3 o 20,
  inglés con el resto), también en el shellcode (stub `shellcode_lang`, que escribe el
  inyector).
- Al recibir SIGTERM, el servidor termina el parche en curso con el mutex y sale, y el
  vigilante lo propaga a nuestros servidores. `kill_last_pid` y el vigilante usan
  SIGTERM y solo después SIGKILL.
- El README describe la carga con elfldr o ps5-payload-manager, los procesos que
  aparecen y cómo pararlo, e incluye una tabla de compatibilidad solo con lo probado.

### v1.6.2 — 9 dic
- Un commit, solo con documentación de la licencia y sin cambios de código.
- Los ELF compilados se distribuyen bajo GPLv3 porque incluyen `sigqueue` y el elfldr
  (GPLv3). Así se indica en `NOTICE`, en los dos README y en CLAUDE.md. `COPYING`
  (texto de la GPLv3) se añade al repo y a los ficheros de la release.

### v1.6.1 — 9 dic
- Commits: `483cb49`, `276c2a1`, `2fc69ee`, `aca9eb5`, `9b3c8e5` (arreglos de
  la revisión ponytail v1), `2fcc918`, `4f49339`, `e947ae3`, `f9351a9`
  (arreglos de la revisión v2) y un último commit con esta documentación.
- El escaneo de memoria recorre el módulo entero (último bloque, bordes entre bloques)
  y descarta las lecturas fallidas.
- El indicador de 120 Hz es por proceso, con un mutex para que dos hilos no parcheen a
  la vez. El parche se aplica en la misma ronda en que carga `libSceVideoOut`.
- No se redirige GetAppInfo, la GOT del juego ni el hook de carga de módulos si el
  shellcode no se escribió. En ese caso `patch.elf` ya no dice «Activo».
- Las apps del sistema (`NPXS`) no reciben el hook (`is_system_title_id`).
- Se eliminan `checkPS4Pro`, el código de PS4, la ruta vdec2, el shellcode de
  mount-root/PreLaunchCheck, los restos de consola/`init_env` y el volcado de procesos
  de `onNewProcess`.
- Se añaden tests en el PC de `memory_scan` y de los title ID.

### v1.6.0 — 8 dic
- Commits: `baae095` (lectura del ajuste y tests en el PC), `e2ec851`
  (vigilante), `ba238a2` (documentación), y `39664f7` y `b7b44bb` con los
  arreglos de las dos verificaciones (el vigilante recoge sus procesos hijos terminados, revisa
  todos los `patch-server.elf`, y la licencia de pugixml va en `NOTICE`, que se
  publica con la release).
- Si ps-patch-system arranca con ps5120hz activo, `ps5120hz.elf` avisa y se desactiva.
  El aviso depende de su opción «Patch VideoOut for 120hz», que se lee de su
  `!_settings.xml` con pugixml (solo lectura).
- Al cargar ps5120hz con ps-patch-system ya activo (`patch-web.elf`), se muestra el
  mismo aviso.
- Se añaden tests en el PC (`tests/run.sh`) y un job `host-tests` en el CI.

### v1.5.1 — 8 dic
- Commits: `130f965` (CHANGELOG), `189d506` (aviso), `da96355` (lanzador),
  `9e40268` (notas) y un último commit con los arreglos de la revisión.
- `ps5120hz.elf` avisa una vez por juego si no se pudieron activar los 120 Hz porque el
  sistema indica que esa salida de vídeo no los admite. Se comprueba cuando el juego
  registra sus buffers (`sceVideoOutRegisterBuffers`). Un código de error no cuenta,
  por lo que no vuelve el aviso falso que arregló la v1.4.1.
- El lanzador es más robusto al buscar ps-patch-system:
  - Valida cada entrada del listado de hilos (`ki_structsize` > 0 y un `kinfo_proc`
    completo).
  - Trata cualquier fallo al comprobar un puerto como «no se puede saber» y se cierra
    sin tocar nada.
  - Si solo encuentra ocupado el puerto 23900 o 23916, indica que el puerto está en uso
    en vez de afirmar que es ps-patch-system.
- Se añade este CHANGELOG.
- Incluye también `6536ef9` (arreglos de revisión de la v1.5, publicados en `main` sin
  release propia). El salto de juegos de PS4 queda en el log de la debug y el README
  explica los title ID no estándar.

### v1.5.0 — 8 dic
- `e742b77`: los juegos de PS4 no se tocan.

### v1.4.1 — 8 dic
- `81bced2`: la versión normal solo avisa cuando los 120 Hz están activos de verdad
  (arregla el aviso falso «Tu pantalla no admite 120Hz»).
- `804409f`: **arreglos de revisión de la v1.4.0** que se hicieron después de
  publicarla y que por ese motivo entraron en el tag v1.4.1 y no en el v1.4.0.
  Contiene solo documentación (README), comentarios y una comprobación en tiempo de
  compilación (`static_assert` de que `OWN_SERVER_MARK` cabe en `ki_tdname`). No
  cambia el comportamiento, por lo que el ELF de la v1.4.0 hace lo mismo. No se
  reescribió el historial para no mover tags ya publicados.

### v1.4.0 — 8 dic
- `0e06284`: se cierra sin tocar nada si ps-patch-system ya está activo.

### v1.3
- No existe (se descartó).

### v1.2.0 — 8 dic
- `c4117eb`: dos ELFs, `ps5120hz.elf` (normal) y `ps5120hz-debug.elf` (debug).

### v1.1.0 — 8 dic
- `b492b7c`, `ce102c3`: el payload pasa a llamarse `ps5120hz.elf`; tabla de
  compatibilidad (Pragmata, firmware 13.60).

### v1.0.0 — 8 dic
- `9507164` … `1d0dc7b`: primera versión (`force120-prospero.elf`), CI y releases.

---

## English

### v2.2.2 — Jan 2, 2027
- Commits: `a08ab10` (docs: changelog of published versions), `e086d55` (fix:
  recognize our own server when its threads can't be read), `96ed1d8` (fix:
  search a game's memory in one pass of 1 MB reads), `19b3ab1` (docs: thread
  list on 14.10 and the memory search in CLAUDE.md), `29af8c8` (fix: search
  again for slots that were not linked during the first search), `b3218f6`
  (fix: wait for the game to be linked once per game, not once per module),
  `1d26721` (docs: reword the release notes of the double load and slow start
  fixes), `6b6cf6a` (fix: keep VRR type B in the games that ask for it),
  `a1c30a5` (fix: tell the user when the console rejects 120 Hz), `f5940e4`
  (docs: v2.2.1 loading change tested on a PS5), `2ce1d65` (docs: PS5 test of
  the joint debug build on firmware 13.60), `2792f3b` (fix: wait for a game
  that is linked only in part), `57fe9f3` (fix: a partly linked module does
  not use up the game's wait).
- Loading the payload twice without a reboot now says that it was already loaded, also on
  firmware 13.60 and 14.10. Before, it could say that it was not possible to check whose
  process `patch-server.elf` was (tested on one PS5 with firmware 13.60; untested on
  14.10). The same fix lets 120hz-force stop its own server on those firmwares if
  ps-patch-system starts later (untested on a PS5).
- If the console rejects 120 Hz with an error, a notice now says so: `Could not turn on
  120Hz: the console rejected it in this game.` Before, nothing was shown and the game
  stayed at 60 Hz. It is shown once per game, and only in games that register their
  buffers with `sceVideoOutRegisterBuffers`. The missing notice was reported by
  v0idwalker-ai855 in issue 28 (the notice itself is untested on a PS5; on one with
  firmware 13.60, Pragmata still goes to 120 Hz).
- Some games and apps should no longer stay frozen for several seconds on start-up (this
  is untested on a PS5 and the time saved is not measured; on one with firmware 13.60,
  games that did not have the problem still start as before). On firmware 14.10, two of them
  waited 4 and 16 seconds, because the list of functions they use could not be read and
  their whole memory was searched. That search now makes far fewer reads. ps-patch-system
  PR 56, by edgar1016, also reads in bigger pieces, once for all functions.
- The debug build logs which part of a game had to be searched and why.
- Games that ask for the other kind of VRR (type B), such as Ghost of Yotei, keep it.
  120hz-force used to turn on the usual kind as well, and the system did not recognize
  the two together. Other games are not affected. The fix comes from ps-patch-system
  PR 61, by yogesh1239, who tested it there on a PS5 Pro with firmware 14.00. In this
  project it is untested with a type B game; on one PS5 with firmware 13.60, Pragmata
  still runs at 120 Hz with VRR.

### v2.2.1 — Dec 31, 2026
- Commits: `8010c1d` (fix: use the cached GetAppInfo call site before scanning
  SceShellCore), `9a7b642` (docs: say which firmwares the cached call site
  helps), `0c82c7b` (docs: changelog of published versions).
- Loading the payload stops the console's menu for less time from the second load on.
  This applies to firmware 9.00 and above and to some older versions. The place to
  patch that an earlier load saved is now looked up first. Before, the patterns of
  other firmwares were searched for on every load. The idea comes from ps-patch-system
  PR 45, by mario-ttide (tested on a single PS5 with firmware 13.60, where loading is
  almost instant; the time saved is not measured).

### v2.2.0 — Dec 31, 2026
- Commits: `851e47b` (docs: changelog of published versions), `ad03b83` (feat: support
  firmware 14.00 to 14.42), `17b1c0d` (docs: known error on 14.10 in the
  release note, log a failed SIGSTOP), `934b0f7` (docs: PS5 test on firmware
  13.60, and Pragmata is PPSA02530), `b7d1fbb` (docs: PS5 test on firmware
  14.10).
- Firmware 14.00 to 14.42 is no longer blocked: ps5-payload-sdk is updated and the
  `SceShellCore` pattern of 14.40 is added (tested on one PS5 with 14.10 and one with
  13.60; other 14.xx versions are untested). If the payload is loaded twice without
  restarting the console, it may show "Could not check whose process patch-server.elf
  is": restart the PS5 and load it only once.
- The debug log records whether `SceShellCore` was patched, and why the owner of a
  `patch-server.elf` process could not be checked.

### v2.1.1 — Dec 29, 2026
- Commits: `837e586` (docs: changelog of published versions), `8ea762e` (ci:
  Dependabot weekly submodules, group only minor and patch actions),
  `cebd0f0` (docs: plainer wording in both READMEs), `c50e5c8` (docs: plainer
  wording in the changelog), `0bf63a8` (docs: plainer wording in CLAUDE.md),
  `54d45e0` (docs: plainer wording in the comments, no code changes),
  `5c08f13` (fix: update pugixml to 1.16), `de62dda` (docs: PS5 test of
  pugixml 1.16).
- pugixml, the library that reads ps-patch-system's setting, is updated from 1.15 to
  1.16. Nothing changes in how the payload works (tested on one PS5).

### v2.1.0 — Dec 25, 2026
- Commits: `4b3c0f3` (ci: draft releases, Dependabot and ignore the code graph),
  `20f4a5f` (docs: third-party notices, README order and badges, v2.0.0 PS5
  test), `e9f6399` (ci: don't build again when a draft release is published;
  list all copied code), `2686e4d` (ci: version, release notes and changelog
  from the notes in changes/), `29cd521` (refactor: write into games and read
  the firmware with the PS5 SDK), `70f4658` (refactor: pass the firmware to
  the SceShellCore shellcode from patch.elf), `1f071e6` (docs: logo and
  banner in both READMEs), `851a444` (ci: drop the draft of reverted notes;
  keep the release test off the real CHANGELOG), `a76a4ad` (fix: read back
  what was written into another process above 8.20), `9ca9501` (ci: an old
  run never replaces a later draft), `4be225b` (ci: check the real tip of
  main before replacing the draft), `5aae54d` (ci: publish versions as
  pre-releases instead of drafts), `b05fafd` (docs: release note for the PS5
  SDK memory writes), `a79c2c7` (docs: animated illustration as banner and
  its 120 sign as logo), `643ddb4` (docs: remove the separate logo from both
  READMEs), `040f8f8` (docs: PS5 test of the SDK memory writes, as v2.1.0).
- The ELF files no longer include the functions based on code without a license.
  Writing into the system and the games, and reading the firmware version, are now done
  with ps5-payload-sdk. Tested on one PS5 with firmware 13.60 (Pragmata and Crisis
  Core: Final Fantasy VII). Other firmware versions are untested.
- On firmware above 8.20, what is written is read back. If it didn't get there, the
  payload reports the failure instead of saying "Active" (that failure has not been
  seen on a PS5).

### v2.0.0 — Dec 22
- Commits: `41a2674` (hook through the import table and its tests), `2fcf4a9` and
  `ca134a2` (docs), `ee8d94f` (first verification: wait until the game really is
  stopped before patching it, and tests for `hook_module`) and a last commit with
  the second one's (also wait if the system is still linking the game).
- `patch-server` no longer searches the memory of every module of the game, with the
  game stopped, for `sceVideoOutOpen` and `sceVideoOutRegisterBuffers`. It now reads
  each module's import table (`shared/import_slots.c`) and goes straight to the slot.
  The idea is from ps5-vicefx, which does it with an address fixed for one game.
- The safeguards stay. A slot is only written if it holds the real function or the
  module's own lazy stub. If a table can't be read or its slots can't be hooked, the
  old search is used once.
- After SIGSTOP it waits (100 ms at most) until the game is stopped, because at the new
  speed the system could still be linking it and overwrite the hook. If the slots are
  not ready yet, it retries for up to another 100 ms.
- The module list is read once per load (before, once per module). Slots are checked on
  every load, so a failed write is retried (finding from PR 10).
- The debug log says how many imports were hooked and for how many milliseconds the
  game was stopped.
- Untested on a PS5 when published. It was tested on one on Dec 23, with PPSA02530:
  120 Hz and stopped for 11 ms at launch.

### v1.6.8 — Dec 15
- Commits: `f73faa7` (crash-risk bugs, checks and format strings), `51b5728`
  (unified process listing, fail-closed detection, loopback server,
  `sigqueue`), `ea16f7f` (offset cache, pattern scan, shellcode and late PRX
  loads), `498aaf4` (dead code, build and CI, tests and docs), `2fec2f1`
  (`upload-artifact` SHA), `50a5e64` (reboot is mandatory: launcher and
  `patch.elf` notices), `15caada` (reboot docs), `f582698` (these notes) and a
  last commit with the verification fixes (`patch.elf` checks the cache before
  restoring it, so an earlier load's hook is not hidden) and another with the
  date and the final wording of the notes.
- Rebooting the PS5 is mandatory to update or reload, because the offset cache changes
  its file names and the earlier `SceShellCore` patch stays. The launcher warns if it
  finds its own server. Otherwise, `patch.elf` finds the GetAppInfo hook, writes nothing
  and warns.
- `patch-server.elf` listens only on `127.0.0.1`, keeps the game stopped during the
  whole initial patch and also patches PRX modules loaded later.
- Untested on a PS5.

### v1.6.7 — Dec 9
- Commits: `2a114cd` (issue form
  `.github/ISSUE_TEMPLATE/compatibility-report.yml`, linked from the
  compatibility table of both READMEs, and a note in CLAUDE.md), another with
  these notes and a last commit with the verification fixes (the PPSA ID has
  its own field; the table uses the form's stability texts). No code changes.
- The required fields are the game and its PPSA ID, the firmware, the ELF version and
  the stability (dropdown: works without problems / fails after a short time / does not
  start / kernel panic). The notes are optional. Reports get the `compatibility` label.

### v1.6.6
- Does not exist. It was going to remove from the repo the files that are regenerated
  when building, but none were committed.

### v1.6.5 — Dec 9
- Commits: `75e112c` (release title is just the version, short
  `RELEASE_NOTES.md` and its rules in CLAUDE.md), `4ff86f2` (project notes in
  CLAUDE.md), `a08395f` (this CHANGELOG), `9227b97` (verification fixes:
  CLAUDE.md no longer repeats the README) and a last commit from the second
  verification. No code changes.
- The workflow creates the release with `--title "$TAG"`. `RELEASE_NOTES.md` contains
  only "What's new" and the "How to install" link to `README.md#usage` and, below,
  "Novedades" and "Cómo instalar" to `README.es.md#uso`.
- CLAUDE.md now includes what was only in the project notes: the ps-patch-system facts
  the detection relies on, what is untested or left as is on purpose, the verification
  workflow and how to publish from a cloud session.

### v1.6.4 — Dec 9
- Commits: `f6d6f1c` (notice when a game with 120 Hz closes), `22bfe27`
  (documentation), `d9c7253` (verification fixes: the notices go out without
  holding the mutex; a pid reused by another app counts as a closed game and
  its memory is not read) and a last commit from the second verification (the
  `title_id` is compared instead of the `app_id`; a stopped game is not read).
- The VideoOut shellcode exports its `__export_g_120hz_on` flag. `patch-server` reads it
  while the game is still open, each time its main thread wakes (every 5 s, or sooner on
  a signal). Once the game is gone, it shows "120Hz desactivado al cerrar el juego." /
  "120Hz off: the game was closed.", only if 120 Hz was really on. Nothing is undone,
  because the system does that.

### v1.6.3 — Dec 9
- Commits: `ec5f0a9` (notices in Spanish or English by the console's
  language), `532c94c` (ps5120hz renamed to 120hz-force), `b45ec15` (load
  notice: "PS5 games"), `e537d4a` (clean stop on SIGTERM), `5fe7649` (docs and
  tests) and a last commit with the stop notice text, the removal of
  `ponytail-revision-v1.md` (already applied in v1.6.1) and these notes, and
  another with the review fixes (the language is read before SceShellCore is
  stopped; the signal queue is not closed before waiting for the patch in
  progress; the old watcher is also closed through its pid file).
- The name is now `120hz-force` (ELF, process, log, pid file, server mark
  `120hz-force-srv`). The old `ps5120hz-srv` mark is still recognised, and the old
  watcher is closed when the new version loads.
- The language comes from `sceSystemServiceParamGetInt` (Spanish with 3 or 20, English
  with anything else), also in the shellcode (`shellcode_lang` stub, written by the
  injector).
- On SIGTERM, the server finishes the patch in progress under the mutex and exits, and
  the watcher forwards it to our servers. `kill_last_pid` and the watcher use SIGTERM
  and only then SIGKILL.
- The README describes loading with elfldr or ps5-payload-manager, the processes that
  show up and how to stop it, and includes a compatibility table with only what was
  tested.

### v1.6.2 — Dec 9
- One commit, with license documentation only and no code changes.
- The compiled ELF files are distributed under the GPLv3 because they include `sigqueue`
  and elfldr (GPLv3). `NOTICE`, both READMEs and CLAUDE.md say so. `COPYING` (the GPLv3
  text) is added to the repo and to the release files.

### v1.6.1 — Dec 9
- Commits: `483cb49`, `276c2a1`, `2fc69ee`, `aca9eb5`, `9b3c8e5` (fixes from
  ponytail review v1), `2fcc918`, `4f49339`, `e947ae3`, `f9351a9` (fixes from
  review v2) and a last commit with this documentation.
- The memory scan covers the whole module (last chunk, chunk edges) and discards failed
  reads.
- The 120 Hz flag is per process, with a mutex so that two threads don't patch at once.
  The patch is applied on the same round in which `libSceVideoOut` loads.
- GetAppInfo, the game's GOT and the module-load hook are not redirected if the
  shellcode was not written. In that case `patch.elf` no longer says "Activo".
- System apps (`NPXS`) don't get the hook (`is_system_title_id`).
- Removed `checkPS4Pro`, the PS4 code, the vdec2 path, the mount-root/PreLaunchCheck
  shellcode, the console/`init_env` leftovers and the `onNewProcess` process dump.
- Added PC tests for `memory_scan` and the title IDs.

### v1.6.0 — Dec 8
- Commits: `baae095` (setting reader and PC tests), `e2ec851` (watcher),
  `ba238a2` (documentation), and `39664f7` and `b7b44bb` with the fixes from the
  two reviews (the watcher
  reaps its exited child processes and checks every `patch-server.elf`, and
  pugixml's license is in `NOTICE`, now shipped with the release).
- If ps-patch-system starts while ps5120hz is running, `ps5120hz.elf` shows a notice and
  turns itself off. The notice depends on its "Patch VideoOut for 120hz" option, read
  from its `!_settings.xml` with pugixml (read only).
- Loading ps5120hz while ps-patch-system is already running (`patch-web.elf`) shows the
  same notice.
- Added PC tests (`tests/run.sh`) and a `host-tests` CI job.

### v1.5.1 — Dec 8
- Commits: `130f965` (CHANGELOG), `189d506` (notice), `da96355` (launcher),
  `9e40268` (notes) and a last commit with the review fixes.
- `ps5120hz.elf` shows a notice once per game if 120 Hz could not be turned on because
  the system says that this video output does not support it. It is checked when the
  game registers its buffers (`sceVideoOutRegisterBuffers`). An error code doesn't
  count, so the false notice fixed in v1.4.1 does not come back.
- The launcher is more robust when it looks for ps-patch-system:
  - It validates each entry of the thread listing (`ki_structsize` > 0 and a whole
    `kinfo_proc`).
  - It treats any failure to check a port as "cannot tell" and exits without touching
    anything.
  - If it only finds port 23900 or 23916 taken, it says that the port is in use instead
    of claiming that it is ps-patch-system.
- Added this CHANGELOG.
- Also includes `6536ef9` (v1.5 review fixes, pushed to `main` without a release of
  their own). PS4 skips are logged in the debug build and the README explains
  non-standard title IDs.

### v1.5.0 — Dec 8
- `e742b77`: PS4 games are left alone.

### v1.4.1 — Dec 8
- `81bced2`: the normal build only shows its notice when 120 Hz is really on (fixes the
  false "Tu pantalla no admite 120Hz" notice).
- `804409f`: **v1.4.0 review fixes** made after v1.4.0 was published, which is why they
  are in the v1.4.1 tag and not in v1.4.0. It contains only documentation (README),
  comments and a compile-time check (`static_assert` that `OWN_SERVER_MARK` fits in
  `ki_tdname`). It does not change behaviour, so the v1.4.0 ELF does the same. History
  was not rewritten, so as not to move tags that were already published.

### v1.4.0 — Dec 8
- `0e06284`: exits without touching anything if ps-patch-system is running.

### v1.3
- Does not exist (it was dropped).

### v1.2.0 — Dec 8
- `c4117eb`: two ELFs, `ps5120hz.elf` (normal) and `ps5120hz-debug.elf` (debug).

### v1.1.0 — Dec 8
- `b492b7c`, `ce102c3`: payload renamed to `ps5120hz.elf`; compatibility table
  (Pragmata, firmware 13.60).

### v1.0.0 — Dec 8
- `9507164` … `1d0dc7b`: first version (`force120-prospero.elf`), CI and releases.
