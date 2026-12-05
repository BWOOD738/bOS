#include "bootloader.h"
#include "kernel/lib/kprintf.h"

__attribute__((used, section(".limine_requests")))
volatile struct limine_hhdm_request g_hhdm_req = 
{
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
volatile struct limine_memmap_request g_mmap_request = 
{
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
volatile struct limine_rsdp_request g_rsdp_request = 
{
    .id = LIMINE_RSDP_REQUEST_ID,
    .revision = 0
};

/* These will be immutable and we will only touch these once. This also gives us one point of initialization in BootloaderInit()*/
static uint64_t g_hhdm_offset;
static struct limine_memmap_response* g_memmap;
static struct limine_rsdp_response* g_rsdp;

void BootloaderInit()
{
    /* In future: ASSERT(g_hhdm_req not null) */

    if(!g_hhdm_req.response)
    {
        kprintf("Global HHDM response is Null");
    }

    if(!g_mmap_request.response)
    {
        kprintf("Could not get Global Memmap Request.");
    }

    g_hhdm_offset = g_hhdm_req.response->offset;
    g_memmap = g_mmap_request.response;
    g_rsdp = g_rsdp_request.response;
}

uint64_t GetHhdmOffset()
{
    return g_hhdm_offset;
}

struct limine_memmap_response* GetMemmapResponse()
{
    return g_memmap;
}

struct limine_rsdp_response* GetRsdpResponse()
{
    return g_rsdp;
}