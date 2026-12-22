## What's new in v2.0.0
- **Games no longer wait for a slow search to get 120 Hz.** `patch-server.elf`
  used to search the game's whole memory, with the game stopped, to find where
  it calls the video functions. It now reads that from the game's import table
  and goes straight there; the old search only runs, once, if a table can't be
  read or what it points to can't be hooked (untested on a PS5).
- A video hook that fails to be written is tried again the next time the game
  loads a module, instead of leaving that game without 120 Hz (untested on a PS5).
- `120hz-force-debug.elf` logs how long each game was kept stopped
  (`stopped for … ms`) (untested on a PS5).

**[How to install](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.md#usage)**

---

## Novedades en v2.0.0
- **Los juegos ya no esperan a una búsqueda lenta para salir a 120 Hz.**
  `patch-server.elf` recorría toda la memoria del juego, con el juego parado,
  para encontrar dónde llama a las funciones de vídeo. Ahora lo lee de la tabla
  de importaciones del juego y va directo; la búsqueda anterior solo se usa, una
  vez, si una tabla no se puede leer o lo que señala no se puede enganchar (sin
  probar en una PS5).
- Si falla la escritura de un hook de vídeo, se reintenta la siguiente vez que el
  juego carga un módulo, en vez de dejar ese juego sin 120 Hz (sin probar en una
  PS5).
- `120hz-force-debug.elf` apunta en su log cuánto estuvo parado cada juego
  (`stopped for … ms`) (sin probar en una PS5).

**[Cómo instalar](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.es.md#uso)**
