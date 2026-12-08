# Revisión ponytail v1 (2026-12-08)

Auditoría del repositorio completo sobre `7fcb02b`. Informe de solo lectura: no cambia código.

**Qué hace el repositorio:** genera un payload ELF para una PS5 con jailbreak. Ese payload parchea `SceShellCore` para activar los bits HFR/VRR de los juegos de PS5. Después, un servidor residente engancha `sceVideoOut` dentro de cada juego para pedir 120 Hz.

**Carga supuesta:** una consola y un usuario, con un juego cada vez. A eso se suman los procesos del sistema y las apps que arrancan a la vez que el juego.

## Must fix

1. **El escaneo de memoria nunca mira el último bloque de 8 KiB** (`shared/memory.c:29`, `:34`, `:65`)
   - **Qué es:** `pid_chunk_scan` y `pid_chunk_scan_data` leen la memoria de otro proceso en bloques de 8 KiB. Buscan un patrón de código o el valor de un puntero.
   - **Problema:** el bucle `i < mem_sz - chunk_size` se salta siempre el último bloque completo y el resto. Ejemplo: en un módulo de 96 KiB, los bytes 88–96 KiB nunca se leen. Tampoco encuentra un patrón que cruce el borde entre dos bloques, ni un puntero en el offset 8184 de un bloque (`j < chunk_size - data_sz`). Si `mem_sz` es menor que 8 KiB, la resta da la vuelta y el bucle no termina.
   - **Arreglo:** recorre con `i < mem_sz` y lee `min(chunk_size, mem_sz - i)` bytes. Solapa cada bloque con el anterior unos 64 bytes. Compara hasta `j <= n - data_sz`. Añade un test en el PC con un `userland_copyout` falso y el valor justo al final del módulo.
   - **Si no se arregla:** cuando la ranura de importación de `sceVideoOutOpen` cae en esa zona, `relocate_symbol_to_hook_` no la encuentra. Ese juego se queda sin 120 Hz y la versión normal no avisa.

2. **Un solo indicador de «120 Hz ya parcheado» para todos los procesos** (`patch-server/server_patch.cpp:123-155`, `patch-server/patch_reg.cpp:55`)
   - **Qué es:** `m_hfr_patched` evita instalar dos veces el hook de VideoOut.
   - **Problema:** es un único `bool` global, aunque el comentario dice «mark patched for this pid». Un caso: una app que carga `libSceVideoOut` y sigue viva arranca primero, por ejemplo una de música en segundo plano. No está comprobado que alguna lo haga. Esa app pone el indicador a `true`. Después arranca el juego, y `remove_stale_pids` no lo baja porque la app sigue viva. El juego nunca recibe el hook. Además, el hilo del servidor y el hilo principal leen y escriben el indicador sin el mutex.
   - **Arreglo:** guarda el indicador por pid en el registro que ya existe, por ejemplo `is_patched(pid, 1, sid("#hfr"))` y `mark_patched(...)`. Así se borran el campo y el reinicio en `remove_stale_pids`.
   - **Si no se arregla:** algunos juegos no reciben 120 Hz según lo que esté abierto, sin ningún aviso.

## Should fix

3. **`checkPS4Pro` toca juegos de PS4** (`host/shellcode/shellcore_attribute.cpp:96`, `:139`, `:153`, `:167`)
   - **Qué es:** es una función heredada que quita el modo PS4 Pro a los títulos que aparecen en `/data/user/disable_ps4_pro.txt`.
   - **Problema:** `enableHFR` respeta `is_ps4_title_id`, pero `checkPS4Pro` no lo hace. La misma regla se aplica de dos formas. Si queda ese fichero de ps-patch-system, que usa la misma ruta `BASE_PATH`, ps5120hz cambia juegos de PS4. El proyecto documenta que los ignora. Además, abre un fichero en cada llamada a GetAppInfo dentro de `SceShellCore`. El README no menciona esta función.
   - **Arreglo:** borra `checkPS4Pro` y sus tres llamadas. Borra también `shared/match.c` del shellcode y el símbolo `fgets`.
   - **Si no se arregla:** un usuario que viene de ps-patch-system pierde el modo Pro en un juego de PS4 sin saber por qué.

4. **No hay test de `is_ps4_title_id`** (`shared/ps4_title.h`)
   - **Qué es:** decide qué juegos se dejan sin tocar. La usan el shellcode de `SceShellCore` y el servidor.
   - **Problema:** es una función pura, sin dependencias de la PS5, y ningún test falla si alguien la rompe. Si un cambio en la rama `PLJM`/`PCJS` deja pasar un prefijo de PS4, ese juego recibe los bits HFR.
   - **Arreglo:** añade un `tests/ps4_title_test.cpp` a `tests/run.sh` con `CUSA`, `PLJM`, `PCJM` (no es PS4), `PPSA`, la cadena vacía y una de 3 caracteres.
   - **Si no se arregla:** el próximo cambio en esa lista se descubre en la consola de un usuario.

5. **La ruta de vdec2 / «Big Collection» está muerta pero sigue instalando hooks** (`patch-server/server_120hz_patch.cpp`, `patch-server/server_patch.cpp:115-150`, `host/shellcode/user_videoout_120hz.cpp`)
   - **Qué es:** es un arreglo para una colección de PS4: limita el vsync mientras se decodifica vídeo.
   - **Problema:** `isUCC` solo lista IDs `CUSA` (PS4), y los títulos de PS4 ya se descartan antes. `g_isBigCollection` nunca vale `true`. Aun así, en cada juego de PS5 que carga `libSceVideodec2`, el servidor pone ese módulo en RWX y engancha `sceVideodec2CreateDecoder/DeleteDecoder`. Los hooks no hacen nada.
   - **Arreglo:** borra `isUCC`, `ucc`, los campos `m_vdec2*`, `apply_vdec2_hooks`, la lista `vdec2_symlist`, los dos hooks y `g_isBigCollection`. Son unas 100 líneas.
   - **Si no se arregla:** hay escrituras en memoria del juego que no aportan nada y que pueden romper si cambia el módulo.

