#ifndef DG_INCBIN_H
#define DG_INCBIN_H
#include "res_stamp.h"

#ifdef _WIN32
#define DG_RSEC ".section .rdata,\"dr\"\n"
#else
#define DG_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file)                                                                                         \
    __asm__(DG_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym \
            "_end:\n.byte 0\n.text\n");                                                                            \
    extern const unsigned char sym[], sym##_end[];

#endif
