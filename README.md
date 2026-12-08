# ps5-force-120hz

Payload ELF independiente para **PS5 con jailbreak** cuyo único propósito es
**forzar la salida a 120 Hz en los juegos**. Al cargarlo, aplica el parche de
120 Hz y nada más: no trae toolbox, ni servidor web, ni instalador de paquetes,
ni parches XML, ni bloqueo de actualizaciones.

Es un *fork reducido* de [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system)
(Apache-2.0), del que se ha extraído exclusivamente la funcionalidad de 120 Hz.
Esta es la misma técnica que [onionHEN](https://github.com/aydencharles/onionHEN)
acredita a ese proyecto para su opción de «Forced 120Hz».

> ⚠️ Solo para consolas que **ya tienen jailbreak**. Este payload **no** incluye
> ningún exploit de kernel: necesitas cargarlo con tu cadena de exploit habitual.

---

## Cómo funciona

El forzado de 120 Hz son dos parches que trabajan juntos, exactamente como en el
proyecto original:

1. **Desbloqueo del atributo HFR en `SceShellCore`.**
   Se instala un hook sobre `GetAppInfo` que, por cada juego que se lanza, activa
   los bits `kHFR` y `kVRR` de sus atributos de aplicación. Así el sistema acepta
   alta tasa de refresco / VRR para ese título.

2. **Reconfiguración de la salida de vídeo dentro del juego.**
   `SceShellCore` avisa al payload residente cada vez que arranca un juego. El
   payload inyecta en el proceso del juego un hook sobre `sceVideoOutOpen` /
   `sceVideoOutRegisterBuffers` que llama a `sceVideoOutConfigureOutput` con el
   modo de 120 Hz cuando el televisor lo soporta
   (`sceVideoOutIsOutputSupported`).

El payload desplegable (`force120-prospero.elf`) es un *bundle*: al ejecutarse,
lanza mediante el elfldr de Prospero sus dos componentes internos:

- `patch-server.elf` — residente; recibe los avisos e inyecta el parche de vídeo.
- `patch.elf` — se ejecuta una vez; parchea `SceShellCore` (hooks de atributo HFR
  y de aviso de nuevos procesos).

## Firmwares soportados

Heredados de ps-patch-system:

- **PS5 3.00 – 12.70**: confirmados por el proyecto original.

El código incluye además offsets para firmwares más nuevos (p. ej. 13.xx), pero
**no están confirmados**. No se ha podido probar en hardware real en este
repositorio (ver *Limitaciones*).

## Compilar

El binario lo compila automáticamente **GitHub Actions**
(`.github/workflows/build.yml`) en cada *push*; el ELF queda como *artifact* y,
en `main`, como *release*.

Para compilar en local necesitas:

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) → `PS5_PAYLOAD_SDK`
- [ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew) → `PS4_PAYLOAD_SDK`
  (solo lo usa el generador de *shellcode*; el payload es solo PS5)
- `keystone` y `zydis` instalados (el generador enlaza `-lkeystone -lZydis`)

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
# salida: build_ps5/force120/force120-prospero.elf
```

## Uso

1. Ejecuta tu exploit de kernel y arranca un `elfldr` escuchando en el puerto
   **9021** ([ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
2. Carga tu `kstuff` como de costumbre.
3. Envía `force120-prospero.elf` al loader.
4. Lanza un juego: debería salir a 120 Hz si tu televisor y el juego lo permiten.

El payload guarda una pequeña caché de offsets parcheados en
`/data/user/patch_backup` (heredado del proyecto original) para acelerar
relanzamientos.

## Limitaciones

- **No probado en hardware real.** Este repositorio solo verifica que el proyecto
  compila; el comportamiento en consola no se ha podido comprobar aquí.
- Que un juego llegue realmente a 120 Hz depende del propio juego, del televisor
  y del firmware.
- No incluye exploit: requiere una PS5 ya con jailbreak.

## Créditos

- [illusionyy / ps-patch-system](https://github.com/illusionyy/ps-patch-system) —
  fuente original del parche de 120 Hz; este proyecto es una reducción suya.
- [onionHEN](https://github.com/aydencharles/onionHEN) — popularizó la opción de
  120 Hz forzados y acredita a ps-patch-system.
- [John Törnblom](https://github.com/john-tornblom) — ps5-payload-sdk, elfldr y la
  implementación de `sigqueue`.
- [idlesauce](https://github.com/idlesauce) — truco de escritura de memoria
  `proc_rw` en firmwares 8.20+.

## Licencia

[Apache-2.0](LICENSE), igual que el proyecto del que deriva. Consulta
[`NOTICE`](NOTICE) para la atribución.
