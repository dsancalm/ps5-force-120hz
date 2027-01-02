- Some games and apps should no longer stay frozen for several seconds on start-up (this
  is untested on a PS5 and the time saved is not measured; on one with firmware 13.60,
  games that did not have the problem still start as before). On firmware 14.10, two of them
  waited 4 and 16 seconds, because the list of functions they use could not be read and
  their whole memory was searched. That search now makes far fewer reads. ps-patch-system
  PR 56, by edgar1016, also reads in bigger pieces, once for all functions.
- The debug build logs which part of a game had to be searched and why.
---
- Algunos juegos y aplicaciones ya no deberían quedarse parados varios segundos al
  arrancar (esto está sin probar en una PS5 y el tiempo que ahorra no está medido; en una
  con firmware 13.60, los juegos que no tenían el problema arrancan igual). En el firmware
  14.10, dos de ellos esperaron 4 y 16 segundos, porque no se pudo leer la lista de
  funciones que usan y se recorrió toda su memoria. Esa búsqueda hace ahora muchas menos
  lecturas. El PR 56 de ps-patch-system, de edgar1016, también lee en trozos más grandes,
  una sola vez para todas las funciones.
- La versión debug anota en su log qué parte de un juego hubo que recorrer y por qué.
