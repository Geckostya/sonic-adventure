/* the US release's glyphs for French, Spanish and German: the codes from a
 * space to 0xff, each 24 dots square as util.c's fonts are (three bytes a
 * row, the leftmost dot in the first byte's lowest bit). util.c's
 * us_font_widths_eu gives their widths.
 *
 * no other source of these glyphs is known, so their body, font_eu.inc, is
 * written at build time from the US 1ST_READ.BIN in orig/us, as the JP build
 * writes its .inc bodies from the disc. it is never committed */
#include <ninja.h>

#define GLYPH_WORDS (24 * 24 / 32)
#define EU_GLYPHS 224

const Uint32 us_font_ascii_eu_8c14ee3c[EU_GLYPHS * GLYPH_WORDS] = {
#include "font_eu.inc"
};
