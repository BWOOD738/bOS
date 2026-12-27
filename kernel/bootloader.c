#include "bootloader.h"
#include "kernel/lib/kprintf.h"


DECLARE_LIMINE_REQUEST(globalModuleRequest, struct limine_module_request, LIMINE_MODULE_REQUEST_ID);
DECLARE_LIMINE_REQUEST(globalHhdmRequest, struct limine_hhdm_request, LIMINE_HHDM_REQUEST_ID);
DECLARE_LIMINE_REQUEST(globalMmapRequest, struct limine_memmap_request, LIMINE_MEMMAP_REQUEST_ID);
DECLARE_LIMINE_REQUEST(globalRsdpRequest, struct limine_rsdp_request, LIMINE_RSDP_REQUEST_ID);
DECLARE_LIMINE_REQUEST(globalFramebufferRequest, struct limine_framebuffer_request, LIMINE_FRAMEBUFFER_REQUEST_ID);

/* These will be immutable and we will only touch these once. This also gives us one point of initialization in BootloaderInit()*/

static uint64_t g_HhdmOffset;
static struct limine_memmap_response* g_Memmap;
static struct limine_rsdp_response* g_Rsdp;
static framebuffer_t g_Framebuffer;
static psf1_font_t g_Font;

static struct limine_file* GetFile(const char* name)
{
    if (globalModuleRequest.response == NULL || 
        globalModuleRequest.response->module_count == 0) 
    {
        return NULL;
    }
    
    for (uint64_t i = 0; i < globalModuleRequest.response->module_count; i++) 
    {
        struct limine_file* file = globalModuleRequest.response->modules[i];
        
        const char* filename = file->path;
        const char* basename = filename;
        for (const char* p = filename; *p != '\0'; p++) 
        {
            if (*p == '/') basename = p + 1;
        }
        
        // Compare strings
        const char* a = name;
        const char* b = basename;
        while (*a && *b && *a == *b) 
        {
            a++;
            b++;
        }
        if (*a == '\0' && *b == '\0') 
        {
            return file;
        }
    }
    
    return NULL;
}

void BootloaderInit()
{
    if(!globalHhdmRequest.response)
    {
        kprintf("Global HHDM response is Null");
    }

    if(!globalMmapRequest.response)
    {
        kprintf("Could not get Global Memmap Request.");
    }

    if(!globalFramebufferRequest.response || globalFramebufferRequest.response->framebuffer_count < 1)
    {
        kprintf("Could not get Global Framebuffer.");
    }

    g_HhdmOffset = ((struct limine_hhdm_response*)globalHhdmRequest.response)->offset;
    g_Memmap = globalMmapRequest.response;
    g_Rsdp = globalRsdpRequest.response;

    struct limine_framebuffer* fb = globalFramebufferRequest.response->framebuffers[0];
    g_Framebuffer = FramebufferInit(fb->address, fb->width, fb->height, fb->pitch);

    struct limine_file* file = GetFile("zap-light16.psf");
    if (!file || !LoadFont(&g_Font, file->address, file->size))
    {
        return; /* Need some way to communicate that this failed */
    }

}

uint64_t GetHhdmOffset()
{
    return g_HhdmOffset;
}

struct limine_memmap_response* GetMemmapResponse()
{
    return g_Memmap;
}

struct limine_rsdp_response* GetRsdpResponse()
{
    return g_Rsdp;
}
/* Should this be const framebuffer_t? */
framebuffer_t* GetFramebuffer()
{
    return &g_Framebuffer;
}

const psf1_font_t* GetPsf1Font()
{
    return &g_Font;
}