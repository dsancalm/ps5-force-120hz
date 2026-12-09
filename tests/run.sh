#!/bin/sh
# PC tests (no PS5 SDK needed). Usage: sh tests/run.sh
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pps_watch_test"
g++ -std=c++17 -Wall -Werror \
    -I extern/reader/pugixml/pugixml/src \
    tests/pps_watch_test.cpp ps5120hz/pps_watch.cpp \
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
