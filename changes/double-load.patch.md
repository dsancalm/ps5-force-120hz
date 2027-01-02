- Loading the payload twice without a reboot now says that it was already loaded, also on
  firmware 13.60 and 14.10. Before, it could say that it was not possible to check whose
  process `patch-server.elf` was (tested on one PS5 with firmware 13.60; untested on
  14.10). The same fix lets 120hz-force stop its own server on those firmwares if
  ps-patch-system starts later (untested on a PS5).
---
- Al cargar el payload dos veces sin reiniciar, el aviso indica ahora que ya se había
  cargado, también en los firmwares 13.60 y 14.10. Antes podía indicar que no se pudo
  comprobar de quién era el proceso `patch-server.elf` (probado en una PS5 con firmware
  13.60; sin probar en la 14.10). Con el mismo arreglo, 120hz-force ya puede cerrar su
  servidor en esos firmwares si ps-patch-system arranca después (sin probar en una PS5).
