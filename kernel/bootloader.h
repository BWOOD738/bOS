#pragma once 

/* Common requests that are global will be here. Request definitions are defined in a .c file 
since defining it in a header causes linker issues when included in multiple files.
*/
#include "limine.h"

/* symbols from linker script */
extern uint64_t _kernel_start;
extern uint64_t _kernel_end;

void BootloaderInit();

uint64_t GetHhdmOffset();
struct limine_memmap_response* GetMemmapResponse(); 
struct limine_rsdp_response* GetRsdpResponse();
