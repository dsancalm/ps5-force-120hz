#!/usr/bin/env bash
# Tests release.sh in a temporary repo. The version comes from the notes in changes/,
# and their text reaches the release and CHANGELOG.md in both languages, only once.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

tmp="$(mktemp -d "${TMPDIR:-/tmp}/ps5-force-120hz-release.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cp release.sh "$tmp"
cd "$tmp"
# The real one is not used, because it will have the versions used here some day.
printf '# Changelog\n\n## Español\n\n### v2.0.0 — 22 dic\n- Uno\n\n---\n\n## English\n\n### v2.0.0 — Dec 22\n- One\n' >CHANGELOG.md
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_SYSTEM=/dev/null
export GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t
git init -q

fail() { echo "release_test: $*" >&2; exit 1; }
eq() { [ "$2" = "$3" ] || fail "$1: expected '$3', got '$2'"; }
has() { grep -qF -- "$3" <<<"$2" || fail "$1: '$3' is missing in: $2"; }
note() { mkdir -p changes; printf -- '- %s\n  second line\n\n---\n\n- %s\n' "$2" "$3" >"changes/$1.md"; }
commit() { git add -A; git commit -qm "$1"; }
# prints the part of CHANGELOG.md in one language
spanish() { sed '/^## English$/,$d' CHANGELOG.md; }
english() { sed '1,/^## English$/d' CHANGELOG.md; }

commit first
git tag v2.0.0
eq "no notes: no version" "$(bash release.sh version)" ""
! bash release.sh notes 2>/dev/null || fail "notes without any note"

note fix.patch 'Fixed `x` & \1' 'Arreglado `x` y ñ'
commit 'fix: "x" & y'
eq "only fixes" "$(bash release.sh version)" v2.0.1
note other.minor 'New thing' 'Cosa nueva'
GIT_COMMITTER_DATE=2026-12-31T23:30:00Z commit 'feat: thing'
bash release.sh check
eq "a new feature" "$(bash release.sh version)" v2.1.0
notes="$(bash release.sh notes)"
eq "release text" "$notes" "$(cat <<'END'
## What's new in v2.1.0
- New thing
  second line
- Fixed `x` & \1
  second line

**[How to install](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.md#usage)**

---

## Novedades en v2.1.0
- Cosa nueva
- Arreglado `x` y ñ

**[Cómo instalar](https://github.com/dsancalm/ps5-force-120hz/blob/main/README.es.md#uso)**
END
)"

# The version is published and another change reaches main before the CHANGELOG commit.
git tag v2.1.0
eq "published notes are not released again" "$(bash release.sh version)" ""
note late.patch 'Late fix' 'Arreglo tardío'
commit 'fix: late'
bash release.sh changelog
eq "only the published notes go" "$(ls changes)" late.patch.md
has "Spanish, date in Spain" "$(spanish)" "### v2.1.0 — 1 ene 2027"
has "Spanish text" "$(spanish)" '- Arreglado `x` y ñ'
has "English" "$(english)" "### v2.1.0 — Jan 1, 2027"
has "English text" "$(english)" '- Fixed `x` & \1'
has "commits" "$(english)" "(fix: \"x\" & y), \`$(git rev-parse --short=7 v2.1.0)\` (feat: thing)."
! grep -q 'Late fix\|fix: late' CHANGELOG.md || fail "a later change is in v2.1.0"
eq "nothing is removed from CHANGELOG.md" "$(git diff --numstat CHANGELOG.md | cut -f2)" 0
commit 'docs: changelog for v2.1.0'
bash release.sh changelog
git diff --quiet HEAD || fail "the same version is written twice"
eq "next version" "$(bash release.sh version)" v2.1.1

# a note with the same file name as a published one is still a new note
git tag v2.1.1
bash release.sh changelog
commit 'docs: changelog for v2.1.1'
note late.major 'Breaking' 'Incompatible'
note late.patch 'Another fix' 'Otro arreglo'
commit 'feat: breaking'
eq "breaking change" "$(bash release.sh version)" v3.0.0
has "reused file name" "$(bash release.sh notes)" '- Otro arreglo'

# A note corrected on main after its version was published: that text is not
# published yet, so it stays for the next version.
git rm -q changes/late.major.md
commit 'revert: breaking'
git tag v2.1.2
note late.patch 'Another fix, corrected' 'Otro arreglo, corregido'
commit 'docs: correct a note'
bash release.sh changelog
has "the published text goes to CHANGELOG.md" "$(spanish)" '- Otro arreglo'
! grep -q corregido CHANGELOG.md || fail "unpublished text is in v2.1.2"
commit 'docs: changelog for v2.1.2'
has "the corrected note stays" "$(bash release.sh notes)" '- Otro arreglo, corregido'

# two versions are still missing (the push to main failed the first time)
git tag v2.1.3
note one-more.patch 'One more' 'Uno mas'
commit 'fix: one more'
git tag v2.1.4
bash release.sh changelog
eq "both are written, newest first" "$(spanish | grep -o '^### v2.1.[34]' | tr '\n' ' ')" "### v2.1.4 ### v2.1.3 "
eq "no notes left" "$(ls changes 2>/dev/null)" ""
mkdir -p changes

# the CI has to stop malformed notes before they reach main
bad() { printf -- "$2" >"changes/$1"; ! bash release.sh check 2>/dev/null || fail "check accepts $1"; rm "changes/$1"; }
bad no-spanish.patch.md '- One\n'
bad empty-spanish.patch.md '- One\n\n---\n'
bad fewer-in-spanish.patch.md '- One\n- Two\n\n---\n\n- Uno\n'
bad no-list.patch.md 'One\n\n---\n\nUno\n'
bad .hidden.patch.md '- One\n\n---\n\n- Uno\n'
bad no-level.md '- One\n\n---\n\n- Uno\n'
bash release.sh check
echo "release_test: ok"
