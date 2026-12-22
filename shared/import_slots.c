// Kept free of PS5 headers so tests/import_slots_test.cpp can build it on the PC.
#include "import_slots.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

#include "macro.h"
#include "proc_rw.h"

int kernel_copyout(unsigned long kaddr, void* uaddr, unsigned long len);

#define NID_LEN 11
#define MAX_TABLE_SIZE (64ul * 1024 * 1024)

/**
 * The start of the kernel's dynlib_dynsec_t (ps5-payload-dev/sdk, crt/kernel.h):
 * the same symtab and strtab kernel_dynlib_dlsym() uses.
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
    // only kernel addresses: these pointers go straight to kernel_copyout()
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
 * Adds the slots of one relocation table to out[count...]. Returns the new count, or -1.
 * Read in pieces: a big game's table has tens of MB.
 **/
static int scan_rela(const unsigned long kaddr, const unsigned long size, const size_t* sym_nid, const size_t nsyms, const uintptr_t mapbase, const size_t mapsize, struct import_slot* out, const size_t max, int count)
{
    static const unsigned long piece = 8192 * sizeof(Elf64_Rela);
    if (size && !table_ok(kaddr, size, sizeof(Elf64_Rela)))
    {
        return -1;
    }
    for (unsigned long off = 0; off < size; off += piece)
    {
        const unsigned long len = size - off < piece ? size - off : piece;
        Elf64_Rela* const rela = read_table(kaddr + off, len, sizeof(Elf64_Rela));
        if (!rela)
        {
            return -1;
        }
        for (size_t i = 0; i < len / sizeof(*rela) && count >= 0; i++)
        {
            const size_t sym = ELF64_R_SYM(rela[i].r_info);
            const uint32_t type = ELF64_R_TYPE(rela[i].r_info);
            if (sym >= nsyms)
            {
                count = -1;
            }
            // JUMP_SLOT (called through the PLT), GLOB_DAT and 64 (its address is taken)
            else if (sym_nid[sym] && (type == 7 || type == 6 || type == 1) && rela[i].r_addend == 0)
            {
                if (mapsize < sizeof(uintptr_t) || rela[i].r_offset > mapsize - sizeof(uintptr_t))
                {
                    count = -1;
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
            return -1;
        }
    }
    return count;
}

int import_slots_find(const unsigned long dynsec, const uintptr_t mapbase, const size_t mapsize, const char* const* nids, const size_t nnids, struct import_slot* out, const size_t max)
{
    struct dynsec_head d = {};
    if (!table_ok(dynsec, sizeof(d), 1) || kernel_copyout(dynsec, &d, sizeof(d)) != 0)
    {
        return -1;
    }
    // every module imports something: no relocations at all means a table we don't understand
    if (!d.pltrelasize && !d.relasize)
    {
        return -1;
    }
    int count = -1;
    Elf64_Sym* const symtab = read_table(d.symtab, d.symtabsize, sizeof(Elf64_Sym));
    char* const strtab = read_table(d.strtab, d.strtabsize, 1);
    const size_t nsyms = d.symtabsize / sizeof(Elf64_Sym);
    // symbol index -> 1 + index in nids, 0 for every other symbol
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
        // most modules import none of them: skip their relocations, the big part
        if (imports)
        {
            count = scan_rela(d.pltrela, d.pltrelasize, sym_nid, nsyms, mapbase, mapsize, out, max, count);
            if (count >= 0)
            {
                count = scan_rela(d.rela, d.relasize, sym_nid, nsyms, mapbase, mapsize, out, max, count);
            }
            if (count == 0)
            {
                count = -1;  // imported but no slot: not a table we understand either
            }
        }
    }
    free(sym_nid);
    free(strtab);
    free(symtab);
    return count;
}

bool import_slot_ready(const int pid, const uintptr_t slot, const uintptr_t value, const uintptr_t target)
{
    if (value == target)
    {
        return true;
    }
    // a lazy slot points back at its PLT stub, just past "ff 25 disp32" (jmp [rip + disp32])
    uint8_t stub[6] = {};
    int32_t disp = 0;
    if (value < sizeof(stub) || userland_copyout(pid, value - sizeof(stub), stub, sizeof(stub)) != 0)
    {
        return false;
    }
    memcpy(&disp, stub + 2, sizeof(disp));
    return stub[0] == 0xff && stub[1] == 0x25 && value + (uintptr_t)(intptr_t)disp == slot;
}
