#!/usr/bin/env bash
set -euo pipefail

: "${PS4_PAYLOAD_SDK:?set PS4_PAYLOAD_SDK to your ps4-payload-sdk install}"
: "${PS5_PAYLOAD_SDK:?set PS5_PAYLOAD_SDK to your ps5-payload-sdk install}"

compile_asm() {
    local clang="$1"
    local cpp_file="$2"
    local postfix="$3"
    shift 3
    local base_name="${cpp_file##*/}"
    local out_file="${base_name%.cpp}${postfix}.txt"
    local -a cflags=(
        "-fplt" # forces the PLT, so that functions use `call -> jmp qword ptr` instead of being read by pointer with `call qword ptr`
        "-fno-jump-tables" # jump tables would break the shellcode
        "-fno-inline" # saves space on sid(s)
        "-fvisibility-nodllstorageclass=hidden" # exact effect not known, but global variables have @GOTPCREL as pointers
                                                # https://github.com/ps4-payload-dev/sdk/blob/14ffdcbc5bef2315ece33082be9a777ee163fd64/host/bin/orbis-clang%2B%2B#L71
                                                # https://github.com/ps5-payload-dev/sdk/blob/9e7b5f8ccae6f4bf684de32c5c425d9edbfaeea5/host/bin/prospero-clang%2B%2B#L77
        "-Wall"
        "-Werror"
        "-fms-extensions" # for inline function information
        "-Wno-microsoft-string-literal-from-predefined" # for the option above
    )

    "$clang" -S -mllvm --x86-asm-syntax=intel \
        "${cflags[@]}" "$@" \
        "$cpp_file" -o - | awk '
        function strip_comment(s,    i, c, inq, esc) {
            inq = 0; esc = 0
            for (i = 1; i <= length(s); i++) {
                c = substr(s, i, 1)
                if (esc) { esc = 0; continue }
                if (c == "\\" && inq) { esc = 1; continue }
                if (c == "\"") { inq = !inq; continue }
                if (c == "#" && !inq) { return substr(s, 1, i - 1) }
            }
            return s
        }
        /^[[:space:]]*\.(data|hidden|file|loc|cfi|type|size|ident|addrsig|attribute|section|bss|globl|text|intel_syntax|p2align|weak)/ { next }
        /^[[:space:]]*#/ { next }
        {
            $0 = strip_comment($0)
            sub(/[[:space:]]+$/, "")
        }
        /^[[:space:]]*$/ { next }

        # Fixup static symbols
        /^[[:space:]]*\.comm[[:space:]]+/ {
            if (match($0, /\.comm[[:space:]]+([^,]+),([^,]+),([^,]+)/, m)) {
                label = m[1]
                total = m[2] + 0
                bpd = m[3] + 0

                # 1 = .byte, 2 = .word, 4 = .long, 8 = .quad
                if      (bpd == 1) dir = "byte"
                else if (bpd == 2) dir = "word"
                else if (bpd == 4) dir = "long"
                else if (bpd >= 8) dir = "quad"
                else               dir = "byte"
                count = int(total / bpd)
                remainder = total % bpd

                printf "%s:\n", label

                if (count > 0) {
                    printf "    .%s", dir
                    for (i = 1; i <= count; i++) {
                        printf " 0"
                        if (i < count) printf ","
                    }
                    printf "\n"
                }

                for (i = 0; i < remainder; i++) {
                    printf "    .byte 0\n"
                }
            }
            next
        }
        { print }
    ' > "$out_file"
}

# Generates the shellcode headers for both build variants:
#   host/generated/debug/    technical notifications (120hz-force-debug.elf)
#   host/generated/release/  short user messages only (120hz-force.elf)
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$here"

# headers from older versions were next to the sources and would take precedence over these
rm -f ../patch/shellcore_onNewProcess.h ../patch-server/usermode_prx_load.h ../patch-server/videoout_120hz.h

clang++ -std=c++17 -Wall -Wextra -Werror shellcode_gen.cpp -o shellcode_gen.elf -lkeystone -lZydis

for variant in debug release; do
    extra=()
    if [ "$variant" = release ]; then
        extra+=("-DFORCE120HZ_RELEASE")
    fi
    compile_asm "$PS4_PAYLOAD_SDK/bin/orbis-clang++" shellcode/user_load_prx.cpp _ps4 -O2 ${extra[@]+"${extra[@]}"}
    compile_asm "$PS4_PAYLOAD_SDK/bin/orbis-clang++" shellcode/shellcore.cpp _ps4 -O2 ${extra[@]+"${extra[@]}"}
    compile_asm "$PS5_PAYLOAD_SDK/bin/prospero-clang++" shellcode/user_videoout_120hz.cpp _ps5 -O2 ${extra[@]+"${extra[@]}"}
    mkdir -p "generated/$variant"
    ./shellcode_gen.elf "generated/$variant"
done
