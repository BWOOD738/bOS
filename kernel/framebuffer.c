#include "framebuffer.h"

framebuffer_t FramebufferInit(void *baseAddress, unsigned int width, unsigned int height, uint64_t pitch)
{
    return (framebuffer_t)
    {
        .base_addr = baseAddress,
        .buffer_size = height * pitch,
        .width = width,
        .height = height,
        .pixels_per_scan_line = pitch / 4
    };
}
