// PC tests for shared/import_slots.c (v2.0.0), which finds in the import table where a
// game keeps the address of sceVideoOutOpen. A wrong answer writes a hook over the
// game's memory, and answering "none" for a misread table leaves the game without
// 120Hz and no warning, so unreadable or odd tables must return a negative value (search the memory).

#include "../shared/import_slots.h"

#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include <map>
#include <vector>

static int failures = 0;

#define EXPECT(cond, why)                                                 \
    do                                                                    \
    {                                                                     \
        if (!(cond))                                                      \
        {                                                                 \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, why); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

// memory by start address: the kernel's tables and the game's
static std::map<uintptr_t, std::vector<uint8_t>> g_kernel, g_game;
static size_t g_kernel_bytes = 0, g_game_reads = 0;
static uintptr_t g_hole = 0;    // unreadable 16 KB page of the game, if any
static bool g_hole_silent = false;  // a read into the hole returns 0, like mdbg_copyout() after a partial read

static int read_from(const std::map<uintptr_t, std::vector<uint8_t>>& mem, const uintptr_t addr, void* buf, const size_t len)
{
    auto it = mem.upper_bound(addr);
    if (it == mem.begin())
    {
        return -1;
    }
    --it;
    const size_t off = addr - it->first;
    if (off > it->second.size() || len > it->second.size() - off)
    {
        return -1;
    }
    memcpy(buf, it->second.data() + off, len);
    return 0;
}

extern "C" int kernel_copyout(unsigned long kaddr, void* buf, unsigned long len)
{
    g_kernel_bytes += len;
    return read_from(g_kernel, kaddr, buf, len);
}

extern "C" int userland_copyout_(pid_t, intptr_t addr, void* buf, size_t len, const char*)
{
    g_game_reads++;
    const uintptr_t a = (uintptr_t)addr;
    if (g_hole && a < g_hole + 0x4000 && a + len > g_hole)
    {
        if (a < g_hole)
        {
            read_from(g_game, a, buf, g_hole - a);
        }
        return g_hole_silent ? 0 : -1;
    }
    return read_from(g_game, a, buf, len);
}

extern "C" void evlog(const char*, ...)
{
}

static const uintptr_t kBase = 0x800000000ul;
static const size_t kSize = 0x10000000;  // 256 MB
static const unsigned long kDynsec = 0xffffa00000001000ul;
static const unsigned long kSymtab = 0xffffa00000100000ul;
static const unsigned long kStrtab = 0xffffa00000200000ul;
static const unsigned long kPltrela = 0xffffa00000300000ul;
static const unsigned long kRela = 0xffffa00001000000ul;

// what nid_encode() gives for sceVideoOutOpen and sceVideoOutRegisterBuffers
static const char* const kNids[] = {"Up36PTk687E", "w3BY+tAEiQY"};

struct Module
{
    std::vector<Elf64_Sym> sym{Elf64_Sym{}};
    std::vector<char> str{'\0'};
    std::vector<Elf64_Rela> plt, rela;

    size_t import(const char* name)
    {
        Elf64_Sym s = {};
        s.st_name = (Elf64_Word)str.size();
        str.insert(str.end(), name, name + strlen(name) + 1);
        sym.push_back(s);
        return sym.size() - 1;
    }
};

static Elf64_Rela reloc(const uint64_t off, const size_t sym, const uint32_t type, const int64_t addend = 0)
{
    Elf64_Rela r = {};
    r.r_offset = off;
    r.r_info = ELF64_R_INFO(sym, type);
    r.r_addend = addend;
    return r;
}

template <typename T>
static void put(const unsigned long addr, const std::vector<T>& v)
{
    const uint8_t* p = (const uint8_t*)v.data();
    g_kernel[addr].assign(p, p + v.size() * sizeof(T));
}

// indexes in dynlib_dynsec_t, as 8-byte fields
enum
{
    kFieldSymtab = 5,
    kFieldSymtabSize,
    kFieldStrtab,
    kFieldStrtabSize,
    kFieldPltrela,
    kFieldPltrelaSize,
    kFieldRela,
    kFieldRelaSize,
    kFields = 32
};

static std::vector<uint64_t> load(const Module& m)
{
    g_kernel.clear();
    g_kernel_bytes = 0;
    put(kSymtab, m.sym);
    put(kStrtab, m.str);
    put(kPltrela, m.plt);
    put(kRela, m.rela);
    std::vector<uint64_t> d(kFields, 0);
    d[kFieldSymtab] = kSymtab;
    d[kFieldSymtabSize] = m.sym.size() * sizeof(Elf64_Sym);
    d[kFieldStrtab] = kStrtab;
    d[kFieldStrtabSize] = m.str.size();
    d[kFieldPltrela] = kPltrela;
    d[kFieldPltrelaSize] = m.plt.size() * sizeof(Elf64_Rela);
    d[kFieldRela] = kRela;
    d[kFieldRelaSize] = m.rela.size() * sizeof(Elf64_Rela);
    put(kDynsec, d);
    return d;
}

static import_slot g_out[8];

static int find(const size_t max = 8)
{
    memset(g_out, 0, sizeof(g_out));
    return import_slots_find(kDynsec, kBase, kSize, kNids, 2, g_out, max);
}

// a game like the real ones, with other imports around ours and names with the "#lib#module" suffix
static Module game(void)
{
    Module m;
    const size_t other = m.import("AAAAAAAAAAA#A#B");
    const size_t open = m.import("Up36PTk687E#C#D");
    const size_t regbuf = m.import("w3BY+tAEiQY#C#D");
    m.plt = {reloc(0x1000, other, 7), reloc(0x1008, open, 7), reloc(0x1010, regbuf, 7)};
    m.rela = {reloc(0x2000, 0, 8, 0x1234)};
    return m;
}

static void test_find(void)
{
    load(game());
    EXPECT(find() == 2, "both sceVideoOut imports are found, and nothing else");
    EXPECT(g_out[0].addr == kBase + 0x1008 && g_out[0].which == 0, "sceVideoOutOpen's own slot");
    EXPECT(g_out[1].addr == kBase + 0x1010 && g_out[1].which == 1, "sceVideoOutRegisterBuffers' own slot");

    Module m = game();
    m.rela.push_back(reloc(0x3000, 2, 6));
    m.rela.push_back(reloc(0x3008, 2, 1));
    m.rela.push_back(reloc(0x3010, 2, 1, 16));
    load(m);
    EXPECT(find() == 4, "a game that also keeps the function's address elsewhere gets those slots too");
    EXPECT(g_out[2].addr == kBase + 0x3000 && g_out[3].addr == kBase + 0x3008, "but not one that points past the function");

    // this is the reason for v2.0.0: most modules don't import sceVideoOut and must have no cost
    m = Module();
    const size_t other = m.import("AAAAAAAAAAA#A#B");
    m.plt = {reloc(0x1000, other, 7)};
    m.rela.assign(500000, reloc(0x2000, 0, 8));
    load(m);
    EXPECT(find() == 0, "a module that doesn't import them has no slots, and is not searched");
    EXPECT(g_kernel_bytes < 1024, "and its relocations are not even read");

    // a big table is read in pieces, and an import at its very end must not be lost
    m = Module();
    const size_t open = m.import("Up36PTk687E#C#D");
    m.rela.assign(8192 * 3 + 5, reloc(0x2000, 0, 8));
    m.rela[8191] = reloc(0x3ff0, open, 6);
    m.rela[8192] = reloc(0x3ff8, open, 6);
    m.rela.push_back(reloc(0x4000, open, 6));
    load(m);
    EXPECT(find() == 3, "no entry is lost at the borders or the end of a table read in pieces");

    m = game();
    m.rela.assign(10, reloc(0x5000, 2, 6));
    load(m);
    EXPECT(find(4) == 4 && !g_out[4].addr, "never more slots than there is room for");
}

static void test_bad_tables(void)
{
    g_kernel.clear();
    EXPECT(find() < 0, "an unreadable dynsec is not 'no imports'");
    EXPECT(import_slots_find(0, kBase, kSize, kNids, 2, g_out, 8) < 0, "nor is a missing one");

    for (const int field : {kFieldSymtab, kFieldStrtab, kFieldPltrela, kFieldRela})
    {
        std::vector<uint64_t> d = load(game());
        const auto table = g_kernel[d[field]];  // also readable there: the table must be refused, not fail by chance
        d[field] = 0x800001000ul;
        g_kernel[d[field]] = table;
        put(kDynsec, d);
        EXPECT(find() < 0, "a table outside the kernel means another layout");
    }
    for (const int field : {kFieldSymtabSize, kFieldPltrelaSize, kFieldRelaSize})
    {
        std::vector<uint64_t> d = load(game());
        d[field] += 1;
        g_kernel[d[field - 1]].resize(d[field]);
        put(kDynsec, d);
        EXPECT(find() < 0, "a size that is not a whole number of entries means another layout");
    }
    std::vector<uint64_t> d = load(game());
    d[kFieldPltrelaSize] = d[kFieldRelaSize] = 0;
    put(kDynsec, d);
    EXPECT(find() < 0, "imported by a module without a single relocation means another layout");

    Module m = game();
    m.rela.assign(64ul * 1024 * 1024 / sizeof(Elf64_Rela) + 1, reloc(0x2000, 0, 8));
    load(m);
    EXPECT(find() < 0, "an absurd size is refused, not read");

    m = game();
    m.plt[0] = reloc(0x1000, m.sym.size(), 7);
    load(m);
    EXPECT(find() < 0, "a relocation to a symbol that doesn't exist means another layout");

    m = game();
    m.plt[1] = reloc(kSize - 7, 2, 7);
    load(m);
    EXPECT(find() < 0, "a slot that ends outside the module is never returned");

    m = game();
    m.plt.resize(1);
    load(m);
    EXPECT(find() < 0, "imported but without a slot: search the memory instead of giving up");

    m = game();
    m.str.resize(m.str.size() - 10);  // the last name is cut short
    load(m);
    EXPECT(find() == 1, "a name cut by the end of the table is not read past it");
}

static void test_ready(void)
{
    const uintptr_t slot = kBase + 0x9000, target = 0x900001230ul, stub = kBase + 0x500;
    // jmp [rip + disp32] to the slot, then push/jmp: the lazy slot points at the push
    const int32_t disp = (int32_t)(slot - (stub + 6));
    std::vector<uint8_t> code(0x1000, 0xcc);
    code[0x500] = 0xff;
    code[0x501] = 0x25;
    memcpy(&code[0x502], &disp, sizeof(disp));
    g_game.clear();
    g_game[kBase] = code;

    EXPECT(import_slot_ready(1, slot, target, target), "a linked slot can be hooked");
    EXPECT(import_slot_ready(1, slot, stub + 6, target), "a lazy slot can be hooked before the game's first call");
    EXPECT(!import_slot_ready(1, slot + 8, stub + 6, target), "another slot's stub proves nothing");
    EXPECT(!import_slot_ready(1, slot, 0x506, target), "a slot without the module's base is not linked yet: the system would overwrite the hook");
    EXPECT(!import_slot_ready(1, slot, 0, target), "nor is an empty one");
    EXPECT(!import_slot_ready(1, slot, kBase + 0x700, target), "someone else's hook is left alone");
    for (const size_t opcode : {0x500, 0x501})
    {
        g_game[kBase][opcode] ^= 1;
        EXPECT(!import_slot_ready(1, slot, stub + 6, target), "only a real jmp through the slot is a stub");
        g_game[kBase][opcode] ^= 1;
    }
}

static void test_scan(void)
{
    static const uintptr_t targets[] = {0x900001230ul, 0x900004560ul};
    static const size_t kMB = 1024 * 1024, size = 3 * kMB + 0x4000;
    const auto put_slot = [](const size_t off, const uintptr_t value) { memcpy(&g_game[kBase][off], &value, sizeof(value)); };
    import_slot out[4] = {};
    const auto scan = [&](const size_t mapsize) {
        g_game_reads = 0;
        return import_slots_scan(1, kBase, mapsize, targets, 2, out, 4);
    };

    g_game.clear();
    g_game[kBase].resize(size);
    EXPECT(scan(size) == 0, "a module without them has no slots");
    // The game is stopped during the search. With 8 KB reads, one PS5 game waited 16 s.
    EXPECT(g_game_reads == 4, "the module is read once for both functions, in 1 MB pieces");

    put_slot(8, targets[1]);
    put_slot(kMB - 8, targets[0]);
    put_slot(size - 8, targets[0]);
    EXPECT(scan(size) == 3 && out[0].addr == kBase + 8 && out[0].which == 1 && out[1].addr == kBase + kMB - 8 && out[1].which == 0 && out[2].addr == kBase + size - 8,
           "every slot is found, up to the last one, each with its own function");
    EXPECT(scan(size - 1) == 2, "a slot that ends outside the module is never returned");
    put_slot(16, targets[0]);
    put_slot(24, targets[0]);
    EXPECT(scan(size) == 4, "more slots than fit are dropped, not written past the end");

    g_game[kBase].assign(size, 0);
    for (const bool silent : {false, true})
    {
        g_hole_silent = silent;
        // the first piece leaves a slot in the buffer at the same place as the hole of the second one
        put_slot(0x8000, targets[0]);
        put_slot(kMB + 0x7ff8, targets[0]);
        put_slot(kMB + 0xc000, targets[1]);
        g_hole = kBase + kMB + 0x8000;
        EXPECT(scan(size) == 3 && out[0].addr == kBase + 0x8000 && out[1].addr == kBase + kMB + 0x7ff8 && out[2].addr == kBase + kMB + 0xc000,
               "a page that can't be read hides only its own slots, and no slot is made up from an earlier read");
    }
    g_hole = 0;
}

int main(void)
{
    test_find();
    test_bad_tables();
    test_ready();
    test_scan();
    if (failures)
    {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("import_slots tests passed");
    return 0;
}
