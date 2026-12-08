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
