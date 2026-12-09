#!/bin/sh
# PC tests (no PS5 SDK needed). Usage: sh tests/run.sh
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pps_watch_test"
# OWN_SERVER_MARK and OLD_OWN_SERVER_MARK as CMakeLists.txt defines them (one -D each, no spaces)
marks=$(sed -n 's/^add_compile_definitions(\(\(OLD_\)\{0,1\}OWN_SERVER_MARK=".*"\))$/-D\1/p' CMakeLists.txt)
[ "$(echo "$marks" | wc -l)" -eq 2 ] || { echo "OWN_SERVER_MARK / OLD_OWN_SERVER_MARK not found in CMakeLists.txt" >&2; exit 1; }
g++ -std=c++17 -Wall -Werror $marks \
    -I extern/reader/pugixml/pugixml/src \
    tests/pps_watch_test.cpp 120hz-force/pps_watch.cpp \
    extern/reader/pugixml/pugixml/src/pugixml.cpp \
    -o "$out"
"$out"

# __FUNCSIG__ comes from -fms-extensions in the PS5 build
out="${TMPDIR:-/tmp}/memory_scan_test"
gcc -std=gnu2x -Wall -Werror '-D__FUNCSIG__="test"' -c shared/memory_scan.c -o "$out.o"
g++ -std=c++17 -Wall -Werror '-D__FUNCSIG__="test"' \
    tests/memory_scan_test.cpp shared/memory.cpp "$out.o" \
    -o "$out"
"$out"

out="${TMPDIR:-/tmp}/ps4_title_test"
g++ -std=c++17 -Wall -Werror tests/ps4_title_test.cpp -o "$out"
"$out"

out="${TMPDIR:-/tmp}/lang_test"
g++ -std=c++17 -Wall -Werror tests/lang_test.cpp -o "$out"
"$out"
