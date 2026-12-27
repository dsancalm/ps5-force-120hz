add_definitions(
        -Wall
        -Werror
        -fplt # call + jmp qword ptr
        -O0 # no optimization, on purpose: the release builds tested on PS5 use -O0
        -fno-inline # no inlining unless stated explicitly
        -fvisibility-nodllstorageclass=hidden # smaller code size for global memory reads
        -fms-extensions # for inline function information
        -Wno-microsoft-string-literal-from-predefined # for the option above
)

if(FORCE120HZ_DEBUG)
    add_definitions(-g) # debug symbols only in the debug variant
endif()
