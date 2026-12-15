## What's new in v1.6.8
- **Reboot the PS5 to update or reload 120hz-force.** If it was already loaded
  since the console was turned on, it now touches nothing and asks you to
  reboot. The cache of patched offsets is rebuilt once after updating
  (untested on a PS5).
- The video patch now also reaches PRX modules a game loads later, and the game
  stays paused during the whole initial patch (untested on a PS5).
- `patch-server.elf` only listens on `127.0.0.1` and only replaces servers that
  carry 120hz-force's mark (untested on a PS5).
- Many robustness fixes: size and bounds checks before writing into
  `SceShellCore` and games, safer process listing, cleaner SIGTERM handling,
  stricter shellcode generator, and pinned CI actions (untested on a PS5).

**[How to install](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.md#usage)**

---

## Novedades en v1.6.8
- **Para actualizar o recargar 120hz-force, reinicia la PS5.** Si ya se cargó
  desde que se encendió la consola, ahora no toca nada y avisa de que hay que
  reiniciar. La caché de offsets parcheados se rehace una vez tras actualizar
  (sin probar en una PS5).
- El parche de vídeo llega también a los módulos PRX que el juego carga más
  tarde, y el juego queda en pausa durante todo el parche inicial (sin probar
  en una PS5).
- `patch-server.elf` solo escucha en `127.0.0.1` y solo sustituye servidores con
  la marca de 120hz-force (sin probar en una PS5).
- Muchos arreglos de robustez: comprobaciones de tamaño y límites antes de
  escribir en `SceShellCore` y en los juegos, recorrido de procesos más seguro,
  SIGTERM más limpio, generador de shellcode más estricto y acciones del CI
  fijadas (sin probar en una PS5).

**[Cómo instalar](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.es.md#uso)**
