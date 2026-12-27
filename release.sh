#!/usr/bin/env bash
# Works out the version, the release notes and CHANGELOG.md from the notes in
# changes/. The CI runs it (build.yml). It never creates tags or releases.
#
#   bash release.sh check      notes in changes/ are well formed
#   bash release.sh version    next version (nothing if no new notes)
#   bash release.sh notes      text of its release
#   bash release.sh changelog  moves the notes of the published versions that are
#                              not in CHANGELOG.md yet to it
#
# A note is a changes/<name>.<major|minor|patch>.md file with the changes in
# English, a "---" line and the same changes in Spanish, both as "- " lists.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"

die() { echo "release.sh: $*" >&2; exit 1; }

# last_tag <commit>: last version published before it
last_tag() { git describe --tags --abbrev=0 --match 'v[0-9]*.[0-9]*.[0-9]*' --exclude '*-*' "$1"; }

# new_notes <tag> <commit>: notes written since that version, biggest change
# first. The comparison is with the tag, so a note still in changes/ is not released
# twice. M is included because a new note may reuse the file name of a published one.
new_notes() {
  local all level
  all="$(git diff --name-only --no-renames --diff-filter=AM "$1" "$2" -- changes/)"
  for level in major minor patch; do
    grep "\.$level\.md$" <<<"$all" || true
  done
}

# text <1: English, 2: Spanish> <commit> <notes>
text() {
  local file
  while read -r file; do
    git show "$2:$file" | awk -v part="$1" '/^---$/ { n++; next } n == part - 1 && NF'
  done <<<"$3"
}

check() {
  local file
  shopt -s dotglob
  for file in changes/*; do
    [ -e "$file" ] || continue
    [[ "$file" =~ ^changes/[A-Za-z0-9_-]+\.(major|minor|patch)\.md$ ]] ||
      die "$file: the name must be <name>.<major|minor|patch>.md"
    awk '
      /^---$/ { n++; next }
      !NF { next }
      /^- / { items[n + 0]++; next }
      !/^  / || !items[n + 0] { bad = 1 }
      END { exit bad || n != 1 || !items[0] || items[0] != items[1] }
    ' "$file" || die "$file: it must be a \"- \" list in English, a \"---\" line and the same list in Spanish"
  done
}

version() {
  local tag notes major minor patch
  tag="$(last_tag HEAD)"
  notes="$(new_notes "$tag" HEAD)"
  [ -n "$notes" ] || return 0
  IFS=. read -r major minor patch <<<"${tag#v}"
  case "$notes" in
    *.major.md*) tag="v$((major + 1)).0.0" ;;
    *.minor.md*) tag="v$major.$((minor + 1)).0" ;;
    *) tag="v$major.$minor.$((patch + 1))" ;;
  esac
  ! git rev-parse -q --verify "refs/tags/$tag" >/dev/null || die "$tag already exists"
  echo "$tag"
}

notes() {
  local tag notes url=https://github.com/dsancalm/ps5-force-120hz/blob/main
  tag="$(version)"
  [ -n "$tag" ] || die "no new notes in changes/"
  notes="$(new_notes "$(last_tag HEAD)" HEAD)"
  cat <<END
## What's new in $tag
$(text 1 HEAD "$notes")

**[How to install]($url/README.md#usage)**

---

## Novedades en $tag
$(text 2 HEAD "$notes")

**[Cómo instalar]($url/README.es.md#uso)**
END
}

changelog() {
  local tag
  for tag in $(git tag --merged HEAD --list 'v[0-9]*.[0-9]*.[0-9]*' --sort=v:refname); do
    [[ "$tag" == *-* ]] || grep -q "^### $tag " CHANGELOG.md || add_version "$tag"
  done
}

# add_version <tag>
add_version() {
  local tag="$1" date prev notes commits day month year file
  local months=(ene feb mar abr may jun jul ago sep oct nov dic)
  date="$(git log -1 --format=%cI "$tag")"
  prev="$(last_tag "$tag^")"
  notes="$(new_notes "$prev" "$tag")"
  [ -n "$notes" ] || die "$tag has no notes in changes/"
  # shellcheck disable=SC2016 # the backticks are Markdown
  commits="$(git log --reverse --no-merges --abbrev=7 --format='`%h` (%s),' "$prev..$tag" |
    paste -sd ' ' | sed 's/,$/./' | fold -s -w 76 | sed -e 's/ *$//' -e '2,$s/^/  /')"
  read -r day month year <<<"$(TZ=Europe/Madrid date -d "$date" '+%-d %-m %Y')"
  ES="### $tag — $day ${months[month - 1]} $year
- Commits: $commits
$(text 2 "$tag" "$notes")" \
  EN="### $tag — $(TZ=Europe/Madrid LC_ALL=C date -d "$date" '+%b %-d, %Y')
- Commits: $commits
$(text 1 "$tag" "$notes")" \
    awk '
      { print }
      $0 == "## Español" { printf "\n%s\n", ENVIRON["ES"]; n++ }
      $0 == "## English" { printf "\n%s\n", ENVIRON["EN"]; n++ }
      END { exit n != 2 }
    ' CHANGELOG.md >CHANGELOG.md.new || die "CHANGELOG.md: language headings not found"
  mv CHANGELOG.md.new CHANGELOG.md
  while read -r file; do
    # a note that changed on main since the tag is a new one, for the next version
    if git diff --quiet "$tag" -- "$file"; then git rm -q -- "$file"; fi
  done <<<"$notes"
}

case "${1:-}" in
  check | version | notes | changelog) "$1" ;;
  *) die "usage: release.sh check | version | notes | changelog" ;;
esac
