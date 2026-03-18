#include "symbols.h"

/* ── Symbol type ─────────────────────────────────────────────────────── */

static const char *sym_type_str(unsigned char info)
{
    switch (ELF64_ST_TYPE(info)) {
    case STT_NOTYPE:  return "NOTYPE";
    case STT_OBJECT:  return "OBJECT";
    case STT_FUNC:    return "FUNC";
    case STT_SECTION: return "SECTION";
    case STT_FILE:    return "FILE";
    case STT_COMMON:  return "COMMON";
    case STT_TLS:     return "TLS";
    default:          return "UNKNOWN";
    }
}

/* ── Symbol binding ──────────────────────────────────────────────────── */

static const char *sym_bind_str(unsigned char info)
{
    switch (ELF64_ST_BIND(info)) {
    case STB_LOCAL:  return "LOCAL";
    case STB_GLOBAL: return "GLOBAL";
    case STB_WEAK:   return "WEAK";
    default:         return "UNKNOWN";
    }
}

/* ── Symbol visibility ───────────────────────────────────────────────── */

static const char *sym_vis_str(unsigned char other)
{
    switch (ELF64_ST_VISIBILITY(other)) {
    case STV_DEFAULT:   return "DEFAULT";
    case STV_INTERNAL:  return "INTERNAL";
    case STV_HIDDEN:    return "HIDDEN";
    case STV_PROTECTED: return "PROTECTED";
    default:            return "UNKNOWN";
    }
}

/* ── Section index string ────────────────────────────────────────────── */

static const char *shndx_str(uint16_t ndx, char *buf, size_t buflen)
{
    switch (ndx) {
    case SHN_UNDEF:  return "UND";
    case SHN_ABS:    return "ABS";
    case SHN_COMMON: return "COM";
    default:
        snprintf(buf, buflen, "%u", ndx);
        return buf;
    }
}

/* ── Find and print a symbol table section ───────────────────────────── */

static void print_symtab_64(const ElfCtx *ctx, uint16_t sec_idx)
{
    const Elf64_Shdr *sym_shdr = &ctx->shdr64[sec_idx];
    const Elf64_Shdr *str_shdr = &ctx->shdr64[sym_shdr->sh_link];

    if (!elf_range_ok(ctx, sym_shdr->sh_offset, sym_shdr->sh_size) ||
        !elf_range_ok(ctx, str_shdr->sh_offset, str_shdr->sh_size)) {
        fprintf(stderr, "warning: symbol table section out of bounds\n");
        return;
    }

    const Elf64_Sym *syms = (const Elf64_Sym *)(ctx->base + sym_shdr->sh_offset);
    const char      *strs = (const char *)(ctx->base + str_shdr->sh_offset);
    size_t count = sym_shdr->sh_size / sizeof(Elf64_Sym);

    const char *sec_name = "";
    if (ctx->shstrtab)
        sec_name = ctx->shstrtab + sym_shdr->sh_name;

    printf("\nSymbol table '%s' contains %zu entries:\n", sec_name, count);
    printf("  %-6s %-18s %-5s %-8s %-8s %-8s %-4s %s\n",
           "Num:", "Value", "Size", "Type", "Bind", "Vis", "Ndx", "Name");

    for (size_t i = 0; i < count; i++) {
        char ndxbuf[16];
        printf("  %5zu: %016lx %5lu %-8s %-8s %-8s %-4s %s\n",
               i,
               (unsigned long)syms[i].st_value,
               (unsigned long)syms[i].st_size,
               sym_type_str(syms[i].st_info),
               sym_bind_str(syms[i].st_info),
               sym_vis_str(syms[i].st_other),
               shndx_str(syms[i].st_shndx, ndxbuf, sizeof(ndxbuf)),
               strs + syms[i].st_name);
    }
}

static void print_symtab_32(const ElfCtx *ctx, uint16_t sec_idx)
{
    const Elf32_Shdr *sym_shdr = &ctx->shdr32[sec_idx];
    const Elf32_Shdr *str_shdr = &ctx->shdr32[sym_shdr->sh_link];

    if (!elf_range_ok(ctx, sym_shdr->sh_offset, sym_shdr->sh_size) ||
        !elf_range_ok(ctx, str_shdr->sh_offset, str_shdr->sh_size)) {
        fprintf(stderr, "warning: symbol table section out of bounds\n");
        return;
    }

    const Elf32_Sym *syms = (const Elf32_Sym *)(ctx->base + sym_shdr->sh_offset);
    const char      *strs = (const char *)(ctx->base + str_shdr->sh_offset);
    size_t count = sym_shdr->sh_size / sizeof(Elf32_Sym);

    const char *sec_name = "";
    if (ctx->shstrtab)
        sec_name = ctx->shstrtab + sym_shdr->sh_name;

    printf("\nSymbol table '%s' contains %zu entries:\n", sec_name, count);
    printf("  %-6s %-10s %-5s %-8s %-8s %-8s %-4s %s\n",
           "Num:", "Value", "Size", "Type", "Bind", "Vis", "Ndx", "Name");

    for (size_t i = 0; i < count; i++) {
        char ndxbuf[16];
        printf("  %5zu: %08x %5u %-8s %-8s %-8s %-4s %s\n",
               i,
               syms[i].st_value,
               syms[i].st_size,
               sym_type_str(syms[i].st_info),
               sym_bind_str(syms[i].st_info),
               sym_vis_str(syms[i].st_other),
               shndx_str(syms[i].st_shndx, ndxbuf, sizeof(ndxbuf)),
               strs + syms[i].st_name);
    }
}

/* ── Public interface ────────────────────────────────────────────────── */

void elf_print_symbols(const ElfCtx *ctx)
{
    int found = 0;

    if (ctx->is_64 && ctx->shdr64) {
        uint16_t n = ctx->ehdr64->e_shnum;
        for (uint16_t i = 0; i < n; i++) {
            if (ctx->shdr64[i].sh_type == SHT_SYMTAB ||
                ctx->shdr64[i].sh_type == SHT_DYNSYM) {
                print_symtab_64(ctx, i);
                found = 1;
            }
        }
    } else if (!ctx->is_64 && ctx->shdr32) {
        uint16_t n = ctx->ehdr32->e_shnum;
        for (uint16_t i = 0; i < n; i++) {
            if (ctx->shdr32[i].sh_type == SHT_SYMTAB ||
                ctx->shdr32[i].sh_type == SHT_DYNSYM) {
                print_symtab_32(ctx, i);
                found = 1;
            }
        }
    }

    if (!found)
        printf("No symbol table found.\n");
}
