# Cómo funciona

**🌐 [English](how-it-works.md) · Español**

[← README](../README.es.md)

El forzado de 120 Hz son dos parches que trabajan juntos, exactamente como en el
proyecto original:

1. **Desbloqueo del atributo HFR en `SceShellCore`.**
   Se instala un hook sobre `GetAppInfo` que, por cada juego de PS5 que se lanza, activa
   los bits `kHFR` y `kVRR` de sus atributos de aplicación. Así el sistema acepta
   alta tasa de refresco / VRR para ese título.

2. **Reconfiguración de la salida de vídeo dentro del juego.**
   `SceShellCore` avisa al payload residente cada vez que arranca un juego. El
   payload inyecta en el proceso del juego un hook sobre `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` que llama a `sceVideoOutConfigureOutput` con el
   modo de 120 Hz cuando el televisor lo soporta
   (`sceVideoOutIsOutputSupported`).

   Desde la v2.0.0 el payload encuentra dónde llama el juego a esas funciones en
   la tabla de importaciones de cada uno de sus módulos, en vez de recorrer toda
   la memoria del juego con él parado, que en un juego grande era muy lento. Solo
   escribe donde la tabla y el contenido actual coinciden; si una tabla no se
   puede leer, o lo que señala no se puede enganchar, usa una vez la búsqueda
   anterior. La versión debug apunta en su log cuánto estuvo parado cada juego
   (`stopped for … ms`). En una PS5 con la v2.0.0, el juego PPSA02530 salió a
   120 Hz y estuvo parado 11 ms al arrancar y de 1 a 5 ms en cada carga de un
   módulo; otros firmwares están sin probar.

El payload desplegable (`120hz-force.elf`) es un *bundle*: al ejecutarse,
lanza mediante el elfldr de Prospero sus dos componentes internos:

- `patch-server.elf` — residente; escucha solo en loopback (`127.0.0.1:23916`),
  recibe los avisos e inyecta el parche de vídeo (también en los PRX que el
  juego cargue más tarde).
- `patch.elf` — se ejecuta una vez; parchea `SceShellCore` (hooks de atributo HFR
  y de aviso de nuevos procesos).

Después, `120hz-force.elf` se queda vigilando por si arranca ps-patch-system
(desde la v1.6, ver [Si ps-patch-system arranca después](ps-patch-system.es.md#si-ps-patch-system-arranca-después)).

## Procesos que quedan en marcha

Después quedan dos procesos en marcha, y es normal: `120hz-force.elf` (el
vigilante, ver [Si ps-patch-system arranca después](ps-patch-system.es.md#si-ps-patch-system-arranca-después);
se llama así también en la versión debug) y `patch-server.elf` (el servidor
residente que mete el parche en cada juego). `patch.elf` parchea
`SceShellCore` y termina enseguida. Una lista de procesos como la de
ps5-payload-manager muestra esos dos.

## Ficheros que escribe

Todo va en `/data/user/patch_backup/`:

- Una pequeña caché de offsets parcheados (heredada del proyecto original), para
  acelerar relanzamientos. La escriben las dos versiones.
- `120hz-force-watch.pid`, el identificador de proceso del vigilante. Lo escriben
  las dos versiones.
- `120hz-force.log`, el registro de eventos. Solo lo escribe la versión debug.

## Juegos de PS4: no se tocan

Desde la v1.5, si el juego que se lanza es de **PS4**, 120hz-force **no hace nada**
con él: no activa `kHFR`/`kVRR` en sus atributos ni inyecta el parche de
`sceVideoOut`. El juego arranca exactamente como sin el payload.

Se distingue por el prefijo del *title ID*: `CUSA`, `PCJS`, `PLJM` y `PLJS`
(según la [wiki de PS4](https://www.psdevwiki.com/ps4/Game_ID)), más `PCAS`,
`PLAS`, `PCKS` y `PLKS` (prefijos de PS4 de Asia/Corea que esa página no
recoge; no verificados). Ninguno coincide con los de PS5 (`PPSA`, `ECAS`,
`ELAS`, `ELJM`, según la [wiki de PS5](https://playstationdev.wiki/ps5devwiki/index.php/Title_IDs)).
Como consecuencia, el caso especial heredado para la colección de Uncharted de
PS4 ya no se aplica. Un juego de PS4 con un title ID fuera de esa lista (por
ejemplo, homebrew o fPKG con un ID inventado) no se reconoce como PS4 y se trata
como un juego de PS5.

Desde la v1.6.1, las apps del sistema (title ID `NPXS`) tampoco reciben el
parche de `sceVideoOut` ni el aviso de 120 Hz.
