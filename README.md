# vparser - An ELF Binary Parser in C

A lightweight ELF (Executable and Linkable Format) parser that reads Linux binaries and object files, then displays their internal structure in a human-readable format. Similar to `readelf` and `nm`, but built from scratch as a learning tool for understanding how compiled programs are organized on disk and loaded into memory.

## What It Does

vparser takes any ELF file (executables, shared libraries, object files) and dissects its internal structure:

- **ELF Header** (`-h`) - The file's identity: architecture, type, entry point
- **Section Headers** (`-S`) - The file's table of contents: code, data, symbols, strings
- **Symbol Table** (`-s`) - Every function and variable: name, address, type, visibility
- **Program Headers** (`-l`) - The OS loader's blueprint: which sections go where in memory

## How It Works

```mermaid
flowchart TD
    subgraph Input
        A["ELF file on disk<br/>(executable, .so, .o)"] --> B["open() + mmap()"]
    end

    subgraph Parsing
        B -->|"Raw bytes in memory"| C["Validate ELF magic<br/>0x7f 'E' 'L' 'F'"]
        C --> D{"ELF32 or ELF64?"}
        D -->|"EI_CLASS"| E["Parse Elf64_Ehdr / Elf32_Ehdr"]
        E --> F["Locate section headers<br/>via e_shoff"]
        E --> G["Locate program headers<br/>via e_phoff"]
        F --> H["Find .shstrtab<br/>(section name strings)"]
    end

    subgraph Display
        E --> I["-h: Print ELF Header"]
        F --> J["-S: Print Section Headers"]
        F --> K["-s: Find .symtab/.dynsym<br/>+ resolve names from .strtab"]
        G --> L["-l: Print Program Headers<br/>+ section-to-segment mapping"]
    end

    subgraph Cleanup
        I & J & K & L --> M["munmap()"]
    end
```

### Core Mechanism

The file is memory-mapped (`mmap`) as read-only, then all headers are accessed via direct pointer casts into the mapped region. No copying, no dynamic allocation for parsing -- just pointer arithmetic over the ELF structures defined in `<elf.h>`.

Every access is bounds-checked via `elf_range_ok()` before dereferencing, preventing out-of-bounds reads on malformed files.

## Data Structures

```mermaid
classDiagram
    class ElfCtx {
        +uint8_t* base
        +size_t size
        +int is_64
        +Elf64_Ehdr* ehdr64
        +Elf64_Shdr* shdr64
        +Elf64_Phdr* phdr64
        +Elf32_Ehdr* ehdr32
        +Elf32_Shdr* shdr32
        +Elf32_Phdr* phdr32
        +char* shstrtab
    }

    class Elf64_Ehdr {
        +e_ident[16] : magic, class, endian
        +e_type : REL / EXEC / DYN
        +e_machine : x86-64, ARM, ...
        +e_entry : entry point address
        +e_phoff : program header offset
        +e_shoff : section header offset
        +e_shnum : number of sections
        +e_shstrndx : .shstrtab index
    }

    class Elf64_Shdr {
        +sh_name : offset into .shstrtab
        +sh_type : PROGBITS, SYMTAB, ...
        +sh_flags : W, A, X
        +sh_addr : virtual address
        +sh_offset : file offset
        +sh_size : section size
        +sh_link : linked section index
    }

    class Elf64_Sym {
        +st_name : offset into .strtab
        +st_info : type + binding
        +st_other : visibility
        +st_shndx : section index
        +st_value : address
        +st_size : symbol size
    }

    class Elf64_Phdr {
        +p_type : LOAD, DYNAMIC, INTERP
        +p_flags : R, W, E
        +p_offset : file offset
        +p_vaddr : virtual address
        +p_filesz : size in file
        +p_memsz : size in memory
    }

    ElfCtx --> Elf64_Ehdr : points to
    ElfCtx --> "0..*" Elf64_Shdr : points to array
    ElfCtx --> "0..*" Elf64_Phdr : points to array
    Elf64_Shdr --> "0..*" Elf64_Sym : .symtab contains
```

## Building

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get install gcc make

