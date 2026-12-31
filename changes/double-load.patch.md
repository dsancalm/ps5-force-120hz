- Loading the payload twice without a reboot on firmware 14.10 now says that it was
  already loaded. Before, it said that it could not check whose process
  `patch-server.elf` was. For the same reason, 120hz-force can now stop its own server on
  that firmware if ps-patch-system starts later (untested on a PS5).
---
- Al cargar el payload dos veces sin reiniciar en el firmware 14.10, el aviso indica
  ahora que ya se había cargado. Antes indicaba que no se pudo comprobar de quién era el
  proceso `patch-server.elf`. Por el mismo motivo, 120hz-force ya puede cerrar su
  servidor en ese firmware si ps-patch-system arranca después (sin probar en una PS5).