6. **Shellcode de `SceShellCore` sin uso** (`host/shellcode/shellcore_mountroot.cpp`, `shared/strstrid.hpp`, `host/shellcode_gen.cpp:604-625`)
   - **Qué es:** son los hooks de mount-root y PreLaunchCheck de ps-patch-system.
   - **Problema:** `patch_shellcore.c` dice que esos parches se quitaron, y nada enlaza esas funciones. Aun así se compilan y se escriben en el `eh_frame` de `SceShellCore`, que tiene un tamaño limitado.
   - **Arreglo:** borra los dos ficheros, el `#include` en `shellcode/shellcore.cpp` y los stubs `__export_mount_root_original`/`PreLaunchCheck*`.
   - **Si no se arregla:** el shellcode ocupa más espacio en `eh_frame` del que necesita.

7. **Código de consola PS4 en una compilación solo de PS5** (`patch/patch_shellcore.c:308-380` y todos los `is_ps4`)
   - **Qué es:** son los parches de PS4 (phone home, patrones de PS4, `__export_PS4_GetAppInfoHook`).
   - **Problema:** el `CMakeLists.txt` raíz falla si no es `PROSPERO`, así que `is_ps4` siempre vale `false` y `__ORBIS__` nunca está definido.
   - **Arreglo:** borra `patch_shellcore_ps4_phone_home`, `ps4_patterns`, `get_ps4_attr`, el hook de PS4 y la variable `is_ps4`. Son unas 110 líneas.
   - **Si no se arregla:** quien lea `patch_shellcore.c` tiene que descartar a mano la mitad de las ramas.

8. **Restos de la consola y de `init_env`** (`patch-server/patch_signal.cpp:61-67`, `:105-121`, `host/shellcode/user_load_prx.cpp`)
   - **Qué es:** era una forma de redirigir la salida del juego a la consola del payload.
   - **Problema:** `open_console_from_existing_fd` empieza con `return;`, y la única llamada a `upload_init_env_ptr` está comentada (`server_patch.cpp:198`). Aun así, el servidor abre `/dev/console` y resuelve `__sys_rdup` y `dup2` en cada juego.
   - **Arreglo:** borra las dos funciones, `__export_init_env_hook`, `payload_console_fd` y esos dos símbolos. Son unas 40 líneas.
   - **Si no se arregla:** se resuelven símbolos que nunca se usan en cada arranque de un juego.

9. **Volcado de la tabla de procesos en cada proceso nuevo** (`host/shellcode/shellcore_onNewProcess.cpp:81-220`)
   - **Qué es:** es el hook `onNewProcess` dentro de `SceShellCore`.
   - **Problema:** antes de avisar al servidor, recorre todos los procesos. Por cada uno llama a `sceKernelGetProcessName` y `sceKernelGetAppInfo` e imprime una línea. Solo sirve para depurar, y retrasa cada arranque de proceso del sistema. El segundo bucle llama a `sceKernelGetAppInfo(clientPid)` en cada vuelta, con el mismo resultado.
   - **Arreglo:** borra el primer bucle, `state_abbrev` y `MiB`. Saca `sceKernelGetAppInfo(clientPid)` fuera del segundo bucle.
   - **Si no se arregla:** cada proceso nuevo de la consola paga ese recorrido dentro de `SceShellCore`.

## Nice to have

10. **Restos pequeños** (varios ficheros)
    - **Qué es:** son sobras del fork.
    - **Problema:**
      - `split_hex` y `split_ver` (`shared/memory.cpp`) no tienen ninguna llamada.
      - `get_app_metadata` en `server_patch.cpp:168` descarta su resultado (`(void)meta`).
      - `mod_n` siempre vale 0 y su comentario dice «1».
      - Hay un `switch` vacío sobre `libc.prx` y `libSceVideoOut.sprx`.
      - `enabled` es una constante `true` y lleva una rama `if (!enabled)`.
      - El macro `print_load_const` no se usa.
    - **Arreglo:** borra todo eso. El comportamiento no cambia.
    - **Si no se arregla:** queda ruido al leer el código, nada más.

## Resumen

**Veredicto:** arregla primero el 1 y el 2. Los dos dejan juegos sin 120 Hz sin ningún aviso.

**Lean:** se pueden quitar unas 530 líneas y ninguna dependencia.

**No revisado:**
- Los tests no se pudieron correr. Los submódulos no estaban descargados en local (`clang++: error: no such file or directory: 'extern/reader/pugixml/pugixml/src/pugixml.cpp'`).
- No se leyeron a fondo `host/shellcode_gen.cpp` (solo las partes citadas), `shared/proc_rw.c`, `shared/dynlib.c`, `shared/app_metadata.c`, `shared/my_assert.cpp`, `cmake/` ni `extern/`.
- Este informe no incluye una revisión de seguridad del puerto del servidor ni del workflow de CI.
- Nada de esto está probado en una PS5. Los arreglos 1, 2, 5 y 9 cambian el comportamiento en la consola y hay que probarlos allí.
