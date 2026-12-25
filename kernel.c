#include "arch/x86_64/gdt.h"
#include "arch/x86_64/idt.h"
#include "limine.h"
#include "kernel/lib/kprintf.h"
#include "kernel/timer.h"
#include "kernel/devices/keyboard_ps2.h"
#include "kernel/mm/mm.h"
#include "types.h"
#include "kernel/framebuffer.h"
#include "kernel/terminal.h"
#include "kernel/lib/memory.h"
#include "kernel/bootloader.h"
#include "arch/system.h"

// Set the base revision to 6, this is recommended as this is the latest
// base revision described by the Limine boot protocol specification.
// See specification for further info.

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

// Finally, define the start and end markers for the Limine requests.
// These can also be moved anywhere, to any .c file, as seen fit.

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

static terminal_t t;
terminal_t* global_terminal;

void kmain(void);

void kmain(void)
{
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) 
    {
        Halt();
    }
    
    BootloaderInit();

    initTerminal(&t, GetFramebuffer(), GetPsf1Font());
    global_terminal = &t;
    
    clear(global_terminal, 0xff000000, true);
    kprintf("Testing\n");

    kprintf("Creating GDT..\n");

    gdtInit();

    kprintf("GDT initialized..\n");

    kprintf("Enabling interrupts...");
    idtInit();
    kprintf("Interrupts enabled...\n");

    kprintf("Initializing PIT...");
    pitInit();
    kprintf("PIT initialized...\n");

    kprintf("Initializing keyboard...");
    initKeyboardPS2();
    kprintf("Keyboard initialized...\n");

    kprintf("Setting up pmm..\n");
    pmmInit();

    kprintf("Initializing virtual memory...\n");

    vmmInit();
    
    kprintf("Initialized virtual memory...\n");

    kprintf("Initializing heap..\n");

    void* heap_start = (void*)0x100000 + GetHhdmOffset();
    size_t heap_size = 16 * 1024 * 1024;

    slobInit(heap_start, heap_size);
    
    printHeap();

    /* This returns 680 bytes allocated due to slob_header_t causing a little overhead. This should reduce with larger allocations */
    void* ptr1 = slobAlloc(100);
    void* ptr2 = slobAlloc(200);
    void* ptr3 = slobAlloc(300);
    
    printHeap();

    if (!ptr1 || !ptr2 || !ptr3) {
        kprintf("Allocation failed");
        return;
    }
    
    // Write to memory
    memset(ptr1, 0xAA, 100);
    memset(ptr2, 0xBB, 200);
    memset(ptr3, 0xCC, 300);
    
    // Verify memory is usable
    uint8_t* check = (uint8_t*)ptr1;
    if (check[0] != 0xAA || check[99] != 0xAA) {
        kprintf("Memory read failed.");
        return;
    }

    Halt();
}