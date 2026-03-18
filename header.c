#include "header.h"

/* ── String lookup tables ────────────────────────────────────────────── */

static const char *elf_class_str(unsigned char c)
{
    switch (c) {
    case ELFCLASS32: return "ELF32";
    case ELFCLASS64: return "ELF64";
    default:         return "Unknown";
    }
}

static const char *elf_data_str(unsigned char d)
{
    switch (d) {
    case ELFDATA2LSB: return "2's complement, little endian";
    case ELFDATA2MSB: return "2's complement, big endian";
    default:          return "Unknown";
    }
}

static const char *elf_osabi_str(unsigned char o)
{
    switch (o) {
    case ELFOSABI_NONE:    return "UNIX - System V";
    case ELFOSABI_LINUX:   return "UNIX - GNU/Linux";
    case ELFOSABI_FREEBSD: return "UNIX - FreeBSD";
    case ELFOSABI_NETBSD:  return "UNIX - NetBSD";
    default:               return "Other";
    }
}

static const char *elf_type_str(uint16_t t)
{
    switch (t) {
    case ET_NONE: return "NONE (No file type)";
    case ET_REL:  return "REL (Relocatable file)";
    case ET_EXEC: return "EXEC (Executable file)";
    case ET_DYN:  return "DYN (Shared object file)";
    case ET_CORE: return "CORE (Core file)";
    default:      return "Unknown";
    }
}

static const char *elf_machine_str(uint16_t m)
{
    switch (m) {
    case EM_NONE:    return "None";
    case EM_386:     return "Intel 80386";
    case EM_ARM:     return "ARM";
    case EM_X86_64:  return "Advanced Micro Devices X86-64";
    case EM_AARCH64: return "AArch64";
    case EM_RISCV:   return "RISC-V";
    case EM_BPF:     return "Linux BPF";
    default:         return "Other";
    }
}

/* ── Parse ───────────────────────────────────────────────────────────── */

int elf_parse_header(ElfCtx *ctx)
{
    /* Need at least EI_NIDENT bytes to check magic */
    if (ctx->size < EI_NIDENT) {
        fprintf(stderr, "error: file too small to be ELF\n");
        return -1;
    }

    /* Check ELF magic: 0x7f 'E' 'L' 'F' */
    if (ctx->base[0] != 0x7f || ctx->base[1] != 'E' ||
        ctx->base[2] != 'L'  || ctx->base[3] != 'F') {
        fprintf(stderr, "error: not an ELF file (bad magic)\n");
        return -1;
    }

    ctx->is_64 = (ctx->base[EI_CLASS] == ELFCLASS64);

    if (ctx->is_64) {
        if (!elf_range_ok(ctx, 0, sizeof(Elf64_Ehdr))) {
            fprintf(stderr, "error: file too small for ELF64 header\n");
            return -1;
        }
        ctx->ehdr64 = (const Elf64_Ehdr *)ctx->base;

        /* Section headers */
        if (ctx->ehdr64->e_shoff &&
            elf_range_ok(ctx, ctx->ehdr64->e_shoff,
                         (size_t)ctx->ehdr64->e_shnum * ctx->ehdr64->e_shentsize)) {
            ctx->shdr64 = (const Elf64_Shdr *)(ctx->base + ctx->ehdr64->e_shoff);
        }

        /* Program headers */
        if (ctx->ehdr64->e_phoff &&
            elf_range_ok(ctx, ctx->ehdr64->e_phoff,
                         (size_t)ctx->ehdr64->e_phnum * ctx->ehdr64->e_phentsize)) {
            ctx->phdr64 = (const Elf64_Phdr *)(ctx->base + ctx->ehdr64->e_phoff);
        }

        /* Section name string table (.shstrtab) */
        if (ctx->shdr64 && ctx->ehdr64->e_shstrndx < ctx->ehdr64->e_shnum) {
            const Elf64_Shdr *shstr = &ctx->shdr64[ctx->ehdr64->e_shstrndx];
            if (elf_range_ok(ctx, shstr->sh_offset, shstr->sh_size))
                ctx->shstrtab = (const char *)(ctx->base + shstr->sh_offset);
        }
    } else {
        if (!elf_range_ok(ctx, 0, sizeof(Elf32_Ehdr))) {
            fprintf(stderr, "error: file too small for ELF32 header\n");
            return -1;
        }
        ctx->ehdr32 = (const Elf32_Ehdr *)ctx->base;

        if (ctx->ehdr32->e_shoff &&
            elf_range_ok(ctx, ctx->ehdr32->e_shoff,
                         (size_t)ctx->ehdr32->e_shnum * ctx->ehdr32->e_shentsize)) {
            ctx->shdr32 = (const Elf32_Shdr *)(ctx->base + ctx->ehdr32->e_shoff);
        }

        if (ctx->ehdr32->e_phoff &&
            elf_range_ok(ctx, ctx->ehdr32->e_phoff,
                         (size_t)ctx->ehdr32->e_phnum * ctx->ehdr32->e_phentsize)) {
            ctx->phdr32 = (const Elf32_Phdr *)(ctx->base + ctx->ehdr32->e_phoff);
        }

        if (ctx->shdr32 && ctx->ehdr32->e_shstrndx < ctx->ehdr32->e_shnum) {
            const Elf32_Shdr *shstr = &ctx->shdr32[ctx->ehdr32->e_shstrndx];
            if (elf_range_ok(ctx, shstr->sh_offset, shstr->sh_size))
                ctx->shstrtab = (const char *)(ctx->base + shstr->sh_offset);
        }
    }

    return 0;
}

