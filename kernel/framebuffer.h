#pragma once

#include "types.h"

typedef struct 
{
    void *base_addr;
    size_t buffer_size;
    unsigned int width;
    unsigned int height;
    unsigned int pixels_per_scan_line;
} framebuffer_t;

framebuffer_t FramebufferInit(void* baseAddress, unsigned int width, 
    unsigned int height, uint64_t pitch);