# Fedora/RHEL
sudo dnf install gcc make
```

No third-party libraries required -- only `<elf.h>` (provided by Linux headers) and standard C library.

### Compile

```bash
cd vparser
make
```

### Output

```
gcc -Wall -Wextra -Wno-unused-parameter -g -c -o main.o main.c
gcc -Wall -Wextra -Wno-unused-parameter -g -c -o header.o header.c
gcc -Wall -Wextra -Wno-unused-parameter -g -c -o sections.o sections.c
gcc -Wall -Wextra -Wno-unused-parameter -g -c -o symbols.o symbols.c
gcc -Wall -Wextra -Wno-unused-parameter -g -c -o segments.o segments.c
gcc -Wall -Wextra -Wno-unused-parameter -g -o vparser main.o header.o sections.o symbols.o segments.o
```

This produces a single executable: `vparser`

## Usage

```
Usage: vparser [options] <elf-file>

Options:
  -h    Display the ELF file header
  -S    Display the section headers
  -s    Display the symbol table
  -l    Display the program headers (segments)
  -a    Display all (equivalent to -hSsl)
  -H    Show this help message
```

If no options are given, `-a` (show all) is the default.

## Usage Examples

### ELF Header (`-h`)

Shows the file's identity -- what kind of binary it is, what architecture, and where to find its internal tables.

```bash
$ ./vparser -h ./vparser
```

```
ELF Header:
  Magic:   7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00
  Class:                              ELF64
  Data:                               2's complement, little endian
  Version:                            1 (current)
  OS/ABI:                             UNIX - System V
  Type:                               DYN (Shared object file)
  Machine:                            Advanced Micro Devices X86-64
  Version:                            0x1
  Entry point address:                0x1220
  Start of program headers:           64 (bytes)
  Start of section headers:           55152 (bytes)
  Flags:                              0x0
  Size of this header:                64 (bytes)
  Size of program headers:            56 (bytes)
  Number of program headers:          13
  Size of section headers:            64 (bytes)
  Number of section headers:          37
  Section header string table index:  36
```

**What this tells you:** This is a 64-bit x86-64 position-independent executable (DYN), little endian, with its entry point at `0x1220`. The OS loader will start executing code from that address.

### Section Headers (`-S`)

Lists every section in the file -- the "table of contents" that tells the linker and debugger where code, data, symbols, and metadata live.

```bash
$ ./vparser -S ./vparser
```

```
Section Headers:
  [Nr] Name               Type         Address          Offset   Size     ES Flg  Lk   Align
  [ 0]                    NULL         0000000000000000 00000000 00000000 00        0     0
  [ 1] .interp            PROGBITS     0000000000000318 00000318 0000001c 00 A      0     1
  [ 2] .note.gnu.property NOTE         0000000000000338 00000338 00000030 00 A      0     8
  ...
  [16] .text              PROGBITS     0000000000001220 00001220 00002ee8 00 AX     0    16
  ...
  [34] .symtab            SYMTAB       0000000000000000 0000c958 000007f8 18       35     8
  [35] .strtab            STRTAB       0000000000000000 0000d150 000004af 00        0     1
  [36] .shstrtab          STRTAB       0000000000000000 0000d5ff 0000016a 00        0     1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings)
  I (info), G (group)
```

**What this tells you:** Section `.text` (your compiled code) starts at offset `0x1220` in the file, is `0x2ee8` bytes, and has flags `AX` (allocatable + executable). The `.symtab` section holds the symbol table, linked to `.strtab` (section 35) for name lookups.

### Symbol Table (`-s`)

Displays every symbol (function, variable, external reference) in the binary. Searches both `.symtab` (static symbols) and `.dynsym` (dynamic/runtime symbols).

```bash
$ ./vparser -s ./vparser
```

```
Symbol table '.dynsym' contains 23 entries:
  Num:   Value              Size  Type     Bind     Vis      Ndx  Name
      0: 0000000000000000     0 NOTYPE   LOCAL    DEFAULT  UND
      1: 0000000000000000     0 FUNC     GLOBAL   DEFAULT  UND  putchar
      2: 0000000000000000     0 FUNC     GLOBAL   DEFAULT  UND  __libc_start_main
      ...
      6: 0000000000000000     0 FUNC     GLOBAL   DEFAULT  UND  mmap
      7: 0000000000000000     0 FUNC     GLOBAL   DEFAULT  UND  printf
      ...

Symbol table '.symtab' contains 85 entries:
  Num:   Value              Size  Type     Bind     Vis      Ndx  Name
      ...
     42: 0000000000001220   708 FUNC     GLOBAL   DEFAULT  16   main
     43: 00000000000014f4   298 FUNC     GLOBAL   DEFAULT  16   elf_parse_header
     44: 000000000000161e   860 FUNC     GLOBAL   DEFAULT  16   elf_print_header
      ...
