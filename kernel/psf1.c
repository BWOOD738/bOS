#include "psf1.h"

bool LoadFont(psf1_font_t* font, const void* data, size_t size)
{
    if(font == NULL || data == NULL || size < sizeof(psf1_header_t))
    {
        return false;
    }

    psf1_header_t* header = data;

    if( header->magic[0] != 0x36 || header->magic[1] != 0x04 
        || header->charsize == 0 )
    {
        return false;
    }

    font->psf1_header = header;
    size_t glyphCount = GlyphCount(font);

    if(size - sizeof(psf1_header_t) < glyphCount * header->charsize)
    {
        return false;
    }

    font->glyph_buffer = (const byte*)data + sizeof(psf1_header_t);
    return true;
}

uint32_t GlyphCount(const psf1_font_t *font)
{
    /* psf1 mode bit 0: 1 => 512 glyphs, 0 => 256 glyphs. */
    return (font->psf1_header->mode & 0x01) ? 512u : 256u;
}
