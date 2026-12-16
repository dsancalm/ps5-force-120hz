# Revisión del repositorio

Base revisada: `44133a9a642be35d9ecb15126e52321cfa917168`. Esta revisión documenta problemas preexistentes y las correcciones aplicadas en esta rama. Se ha supuesto el uso previsto: una PS5, un servidor residente y juegos que cargan módulos durante su ejecución.

## Hallazgos y correcciones

1. **No se reintenta una escritura fallida de los hooks** (`patch-server/server_120hz_patch.cpp:14-35`, `patch-server/server_patch.cpp:196-222`).
   - **Qué hace:** busca las importaciones de VideoOut de cada módulo y las redirige al hook.
   - **Problema:** si `userland_copyin` falla, solo se imprime un mensaje; aun así, el módulo se registra como procesado. En la siguiente carga se omite mientras conserve la misma dirección. Una búsqueda sin resultado también es indistinguible de un fallo de lectura.
   - **Solución:** propagar los fallos de lectura/escritura y registrar el módulo solo cuando el escaneo y las escrituras aplicables hayan terminado. Distinguir «símbolo ausente» de «lectura fallida» para no reintentar indefinidamente módulos que no lo importan.
   - **Corrección:** solo se registra el módulo tras escaneos completos y escrituras correctas. Las pruebas simulan fallos de lectura y escritura y su posterior recuperación; un símbolo no resuelto también se reintenta.

2. **La copia de seguridad puede fallar sin que el parche se entere** (`shared/file.c:73-92`, `patch/patch_shellcore.c:77-80,201-207,345-348`).
   - **Qué hace:** guarda los bytes o punteros originales de ShellCore antes de parchearlos, para restaurarlos al volver a ejecutar el payload.
   - **Problema:** `write_file` ignora errores de `fclose`, donde puede fallar el vaciado de datos, y sus tres llamadas ignoran también el resultado de escritura. Por ejemplo, con almacenamiento lleno se puede aplicar el parche sin una copia válida.
   - **Solución:** comprobar tanto el cierre como la escritura, conservar la copia anterior con un archivo temporal y reemplazo atómico, y no aplicar el parche si no se ha guardado correctamente la copia necesaria. Verificar las garantías de persistencia del sistema de archivos de PS5.
   - **Corrección:** el archivo temporal se escribe, vacía, sincroniza y cierra antes del reemplazo. Si falla la copia o una copia existente no puede restaurarse, se detiene ese parche. Las pruebas simulan fallos de escritura, sincronización, cierre y reemplazo y verifican que se conserva la copia anterior.

3. **El escáner admite patrones más largos que su solapamiento** (`shared/memory.h:8`, `shared/memory_scan.c:13-16,80-97`).
   - **Qué hace:** busca firmas en bloques de 8192 bytes, con 64 bytes repetidos para encontrar firmas que cruzan un límite.
   - **Problema:** `PatternCompile` admite hasta 256 bytes, pero una firma de 66 bytes que empiece en el último byte de un bloque necesita 65 bytes del siguiente. No cabe en el primer bloque ni empieza dentro del segundo, por lo que se pierde. Las firmas actuales inspeccionadas son más cortas; el defecto afecta a usos futuros de la interfaz.
   - **Solución:** dimensionar el solapamiento para `PATTERN_MAX_BYTES - 1`, o rechazar explícitamente firmas que excedan la garantía. Añadir pruebas en ambos lados del límite, incluyendo 65 y 66 bytes.
   - **Corrección:** el solapamiento se calcula a partir de la longitud de la firma, hasta el máximo admitido. Las pruebas incluyen firmas de 65, 66 y 256 bytes en el límite.

## Verificación y límites

- `sh tests/run.sh`: todas las pruebas de escritorio pasaron, con AddressSanitizer y UndefinedBehaviorSanitizer; submódulos inicializados en las versiones fijadas.
- Se revisaron los flujos de carga, servidor, señales, exploración de memoria, copias de seguridad, scripts de compilación y pruebas, aplicando criterios de corrección, seguridad, carga, pruebas, rendimiento y simplicidad.
- No se compiló el payload PS5 ni se ejecutó en hardware: no se preparó el SDK/toolchain. La compatibilidad de las operaciones de archivo y el flujo de parcheo requieren confirmación en consola. La sincronización del archivo no garantiza por sí sola la persistencia del directorio ante un corte de corriente.
- El servidor acepta conexiones solo en loopback. Su lectura sin timeout es una decisión documentada en `CLAUDE.md`, con el riesgo conocido de que un cliente local incompleto bloquee la atención a otros clientes; no se clasifica aquí como regresión.

**Dictamen:** los tres hallazgos están corregidos en el código; la validación en PS5 sigue pendiente.