/* ── Print ───────────────────────────────────────────────────────────── */

void elf_print_header(const ElfCtx *ctx)
{
    const unsigned char *ident = ctx->base;

    printf("ELF Header:\n");
    printf("  Magic:   ");
    for (int i = 0; i < EI_NIDENT; i++)
        printf("%02x ", ident[i]);
    printf("\n");

    printf("  %-35s %s\n", "Class:",   elf_class_str(ident[EI_CLASS]));
    printf("  %-35s %s\n", "Data:",    elf_data_str(ident[EI_DATA]));
    printf("  %-35s %d (current)\n", "Version:", ident[EI_VERSION]);
    printf("  %-35s %s\n", "OS/ABI:",  elf_osabi_str(ident[EI_OSABI]));

    if (ctx->is_64) {
        const Elf64_Ehdr *e = ctx->ehdr64;
        printf("  %-35s %s\n",     "Type:",                  elf_type_str(e->e_type));
        printf("  %-35s %s\n",     "Machine:",               elf_machine_str(e->e_machine));
        printf("  %-35s 0x%x\n",   "Version:",               e->e_version);
        printf("  %-35s 0x%lx\n",  "Entry point address:",   (unsigned long)e->e_entry);
        printf("  %-35s %lu (bytes)\n", "Start of program headers:", (unsigned long)e->e_phoff);
        printf("  %-35s %lu (bytes)\n", "Start of section headers:", (unsigned long)e->e_shoff);
        printf("  %-35s 0x%x\n",   "Flags:",                 e->e_flags);
        printf("  %-35s %u (bytes)\n", "Size of this header:",   e->e_ehsize);
        printf("  %-35s %u (bytes)\n", "Size of program headers:", e->e_phentsize);
        printf("  %-35s %u\n",     "Number of program headers:", e->e_phnum);
        printf("  %-35s %u (bytes)\n", "Size of section headers:", e->e_shentsize);
        printf("  %-35s %u\n",     "Number of section headers:", e->e_shnum);
        printf("  %-35s %u\n",     "Section header string table index:", e->e_shstrndx);
    } else {
        const Elf32_Ehdr *e = ctx->ehdr32;
        printf("  %-35s %s\n",     "Type:",                  elf_type_str(e->e_type));
        printf("  %-35s %s\n",     "Machine:",               elf_machine_str(e->e_machine));
        printf("  %-35s 0x%x\n",   "Version:",               e->e_version);
        printf("  %-35s 0x%x\n",   "Entry point address:",   e->e_entry);
        printf("  %-35s %u (bytes)\n", "Start of program headers:", e->e_phoff);
        printf("  %-35s %u (bytes)\n", "Start of section headers:", e->e_shoff);
        printf("  %-35s 0x%x\n",   "Flags:",                 e->e_flags);
        printf("  %-35s %u (bytes)\n", "Size of this header:",   e->e_ehsize);
        printf("  %-35s %u (bytes)\n", "Size of program headers:", e->e_phentsize);
        printf("  %-35s %u\n",     "Number of program headers:", e->e_phnum);
        printf("  %-35s %u (bytes)\n", "Size of section headers:", e->e_shentsize);
        printf("  %-35s %u\n",     "Number of section headers:", e->e_shnum);
        printf("  %-35s %u\n",     "Section header string table index:", e->e_shstrndx);
    }
}
