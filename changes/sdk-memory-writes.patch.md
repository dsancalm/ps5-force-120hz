- The functions based on code without a license are gone from the ELF files:
  writing into the system and the games, and reading the firmware version, now use
  ps5-payload-sdk (untested on a PS5).
- On firmware above 8.20, what is written is read back: if it didn't get there, the
  payload reports the failure instead of "Active" (untested on a PS5).
---
- Los ELF ya no llevan las funciones basadas en código sin licencia: escribir en el
  sistema y en los juegos, y leer la versión de firmware, usa ahora ps5-payload-sdk
  (sin probar en una PS5).
- En firmwares por encima de 8.20 se relee lo escrito: si no ha llegado, el payload
  avisa del fallo en vez de decir «Activo» (sin probar en una PS5).
