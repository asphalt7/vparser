#include "sections.h"

/* ── Section type to string ──────────────────────────────────────────── */

static const char *sh_type_str(uint32_t t)
{
    switch (t) {
    case SHT_NULL:           return "NULL";
    case SHT_PROGBITS:       return "PROGBITS";
    case SHT_SYMTAB:         return "SYMTAB";
    case SHT_STRTAB:         return "STRTAB";
    case SHT_RELA:           return "RELA";
    case SHT_HASH:           return "HASH";
    case SHT_DYNAMIC:        return "DYNAMIC";
    case SHT_NOTE:           return "NOTE";
    case SHT_NOBITS:         return "NOBITS";
    case SHT_REL:            return "REL";
    case SHT_DYNSYM:         return "DYNSYM";
    case SHT_INIT_ARRAY:     return "INIT_ARRAY";
    case SHT_FINI_ARRAY:     return "FINI_ARRAY";
    case SHT_GNU_HASH:       return "GNU_HASH";
    case SHT_GNU_versym:     return "VERSYM";
    case SHT_GNU_verneed:    return "VERNEED";
    default:                 return "UNKNOWN";
    }
}

/* ── Section flags to string ─────────────────────────────────────────── */

static void sh_flags_str(uint64_t flags, char *buf, size_t buflen)
{
    size_t i = 0;
    memset(buf, 0, buflen);
    if (flags & SHF_WRITE)     buf[i++] = 'W';
    if (flags & SHF_ALLOC)     buf[i++] = 'A';
    if (flags & SHF_EXECINSTR) buf[i++] = 'X';
    if (flags & SHF_MERGE)     buf[i++] = 'M';
    if (flags & SHF_STRINGS)   buf[i++] = 'S';
    if (flags & SHF_INFO_LINK) buf[i++] = 'I';
    if (flags & SHF_GROUP)     buf[i++] = 'G';
    (void)buflen;
}

/* ── Print (64-bit) ──────────────────────────────────────────────────── */

static void print_sections_64(const ElfCtx *ctx)
{
    const Elf64_Ehdr *ehdr = ctx->ehdr64;
    const Elf64_Shdr *shdr = ctx->shdr64;
    uint16_t n = ehdr->e_shnum;

    printf("Section Headers:\n");
    printf("  [Nr] %-18s %-12s %-16s %-8s %-8s %-2s %-4s %-4s %-5s\n",
           "Name", "Type", "Address", "Offset", "Size", "ES", "Flg", "Lk", "Align");

    for (uint16_t i = 0; i < n; i++) {
        const char *name = "";
        if (ctx->shstrtab && shdr[i].sh_name)
            name = ctx->shstrtab + shdr[i].sh_name;

        char flags[16];
        sh_flags_str(shdr[i].sh_flags, flags, sizeof(flags));

        printf("  [%2u] %-18s %-12s %016lx %08lx %08lx %02lx %-4s %3u %5lu\n",
               i,
               name,
               sh_type_str(shdr[i].sh_type),
               (unsigned long)shdr[i].sh_addr,
               (unsigned long)shdr[i].sh_offset,
               (unsigned long)shdr[i].sh_size,
               (unsigned long)shdr[i].sh_entsize,
               flags,
               shdr[i].sh_link,
               (unsigned long)shdr[i].sh_addralign);
    }

    printf("Key to Flags:\n");
    printf("  W (write), A (alloc), X (execute), M (merge), S (strings)\n");
    printf("  I (info), G (group)\n");
}

/* ── Print (32-bit) ──────────────────────────────────────────────────── */

static void print_sections_32(const ElfCtx *ctx)
{
    const Elf32_Ehdr *ehdr = ctx->ehdr32;
    const Elf32_Shdr *shdr = ctx->shdr32;
    uint16_t n = ehdr->e_shnum;

    printf("Section Headers:\n");
    printf("  [Nr] %-18s %-12s %-10s %-8s %-8s %-2s %-4s %-4s %-5s\n",
           "Name", "Type", "Addr", "Offset", "Size", "ES", "Flg", "Lk", "Align");

    for (uint16_t i = 0; i < n; i++) {
        const char *name = "";
        if (ctx->shstrtab && shdr[i].sh_name)
            name = ctx->shstrtab + shdr[i].sh_name;

        char flags[16];
        sh_flags_str(shdr[i].sh_flags, flags, sizeof(flags));

        printf("  [%2u] %-18s %-12s %08x %08x %08x %02x %-4s %3u %5u\n",
               i,
               name,
               sh_type_str(shdr[i].sh_type),
               shdr[i].sh_addr,
               shdr[i].sh_offset,
               shdr[i].sh_size,
               shdr[i].sh_entsize,
               flags,
               shdr[i].sh_link,
               shdr[i].sh_addralign);
    }

    printf("Key to Flags:\n");
    printf("  W (write), A (alloc), X (execute), M (merge), S (strings)\n");
    printf("  I (info), G (group)\n");
}

/* ── Public interface ────────────────────────────────────────────────── */

void elf_print_sections(const ElfCtx *ctx)
{
    if (ctx->is_64) {
        if (!ctx->shdr64) {
            printf("No section headers found.\n");
            return;
        }
        print_sections_64(ctx);
    } else {
        if (!ctx->shdr32) {
            printf("No section headers found.\n");
            return;
        }
        print_sections_32(ctx);
    }
}
