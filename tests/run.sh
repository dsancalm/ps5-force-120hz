#!/bin/sh
# PC tests, without the PS5 SDK. Usage: sh tests/run.sh
set -eu
cd "$(dirname "$0")/.."

tmp="$(mktemp -d "${TMPDIR:-/tmp}/ps5-force-120hz-tests.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT INT TERM

san="-fsanitize=address,undefined -fno-omit-frame-pointer"
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"

g++ -std=c++17 -Wall -Wextra -Werror $san \
    -I extern/reader/pugixml/pugixml/src \
    tests/pps_watch_test.cpp 120hz-force/pps_watch.cpp \
    extern/reader/pugixml/pugixml/src/pugixml.cpp \
    -o "$tmp/pps_watch_test"
"$tmp/pps_watch_test"

# __FUNCSIG__ comes from -fms-extensions in the PS5 build
gcc -std=gnu2x -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    -c shared/memory_scan.c -o "$tmp/memory_scan.o"
g++ -std=c++17 -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    tests/memory_scan_test.cpp shared/memory.cpp "$tmp/memory_scan.o" \
    -o "$tmp/memory_scan_test"
"$tmp/memory_scan_test"

gcc -std=gnu2x -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    -c shared/import_slots.c -o "$tmp/import_slots.o"
g++ -std=c++17 -Wall -Wextra -Werror $san \
    tests/import_slots_test.cpp "$tmp/import_slots.o" \
    -o "$tmp/import_slots_test"
"$tmp/import_slots_test"

g++ -std=c++20 -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    tests/import_hooks_test.cpp patch-server/import_hooks.cpp \
    -o "$tmp/import_hooks_test"
"$tmp/import_hooks_test"

g++ -std=c++17 -Wall -Wextra -Werror $san \
    tests/ps4_title_test.cpp -o "$tmp/ps4_title_test"
"$tmp/ps4_title_test"

g++ -std=c++20 -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    tests/shellcore_attribute_test.cpp host/shellcode/shellcore_attribute.cpp \
    -o "$tmp/shellcore_attribute_test"
"$tmp/shellcore_attribute_test"

g++ -std=c++17 -Wall -Wextra -Werror $san \
    tests/lang_test.cpp -o "$tmp/lang_test"
"$tmp/lang_test"

# without -Werror: g++ warns about the initialized extern "C" flag, which clang accepts
g++ -std=c++20 -Wall -Wextra $san -DFORCE120HZ_RELEASE '-D__FUNCSIG__="test"' \
    tests/videoout_notice_test.cpp -o "$tmp/videoout_notice_test"
"$tmp/videoout_notice_test"

gcc -std=gnu2x -Wall -Wextra -Werror $san \
    -c shared/sys_state.c -o "$tmp/sys_state.o"
gcc -std=gnu2x -Wall -Wextra -Werror $san \
    -c shared/backup_path.c -o "$tmp/backup_path.o"
g++ -std=c++17 -Wall -Wextra -Werror $san '-D__FUNCSIG__="test"' \
    tests/misc_test.cpp "$tmp/sys_state.o" "$tmp/backup_path.o" \
    -o "$tmp/misc_test"
"$tmp/misc_test"

gcc -std=gnu2x -Wall -Wextra -Werror $san -D__PROSPERO__ '-D__FUNCSIG__="test"' \
    -I tests/ps5_stub -c shared/proc_rw.c -o "$tmp/proc_rw.o"
g++ -std=c++17 -Wall -Wextra -Werror $san -I tests/ps5_stub \
    tests/proc_rw_test.cpp "$tmp/proc_rw.o" -o "$tmp/proc_rw_test"
for fw in 0x08200001 0x09000040 0x13600001 0x14420001 0x15000001; do
    "$tmp/proc_rw_test" "$fw"
done

# __FUNCTION__ joins string literals only with -fms-extensions, as in the PS5 build
for src in shared/memory.c tests/patch_shellcore_test.c; do
    gcc -std=gnu2x -Wall -Wextra -Wno-missing-field-initializers -Werror $san -D__PROSPERO__ '-D__FUNCSIG__="test"' '-D__FUNCTION__="test"' \
        -I tests/ps5_stub -c "$src" -o "$tmp/$(basename "$src" .c).o"
done
g++ $san '-D__FUNCSIG__="test"' shared/memory.cpp \
    "$tmp/patch_shellcore_test.o" "$tmp/memory.o" "$tmp/memory_scan.o" "$tmp/backup_path.o" \
    -o "$tmp/patch_shellcore_test"
"$tmp/patch_shellcore_test"

gcc -std=gnu2x -Wall -Wextra -Werror $san \
    -c shared/sigqueue.c -o "$tmp/sigqueue.o"
g++ -std=c++17 -Wall -Wextra -Werror $san \
    tests/sigqueue_test.cpp "$tmp/sigqueue.o" \
    -o "$tmp/sigqueue_test"
"$tmp/sigqueue_test"

bash tests/release_test.sh
