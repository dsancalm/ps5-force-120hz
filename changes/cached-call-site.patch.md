- Loading the payload stops the console's menu for less time from the second load on.
  This applies to firmware 9.00 and above and to some older versions. The place to
  patch that an earlier load saved is now looked up first. Before, the patterns of
  other firmwares were searched for on every load. The idea comes from ps-patch-system
  PR 45, by mario-ttide (untested on a PS5; the time saved is not measured).
---
- Al cargar el payload, el menú de la consola queda parado menos tiempo a partir de
  la segunda carga. Se aplica a los firmwares 9.00 y superiores y a algunos
  anteriores. Ahora se consulta primero el lugar del parche que guardó una carga
  anterior. Antes se buscaban en cada carga los patrones de otros firmwares. La idea
  procede del PR 45 de ps-patch-system, de mario-ttide (sin probar en una PS5; el
  tiempo que ahorra no está medido).
