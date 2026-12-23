#!/usr/bin/env bash
# Writes THIRD-PARTY-NOTICES.md: the third-party code inside the ELF files or
# copied into this repo. Versions come from where they are pinned (submodules
# and setup-local.sh) and license texts from those exact versions, so run it
# again after changing any of them. The CI fails if the file is out of date.
#
#   git submodule update --init --depth 1 && bash gen-notices.sh
#
# Needs git and curl. Build and test tools (LLVM, cmake, keystone, zydis, the
# PS4 SDK...) are not listed: none of their code ends up in the ELF files.
# shortcut: which SDK files get linked is a fixed list, taken from the v2.0.0
# ELF; after an SDK change, check it with the FILE symbols of the new ELF
# (readelf -sW 120hz-force.elf | grep FILE, same for the two ELF files inside).
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"

pin() { sed -n "s/^$1=\([^ ]*\).*/\1/p" setup-local.sh; }
# raw <owner/repo> <ref> <path>
raw() { curl -fsSL --retry 3 "https://raw.githubusercontent.com/$1/$2/$3"; }
# text of a license, as a code block
block() { printf '\n```text\n%s\n```\n' "$1"; }
# first comment of a C file, without the comment marks
header() { sed -n '1,/\*\//p' <<<"$1" | sed -e 's|^/\*-\{0,1\}||' -e 's|^ \*/||' -e 's|\*/$||' -e 's|^ \* \{0,1\}||' -e 's|^ \*||' | sed -e '/./,$!d'; }

elfldr=extern/loader/prospero-elfldr/prospero-elfldr
pugixml=extern/reader/pugixml/pugixml
elfldr_sha="$(git rev-parse ":$elfldr")"
pugixml_sha="$(git rev-parse ":$pugixml")"
sdk_sha="$(pin PS5_SDK_SHA)"
pacbrew_tag="$(pin PS5_PACBREW_TAG)"

libcxx_ver="$(raw ps5-payload-dev/pacbrew-repo "$pacbrew_tag" libcxx/PKGBUILD | sed -n 's/^pkgver=//p')"
llvm_license="$(raw llvm/llvm-project "llvmorg-$libcxx_ver" libcxx/LICENSE.TXT)"
sdk_assert="$(raw ps5-payload-dev/sdk "$sdk_sha" libc/assert.c)"
sdk_musl="$(raw ps5-payload-dev/sdk "$sdk_sha" libc/mbsnrtowcs.c)"
pugixml_license="$(cat "$pugixml/LICENSE.md")"

out="$(mktemp)"
trap 'rm -f "$out"' EXIT
{
    cat <<MD
<!-- Written by gen-notices.sh. Do not edit by hand. -->
# Third-party notices

Third-party code inside \`120hz-force.elf\` and \`120hz-force-debug.elf\`, or
copied into this repository. The license of this project is in
[LICENSE](LICENSE), [NOTICE](NOTICE) and the README.

| Component | Version | License (SPDX) | Where |
|-----------|---------|----------------|-------|
| [ps-patch-system](https://github.com/illusionyy/ps-patch-system) | base commit not recorded | Apache-2.0 | most of the source code |
| [elfldr](https://github.com/ps5-payload-dev/elfldr) | \`${elfldr_sha:0:12}\` | GPL-3.0-or-later | ELF files (submodule) |
| [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) | \`${sdk_sha:0:12}\` | GPL-3.0-or-later, with BSD-3-Clause and MIT files | ELF files (startup code and libc) |
| sigqueue | not versioned | GPL-3.0-or-later | \`shared/sigqueue.c\`, \`shared/sigqueue.h\` |
| [libc++, libc++abi, libunwind](https://github.com/llvm/llvm-project) | $libcxx_ver (pacbrew $pacbrew_tag) | Apache-2.0 WITH LLVM-exception | ELF files |
| [pugixml](https://github.com/zeux/pugixml) | \`${pugixml_sha:0:12}\` | MIT | \`120hz-force.elf\` (submodule) |
| [Abseil](https://github.com/abseil/abseil-cpp) | \`892f5132899d\` | Apache-2.0 | \`host/shellcode_parse.hpp\` (build tool, not in the ELF files) |
| [ps4jb-payloads](https://github.com/sleirsgoevy/ps4jb-payloads) | \`6f2aad7c4773\` | none stated | \`virt2phys()\` in \`shared/proc_rw.c\`, based on it |
| [ps4-hamachi](https://github.com/sleirsgoevy/ps4-hamachi) | \`d41f328fb587\` | none stated | \`get_firmware_version_from_disk()\` in \`shared/memory.c\`, based on it |
| [OpenOrbis-PS4-Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), [Orbis-Suite](https://github.com/OSM-Made/Orbis-Suite) | \`0a1aaf9dd4a9\`, \`67be2f38902d\` | GPL-3.0 | the 7 state constants in \`shared/sys_state.h\` |

## GPL-3.0-or-later: elfldr, ps5-payload-sdk, sigqueue

Copyright (C) 2024-2026 John Törnblom. Parts of ps5-payload-sdk
(\`crt/kernel_procio.c\`): Copyright (C) 2026 John Törnblom, idlesauce, and
sleirsgoevy.

\`shared/sigqueue.c\` was modified in 2026 for ps5-force-120hz. Because of this
code the ELF files are distributed under the GNU General Public License,
version 3; its text is in [COPYING](COPYING), attached to every release. The
complete source code is this repository with its submodules, plus
ps5-payload-sdk at the commit above.

## ps4jb-payloads, ps4-hamachi

By sleirsgoevy. Those repositories state no license. ps-patch-system brought in
the code based on them. ps5-payload-sdk publishes the same page-table walk, with
sleirsgoevy among its copyright holders, under GPL-3.0-or-later
(\`crt/kernel_procio.c\`).

## Apache-2.0: ps-patch-system, Abseil

ps-patch-system is by illusionyy; it has no copyright line and no NOTICE file.
Abseil: Copyright 2017 The Abseil Authors. Both were modified for
ps5-force-120hz. The text of the Apache License 2.0 is in the next section and
in [LICENSE](LICENSE).

## libc++, libc++abi, libunwind
MD
    block "$llvm_license"
    printf '\n## pugixml\n'
    block "$pugixml_license"
    printf '\n## ps5-payload-sdk: `libc/assert.c`\n'
    block "$(header "$sdk_assert")"
    printf '\n## ps5-payload-sdk: `libc/mbsnrtowcs.c`, `libc/wcsnrtombs.c` (musl)\n'
    block "$(header "$sdk_musl")"
} >"$out"
cat "$out" >THIRD-PARTY-NOTICES.md
