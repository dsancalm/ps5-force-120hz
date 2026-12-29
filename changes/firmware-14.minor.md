- Firmware 14.00 to 14.42 is no longer blocked: ps5-payload-sdk is updated and the
  `SceShellCore` pattern of 14.40 is added (untested on a PS5 with 14.xx; on one with
  13.60 it still works). On 14.10 the payload was reported to close earlier with "Could
  not check whose process patch-server.elf is"; the cause is not known yet.
- The debug log records whether `SceShellCore` was patched, and why the owner of a
  `patch-server.elf` process could not be checked.
---
- El firmware 14.00 a 14.42 deja de estar bloqueado: se actualiza ps5-payload-sdk y se
  añade el patrón de `SceShellCore` de la 14.40 (sin probar en una PS5 con 14.xx; en una
  con 13.60 sigue funcionando). En la 14.10 se ha reportado que el payload se cierra
  antes con «No se pudo comprobar de quién es el proceso patch-server.elf»; la causa aún
  no se conoce.
- El log de la versión debug indica si `SceShellCore` se parcheó y por qué no se pudo
  comprobar de quién es un proceso `patch-server.elf`.
