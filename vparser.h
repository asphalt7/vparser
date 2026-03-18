#ifndef VPARSER_H
#define VPARSER_H

#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Parsed ELF file context ─────────────────────────────────────────── */

typedef struct {
    const uint8_t  *base;       /* mmap'd file base address */
    size_t          size;       /* file size in bytes */
    int             is_64;      /* 1 = 64-bit, 0 = 32-bit */

    /* 64-bit headers (used when is_64 == 1) */
    const Elf64_Ehdr *ehdr64;
    const Elf64_Shdr *shdr64;
    const Elf64_Phdr *phdr64;

    /* 32-bit headers (used when is_64 == 0) */
    const Elf32_Ehdr *ehdr32;
    const Elf32_Shdr *shdr32;
    const Elf32_Phdr *phdr32;

    /* Section name string table */
    const char *shstrtab;
} ElfCtx;

/* ── Display flags (CLI options) ─────────────────────────────────────── */

enum {
    SHOW_HEADER   = 1 << 0,     /* -h */
    SHOW_SECTIONS = 1 << 1,     /* -S */
    SHOW_SYMBOLS  = 1 << 2,     /* -s */
    SHOW_SEGMENTS = 1 << 3,     /* -l */
    SHOW_ALL      = 0x0F,       /* -a */
};

/* ── Helper: safe bounds check ───────────────────────────────────────── */

static inline int elf_range_ok(const ElfCtx *ctx, size_t off, size_t len)
{
    return off + len <= ctx->size && off + len >= off;
}

#endif /* VPARSER_H */
