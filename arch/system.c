#include "system.h"
#include "kernel/assert.h"
#include "kernel/lib/kprintf.h"

void outb(short unsigned int port, unsigned char value)
{
    asm volatile("outb %1, %0" : : "dN" (port), "a" (value));
}

unsigned char inb(unsigned short int port)
{
    char rv;
    asm volatile("inb %1, %0": "=a"(rv):"dN"(port));
    return rv;
}

void IoWait()
{
    outb(0x80, 0);
}

NORETURN void _AssertFailed(const char* x, const char* line, const char* file)
{
    asm volatile("cli");
    kprintf("[Assert Failed!] Expr: %s, Line: %s, File: %s, Function: %s\n");

    for(;;)
        asm volatile("hlt");
}