// This file includes no PS5 headers, so that tests/import_slots_test.cpp can build it on the PC.
#include "import_slots.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

#include "evlog.h"
#include "macro.h"
#include "proc_rw.h"

int kernel_copyout(unsigned long kaddr, void* uaddr, unsigned long len);

#define NID_LEN 11
#define MAX_TABLE_SIZE (64ul * 1024 * 1024)

/**
 * Start of the kernel's dynlib_dynsec_t (ps5-payload-dev/sdk, crt/kernel.h), with
 * the same symtab and strtab that kernel_dynlib_dlsym() uses.
 **/
struct dynsec_head
{
    unsigned long list_entry[2];
    unsigned long sysvec;
    unsigned int refcount;
    unsigned long size;
    unsigned long symtab;
    unsigned long symtabsize;
    unsigned long strtab;
    unsigned long strtabsize;
    unsigned long pltrela;
    unsigned long pltrelasize;
    unsigned long rela;
    unsigned long relasize;
};

static bool table_ok(const unsigned long kaddr, const unsigned long size, const size_t entry)
{
    // only kernel addresses are accepted, because these pointers go straight to kernel_copyout()
    return kaddr >= 0xffff800000000000ul && size && size % entry == 0 && size <= MAX_TABLE_SIZE;
}

static void* read_table(const unsigned long kaddr, const unsigned long size, const size_t entry)
{
    if (!table_ok(kaddr, size, entry))
    {
        return 0;
    }
    void* buf = malloc(size);
    if (buf && kernel_copyout(kaddr, buf, size) != 0)
    {
        free(buf);
        return 0;
    }
    return buf;
}

/**
 * Adds the slots of one relocation table to out[count...]. Returns the new count, or -__LINE__.
 * The table is read in pieces, because that of a big game has tens of MB.
 **/
static int scan_rela(const unsigned long kaddr, const unsigned long size, const size_t* sym_nid, const size_t nsyms, const uintptr_t mapbase, const size_t mapsize, struct import_slot* out, const size_t max, int count)
{
    static const unsigned long piece = 8192 * sizeof(Elf64_Rela);
    if (size && !table_ok(kaddr, size, sizeof(Elf64_Rela)))
    {
        return -__LINE__;
    }
    for (unsigned long off = 0; off < size; off += piece)
    {
        const unsigned long len = size - off < piece ? size - off : piece;
        Elf64_Rela* const rela = read_table(kaddr + off, len, sizeof(Elf64_Rela));
        if (!rela)
        {
            return -__LINE__;
        }
        for (size_t i = 0; i < len / sizeof(*rela) && count >= 0; i++)
        {
            const size_t sym = ELF64_R_SYM(rela[i].r_info);
            const uint32_t type = ELF64_R_TYPE(rela[i].r_info);
            if (sym >= nsyms)
            {
                count = -__LINE__;
            }
            // JUMP_SLOT (called through the PLT), GLOB_DAT and 64 (its address is taken)
            else if (sym_nid[sym] && (type == 7 || type == 6 || type == 1) && rela[i].r_addend == 0)
            {
                if (mapsize < sizeof(uintptr_t) || rela[i].r_offset > mapsize - sizeof(uintptr_t))
                {
                    count = -__LINE__;
                }
                else if ((size_t)count < max)
                {
                    out[count].addr = mapbase + rela[i].r_offset;
                    out[count].which = sym_nid[sym] - 1;
                    count++;
                }
            }
        }
        free(rela);
        if (count < 0)
        {
            return count;
        }
    }
    return count;
}

