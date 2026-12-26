#include "system.h"
#include "kernel/assert.h"
#include "kernel/lib/kprintf.h"
#include "kernel/attributes.h"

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

NORETURN 
void AssertFailed(const char* x, const char* file, int line)
{
    asm volatile("cli");
    kprintf("[Assert Failed!] Expression: %s, File: %s Line: %d\n", x, file, line);

    for(;;)
        asm volatile("hlt");
}

void Halt(void)
{
    for (;;)
    {
        asm volatile("cli; hlt");
    }
}