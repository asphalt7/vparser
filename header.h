#ifndef HEADER_H
#define HEADER_H

#include "vparser.h"

/* Parse and validate ELF header, populate ctx fields.
 * Returns 0 on success, -1 on error. */
int  elf_parse_header(ElfCtx *ctx);

/* Pretty-print the ELF header. */
void elf_print_header(const ElfCtx *ctx);

#endif /* HEADER_H */
