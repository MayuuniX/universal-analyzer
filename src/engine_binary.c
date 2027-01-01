#include "engine_binary.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <elf.h>

/* Validate that a header table fits inside the file. */
static int hdr_table_ok(uint64_t off, uint16_t n, uint16_t entsz, uint64_t size) {
    if (!off || !n || !entsz) return 0;
    if (off > size) return 0;
    if ((uint64_t)n * entsz > size - off) return 0;
    return 1;
}

/* Correct for both ELF32 and ELF64. */
static uint64_t vaddr_to_off(const unsigned char *buf, uint64_t phoff,
                             uint16_t phnum, uint16_t phentsize,
                             int is64, uint64_t vaddr) {
    for (int i = 0; i < phnum; i++) {
        uint64_t off = phoff + (uint64_t)i * phentsize;
        if (is64) {
            Elf64_Phdr *ph = (Elf64_Phdr*)(buf + off);
            if (ph->p_type == PT_LOAD && vaddr >= ph->p_vaddr &&
                vaddr < ph->p_vaddr + ph->p_memsz)
                return vaddr - ph->p_vaddr + ph->p_offset;
        } else {
            Elf32_Phdr *ph = (Elf32_Phdr*)(buf + off);
            if (ph->p_type == PT_LOAD && vaddr >= ph->p_vaddr &&
                vaddr < ph->p_vaddr + ph->p_memsz)
                return vaddr - ph->p_vaddr + ph->p_offset;
        }
    }
    return 0;
}

