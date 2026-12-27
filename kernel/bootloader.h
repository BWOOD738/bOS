#pragma once 

/* Common requests that are global will be here. Request definitions are defined in a .c file 
since defining it in a header causes linker issues when included in multiple files.
*/
#include "limine.h"
#include "framebuffer.h"
#include "psf1.h"

/* symbols from linker script */
extern uint64_t _kernel_start;
extern uint64_t _kernel_end;

#define DECLARE_LIMINE_REQUEST(name, type, requestId) \
    __attribute__((used, section(".limine_requests"))) \
    volatile type name = { \
        .id = requestId, \
        .revision = 0 \
    }

void BootloaderInit();

uint64_t GetHhdmOffset();
struct limine_memmap_response* GetMemmapResponse(); 
struct limine_rsdp_response* GetRsdpResponse();
framebuffer_t* GetFramebuffer();
const psf1_font_t* GetPsf1Font();