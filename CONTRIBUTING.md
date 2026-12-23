**🌐 [English](#english) · [Español](#español)**

# Contributing

---

## English

### Reporting a game

Use the [compatibility report form](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml),
also when the game works: the compatibility table only lists what has been
reported.

### Reporting a bug

Open an [issue](https://github.com/dsancalm/ps5-force-120hz/issues) with your
firmware, the version of the ELF, the game and its PPSA ID, and the log of
`120hz-force-debug.elf` (`/data/user/patch_backup/120hz-force.log`). For a security
problem, follow [SECURITY.md](SECURITY.md) instead.

### Setting up and building

You don't need to build locally: **GitHub Actions**
(`.github/workflows/build.yml`) builds both ELFs on every pull request and leaves
them as an artifact.

To build on your machine (macOS arm64 or Linux x86_64) you need bash, git, curl,
tar, xz, make, python3 with `venv`, and clang. `setup-local.sh` downloads and builds
everything else with pinned versions inside `.local/` (git-ignored); nothing is
installed outside the repo. The CI runs the same script on Ubuntu 26.04.

```bash
git clone --recurse-submodules https://github.com/dsancalm/ps5-force-120hz.git
cd ps5-force-120hz
bash setup-local.sh
source .local/env.sh && bash build.sh
# output: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

With your own toolchain instead, you need `keystone` and `zydis` installed (the
shellcode generator links `-lkeystone -lZydis`),
[ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) and
[ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew). Only the shellcode
generator uses the PS4 one; the payload itself is PS5-only.

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/path/to/ps4-payload-sdk
./build.sh
```

`build.sh` builds the two variants, each in its own directory. CMake builds the
normal one by default and the debug one with `-DFORCE120HZ_DEBUG=ON`.
`host/shellcode_build.sh` generates the shellcode of both into
`host/generated/{release,debug}/`.

### Tests

They run on the PC, without any PS5 SDK; they need gcc and g++:

```bash
git submodule update --init --depth 1
sh tests/run.sh
```

They don't replace a console. If your change has not been tried on a PS5, say so in
the pull request.

### Code and commits

- C and C++ follow `.clang-format`. Keep to the style of the file you edit.
- Every message for the user goes in Spanish and English (`L10N` in
  `shared/lang.h`).
- One change per commit, titled `type: summary` (`feat`, `fix`, `docs`, `refactor`,
  `test`, `ci`, `chore`).
- If you change a submodule or a version in `setup-local.sh`, run
  `bash gen-notices.sh` and commit `THIRD-PARTY-NOTICES.md`: the CI fails if it is
  out of date.
- The READMEs and `docs/` have one file per language; change both.

### Pull requests

1. Branch from `main` and open the pull request against `main`.
2. If users will notice the change, add a note in
   `changes/<name>.<major|minor|patch>.md`: a list in English, a `---` line and the
   same list in Spanish. `major` breaks something that worked, `minor` adds
   something and `patch` fixes something. Documentation, CI and tests carry no note.
3. The tests and the build must pass.

Merging a pull request with a note publishes a new version as a pre-release: the CI
works out its number and writes its text and the changelog. Don't edit
`CHANGELOG.md` or create tags by hand.

### License of your contributions

Contributions are accepted under the license of the file they change: Apache-2.0,
or GPLv3 or later in `shared/sigqueue.*` (see [License](README.md#license)). Sign
off every commit with `git commit -s`: the `Signed-off-by` line means that you
accept the [Developer Certificate of Origin 1.1](https://developercertificate.org/).
If you add someone else's code, say where it comes from and under which license.

---

## Español

### Reportar un juego

Usa el [formulario de reporte de compatibilidad](https://github.com/dsancalm/ps5-force-120hz/issues/new?template=compatibility-report.yml),
también cuando el juego funcione: la tabla de compatibilidad solo recoge lo que se
ha reportado.

### Informar de un error

Abre un [*issue*](https://github.com/dsancalm/ps5-force-120hz/issues) con tu
firmware, la versión del ELF, el juego y su ID PPSA, y el log de
`120hz-force-debug.elf` (`/data/user/patch_backup/120hz-force.log`). Si es un
problema de seguridad, sigue [SECURITY.md](SECURITY.md#español).

### Preparar el entorno y compilar

No hace falta compilar en local: **GitHub Actions**
(`.github/workflows/build.yml`) compila los dos ELF en cada *pull request* y los deja
como *artifact*.

Para compilar en tu equipo (macOS arm64 o Linux x86_64) necesitas bash, git, curl,
tar, xz, make, python3 con `venv` y clang. `setup-local.sh` descarga y compila lo
demás con versiones fijas dentro de `.local/` (ignorado por git); no se instala nada
fuera del repositorio. El CI ejecuta el mismo script en Ubuntu 26.04.

```bash
git clone --recurse-submodules https://github.com/dsancalm/ps5-force-120hz.git
cd ps5-force-120hz
bash setup-local.sh
source .local/env.sh && bash build.sh
# salida: build_ps5/120hz-force/120hz-force.elf              (normal)
#         build_ps5_debug/120hz-force/120hz-force-debug.elf  (debug)
```

Si prefieres usar tu propia toolchain, necesitas `keystone` y `zydis` instalados (el
generador de *shellcode* enlaza `-lkeystone -lZydis`),
[ps5-payload-sdk](https://github.com/ps5-payload-dev/pacbrew-repo) y
[ps4-payload-sdk](https://github.com/ps4-payload-dev/pacbrew). El de PS4 solo lo usa
el generador de *shellcode*; el payload es solo de PS5.

```bash
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export PS4_PAYLOAD_SDK=/ruta/a/ps4-payload-sdk
./build.sh
```

`build.sh` compila las dos variantes, cada una en su directorio. CMake compila por
defecto la normal, y la de debug con `-DFORCE120HZ_DEBUG=ON`.
`host/shellcode_build.sh` genera el *shellcode* de ambas en
`host/generated/{release,debug}/`.

### Tests

Se ejecutan en el PC, sin ningún SDK de PS5; necesitan gcc y g++:

```bash
git submodule update --init --depth 1
sh tests/run.sh
```

No sustituyen a una consola. Si tu cambio no se ha probado en una PS5, dilo en la
*pull request*.

### Código y commits

- C y C++ siguen `.clang-format`. Respeta el estilo del fichero que edites.
- Todo mensaje para el usuario va en castellano e inglés (`L10N` en
  `shared/lang.h`).
- Un cambio por commit, con título `tipo: resumen` (`feat`, `fix`, `docs`,
  `refactor`, `test`, `ci`, `chore`).
- Si cambias un submódulo o una versión de `setup-local.sh`, ejecuta
  `bash gen-notices.sh` y añade al commit `THIRD-PARTY-NOTICES.md`: el CI falla si
  no está al día.
- Los README y `docs/` tienen un fichero por idioma; cambia los dos.

### Pull requests

1. Crea la rama desde `main` y abre la *pull request* contra `main`.
2. Si el usuario va a notar el cambio, añade una nota en
   `changes/<nombre>.<major|minor|patch>.md`: una lista en inglés, una línea `---` y
   la misma lista en castellano. `major` rompe algo que funcionaba, `minor` añade
   algo y `patch` arregla algo. Documentación, CI y tests no llevan nota.
3. Los tests y la compilación tienen que pasar.

Fusionar una *pull request* con nota publica una versión nueva como *pre-release*: el
CI calcula el número y escribe su texto y el changelog. No edites `CHANGELOG.md` ni
crees tags a mano.

### Licencia de tus aportaciones

Las aportaciones se aceptan bajo la licencia del fichero que cambian: Apache-2.0, o
GPLv3 o posterior en `shared/sigqueue.*` (ver [Licencia](README.es.md#licencia)).
Firma cada commit con `git commit -s`: la línea `Signed-off-by` significa que aceptas
el [Developer Certificate of Origin 1.1](https://developercertificate.org/). Si
añades código de otra persona, di de dónde sale y con qué licencia.
