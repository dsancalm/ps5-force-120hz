add_definitions(
        -Wall
        -Werror
        -fplt # call + jmp qword ptr
        -O0 # no optimization (kept intentionally; release builds tested on PS5 use -O0)
        -fno-inline # no inline unless explicitly said so
        -fvisibility-nodllstorageclass=hidden # smaller code size for global memory reads
        -fms-extensions # for inline function information
        -Wno-microsoft-string-literal-from-predefined # for above
)

if(FORCE120HZ_DEBUG)
    add_definitions(-g) # debug symbols only in the debug variant
endif()
