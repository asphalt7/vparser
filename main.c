#include "vparser.h"
#include "header.h"
#include "sections.h"
#include "symbols.h"
#include "segments.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <getopt.h>

/* ── Usage ───────────────────────────────────────────────────────────── */

static void usage(const char *prog)
{
    fprintf(stderr,
        "Usage: %s [options] <elf-file>\n"
        "\n"
        "Options:\n"
        "  -h    Display the ELF file header\n"
        "  -S    Display the section headers\n"
        "  -s    Display the symbol table\n"
        "  -l    Display the program headers (segments)\n"
        "  -a    Display all (equivalent to -hSsl)\n"
        "  -H    Show this help message\n",
        prog);
}

/* ── Main ────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[])
{
    int flags = 0;
    int opt;

    while ((opt = getopt(argc, argv, "hSslaH")) != -1) {
        switch (opt) {
        case 'h': flags |= SHOW_HEADER;   break;
        case 'S': flags |= SHOW_SECTIONS; break;
        case 's': flags |= SHOW_SYMBOLS;  break;
        case 'l': flags |= SHOW_SEGMENTS; break;
        case 'a': flags |= SHOW_ALL;      break;
        case 'H': usage(argv[0]); return 0;
        default:  usage(argv[0]); return 1;
        }
    }

    if (optind >= argc) {
        fprintf(stderr, "error: no input file\n");
        usage(argv[0]);
        return 1;
    }

    /* Default: show all */
    if (flags == 0)
        flags = SHOW_ALL;

    const char *path = argv[optind];

    /* ── Open and mmap the file ──────────────────────────────────── */
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror(path);
        return 1;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return 1;
    }

    if (st.st_size == 0) {
        fprintf(stderr, "error: %s is empty\n", path);
        close(fd);
        return 1;
    }

    void *map = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);     /* fd no longer needed after mmap */

    if (map == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    /* ── Build context ───────────────────────────────────────────── */
    ElfCtx ctx = {0};
    ctx.base = (const uint8_t *)map;
    ctx.size = (size_t)st.st_size;

    if (elf_parse_header(&ctx) != 0) {
        munmap(map, st.st_size);
        return 1;
    }

    /* ── Display requested information ───────────────────────────── */
    if (flags & SHOW_HEADER)
        elf_print_header(&ctx);

    if (flags & SHOW_SECTIONS) {
        if (flags & SHOW_HEADER) printf("\n");
        elf_print_sections(&ctx);
    }

    if (flags & SHOW_SYMBOLS)
        elf_print_symbols(&ctx);

    if (flags & SHOW_SEGMENTS)
        elf_print_segments(&ctx);

    /* ── Cleanup ─────────────────────────────────────────────────── */
    munmap(map, st.st_size);
    return 0;
}