int bin_inspect(const char *path, BinaryInfo *out) {
    if (!path || !out) return -1;
    memset(out, 0, sizeof *out);

    struct stat st;
    if (lstat(path, &st) != 0 || !S_ISREG(st.st_mode)) return -1;
    out->mtime_sec = (int64_t)st.st_mtime;
    out->size = (uint64_t)st.st_size;

    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (out->size > 64 * 1024 * 1024) { fclose(f); return -1; }
    unsigned char *buf = malloc(out->size);
    if (!buf) { fclose(f); return -1; }
    if (fread(buf, 1, out->size, f) != out->size) { free(buf); fclose(f); return -1; }
    fclose(f);

    if (out->size < 20 || buf[0] != 0x7F || buf[1] != 'E' || buf[2] != 'L' || buf[3] != 'F') {
        free(buf); return 0;
    }

    out->is_elf = 1;
    out->class64 = (buf[4] == 2);

    uint16_t etype = 0, emach = 0;
    uint64_t phoff = 0, shoff = 0;
    uint16_t phentsize = 0, phnum = 0, shentsize = 0, shnum = 0;

    if (out->class64) {
        if (out->size < sizeof(Elf64_Ehdr)) { free(buf); return -1; }
        Elf64_Ehdr *eh = (Elf64_Ehdr*)buf;
        etype = eh->e_type; emach = eh->e_machine;
        phoff = eh->e_phoff; phentsize = eh->e_phentsize; phnum = eh->e_phnum;
        shoff = eh->e_shoff; shentsize = eh->e_shentsize; shnum = eh->e_shnum;
    } else {
        if (out->size < sizeof(Elf32_Ehdr)) { free(buf); return -1; }
        Elf32_Ehdr *eh = (Elf32_Ehdr*)buf;
        etype = eh->e_type; emach = eh->e_machine;
        phoff = eh->e_phoff; phentsize = eh->e_phentsize; phnum = eh->e_phnum;
        shoff = eh->e_shoff; shentsize = eh->e_shentsize; shnum = eh->e_shnum;
    }

    switch (emach) {
    case 3:   snprintf(out->machine, sizeof out->machine, "i386");     break;
    case 40:  snprintf(out->machine, sizeof out->machine, "arm");      break;
    case 62:  snprintf(out->machine, sizeof out->machine, "x86-64");   break;
    case 183: snprintf(out->machine, sizeof out->machine, "aarch64");  break;
    case 243: snprintf(out->machine, sizeof out->machine, "riscv");    break;
    default:  snprintf(out->machine, sizeof out->machine, "m%d", emach); break;
    }
    switch (etype) {
    case 1: snprintf(out->type, sizeof out->type, "REL");                 break;
    case 2: snprintf(out->type, sizeof out->type, "EXEC");                break;
    case 3: snprintf(out->type, sizeof out->type, "DYN (shared or PIE)"); break;
    case 4: snprintf(out->type, sizeof out->type, "CORE");                break;
    default: snprintf(out->type, sizeof out->type, "t%d", etype);         break;
    }

    int have_phdr = hdr_table_ok(phoff, phnum, phentsize, out->size);
    int have_shdr = hdr_table_ok(shoff, shnum, shentsize, out->size);

    /* PT_DYNAMIC */
    uint64_t dyn_vaddr = 0, dyn_sz = 0;
    if (have_phdr) {
        for (int i = 0; i < phnum; i++) {
            uint64_t off = phoff + (uint64_t)i * phentsize;
            if (out->class64) {
                Elf64_Phdr *ph = (Elf64_Phdr*)(buf + off);
                if (ph->p_type == PT_DYNAMIC) { dyn_vaddr = ph->p_vaddr; dyn_sz = ph->p_filesz; }
            } else {
                Elf32_Phdr *ph = (Elf32_Phdr*)(buf + off);
                if (ph->p_type == PT_DYNAMIC) { dyn_vaddr = ph->p_vaddr; dyn_sz = ph->p_filesz; }
            }
        }
    }

    /* DT_NEEDED via DT_STRTAB */
    if (dyn_vaddr && dyn_sz) {
        uint64_t dyn_off = vaddr_to_off(buf, phoff, phnum, phentsize, out->class64, dyn_vaddr);
        if (dyn_off && dyn_off + dyn_sz <= out->size) {
            uint64_t strtab_vaddr = 0, strtab_sz = 0;
            size_t dyn_entsz = out->class64 ? sizeof(Elf64_Dyn) : sizeof(Elf32_Dyn);
            size_t dyn_count = dyn_sz / dyn_entsz;
            if (out->class64) {
                Elf64_Dyn *d = (Elf64_Dyn*)(buf + dyn_off);
                for (size_t k = 0; k < dyn_count; k++) {
                    if (d[k].d_tag == DT_STRTAB) strtab_vaddr = d[k].d_un.d_ptr;
                    if (d[k].d_tag == DT_STRSZ)  strtab_sz    = d[k].d_un.d_val;
                }
            } else {
                Elf32_Dyn *d = (Elf32_Dyn*)(buf + dyn_off);
                for (size_t k = 0; k < dyn_count; k++) {
                    if (d[k].d_tag == DT_STRTAB) strtab_vaddr = d[k].d_un.d_ptr;
                    if (d[k].d_tag == DT_STRSZ)  strtab_sz    = d[k].d_un.d_val;
                }
            }
            if (strtab_vaddr && strtab_sz) {
                uint64_t strtab_off = vaddr_to_off(buf, phoff, phnum, phentsize, out->class64, strtab_vaddr);
                if (strtab_off && strtab_off + strtab_sz <= out->size) {
                    if (out->class64) {
                        Elf64_Dyn *d = (Elf64_Dyn*)(buf + dyn_off);
                        for (size_t k = 0; k < dyn_count; k++) {
                            if (d[k].d_tag == DT_NEEDED && out->needed_count < BIN_MAXDEPS) {
                                uint64_t so = d[k].d_un.d_val;
                                if (so < strtab_sz) {
                                    const char *s = (const char*)(buf + strtab_off + so);
                                    size_t max = strtab_sz - so;
                                    size_t l = strnlen(s, max);
                                    if (l > 0 && l < max) {
                                        snprintf(out->needed[out->needed_count++], BIN_MAXDEPSZ, "%s", s);
                                    }
                                }
                            }
                        }
                    } else {
                        Elf32_Dyn *d = (Elf32_Dyn*)(buf + dyn_off);
                        for (size_t k = 0; k < dyn_count; k++) {
                            if (d[k].d_tag == DT_NEEDED && out->needed_count < BIN_MAXDEPS) {
                                uint64_t so = d[k].d_un.d_val;
                                if (so < strtab_sz) {
                                    const char *s = (const char*)(buf + strtab_off + so);
                                    size_t max = strtab_sz - so;
                                    size_t l = strnlen(s, max);
                                    if (l > 0 && l < max) {
                                        snprintf(out->needed[out->needed_count++], BIN_MAXDEPSZ, "%s", s);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /* Toolkit detection */
    snprintf(out->gui, sizeof out->gui, "Console");
    int saw_x11 = 0, saw_wayland = 0;
    for (int i = 0; i < out->needed_count; i++) {
        const char *n = out->needed[i];
        if (strstr(n, "libgtk-3") || strstr(n, "libgtk-4")) { snprintf(out->gui, sizeof out->gui, "GTK3/4"); break; }
        if (strstr(n, "libQt5") || strstr(n, "libQt6")) { snprintf(out->gui, sizeof out->gui, "Qt5/6"); break; }
        if (strstr(n, "libncurses") || strstr(n, "libtinfo")) snprintf(out->gui, sizeof out->gui, "TUI (ncurses)");
        if (strstr(n, "libX11")) saw_x11 = 1;
        if (strstr(n, "libwayland-client")) saw_wayland = 1;
    }
    if (strcmp(out->gui, "Console") == 0) {
        if (saw_wayland) snprintf(out->gui, sizeof out->gui, "Wayland (raw)");
        else if (saw_x11) snprintf(out->gui, sizeof out->gui, "X11 (raw)");
    }

    /* Symbols via .dynsym */
    if (have_shdr) {
        int symtab_idx = -1;
        for (int i = 0; i < shnum; i++) {
            uint64_t off = shoff + (uint64_t)i * shentsize;
            if (out->class64) {
                if (((Elf64_Shdr*)(buf + off))->sh_type == SHT_DYNSYM) { symtab_idx = i; break; }
            } else {
                if (((Elf32_Shdr*)(buf + off))->sh_type == SHT_DYNSYM) { symtab_idx = i; break; }
            }
        }
        if (symtab_idx >= 0) {
            uint64_t symtab_off = 0, symtab_sz = 0, symstr_off = 0, symstr_sz = 0;
            int valid = 0;
            if (out->class64) {
                Elf64_Shdr *sh = (Elf64_Shdr*)(buf + shoff + (uint64_t)symtab_idx * shentsize);
                symtab_off = sh->sh_offset; symtab_sz = sh->sh_size;
                if (sh->sh_link < shnum) {
                    Elf64_Shdr *str_sh = (Elf64_Shdr*)(buf + shoff + (uint64_t)sh->sh_link * shentsize);
                    symstr_off = str_sh->sh_offset; symstr_sz = str_sh->sh_size;
                    valid = 1;
                }
            } else {
                Elf32_Shdr *sh = (Elf32_Shdr*)(buf + shoff + (uint64_t)symtab_idx * shentsize);
                symtab_off = sh->sh_offset; symtab_sz = sh->sh_size;
                if (sh->sh_link < shnum) {
                    Elf32_Shdr *str_sh = (Elf32_Shdr*)(buf + shoff + (uint64_t)sh->sh_link * shentsize);
                    symstr_off = str_sh->sh_offset; symstr_sz = str_sh->sh_size;
                    valid = 1;
                }
            }
            if (valid && symtab_off && symstr_off &&
                symtab_off + symtab_sz <= out->size && symstr_off + symstr_sz <= out->size) {
                size_t sym_entsz = out->class64 ? sizeof(Elf64_Sym) : sizeof(Elf32_Sym);
                int nsyms = (int)(symtab_sz / sym_entsz);
                for (int i = 0; i < nsyms && out->symbol_count < BIN_MAXSYMS; i++) {
                    int type, bind;
                    uint32_t name_off;
                    if (out->class64) {
                        Elf64_Sym *s = &((Elf64_Sym*)(buf + symtab_off))[i];
                        type = ELF64_ST_TYPE(s->st_info);
                        bind = ELF64_ST_BIND(s->st_info);
                        name_off = s->st_name;
                    } else {
                        Elf32_Sym *s = &((Elf32_Sym*)(buf + symtab_off))[i];
                        type = ELF32_ST_TYPE(s->st_info);
                        bind = ELF32_ST_BIND(s->st_info);
                        name_off = s->st_name;
                    }
                    if ((type == STT_FUNC || type == STT_OBJECT) &&
                        bind != STB_LOCAL && name_off < symstr_sz) {
                        const char *name = (const char*)(buf + symstr_off + name_off);
                        size_t max = symstr_sz - name_off;
                        size_t l = strnlen(name, max);
                        if (l > 0 && l < max && strcmp(name, "_init") != 0 && strcmp(name, "_fini") != 0) {
                            snprintf(out->symbols[out->symbol_count++], BIN_MAXSYMSZ, "%s", name);
                        }
                    }
                }
            }
        }
    }

    free(buf);
    return 1;
}
