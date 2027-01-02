- If the console rejects 120 Hz with an error, a notice now says so: `Could not turn on
  120Hz: the console rejected it in this game.` Before, nothing was shown and the game
  stayed at 60 Hz. It is shown once per game, and only in games that register their
  buffers with `sceVideoOutRegisterBuffers`. The missing notice was reported by
  v0idwalker-ai855 in issue 28 (the notice itself is untested on a PS5; on one with
  firmware 13.60, Pragmata still goes to 120 Hz).
---
- Si la consola rechaza los 120 Hz con un error, ahora se muestra un aviso: `No se pudo
  activar 120Hz: la consola lo ha rechazado en este juego.` Antes no se mostraba nada y
  el juego se quedaba a 60 Hz. Se muestra una vez por juego, y solo en los juegos que
  registran sus buffers con `sceVideoOutRegisterBuffers`. La falta del aviso la reportó
  v0idwalker-ai855 en la issue 28 (el aviso en sí está sin probar en una PS5; en una con
  firmware 13.60, Pragmata sigue pasando a 120 Hz).
