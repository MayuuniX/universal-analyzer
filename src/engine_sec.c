#include "engine_sec.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>

static int hdr_table_ok(uint64_t off, uint16_t n, uint16_t entsz, uint64_t size) {
    if (!off || !n || !entsz) return 0;
    if (off > size) return 0;
    if ((uint64_t)n * entsz > size - off) return 0;
    return 1;
}

int sec_inspect(const char *path, SecInfo *out) {
    if (!out) return -1;
    memset(out, 0, sizeof *out);
    out->nx = -1;
    out->relro = -1;

    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 64 * 1024 * 1024) { fclose(f); return -1; }
    unsigned char *buf = malloc(sz);
    if (!buf) { fclose(f); return -1; }
    if (fread(buf, 1, sz, f) != (size_t)sz) { free(buf); fclose(f); return -1; }
    fclose(f);

    if (buf[0] != 0x7F || buf[1] != 'E' || buf[2] != 'L' || buf[3] != 'F') {
        free(buf); return 0;
    }
    int is64 = (buf[4] == 2);
    uint64_t phoff = 0; uint16_t phentsize = 0, phnum = 0;

    if (is64) {
        Elf64_Ehdr *eh = (Elf64_Ehdr*)buf;
        out->pie = (eh->e_type == ET_DYN) ? 1 : 0;
        phoff = eh->e_phoff; phentsize = eh->e_phentsize; phnum = eh->e_phnum;
    } else {
        Elf32_Ehdr *eh = (Elf32_Ehdr*)buf;
        out->pie = (eh->e_type == ET_DYN) ? 1 : 0;
        phoff = eh->e_phoff; phentsize = eh->e_phentsize; phnum = eh->e_phnum;
    }

    if (hdr_table_ok(phoff, phnum, phentsize, (uint64_t)sz)) {
        int saw_stack = 0;
        for (int i = 0; i < phnum; i++) {
            uint64_t off = phoff + (uint64_t)i * phentsize;
            int p_type, p_flags;
            if (is64) {
                Elf64_Phdr *ph = (Elf64_Phdr*)(buf + off);
                p_type = ph->p_type; p_flags = ph->p_flags;
            } else {
                Elf32_Phdr *ph = (Elf32_Phdr*)(buf + off);
                p_type = ph->p_type; p_flags = ph->p_flags;
            }
            if (p_type == PT_GNU_STACK) {
                out->nx = (p_flags & PF_X) ? 0 : 1;
                saw_stack = 1;
            }
            if (p_type == PT_GNU_RELRO) out->relro = 1;
        }
        /* If we parsed program headers and found no PT_GNU_STACK,
         * NX is determined by the kernel default — cannot conclude. */
        (void)saw_stack;
        /* If we parsed program headers and found no PT_GNU_RELRO,
         * then RELRO is definitively absent. */
        if (out->relro == -1) out->relro = 0;
    }

    /* Canary heuristic: search for __stack_chk_fail anywhere in file. */
    if (memmem(buf, sz, "__stack_chk_fail", 16)) out->canary = 1;
    else                                  out->canary = 0;

    /* Full RELRO if PT_GNU_RELRO is present AND the binary requests BIND_NOW.
     * A false positive on "NOW" is possible but is guarded by relro == 1. */
    if (out->relro == 1) {
        if (memmem(buf, sz, "BIND_NOW", 8) || memmem(buf, sz, "FLAGS_1", 7))
            out->relro_full = 1;
        else
            out->relro_full = 0;
    }

    free(buf);
    return 0;
}
