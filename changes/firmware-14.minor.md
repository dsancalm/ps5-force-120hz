- Firmware 14.00 to 14.42 is no longer blocked: ps5-payload-sdk is updated and the
  `SceShellCore` pattern of 14.40 is added (tested on one PS5 with 14.10 and one with
  13.60; other 14.xx versions are untested). If the payload is loaded twice without
  restarting the console, it may show "Could not check whose process patch-server.elf
  is": restart the PS5 and load it only once.
- The debug log records whether `SceShellCore` was patched, and why the owner of a
  `patch-server.elf` process could not be checked.
---
- El firmware 14.00 a 14.42 deja de estar bloqueado: se actualiza ps5-payload-sdk y se
  añade el patrón de `SceShellCore` de la 14.40 (probado en una PS5 con 14.10 y en una con
  13.60; las demás versiones 14.xx están sin probar). Si el payload se carga dos veces sin
  reiniciar la consola, puede mostrar «No se pudo comprobar de quién es el proceso
  patch-server.elf»: se debe reiniciar la PS5 y cargarlo una sola vez.
- El log de la versión debug indica si `SceShellCore` se parcheó y por qué no se pudo
  comprobar de quién es un proceso `patch-server.elf`.
