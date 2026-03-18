#include "segments.h"

/* ── Segment type to string ──────────────────────────────────────────── */

static const char *ph_type_str(uint32_t t)
{
    switch (t) {
    case PT_NULL:    return "NULL";
    case PT_LOAD:    return "LOAD";
    case PT_DYNAMIC: return "DYNAMIC";
    case PT_INTERP:  return "INTERP";
    case PT_NOTE:    return "NOTE";
    case PT_SHLIB:   return "SHLIB";
    case PT_PHDR:    return "PHDR";
    case PT_TLS:     return "TLS";
    case PT_GNU_EH_FRAME: return "GNU_EH_FRAME";
    case PT_GNU_STACK:    return "GNU_STACK";
    case PT_GNU_RELRO:    return "GNU_RELRO";
    default:
        if (t >= PT_LOOS && t <= PT_HIOS) return "OS-specific";
        return "UNKNOWN";
    }
}

/* ── Segment flags to string ─────────────────────────────────────────── */

static void ph_flags_str(uint32_t flags, char *buf)
{
    buf[0] = (flags & PF_R) ? 'R' : ' ';
    buf[1] = (flags & PF_W) ? 'W' : ' ';
    buf[2] = (flags & PF_X) ? 'E' : ' ';
    buf[3] = '\0';
}

/* ── Print INTERP segment content ────────────────────────────────────── */

static void print_interp(const ElfCtx *ctx, uint64_t offset, uint64_t filesz)
{
    if (elf_range_ok(ctx, offset, filesz) && filesz > 0) {
        printf("      [Requesting program interpreter: %.*s]\n",
               (int)(filesz - 1), (const char *)(ctx->base + offset));
    }
}

/* ── Print (64-bit) ──────────────────────────────────────────────────── */

static void print_segments_64(const ElfCtx *ctx)
{
    const Elf64_Ehdr *ehdr = ctx->ehdr64;
    const Elf64_Phdr *phdr = ctx->phdr64;
    uint16_t n = ehdr->e_phnum;

    printf("Program Headers:\n");
    printf("  %-14s %-18s %-18s %-18s\n",
           "Type", "Offset", "VirtAddr", "PhysAddr");
    printf("  %-14s %-18s %-18s %-6s %-6s\n",
           "", "FileSiz", "MemSiz", "Flags", "Align");

    for (uint16_t i = 0; i < n; i++) {
        char flags[4];
        ph_flags_str(phdr[i].p_flags, flags);

        printf("  %-14s 0x%016lx 0x%016lx 0x%016lx\n",
               ph_type_str(phdr[i].p_type),
               (unsigned long)phdr[i].p_offset,
               (unsigned long)phdr[i].p_vaddr,
               (unsigned long)phdr[i].p_paddr);
        printf("  %-14s 0x%016lx 0x%016lx %-6s 0x%lx\n",
               "",
               (unsigned long)phdr[i].p_filesz,
               (unsigned long)phdr[i].p_memsz,
               flags,
               (unsigned long)phdr[i].p_align);

        if (phdr[i].p_type == PT_INTERP)
            print_interp(ctx, phdr[i].p_offset, phdr[i].p_filesz);
    }

    /* Section to segment mapping */
    if (!ctx->shdr64 || !ctx->shstrtab)
        return;

    printf("\n Section to Segment mapping:\n");
    printf("  Segment Sections...\n");

    for (uint16_t i = 0; i < n; i++) {
        printf("   %02u    ", i);
        for (uint16_t j = 1; j < ehdr->e_shnum; j++) {
            const Elf64_Shdr *s = &ctx->shdr64[j];
            if (s->sh_type == SHT_NULL) continue;
            /* Section is in segment if its address range is within */
            if (s->sh_addr >= phdr[i].p_vaddr &&
                s->sh_addr + s->sh_size <= phdr[i].p_vaddr + phdr[i].p_memsz &&
                s->sh_flags & SHF_ALLOC) {
                printf("%s ", ctx->shstrtab + s->sh_name);
            }
        }
        printf("\n");
    }
}

/* ── Print (32-bit) ──────────────────────────────────────────────────── */

static void print_segments_32(const ElfCtx *ctx)
{
    const Elf32_Ehdr *ehdr = ctx->ehdr32;
    const Elf32_Phdr *phdr = ctx->phdr32;
    uint16_t n = ehdr->e_phnum;

    printf("Program Headers:\n");
    printf("  %-14s %-10s %-10s %-10s %-8s %-8s %-6s %-6s\n",
           "Type", "Offset", "VirtAddr", "PhysAddr",
           "FileSiz", "MemSiz", "Flags", "Align");

    for (uint16_t i = 0; i < n; i++) {
        char flags[4];
        ph_flags_str(phdr[i].p_flags, flags);

        printf("  %-14s 0x%08x 0x%08x 0x%08x 0x%05x 0x%05x %-6s 0x%x\n",
               ph_type_str(phdr[i].p_type),
               phdr[i].p_offset,
               phdr[i].p_vaddr,
               phdr[i].p_paddr,
               phdr[i].p_filesz,
               phdr[i].p_memsz,
               flags,
               phdr[i].p_align);

        if (phdr[i].p_type == PT_INTERP)
            print_interp(ctx, phdr[i].p_offset, phdr[i].p_filesz);
    }
}

/* ── Public interface ────────────────────────────────────────────────── */

void elf_print_segments(const ElfCtx *ctx)
{
    if (ctx->is_64) {
        if (!ctx->phdr64) {
            printf("No program headers found.\n");
            return;
        }
        printf("\nElf file type is %s\n",
               ctx->ehdr64->e_type == ET_EXEC ? "EXEC (Executable file)" :
               ctx->ehdr64->e_type == ET_DYN  ? "DYN (Shared object file)" :
               "Other");
        printf("Entry point 0x%lx\n", (unsigned long)ctx->ehdr64->e_entry);
        printf("There are %u program headers, starting at offset %lu\n\n",
               ctx->ehdr64->e_phnum, (unsigned long)ctx->ehdr64->e_phoff);
        print_segments_64(ctx);
    } else {
        if (!ctx->phdr32) {
            printf("No program headers found.\n");
            return;
        }
        printf("\nElf file type is %s\n",
               ctx->ehdr32->e_type == ET_EXEC ? "EXEC (Executable file)" :
               ctx->ehdr32->e_type == ET_DYN  ? "DYN (Shared object file)" :
               "Other");
        printf("Entry point 0x%x\n", ctx->ehdr32->e_entry);
        printf("There are %u program headers, starting at offset %u\n\n",
               ctx->ehdr32->e_phnum, ctx->ehdr32->e_phoff);
        print_segments_32(ctx);
    }
}