```

**What this tells you:**
- `UND` (undefined) symbols like `printf` and `mmap` are external -- resolved at runtime by the dynamic linker from libc
- `FUNC GLOBAL` symbols like `main` at `0x1220` are defined functions in this binary
- `Ndx 16` means these functions live in section 16 (`.text`)
- `.dynsym` contains only symbols needed at runtime; `.symtab` has everything (including internal/static functions)

### Program Headers (`-l`)

Shows how the OS loader maps the file into memory at runtime. Each segment groups related sections and specifies permissions (read/write/execute).

```bash
$ ./vparser -l ./vparser
```

```
Elf file type is DYN (Shared object file)
Entry point 0x1220
There are 13 program headers, starting at offset 64

Program Headers:
  Type           Offset             VirtAddr           PhysAddr
                 FileSiz            MemSiz             Flags  Align
  PHDR           0x0000000000000040 0x0000000000000040 0x0000000000000040
                 0x00000000000002d8 0x00000000000002d8 R      0x8
  INTERP         0x0000000000000318 0x0000000000000318 0x0000000000000318
                 0x000000000000001c 0x000000000000001c R      0x1
      [Requesting program interpreter: /lib64/ld-linux-x86-64.so.2]
  LOAD           0x0000000000001000 0x0000000000001000 0x0000000000001000
                 0x0000000000003115 0x0000000000003115 R E    0x1000
  LOAD           0x0000000000006d48 0x0000000000007d48 0x0000000000007d48
                 0x00000000000002c8 0x0000000000000308 RW     0x1000
  ...

 Section to Segment mapping:
  Segment Sections...
   00
   01    .interp
   02    .interp .note.gnu.property .note.gnu.build-id ...
   03    .init .plt .plt.got .plt.sec .text .fini
   04    .rodata .eh_frame_hdr .eh_frame
   05    .init_array .fini_array .dynamic .got .data .bss
   ...
```

**What this tells you:**
- The `INTERP` segment names the dynamic linker (`/lib64/ld-linux-x86-64.so.2`) that loads this program
- `LOAD` segments with `R E` (read + execute) contain code (`.text`, `.plt`)
- `LOAD` segments with `RW` (read + write) contain mutable data (`.data`, `.bss`, `.got`)
- The section-to-segment mapping shows exactly which sections the OS loads into each memory region

### Parsing Different File Types

```bash
# Shared library
$ ./vparser -h /usr/lib/x86_64-linux-gnu/libc.so.6

# Object file (relocatable, no program headers)
$ gcc -c hello.c -o hello.o
$ ./vparser -s hello.o

# System binary
$ ./vparser /bin/ls

# Error handling: non-ELF file
$ ./vparser /etc/hosts
error: not an ELF file (bad magic)
```

## Project Structure

```
vparser/
├── Makefile         # Build configuration
├── vparser.h        # Common definitions (ElfCtx, display flags, bounds check)
├── main.c           # Entry point: CLI parsing, open + mmap, dispatch
├── header.c/.h      # ELF Header parsing + display
├── sections.c/.h    # Section Headers parsing + display
├── symbols.c/.h     # Symbol Table (.symtab + .dynsym) parsing + display
└── segments.c/.h    # Program Headers (segments) parsing + display
```

## System Calls Used

| System Call | Purpose | Used In |
|------------|---------|---------|
| `open()` | Open ELF file for reading | main.c |
| `fstat()` | Get file size for mmap | main.c |
| `mmap()` | Map file into memory (zero-copy) | main.c |
| `munmap()` | Release mapped memory | main.c |
| `close()` | Close file descriptor after mmap | main.c |

## Comparison with Standard Tools

| Feature | vparser | readelf | nm |
|---------|---------|---------|-----|
| ELF header | `-h` | `-h` | -- |
| Section headers | `-S` | `-S` | -- |
| Symbol table | `-s` | `-s` | default |
| Program headers | `-l` | `-l` | -- |
| 32-bit + 64-bit | Yes | Yes | Yes |
| Bounds checking | Yes | Yes | Yes |
| Dependencies | None | libelf | libelf |

## Learning Path

Recommended order for reading the source code:

1. **vparser.h** - Understand `ElfCtx` and how the parsed state is represented
2. **main.c** - See how the file is opened, mmap'd, and dispatched
3. **header.c** - Learn how `Elf64_Ehdr` fields map to human-readable output
4. **sections.c** - See how section headers form the file's table of contents
5. **symbols.c** - Understand the `.symtab` -> `.strtab` name resolution chain
6. **segments.c** - See how sections are grouped into loadable segments

## License

Educational use. Feel free to modify and learn from it.