int import_slots_find(const unsigned long dynsec, const uintptr_t mapbase, const size_t mapsize, const char* const* nids, const size_t nnids, struct import_slot* out, const size_t max)
{
    struct dynsec_head d = {};
    if (!table_ok(dynsec, sizeof(d), 1) || kernel_copyout(dynsec, &d, sizeof(d)) != 0)
    {
        return -__LINE__;
    }
    int count = -__LINE__;
    Elf64_Sym* const symtab = read_table(d.symtab, d.symtabsize, sizeof(Elf64_Sym));
    char* const strtab = read_table(d.strtab, d.strtabsize, 1);
    const size_t nsyms = d.symtabsize / sizeof(Elf64_Sym);
    // maps a symbol index to 1 + its index in nids, or to 0 for every other symbol
    size_t* const sym_nid = symtab && strtab ? calloc(nsyms, sizeof(*sym_nid)) : 0;
    if (sym_nid)
    {
        bool imports = false;
        for (size_t i = 0; i < nsyms; i++)
        {
            for (size_t n = 0; n < nnids; n++)
            {
                if ((unsigned long)symtab[i].st_name + NID_LEN <= d.strtabsize && memcmp(strtab + symtab[i].st_name, nids[n], NID_LEN) == 0)
                {
                    sym_nid[i] = n + 1;
                    imports = true;
                }
            }
        }
        count = 0;
        // Most modules import none of them, so their relocations, which are the big part, are skipped.
        if (imports)
        {
            count = scan_rela(d.pltrela, d.pltrelasize, sym_nid, nsyms, mapbase, mapsize, out, max, count);
            if (count >= 0)
            {
                count = scan_rela(d.rela, d.relasize, sym_nid, nsyms, mapbase, mapsize, out, max, count);
            }
            if (count == 0)
            {
                count = -__LINE__;  // imported but without a slot, so this table is not understood either
            }
        }
    }
    free(sym_nid);
    free(strtab);
    free(symtab);
    if (count < 0)
    {
        evlog("import table 0x%lx not usable (error %d): symtab %lu, strtab %lu, pltrela %lu, rela %lu bytes", dynsec, count, d.symtabsize, d.strtabsize, d.pltrelasize, d.relasize);
    }
    return count;
}

/**
 * Reads size bytes (a multiple of 8). mdbg_copyout() can return 0 after reading only a
 * part, so a value that no slot can hold is left at the end to check that it got there.
 * What was not read stays at 0 or at that value, never at the bytes of an earlier read.
 **/
static bool read_words(const int pid, const uintptr_t addr, uint64_t* buf, const size_t size)
{
    static const uint64_t unread = 0xa5a5a5a5a5a5a5a5ul;
    uint64_t* const last = buf + size / sizeof(*buf) - 1;
    memset(buf, 0, size);
    *last = unread;
    return userland_copyout(pid, addr, buf, size) == 0 && *last != unread;
}

int import_slots_scan(const int pid, const uintptr_t mapbase, const size_t mapsize, const uintptr_t* targets, const size_t ntargets, struct import_slot* out, const size_t max)
{
    // Each read has a high fixed cost (mdbg_copyout() swaps our credentials in the kernel), so pieces are big.
    static const size_t piece = 1024 * 1024, page = 16 * 1024;
    uint64_t* const buf = malloc(piece);
    if (!buf)
    {
        return -__LINE__;
    }
    size_t count = 0;
    const size_t end = mapsize & ~(sizeof(*buf) - 1);  // slots are aligned to 8 bytes
    for (size_t off = 0; off < end; off += piece)
    {
        const size_t len = end - off < piece ? end - off : piece;
        if (!read_words(pid, mapbase + off, buf, len))
        {
            // some page can't be read, so they are read one by one and that one is skipped
            for (size_t i = 0; i < len; i += page)
            {
                read_words(pid, mapbase + off + i, buf + i / sizeof(*buf), len - i < page ? len - i : page);
            }
        }
        for (size_t i = 0; i < len / sizeof(*buf); i++)
        {
            for (size_t t = 0; t < ntargets; t++)
            {
                if (buf[i] == targets[t] && count < max)
                {
                    out[count].addr = mapbase + off + i * sizeof(*buf);
                    out[count].which = t;
                    count++;
                }
            }
        }
    }
    free(buf);
    return (int)count;
}

bool import_slot_ready(const int pid, const uintptr_t slot, const uintptr_t value, const uintptr_t target)
{
    if (value == target)
    {
        return true;
    }
    // a lazy slot points back at its PLT stub, just after "ff 25 disp32" (jmp [rip + disp32])
    uint8_t stub[6] = {};
    int32_t disp = 0;
    if (value < sizeof(stub) || userland_copyout(pid, value - sizeof(stub), stub, sizeof(stub)) != 0)
    {
        return false;
    }
    memcpy(&disp, stub + 2, sizeof(disp));
    return stub[0] == 0xff && stub[1] == 0x25 && value + (uintptr_t)(intptr_t)disp == slot;
}
