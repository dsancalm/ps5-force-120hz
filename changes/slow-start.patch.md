- Some games no longer stay frozen for several seconds on start-up. On firmware 14.10,
  two of them waited 4 and 16 seconds: the list of functions they use could not be read,
  so their whole memory was searched. That search now makes far fewer reads. The idea of
  reading in bigger pieces, once for all functions, is also in ps-patch-system PR 56, by
  edgar1016 (untested on a PS5; the time saved is not measured).
- The debug build logs which part of a game had to be searched and why.
---
- Algunos juegos dejan de quedarse parados varios segundos al arrancar. En el firmware
  14.10, dos de ellos esperaron 4 y 16 segundos: no se pudo leer la lista de funciones
  que usan y se recorrió toda su memoria. Esa búsqueda hace ahora muchas menos lecturas.
  La idea de leer en trozos más grandes, una sola vez para todas las funciones, está
  también en el PR 56 de ps-patch-system, de edgar1016 (sin probar en una PS5; el tiempo
  que ahorra no está medido).
- La versión debug anota en su log qué parte de un juego hubo que recorrer y por qué.
