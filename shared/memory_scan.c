// pid_chunk_scan* functions, kept apart from memory.c so that tests/memory_scan_test.cpp can build them on the PC.
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "../shared/debug.h"
#include "../shared/proc_rw.h"
#include "memory.h"

int sceKernelUsleep(int);

#define chunk_size (8ul * 1024)
// Bytes of the next chunk read along with each chunk, so that a match that crosses the
// border is found. It must be at least the length of the longest pattern or data - 1.
#define chunk_overlap 64ul

/**
 * Reads the chunk at mem_start + i, plus up to chunk_overlap bytes of the next one,
 * never past mem_sz. Returns the bytes read, or 0 if the chunk can't be read. A failed
 * read is skipped and never scanned with the bytes of the previous chunk.
 **/
static size_t read_chunk(const int pid, const uintptr_t mem_start, const uintptr_t mem_sz, const size_t i, uint8_t* mem)
{
    const size_t left = mem_sz - i;
    const size_t n = left < chunk_size + chunk_overlap ? left : chunk_size + chunk_overlap;
    if (userland_copyout(pid, mem_start + i, mem, n) == 0)
    {
        return n;
    }
    // the next chunk may be unreadable, so this one is also tried on its own
    if (n > chunk_size && userland_copyout(pid, mem_start + i, mem, chunk_size) == 0)
    {
        return chunk_size;
    }
    debugf("couldn't read chunk 0x%lx pid %d\n", mem_start + i, pid);
    return 0;
}

uintptr_t pid_chunk_scan_data(const int pid, const uintptr_t mem_start, const uintptr_t mem_sz, const void* data, const size_t data_sz, const size_t pattern_offset)
{
    if (!data || !data_sz)
    {
        return 0;
    }
    uintptr_t found = 0;
    for (size_t i = 0; i < mem_sz; i += chunk_size)
    {
        uint8_t mem[chunk_size + chunk_overlap];
        const uintptr_t chunk_start = mem_start + i;
        const size_t n = read_chunk(pid, mem_start, mem_sz, i, mem);
        // Each chunk owns the matches that start inside it. As before, the first match of a
        // chunk wins and a match in a later chunk replaces it.
        for (size_t j = 0; j < chunk_size && j + data_sz <= n; j++)
        {
            if (memcmp((void*)(mem + j), data, data_sz) == 0)
            {
                const uintptr_t chunk_offset = (uintptr_t)(mem + j) - (uintptr_t)mem;
                const uintptr_t chunk_found = chunk_start + chunk_offset + pattern_offset;
                found = chunk_found;
                debugf("found data at chunk loc 0x%lx offset 0x%lx result 0x%lx\n",
                       chunk_start,
                       chunk_offset,
                       chunk_found);
                break;
            }
        }
        sceKernelUsleep(1);
    }
    if (!found)
    {
        debugf(
            "couldn't find data\n"
            "pid %d\n",
            pid);
    }
    return found;
}

uintptr_t pid_chunk_scan(const int pid, const uintptr_t mem_start, const uintptr_t mem_sz, const char* pattern, const size_t pattern_offset)
{
    int16_t compiled[PATTERN_MAX_BYTES];
    const size_t compiled_len = PatternCompile(pattern, compiled, PATTERN_MAX_BYTES);
    if (!compiled_len)
    {
        debugf("invalid pattern for pid %d\n", pid);
        return 0;
    }
    uintptr_t found = 0;
    for (size_t i = 0; i < mem_sz; i += chunk_size)
    {
        uint8_t mem[chunk_size + chunk_overlap];
        const uintptr_t chunk_start = mem_start + i;
        const size_t n = read_chunk(pid, mem_start, mem_sz, i, mem);
        const uintptr_t local_start = (uintptr_t)mem;
        // the first match wins: one in the overlap is also the first of the next chunk
        const uintptr_t found_pattern = PatternScanCompiled(mem, n, compiled, compiled_len, pattern_offset);
        if (found_pattern)
        {
            const uintptr_t chunk_offset = found_pattern - local_start;
            const uintptr_t chunk_found = chunk_start + chunk_offset;
            found = chunk_found;
            debugf("found data at 0x%lx 0x%lx chunk loc 0x%lx offset 0x%lx\n", found_pattern, chunk_offset, chunk_start, chunk_found);
            break;
        }
        sceKernelUsleep(10);
    }
    if (!found)
    {
        debugf(
            "couldn't find pattern\n"
            "%s\n"
            "pid %d\n",
            pattern,
            pid);
    }
    return found;
}
