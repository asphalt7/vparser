#ifndef SYMBOLS_H
#define SYMBOLS_H

#include "vparser.h"

/* Pretty-print the symbol table (.symtab and .dynsym). */
void elf_print_symbols(const ElfCtx *ctx);

#endif /* SYMBOLS_H */
