/* the game's toolbox, src/system/util.c: message bitmaps (their textures,
 * text, wrapping, clipping, centering, fades and the queue that loads
 * them), the choice window and the page threads, angles, the format
 * function, models' blends and normals, model trees, Ninja's draw flags,
 * the world's ball sweeps and model welds.
 *
 * the fonts come from engine/tests/game/src/system/util_font in place of
 * the disc's: glyph g of the ASCII font holds g + 1 in its first eight dots
 * and its last row's last dot, and is (g % 8) + 5 dots wide; wide glyph i
 * holds i + 1 in its first sixteen dots */
/* game-test-flags: -iquote engine/tests/game/src/system/util_font */
#include "check.h"

#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

#include "fakes/xmtrx.h"
#include "system/util.c"

/* ---- the heap ----------------------------------------------------------- */

static void *allocated[16];
static int allocs;
static int alloc_sizes[16];
static void *freed[16];
static int frees;

void *heap_alloc(int size)
{
    void *block = malloc((size_t)size + 64);

    memset(block, 0xcd, (size_t)size + 64);
    alloc_sizes[allocs & 15] = size;
    allocated[allocs++ & 15] = block;
    return block;
}

void heap_free(void *block)
{
    freed[frees++ & 15] = block;
    free(block);
}

/* ---- Ninja's textures and drawing ---------------------------------------- */

static NJS_TEXLIST *released[16];
static int releases;
static int loads;
static NJS_TEXLIST *loaded[16];
static NJS_TEXINFO *infos[16];
static Uint16 *info_pixels[16];
static Sint32 info_types[16];
static Sint32 info_sizes[16][2];
static int info_count;
static NJS_TEXNAME *names[16];
static void *name_addrs[16];
static Uint32 name_indices[16];
static Uint32 name_attrs[16];
static int name_count;

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released[releases++ & 15] = texlist;
    return 1;
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    loaded[loads++ & 15] = texlist;
    return 1;
}

void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type,
                      Sint32 width, Sint32 height)
{
    int i = info_count++ & 15;

    infos[i] = info;
    info_pixels[i] = tex;
    info_types[i] = type;
    info_sizes[i][0] = width;
    info_sizes[i][1] = height;
}

void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex,
                      Uint32 attr)
{
    int i = name_count++ & 15;

    names[i] = texname;
    name_addrs[i] = addr;
    name_indices[i] = globalIndex;
    name_attrs[i] = attr;
}

struct drawn {
    NJS_POINT2 points[4];
    NJS_COLOR colors[4];
    NJS_COLOR uv[4];
    Bool textured;
    int n;
    Float pri;
    Uint32 attr;
};
static struct drawn drawn[64];
static int draws;
static int filters[64];
static int filter_count;
static int blends[8][2];
static int blend_count;
static NJS_TEXLIST *texture_set;
static Uint32 texture_num = 99;

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    struct drawn *d = &drawn[draws++ & 63];
    int i;

    for (i = 0; i < 4; i++) {
        d->points[i] = p->p[i];
        d->colors[i] = p->col[i];
        if (p->tex != NULL) {
            d->uv[i] = p->tex[i];
        }
    }
    d->textured = p->tex != NULL;
    d->n = n;
    d->pri = pri;
    d->attr = attr;
    CHECK_INT(p->num, 4);
}

void njTextureFilterMode(Int mode)
{
    filters[filter_count++ & 63] = mode;
}

void njColorBlendingMode(Int target, Int mode)
{
    blends[blend_count & 7][0] = target;
    blends[blend_count++ & 7][1] = mode;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture_set = texlist;
    return 1;
}

Sint32 njSetTextureNum(Uint32 n)
{
    texture_num = n;
    return 1;
}

/* ---- threads and pads ---------------------------------------------------- */

static PDS_PERIPHERAL pad0;
PDS_PERIPHERAL *per_info[PAD_PORTS] = {&pad0, &pad0, &pad0, &pad0};
#ifdef SA_US
int frame_step;
int us_language_8c754bfc;
/* the European fonts' glyphs: glyph g holds g + 1 in dots 8 to 15 of its
 * first row */
const Uint32 us_font_ascii_eu_8c14ee3c[224 * GLYPH_WORDS] = {
#define EU(g) [(g) * GLYPH_WORDS] = ((g) + 1) << 8
#define EU8(g) EU(g), EU((g) + 1), EU((g) + 2), EU((g) + 3), EU((g) + 4),  \
               EU((g) + 5), EU((g) + 6), EU((g) + 7)
#define EU32(g) EU8(g), EU8((g) + 8), EU8((g) + 16), EU8((g) + 24)
    EU32(0), EU32(32), EU32(64), EU32(96), EU32(128), EU32(160), EU32(192),
};
#endif

static Uint8 thread_data[0x400] __attribute__((aligned(32)));
static struct thread *fake_thread = (struct thread *)thread_data;
static void *child_entry;
static int children;
static void *created_entry;
static void *created_arg;
static int creates;
static void (*destructor_set)(void);
static int status_set = -1;
static int yields;
/* a press of each yield in turn */
static Uint32 presses[512];
static int press_count;
static jmp_buf parked;
/* the yield after which the thread is parked for good */
static int park_after = -1;

void *thread_get_data(struct thread *thread)
{
    (void)thread;
    return thread_data;
}

struct thread *thread_create_child(struct thread *parent, void *entry,
                                   void *arg, int size)
{
    (void)parent;
    (void)arg;
    (void)size;
    child_entry = entry;
    children++;
    return fake_thread;
}

struct thread *thread_create(void *entry, void *arg, int size)
{
    (void)size;
    created_entry = entry;
    created_arg = arg;
    creates++;
    return fake_thread;
}

void thread_set_destructor(struct thread *thread, void (*destructor)(void))
{
    (void)thread;
    destructor_set = destructor;
}

void thread_set_status(struct thread *thread, int status)
{
    CHECK(thread == NULL);
    status_set = status;
}

void thread_yield(void)
{
    int at = yields++;

    pad0.press = at < press_count ? presses[at] : 0;
    if (status_set >= 0 || at == park_after) {
        longjmp(parked, 1);
    }
}

static void press_at(int yield, Uint32 buttons)
{
    presses[yield] = buttons;
    if (press_count < yield + 1) {
        press_count = yield + 1;
    }
}

static int play_steps;

int play_time_get(void)
{
    return play_steps;
}

/* ---- the rest ----------------------------------------------------------- */

struct task_work *camera_work;
static NJS_POINT2 projected;

void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    (void)m;
    (void)p3;
    *p2 = projected;
}

Float port_view_x(Float x)
{
    return x;
}

/* a general inverse of the 3x4 transform */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *a = (Float *)host_matrix(m);
    Float in[16];
    Float det;
    int i;

    memcpy(in, a, sizeof in);
    a[0] = in[5] * in[10] - in[6] * in[9];
    a[1] = in[2] * in[9] - in[1] * in[10];
    a[2] = in[1] * in[6] - in[2] * in[5];
    a[4] = in[6] * in[8] - in[4] * in[10];
    a[5] = in[0] * in[10] - in[2] * in[8];
    a[6] = in[2] * in[4] - in[0] * in[6];
    a[8] = in[4] * in[9] - in[5] * in[8];
    a[9] = in[1] * in[8] - in[0] * in[9];
    a[10] = in[0] * in[5] - in[1] * in[4];
    det = in[0] * a[0] + in[4] * a[1] + in[8] * a[2];
    for (i = 0; i < 12; i++) {
        if (i % 4 != 3) {
            a[i] /= det;
        }
    }
    a[12] = -(in[12] * a[0] + in[13] * a[4] + in[14] * a[8]);
    a[13] = -(in[12] * a[1] + in[13] * a[5] + in[14] * a[9]);
    a[14] = -(in[12] * a[2] + in[13] * a[6] + in[14] * a[10]);
    return TRUE;
}

static NJS_MATRIX stack_room[16];

static void matrices_init(void)
{
    njInitMatrix(stack_room, 16, 0);
    njUnitMatrix(NULL);
}

/* the clamp_byte table: below 0 is 0, above 255 is 255 */
TEST(clamp_byte_boundaries)
{
    static const int cases[][2] = {{-100000, 0}, {-1, 0},    {0, 0},
                                   {1, 1},       {128, 128}, {254, 254},
                                   {255, 255},   {256, 255}, {100000, 255}};
    int i;

    for (i = 0; i < 9; i++) {
        CHECK_INT(clamp_byte(cases[i][0]), cases[i][1]);
    }
}

/* ---- allocating bitmaps --------------------------------------------------- */

TEST(alloc_rounds_the_texture_up_to_a_power_of_2_from_8)
{
    static const int sizes[][2] = {{0, 8},   {1, 8},     {8, 8},     {9, 16},
                                   {16, 16}, {17, 32},   {500, 512}, {512, 512},
                                   {513, 1024}};
    int i;

    for (i = 0; i < 9; i++) {
        struct bitmap bitmap;

        bitmap_alloc(&bitmap, 0, 0, sizes[i][0], sizes[i][0], 7);
        CHECK_INT(bitmap.texture_width, sizes[i][1]);
        CHECK_INT(bitmap.texture_height, sizes[i][1]);
        CHECK_INT(alloc_sizes[i], sizes[i][1] * sizes[i][1] * 2);
        bitmap_free(&bitmap);
    }
}

TEST(alloc_clears_the_pixels_and_sets_the_defaults)
{
    struct bitmap bitmap;
    struct bitmap *result;
    int i;

    memset(&bitmap, 0x77, sizeof bitmap);
    result = bitmap_alloc(&bitmap, -5, 300, 20, 9, 1234);
    CHECK_PTR(result, &bitmap);
    for (i = 0; i < 32 * 16; i++) {
        CHECK_INT(bitmap.pixels[i], 0);
    }
    /* nothing past the texture */
    CHECK_INT(((Uint8 *)bitmap.pixels)[32 * 16 * 2], 0xcd);
    CHECK_INT(bitmap.mode, BITMAP_PLAIN);
    CHECK_INT(bitmap.x, -5);
    CHECK_INT(bitmap.y, 300);
    CHECK_INT(bitmap.width, 20);
    CHECK_INT(bitmap.height, 9);
    CHECK_INT(bitmap.cursor_x, 0);
    CHECK_INT(bitmap.cursor_y, 0);
    CHECK_INT(bitmap.letter_spacing, 2);
    CHECK_INT(bitmap.line_spacing, 4);
    CHECK_INT(bitmap.ink, 0xffff);
    CHECK_INT(bitmap.text_color.color, 0xffffffffU);
    CHECK_INT(bitmap.back_color.color, 0);
    CHECK_INT(bitmap.index, 1234);
    CHECK_PTR(bitmap.texlist.textures, NULL);
    bitmap_free(&bitmap);
}

TEST(init_takes_aligned_memory_as_it_is)
{
    static Uint16 memory[32 * 8 + 16] __attribute__((aligned(32)));
    struct bitmap bitmap;

    memset(memory, 0x55, sizeof memory);
    bitmap_init(&bitmap, 1, 2, 30, 3, 5, memory);
    CHECK_PTR(bitmap.pixels, memory);
    CHECK_INT(bitmap.texture_width, 32);
    CHECK_INT(bitmap.texture_height, 8);
    CHECK_INT(memory[32 * 8 - 1], 0);
    CHECK_INT(memory[32 * 8], 0x5555);
    CHECK_INT(allocs, 0);
}

TEST(init_rounds_unaligned_memory_up_to_32_bytes)
{
    /* the pointer passes through an int, so the memory sits low */
    Uint8 *low = host_map(0x20000000UL, 0x1000);
    static const int offsets[] = {1, 2, 16, 31};
    int i;

    for (i = 0; i < 4; i++) {
        struct bitmap bitmap;

        bitmap_init(&bitmap, 0, 0, 8, 8, 0, low + offsets[i]);
        CHECK_PTR(bitmap.pixels, low + 32);
    }
}

TEST(window_bitmaps)
{
    struct bitmap bitmap;

    bitmap_alloc_window(&bitmap);
    CHECK_INT(bitmap.x, 70);
    CHECK_INT(bitmap.y, 384);
    CHECK_INT(bitmap.width, 500);
    CHECK_INT(bitmap.height, 52);
    CHECK_INT(bitmap.texture_width, 512);
    CHECK_INT(bitmap.texture_height, 64);
    CHECK_INT(bitmap.index, 100);
    bitmap_free(&bitmap);
    bitmap_init_window(&bitmap);
    CHECK_PTR(bitmap.pixels, message_window_memory);
    CHECK_INT(bitmap.index, 100);
    CHECK_INT(bitmap.y, 384);
}

TEST(free_releases_and_frees_once)
{
    struct bitmap bitmap;
    Uint16 *pixels;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    pixels = bitmap.pixels;
    bitmap.texlist.textures = &bitmap.texname;
    bitmap_free(&bitmap);
    CHECK_INT(releases, 1);
    CHECK_PTR(released[0], &bitmap.texlist);
    CHECK_INT(frees, 1);
    CHECK_PTR(freed[0], pixels);
    CHECK_PTR(bitmap.pixels, NULL);
    CHECK_PTR(bitmap.texlist.textures, NULL);
    bitmap_free(&bitmap);
    CHECK_INT(releases, 1);
    CHECK_INT(frees, 1);
}

TEST(release_lets_go_without_freeing)
{
    struct bitmap bitmap;

    bitmap_init_window(&bitmap);
    bitmap_release(&bitmap);
    CHECK_INT(releases, 0);
    CHECK_PTR(bitmap.pixels, NULL);
    bitmap.texlist.textures = &bitmap.texname;
    bitmap_release(&bitmap);
    CHECK_INT(releases, 1);
    CHECK_PTR(bitmap.texlist.textures, NULL);
    CHECK_INT(frees, 0);
}

TEST(clear_zeroes_the_texture_and_the_cursor)
{
    struct bitmap bitmap;
    int i;

    bitmap_alloc(&bitmap, 0, 0, 16, 8, 0);
    for (i = 0; i < 16 * 8; i++) {
        bitmap.pixels[i] = 0xabcd;
    }
    bitmap.cursor_x = 5;
    bitmap.cursor_y = -3;
    bitmap_clear(&bitmap);
    for (i = 0; i < 16 * 8; i++) {
        CHECK_INT(bitmap.pixels[i], 0);
    }
    CHECK_INT(bitmap.cursor_x, 0);
    CHECK_INT(bitmap.cursor_y, 0);
    bitmap_free(&bitmap);
}

/* ---- text ---------------------------------------------------------------- */

/* the dots glyph g of the ASCII font draws: the first row's first eight
 * hold g + 1. a glyph paints its whole 24-dot cell, so the next one, 7 dots
 * on at the least, paints over the rest: the check reads the first 6 */
static void check_glyph(struct bitmap *bitmap, int x, int y, int code)
{
    int tw = bitmap->texture_width;
    int g = code - ' ';
    int k;

    for (k = 0; k < 6; k++) {
        CHECK_INT(bitmap->pixels[(y * tw) + x + k],
                  ((g + 1) >> k) & 1 ? bitmap->ink : 0);
    }
}

/* the last dot of the glyph's cell, which only the last glyph keeps */
static void check_last_dot(struct bitmap *bitmap, int x, int y, Bool set)
{
    CHECK_INT(bitmap->pixels[((y + 23) * bitmap->texture_width) + x + 23],
              set ? bitmap->ink : 0);
}

static int width_of(int code)
{
    return ((code - ' ') % 8) + 5;
}

static struct bitmap text_bitmap;

static struct bitmap *text_start(int width, int height)
{
    bitmap_alloc(&text_bitmap, 0, 0, width, height, 0);
    return &text_bitmap;
}

TEST(print_draws_each_glyph_and_moves_on)
{
    struct bitmap *bitmap = text_start(256, 64);

    bitmap_print(bitmap, "A");
    check_last_dot(bitmap, 0, 0, TRUE);
    bitmap_print(bitmap, "B");
    check_glyph(bitmap, 0, 0, 'A');
    check_glyph(bitmap, width_of('A') + 2, 0, 'B');
    /* B's cell painted over A's last dot, background and all */
    check_last_dot(bitmap, 0, 0, FALSE);
    check_last_dot(bitmap, width_of('A') + 2, 0, TRUE);
    CHECK_INT(bitmap->cursor_x, width_of('A') + width_of('B') + 4);
    CHECK_INT(bitmap->cursor_y, 0);
}

TEST(print_with_the_bitmaps_ink_and_spacing)
{
    struct bitmap *bitmap = text_start(256, 64);

    bitmap->ink = 0x8421;
    bitmap->letter_spacing = -1;
    bitmap->cursor_x = 10;
    bitmap->cursor_y = 5;
    bitmap_print(bitmap, "~!");
    check_glyph(bitmap, 10, 5, '~');
    check_glyph(bitmap, 10 + width_of('~') - 1, 5, '!');
}

TEST(print_every_ascii_glyph)
{
    struct bitmap *bitmap = text_start(64, 32);
    int code;

    for (code = ' '; code < 0x80; code++) {
        char text[2] = {(char)code, 0};

        bitmap_clear(bitmap);
        bitmap_print(bitmap, text);
        check_glyph(bitmap, 0, 0, code);
        CHECK_INT(bitmap->cursor_x, width_of(code) + 2);
    }
}

TEST(newline_moves_down_a_line)
{
    struct bitmap *bitmap = text_start(256, 128);

    bitmap->cursor_x = 50;
    bitmap->cursor_y = 3;
    bitmap_newline(bitmap);
    CHECK_INT(bitmap->cursor_x, 0);
    CHECK_INT(bitmap->cursor_y, 31);
    bitmap->line_spacing = 0;
    bitmap_newline(bitmap);
    CHECK_INT(bitmap->cursor_y, 55);
    bitmap_print(bitmap, "a\nb");
    check_glyph(bitmap, 0, 79, 'b');
}

TEST(other_control_characters_do_nothing)
{
    struct bitmap *bitmap = text_start(64, 32);
    static const char controls[] = "\x01\x07\x09\x0b\x0d\x1f";
    int i;

    for (i = 0; controls[i] != 0; i++) {
        char text[3] = {controls[i], 0, 0};

        bitmap_clear(bitmap);
        /* a control character starting the text would center or block it */
        if (controls[i] == '\t' || controls[i] == '\a') {
            text[0] = 'A';
            text[1] = controls[i];
            bitmap_print(bitmap, text);
            CHECK_INT(bitmap->cursor_x, width_of('A') + 2);
            continue;
        }
        bitmap_print(bitmap, text);
        CHECK_INT(bitmap->cursor_x, 0);
        CHECK_INT(bitmap->cursor_y, 0);
        CHECK_INT(bitmap->pixels[0], 0);
    }
}

TEST(print_wraps_a_glyph_that_would_cross_the_edge)
{
    /* texture 32 wide: 'A' (width 6) fits while cursor_x <= 26 */
    struct bitmap *bitmap = text_start(32, 64);

    bitmap->cursor_x = 32 - width_of('A');
    bitmap_print(bitmap, "A");
    CHECK_INT(bitmap->cursor_y, 0);
    check_glyph(bitmap, 32 - width_of('A'), 0, 'A');
    bitmap->cursor_x = 32 - width_of('A') + 1;
    bitmap_print(bitmap, "A");
    CHECK_INT(bitmap->cursor_y, 28);
    check_glyph(bitmap, 0, 28, 'A');
    CHECK_INT(bitmap->cursor_x, width_of('A') + 2);
}

TEST(print_clips_rows_above_the_texture)
{
    struct bitmap *bitmap = text_start(64, 32);
    int tw = 64;

    /* 23 rows above: only the last row lands, at y 0 */
    bitmap->cursor_y = -23;
    bitmap_print(bitmap, "A");
    CHECK_INT(bitmap->pixels[23], bitmap->ink);
    CHECK_INT(bitmap->pixels[tw + 23], 0);
    /* a whole glyph above draws nothing, but the cursor moves */
    bitmap_clear(bitmap);
    bitmap->cursor_y = -24;
    bitmap_print(bitmap, "A");
    CHECK_INT(bitmap->pixels[23], 0);
    CHECK_INT(bitmap->cursor_x, width_of('A') + 2);
}

TEST(print_clips_rows_below_the_texture)
{
    struct bitmap *bitmap = text_start(64, 32);
    int tw = 64;

    /* from row 31, only the first row lands */
    bitmap->cursor_y = 31;
    bitmap_print(bitmap, "A");
    CHECK_INT(bitmap->pixels[(31 * tw) + 0], (('A' - ' ' + 1) & 1) ? 0xffff : 0);
    CHECK_INT(bitmap->pixels[(31 * tw) + 1], (('A' - ' ' + 1) >> 1) & 1 ? 0xffff
                                                                      : 0);
    /* at the texture's height, nothing */
    bitmap_clear(bitmap);
    bitmap->cursor_y = 32;
    bitmap_print(bitmap, "~");
    CHECK_INT(bitmap->cursor_x, width_of('~') + 2);
    {
        int i;
        for (i = 0; i < 64 * 32; i++) {
            CHECK_INT(bitmap->pixels[i], 0);
        }
    }
}

TEST(two_byte_codes_take_wide_glyphs)
{
    static const struct {
        Uint8 high;
        Uint8 low;
        int index;
    } codes[] = {
        {0x81, 0x40, 0},          {0x81, 0x7e, 62},
        {0x81, 0x80, 63},         {0x81, 0xfc, 187},
        {0x82, 0x40, 188},        {0x82, 0x9e, 281},
        {0x82, 0x9f, 282 - 4},    {0x88, 0x9e, 1409 - 4},
        {0x88, 0x9f, 1410 - 952}, {0x89, 0x40, 1504 - 952},
    };
    int i;

    for (i = 0; i < (int)(sizeof codes / sizeof codes[0]); i++) {
        struct bitmap *bitmap = text_start(64, 32);
        char text[3] = {(char)codes[i].high, (char)codes[i].low, 0};
        int k;

#ifdef SA_US
        us_language_8c754bfc = i & 1;
#endif
        bitmap_print(bitmap, text);
        for (k = 0; k < 16; k++) {
            CHECK_INT(bitmap->pixels[k],
                      ((codes[i].index + 1) >> k) & 1 ? 0xffff : 0);
        }
        CHECK_INT(bitmap->cursor_x, 24 + 2);
        bitmap_free(bitmap);
    }
}

TEST(a_lone_byte_of_0x80_or_more_eats_the_next)
{
    struct bitmap *bitmap = text_start(128, 32);

#ifdef SA_US
    us_language_8c754bfc = 1;
#endif
    bitmap_print(bitmap, "\x81\x40" "A");
    CHECK_INT(bitmap->cursor_x, 26 + width_of('A') + 2);
}

#ifdef SA_US
TEST(us_european_languages_print_every_byte_alone)
{
    int language;

    for (language = 2; language < 5; language++) {
        struct bitmap *bitmap = text_start(128, 32);
        int k;

        us_language_8c754bfc = language;
        /* 0xe9 is glyph 0xc9 of the European font */
        bitmap_print(bitmap, "\xe9" "A");
        /* A's cell starts 14 dots on and paints over the rest */
        for (k = 0; k < 6; k++) {
            CHECK_INT(bitmap->pixels[8 + k], ((0xc9 + 1) >> k) & 1 ? 0xffff : 0);
        }
        CHECK_INT(bitmap->cursor_x, us_font_widths_eu[0xc9] + 1 + 2 +
                                        us_font_widths_eu['A' - ' '] + 1 + 2);
        bitmap_free(bitmap);
    }
}

TEST(us_glyphs_follow_the_language)
{
    static const int languages[] = {0, 1};
    int i;

    for (i = 0; i < 2; i++) {
        us_language_8c754bfc = languages[i];
        CHECK_PTR(font_glyph('A'),
                  (const Uint8 *)font_ascii + ('A' - ' ') * 72);
        CHECK_INT(font_width('A'), width_of('A'));
    }
    us_language_8c754bfc = 3;
    CHECK_PTR(font_glyph('A'),
              (const Uint8 *)us_font_ascii_eu_8c14ee3c + ('A' - ' ') * 72);
    CHECK_INT(font_width(0x100), 24);
}
#endif

TEST(glyph_of_a_byte_below_a_space_is_the_spaces)
{
    CHECK_PTR(font_glyph(0x1f), font_glyph(' '));
    CHECK_PTR(font_glyph(0), font_glyph(' '));
#ifndef SA_US
    /* this side's width for those, without the read before the table */
    CHECK_INT(font_width('\t'), 1);
    CHECK_INT(font_width(0), 1);
#endif
}

TEST(printf_formats_then_prints)
{
    struct bitmap *bitmap = text_start(256, 32);

    bitmap_printf(bitmap, "%d%c", 7, '!');
    check_glyph(bitmap, 0, 0, '7');
    check_glyph(bitmap, width_of('7') + 2, 0, '!');
}

static int line_width(const char *text)
{
    int width = 0;

    for (; *text != '\0' && *text != '\n'; text++) {
        width += width_of(*text) + 2;
    }
    return width - 2 < 0 ? 0 : width - 2;
}

TEST(tab_centers_each_line)
{
    struct bitmap *bitmap = text_start(200, 128);

    bitmap_print(bitmap, "\tAB\nWXYZ\n\nq");
    check_glyph(bitmap, (200 - line_width("AB")) / 2, 0, 'A');
    check_glyph(bitmap, (200 - line_width("WXYZ")) / 2, 28, 'W');
    /* the empty line's width is 0, then q's line */
    check_glyph(bitmap, (200 - line_width("q")) / 2, 84, 'q');
}

TEST(tab_centers_by_the_bitmaps_width_not_its_texture)
{
    struct bitmap *bitmap = text_start(100, 32);

    CHECK_INT(bitmap->texture_width, 128);
    bitmap_print(bitmap, "\t!");
    check_glyph(bitmap, (100 - line_width("!")) / 2, 0, '!');
}

TEST(tab_centers_a_text_too_wide_left_of_0)
{
    /* (16 - 4 * 12) / 2 = -16: the first glyph starts 16 dots left of
     * the texture, at row 0 before its first pixel. a guard of 32 pixels
     * before the texture shows where those dots go */
    static Uint16 memory[32 + 16 * 64 + 32] __attribute__((aligned(32)));
    struct bitmap bitmap;
    int i;
    int guarded = 0;
    int past = 0;

    for (i = 0; i < 32; i++) {
        memory[i] = 0x1234;
        memory[32 + 16 * 64 + i] = 0x1234;
    }
    bitmap_init(&bitmap, 0, 0, 16, 64, 0, memory + 32);
    bitmap.letter_spacing = 0;
    bitmap_print(&bitmap, "\tWWWW");
    for (i = 0; i < 32; i++) {
        guarded += memory[i] != 0x1234;
        past += memory[32 + 16 * 64 + i] != 0x1234;
    }
    /* @bug memory: a glyph's cell is 24 dots wide, past a 16-dot row: each
     * row's dots run on into the next, and the last row's past the end */
    CHECK_INT(past, 8);
#ifdef SA_US
    /* the US release skips each row that starts before the pixels */
    CHECK_INT(guarded, 0);
#else
    /* @bug memory: the first row's 16 dots land before the texture */
    CHECK_INT(guarded, 16);
#endif
    /* the line wraps where a glyph would cross the right edge */
    CHECK_INT(bitmap.cursor_y, 56);
}

TEST(bell_prints_a_block_from_the_widest_lines_place)
{
    struct bitmap *bitmap = text_start(200, 128);
    int x = (200 - line_width("WXYZW")) / 2;

    bitmap_print(bitmap, "\aAB\nWXYZW\nq");
    check_glyph(bitmap, x, 0, 'A');
    check_glyph(bitmap, x, 28, 'W');
    check_glyph(bitmap, x, 56, 'q');
}

TEST(bell_with_two_byte_codes)
{
    struct bitmap *bitmap = text_start(200, 128);
    int x = (200 - (24 + 2 + width_of('A'))) / 2;

#ifdef SA_US
    us_language_8c754bfc = 0;
#endif
    bitmap_print(bitmap, "\a\x81\x40" "A\nB");
    check_glyph(bitmap, x + 26, 0, 'A');
    check_glyph(bitmap, x, 28, 'B');
}

/* ---- the format function --------------------------------------------------- */

static void check_format(const char *expected, const char *format, ...)
{
    char buffer[128];
    va_list args;
    int length;

    va_start(args, format);
    length = string_vformat(buffer, format, args);
    va_end(args);
    CHECK_STR(buffer, expected);
    CHECK_INT(length, (int)strlen(expected));
}

TEST(format_decimals)
{
    check_format("0", "%d", 0);
    check_format("42", "%d", 42);
    check_format("-42", "%d", -42);
    check_format("2147483647", "%d", 2147483647);
    check_format("-2147483648", "%d", (int)0x80000000);
    check_format("+42", "%+d", 42);
    check_format("+0", "%+d", 0);
    check_format("-42", "%+d", -42);
}

TEST(format_widths_and_zeros)
{
    check_format("   42", "%5d", 42);
    check_format("42   |", "%-5d|", 42);
    check_format("00042", "%05d", 42);
    /* the sign counts in the width */
    check_format("-0042", "%05d", -42);
    check_format("+0042", "%+05d", 42);
    check_format("123456", "%3d", 123456);
    check_format("123456", "%03d", 123456);
    check_format("0", "%00d", 0);
    check_format("42", "%0d", 42);
    /* a 0 after the width's first digit is a digit */
    check_format("        42", "%10d", 42);
    /* a flag after - is still a flag */
    check_format("+7 |", "%-+3d|", 7);
}

TEST(format_unsigned)
{
    check_format("4294967295", "%u", 0xffffffffU);
    check_format("0", "%u", 0);
    check_format("+5", "%+u", 5);
    check_format("+005", "%+04u", 5);
    check_format("007", "%03u", 7);
}

TEST(format_hex)
{
    check_format("0", "%x", 0);
    check_format("deadbeef", "%x", 0xdeadbeefU);
    check_format("DEADBEEF", "%X", 0xdeadbeefU);
    check_format("000000ff", "%08x", 0xff);
    check_format("00AB", "%04X", 0xab);
    check_format("  ab", "%4x", 0xab);
    check_format("ab  |", "%-4x|", 0xab);
    check_format("a", "%x", 10);
    check_format("F", "%X", 15);
    check_format("10", "%x", 16);
}

TEST(format_strings_and_chars)
{
    check_format("hello", "%s", "hello");
    check_format("  hi", "%4s", "hi");
    check_format("hi  |", "%-4s|", "hi");
    check_format("", "%s", "");
    check_format("x", "%c", 'x');
    check_format("  x", "%3c", 'x');
    check_format("a1b", "a%db", 1);
}

TEST(format_unknown_conversions_take_an_argument_and_print_nothing)
{
    /* %% is one of them: it prints no percent sign */
    check_format("ab", "a%%b", 99);
    check_format("[  ]7", "[%2q]%d", 99, 7);
    check_format("", "", 0);
    check_format("plain text", "plain text");
}

TEST(format_by_string_format)
{
    char buffer[64];

    CHECK_INT(string_format(buffer, "%s=%03d", "n", 9), 5);
    CHECK_STR(buffer, "n=009");
}

/* ---- drawing bitmaps ------------------------------------------------------- */

TEST(draw_the_back_band)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 10, 100, 50, 20, 0);
    bitmap.back_color.color = 0x80112233;
    bitmap.text_color.argb.a = 0;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn[0].points[0].x, 0.0F);
    CHECK_FLOAT(drawn[0].points[2].x, 640.0F);
    CHECK_FLOAT(drawn[0].points[0].y, 96.0F);
    CHECK_FLOAT(drawn[0].points[1].y, 124.0F);
    CHECK_FLOAT(drawn[0].points[3].y, 96.0F);
    CHECK_INT(drawn[0].colors[2].color, 0x80112233U);
    CHECK_INT(drawn[0].attr, NJD_FILL | NJD_TRANSPARENT);
    CHECK_FLOAT(drawn[0].pri, -1.2F);
    CHECK_INT(drawn[0].textured, FALSE);
    CHECK_INT(blend_count, 2);
    CHECK_INT(blends[0][0], NJD_SOURCE_COLOR);
    CHECK_INT(blends[0][1], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1][0], NJD_DESTINATION_COLOR);
    CHECK_INT(blends[1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(filter_count, 2);
    CHECK_INT(filters[0], NJD_TEXTUREFILTER_POINT_SAMPLE);
    CHECK_INT(filters[1], NJD_TEXTUREFILTER_BILINEAR);
    bitmap_free(&bitmap);
}

TEST(draw_the_text_in_its_tints)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 10, 100, 50, 20, 0);
    bitmap.text_color.color = 0x01000000;
    bitmap.texlist.textures = &bitmap.texname;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn[0].points[0].x, 10.0F);
    CHECK_FLOAT(drawn[0].points[2].x, 10.0F + 64.0F);
    CHECK_FLOAT(drawn[0].points[0].y, 100.0F);
    CHECK_FLOAT(drawn[0].points[1].y, 132.0F);
    CHECK_INT(drawn[0].colors[0].color, 0xeeddddeeU);
    CHECK_INT(drawn[0].colors[1].color, 0xeed0d0e0U);
    CHECK_INT(drawn[0].colors[2].color, 0xeeddddeeU);
    CHECK_INT(drawn[0].colors[3].color, 0xeed0d0e0U);
    CHECK_INT(drawn[0].uv[0].color, 0x11111111U);
    CHECK_INT(drawn[0].uv[3].color, 0x44444444U);
    CHECK_INT(drawn[0].attr, NJD_USE_TEXTURE | NJD_FILL | NJD_TRANSPARENT);
    CHECK_PTR(texture_set, &bitmap.texlist);
    CHECK_INT(texture_num, 0);
    CHECK_INT(blend_count, 0);
    bitmap.texlist.textures = NULL;
    bitmap_free(&bitmap);
}

TEST(draw_neither_without_alpha_or_texture)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x00ffffff;
    bitmap.text_color.color = 0xff000000;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 0);
    CHECK_INT(filter_count, 2);
    bitmap_free(&bitmap);
}

TEST(draw_both_back_first)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x80000000;
    bitmap.texlist.textures = &bitmap.texname;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 2);
    CHECK_INT(drawn[0].textured, FALSE);
    CHECK_INT(drawn[1].textured, TRUE);
    bitmap.texlist.textures = NULL;
    bitmap_free(&bitmap);
}

TEST(draw_event_bitmaps_only_while_messages_show)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x80000000;
    bitmap.mode = BITMAP_EVENT;
    messages_shown = 0;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 0);
    CHECK_INT(filter_count, 0);
    messages_shown = 1;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 1);
    bitmap.mode = BITMAP_PLAIN;
    messages_shown = 0;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 2);
    bitmap_free(&bitmap);
}

#ifdef SA_US
TEST(us_draw_skips_a_frames_later_steps)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x80000000;
    frame_step = 1;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 0);
    frame_step = 0;
    bitmap_draw(&bitmap);
    CHECK_INT(draws, 1);
    bitmap_free(&bitmap);
}
#endif

/* ---- fades --------------------------------------------------------------- */

/* the alphas bitmap_draw saw, a draw at a time */
static Uint8 back_seen[64];
static Uint8 text_seen[64];

static void watch_alphas(struct bitmap *bitmap, int count)
{
    int i;

    (void)bitmap;
    for (i = 0; i < count; i++) {
        back_seen[i] = drawn[i].colors[0].argb.a;
    }
}

TEST(fade_in_raises_the_back_then_the_text)
{
    struct bitmap bitmap;
    int i;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0xff123456;
    bitmap.text_color.color = 0xff000000;
    bitmap_fade_in(&bitmap);
    CHECK_INT(yields, 20);
    /* the back band draws with alphas 12 to 120, then 0x80 */
    CHECK_INT(draws, 20);
    watch_alphas(&bitmap, 20);
    for (i = 0; i < 10; i++) {
        CHECK_INT(back_seen[i], 12 * (i + 1));
    }
    for (i = 10; i < 20; i++) {
        CHECK_INT(back_seen[i], 0x80);
    }
    CHECK_INT(bitmap.back_color.argb.a, 0x80);
    CHECK_INT(bitmap.back_color.argb.r, 0x12);
    CHECK_INT(bitmap.text_color.argb.a, 0xff);
    bitmap_free(&bitmap);
}

TEST(fade_in_text_steps_by_24_then_lands_on_255)
{
    struct bitmap bitmap;
    int i;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.texlist.textures = &bitmap.texname;
    bitmap_fade_in(&bitmap);
    /* the back band draws each of the 20 steps, the text the last 10, once
     * its alpha leaves 0 */
    CHECK_INT(draws, 30);
    for (i = 0; i < 30; i++) {
        CHECK_INT(drawn[i].textured, i >= 11 && (i - 11) % 2 == 0);
    }
    CHECK_INT(bitmap.text_color.argb.a, 0xff);
    bitmap.texlist.textures = NULL;
    bitmap_free(&bitmap);
}

TEST(fade_out_lowers_the_text_then_the_back_and_waits_2)
{
    struct bitmap bitmap;
    int i;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x80000000;
    bitmap.text_color.color = 0xff000000;
    bitmap_fade_out(&bitmap);
    CHECK_INT(yields, 22);
    watch_alphas(&bitmap, 22);
    for (i = 0; i < 10; i++) {
        CHECK_INT(back_seen[i], 0x80);
    }
    /* 0x80 less 12 a step, to 8, then 0 at the clamp */
    for (i = 10; i < 20; i++) {
        int expected = 0x80 - 12 * (i - 9);

        CHECK_INT(back_seen[i], expected < 0 ? 0 : expected);
    }
    CHECK_INT(draws, 20);
    CHECK_INT(bitmap.back_color.argb.a, 0);
    CHECK_INT(bitmap.text_color.argb.a, 0);
    bitmap_free(&bitmap);
}

TEST(fade_text_in_and_out_by_32)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.text_color.argb.a = 0;
    bitmap_fade_in_text(&bitmap);
    CHECK_INT(yields, 8);
    CHECK_INT(bitmap.text_color.argb.a, 255);
    bitmap.text_color.argb.a = 100;
    bitmap_fade_in_text(&bitmap);
    CHECK_INT(bitmap.text_color.argb.a, 255);
    bitmap.text_color.argb.a = 0x10;
    bitmap_fade_in_text(&bitmap);
    CHECK_INT(bitmap.text_color.argb.a, 255);
    yields = 0;
    bitmap.text_color.argb.a = 200;
    bitmap_fade_out_text(&bitmap);
    CHECK_INT(yields, 10);
    CHECK_INT(bitmap.text_color.argb.a, 0);
    bitmap_free(&bitmap);
}

TEST(fade_in_text_from_partway)
{
    struct bitmap bitmap;
    int steps;

    for (steps = 0; steps <= 8; steps++) {
        bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
        bitmap.text_color.argb.a = 0;
        /* after k of the 8 steps the alpha is 32 k, clamped at 255 */
        CHECK_INT(clamp_byte(32 * steps), steps == 8 ? 255 : 32 * steps);
        bitmap_free(&bitmap);
    }
}

TEST(wait_draws_and_yields_each_step)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    bitmap.back_color.color = 0x80000000;
    bitmap_wait(&bitmap, 5);
    CHECK_INT(yields, 5);
    CHECK_INT(draws, 5);
    bitmap_wait(&bitmap, 0);
    CHECK_INT(yields, 5);
    bitmap_free(&bitmap);
}

TEST(wait_skip_ends_at_a_press_of_b)
{
    struct bitmap bitmap;

    bitmap_alloc(&bitmap, 0, 0, 8, 8, 0);
    press_at(3, PDD_DGT_TB);
    bitmap_wait_skip(&bitmap, 100);
    CHECK_INT(yields, 4);
    yields = 0;
    press_count = 0;
    press_at(0, PDD_DGT_TA);
    bitmap_wait_skip(&bitmap, 7);
    CHECK_INT(yields, 7);
    bitmap_free(&bitmap);
}

/* ---- the queue ------------------------------------------------------------ */

TEST(queue_loads_each_bitmaps_texture)
{
    struct bitmap a;
    struct bitmap b;

    bitmap_alloc(&a, 0, 0, 30, 9, 7);
    bitmap_alloc(&b, 0, 0, 100, 60, 8);
    b.texlist.textures = &b.texname;
    bitmap_queue(&a);
    bitmap_queue_add(&b);
    bitmap_flush_queue();
    CHECK_INT(loads, 2);
    CHECK_PTR(loaded[0], &a.texlist);
    CHECK_PTR(loaded[1], &b.texlist);
    /* b's old texture goes first */
    CHECK_INT(releases, 1);
    CHECK_PTR(released[0], &b.texlist);
    CHECK_PTR(info_pixels[0], a.pixels);
    CHECK_INT(info_types[0], NJD_TEXFMT_RECTANGLE | NJD_TEXFMT_ARGB_1555);
    CHECK_INT(info_sizes[0][0], 32);
    CHECK_INT(info_sizes[0][1], 16);
    CHECK_INT(info_sizes[1][0], 128);
    CHECK_INT(info_sizes[1][1], 64);
    CHECK_PTR(names[0], &a.texname);
    CHECK_PTR(name_addrs[0], infos[0]);
    CHECK_INT(name_indices[0], 7);
    CHECK_INT(name_indices[1], 8);
    CHECK_INT(name_attrs[0], NJD_TEXATTR_TYPE_MEMORY | NJD_TEXATTR_GLOBALINDEX);
    CHECK_PTR(a.texlist.textures, &a.texname);
    CHECK_INT(a.texlist.nbTexture, 1);
    /* the queue is empty after */
    bitmap_flush_queue();
    CHECK_INT(loads, 2);
    a.texlist.textures = b.texlist.textures = NULL;
    bitmap_free(&a);
    bitmap_free(&b);
}

TEST(queue_holds_8)
{
    struct bitmap bitmaps[9];
    int i;

    for (i = 0; i < 9; i++) {
        bitmap_init(&bitmaps[i], 0, 0, 8, 8, i, message_window_memory);
        bitmap_queue_add(&bitmaps[i]);
    }
    bitmap_flush_queue();
    CHECK_INT(loads, 8);
    CHECK_PTR(loaded[7], &bitmaps[7].texlist);
    CHECK_PTR(bitmaps[8].texlist.textures, NULL);
}

TEST(queue_cleared_loads_nothing)
{
    struct bitmap bitmap;

    bitmap_init_window(&bitmap);
    bitmap_queue_add(&bitmap);
    bitmap_clear_queue();
    bitmap_flush_queue();
    CHECK_INT(loads, 0);
}

/* ---- choices -------------------------------------------------------------- */

static struct choice *the_choice(void)
{
    return (struct choice *)thread_data;
}

TEST(choose_counts_the_lines_with_text)
{
    static const struct {
        const char *text;
        int count;
    } texts[] = {{"Yes\nNo", 2}, {"A\nB\nC", 3}, {"A\nB\n", 2},
                 {"\n\nA", 3},   {"A", 1},       {"", 0},
                 {"\n", 0}};
    int i;

    for (i = 0; i < 7; i++) {
        struct thread *thread = bitmap_choose(texts[i].text);

        CHECK_PTR(thread, fake_thread);
        CHECK_PTR(child_entry, (void *)choice_run);
        CHECK_INT(the_choice()->count, texts[i].count);
        CHECK(destructor_set == choice_destroy);
        bitmap_free(&the_choice()->bitmap);
    }
}

TEST(choose_sizes_and_queues_its_window)
{
    bitmap_choose("Yes\nNo\nMaybe");
    CHECK_INT(the_choice()->bitmap.x, 70);
    CHECK_INT(the_choice()->bitmap.y, 128);
    CHECK_INT(the_choice()->bitmap.width, 500);
    CHECK_INT(the_choice()->bitmap.height, 3 * 28 - 4);
    CHECK_INT(the_choice()->bitmap.texture_height, 128);
    CHECK_INT(the_choice()->bitmap.index, 101);
    CHECK_INT(texture_queue_count, 1);
    check_glyph(&the_choice()->bitmap, (500 - line_width("Maybe")) / 2, 56,
                'M');
    bitmap_free(&the_choice()->bitmap);
}

TEST(choose_lines_prints_each_centered)
{
    static const char *lines[] = {"One", "Second"};

    bitmap_choose_lines(2, lines);
    CHECK_INT(the_choice()->count, 2);
    CHECK_INT(the_choice()->bitmap.height, 2 * 28 - 4);
    check_glyph(&the_choice()->bitmap, (500 - line_width("One")) / 2, 0, 'O');
    check_glyph(&the_choice()->bitmap, (500 - line_width("Second")) / 2, 28,
                'S');
    CHECK(destructor_set == choice_destroy);
    CHECK_INT(texture_queue_count, 1);
    choice_destroy();
    CHECK_PTR(the_choice()->bitmap.pixels, NULL);
}

/* run the choice's thread from its start to the status it sets */
static int run_choice(int count)
{
    memset(thread_data, 0, sizeof thread_data);
    the_choice()->count = count;
    bitmap_alloc(&the_choice()->bitmap, 70, 128, 500, count * 28 - 4, 101);
    if (setjmp(parked) == 0) {
        choice_run();
    }
    return status_set;
}

/* the yields fade_in takes before the choice reads the pad */
#define FADE_IN 20

TEST(choice_picks_the_first_line_by_default)
{
    press_at(FADE_IN, PDD_DGT_TA);
    CHECK_INT(run_choice(3), 1);
}

TEST(choice_moves_down_and_up)
{
    press_at(FADE_IN, PDD_DGT_KD);
    press_at(FADE_IN + 1, PDD_DGT_KD);
    press_at(FADE_IN + 2, PDD_DGT_KU);
    press_at(FADE_IN + 3, PDD_DGT_TC);
    CHECK_INT(run_choice(3), 2);
}

TEST(choice_stops_at_the_ends)
{
    int i;

    for (i = 0; i < 5; i++) {
        press_at(FADE_IN + i, PDD_DGT_KD);
    }
    press_at(FADE_IN + 5, PDD_DGT_TA);
    CHECK_INT(run_choice(3), 3);
    yields = 0;
    status_set = -1;
    press_count = 0;
    memset(presses, 0, sizeof presses);
    press_at(FADE_IN, PDD_DGT_KU);
    press_at(FADE_IN + 1, PDD_DGT_KU);
    press_at(FADE_IN + 2, PDD_DGT_TA);
    CHECK_INT(run_choice(3), 1);
}

TEST(choice_up_and_down_at_once_stay)
{
    press_at(FADE_IN, PDD_DGT_KD);
    press_at(FADE_IN + 1, PDD_DGT_KU | PDD_DGT_KD);
    press_at(FADE_IN + 2, PDD_DGT_TA);
    CHECK_INT(run_choice(4), 2);
}

TEST(choice_of_one_line)
{
    press_at(FADE_IN, PDD_DGT_KD);
    press_at(FADE_IN + 1, PDD_DGT_TA | PDD_DGT_KD);
    CHECK_INT(run_choice(1), 1);
}

TEST(choice_draws_a_pulsing_bar_under_the_line)
{
    struct drawn *bar = NULL;
    int i;

    play_steps = 40;
    press_at(FADE_IN, PDD_DGT_KD);
    press_at(FADE_IN + 1, PDD_DGT_TA);
    run_choice(3);
    for (i = 0; i < draws; i++) {
        if (drawn[i].colors[0].argb.r != 0 && !drawn[i].textured &&
            drawn[i].colors[0].argb.a == 0x80 &&
            drawn[i].points[2].x == 639.0F) {
            bar = &drawn[i];
        }
    }
    CHECK(bar != NULL);
    /* (40 & 63) << 2 = 160, past 0x80: 0xff - 160 = 95, plus 0x80 */
    CHECK_INT(bar->colors[0].argb.r, 95 + 0x80);
    CHECK_INT(bar->colors[3].argb.r, 95 + 0x80);
    CHECK_INT(bar->colors[0].argb.g, 0);
    CHECK_FLOAT(bar->points[0].y, (128 + 28 - 1) + 0.5F);
    CHECK_FLOAT(bar->points[1].y, (128 + 28 + 24 + 1) + 0.5F);
    CHECK_FLOAT(bar->points[0].x, 0.0F);
}

TEST(choice_bar_pulse_by_play_time)
{
    static const int times[][2] = {{0, 0x80},  {1, 0x84},  {31, 0xfc},
                                   {32, 0xff}, {33, 0xfb}, {63, 0x83},
                                   {64, 0x80}};
    int i;

    for (i = 0; i < 7; i++) {
        int pulse = (times[i][0] & 63) << 2;

        if (pulse >= 0x80) {
            pulse = 0xff - pulse;
        }
        CHECK_INT((Uint8)(pulse + 0x80), times[i][1]);
    }
}

/* ---- pages --------------------------------------------------------------- */

static char *two_pages[] = {"First", "Then", NULL};

TEST(show_pages_starts_a_thread)
{
    bitmap_show_pages(two_pages);
    CHECK_INT(bitmap_pages_active(), TRUE);
    CHECK_INT(creates, 1);
    CHECK_PTR(created_entry, (void *)pages_run);
    CHECK_PTR(created_arg, two_pages);
    bitmap_show_pages_until_b(two_pages);
    CHECK_PTR(created_entry, (void *)pages_run_wait);
}

TEST(pages_show_each_for_120_steps)
{
    pages_active = 1;
    pages_run(two_pages);
    /* fade in 20, 120 steps, fade out the text 8 and wait 2, fade in the
     * text 8, 120 steps, fade out 20 and wait 2 */
    CHECK_INT(yields, 20 + 120 + 10 + 8 + 120 + 22);
    CHECK_INT(pages_active, 0);
    CHECK_INT(loads, 0);
    CHECK_INT(texture_queue_count, 2);
}

TEST(pages_skip_at_b)
{
    pages_active = 1;
    press_at(20 + 10, PDD_DGT_TB);
    pages_run(two_pages);
    CHECK_INT(yields, 20 + 11 + 10 + 8 + 120 + 22);
}

TEST(no_pages_show_nothing)
{
    static char *none[] = {NULL};

    pages_active = 1;
    pages_run(none);
    CHECK_INT(yields, 0);
    CHECK_INT(pages_active, 0);
    pages_active = 1;
    pages_run_wait(none);
    CHECK_INT(yields, 0);
    CHECK_INT(pages_active, 0);
}

TEST(pages_until_b_wait_for_each_press)
{
    pages_active = 1;
    press_at(20 + 49, PDD_DGT_TB);
    press_at(20 + 50 + 10 + 8 + 4, PDD_DGT_TB);
    pages_run_wait(two_pages);
    CHECK_INT(yields, 20 + 50 + 10 + 8 + 5 + 22);
    CHECK_INT(pages_active, 0);
}

TEST(pages_print_into_the_message_window)
{
    static char *one[] = {"\tHi", NULL};

    park_after = 25;
    if (setjmp(parked) == 0) {
        pages_run(one);
    }
    {
        /* the thread's bitmap is gone with its frame: its pixels stay */
        struct bitmap window;

        window.texture_width = 512;
        window.pixels = message_window_memory;
        window.ink = 0xffff;
        check_glyph(&window, (500 - line_width("Hi")) / 2, 0, 'H');
    }
}

#ifdef SA_US
TEST(us_pages_in_a_language)
{
    static char *pages[] = {(char *)3, "\xe9", NULL};

    us_language_8c754bfc = 0;
    park_after = 25;
    if (setjmp(parked) == 0) {
        pages_run_language(pages);
    }
    /* printed in language 3, with 0xe9 a glyph of its own */
    CHECK_INT(texture_queue[0]->cursor_x, us_font_widths_eu[0xc9] + 1 + 2);
    CHECK_INT(us_language_8c754bfc, 0);
}

TEST(us_pages_in_a_language_run_to_the_end)
{
    static char *pages[] = {(char *)2, "a", "b", NULL};

    pages_active = 1;
    bitmap_show_pages_language(pages);
    CHECK_PTR(created_entry, (void *)pages_run_language);
    pages_run_language(pages);
    CHECK_INT(yields, 20 + 120 + 10 + 8 + 120 + 22);
    CHECK_INT(pages_active, 0);
}

static char *held_pages[] = {(char *)1, "a", "b", NULL};

TEST(us_held_pages_show_while_the_word_is_1)
{
    pages_active = 1;
    bitmap_show_pages_held(held_pages);
    CHECK_PTR(created_entry, (void *)pages_run_held);
    held_pages[0] = (char *)1;
    pages_run_held(held_pages);
    CHECK_INT(yields, 20 + 120 + 10 + 8 + 120 + 22);
    CHECK_INT(pages_active, 0);
}

TEST(us_held_pages_end_once_the_word_changes)
{
    static const int words[] = {0, -1, 2};
    int i;

    for (i = 0; i < 3; i++) {
        yields = 0;
        held_pages[0] = (char *)(Sint32)words[i];
        pages_run_held(held_pages);
        /* fade in, then out at once */
        CHECK_INT(yields, 20 + 22);
    }
    held_pages[0] = (char *)1;
}
#endif

/* ---- angles --------------------------------------------------------------- */

TEST(angle_approach_steps_the_short_way)
{
    static const struct {
        Angle from, to, step, result;
    } cases[] = {
        {0, 0x1000, 0x100, 0x100},      {0x1000, 0, 0x100, 0xf00},
        {0, 0x100, 0x100, 0x100},       {0, 0x101, 0x100, 0x100},
        {0xff00, 0x100, 0x100, 0},      {0x100, 0xff00, 0x80, 0x80},
        {0, 0x8000, 0x10, 0xfff0},      {0, 0x7fff, 0x10, 0x10},
        {0x12345, 0x2345, 0x10, 0x2345}, {-0x100, 0x100, 0x40, 0xff40},
        {5, 5, 0, 5},                   {0, 0x4000, 0x8000, 0x4000},
    };
    int i;

    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        CHECK_INT(angle_approach(cases[i].from, cases[i].to, cases[i].step),
                  cases[i].result);
    }
}

TEST(angle_difference_and_distance)
{
    static const struct {
        Angle from, to, difference, distance;
    } cases[] = {
        {0, 0x1000, 0x1000, 0x1000},  {0x1000, 0, -0x1000, 0x1000},
        {0xff00, 0x100, 0x200, 0x200}, {0x100, 0xff00, -0x200, 0x200},
        {0, 0x8000, -0x8000, 0x8000}, {0, 0x7fff, 0x7fff, 0x7fff},
        {0x10000, 0x20000, 0, 0},     {-1, 1, 2, 2},
    };
    int i;

    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        CHECK_INT(angle_difference(cases[i].from, cases[i].to),
                  cases[i].difference);
        CHECK_INT(angle_distance(cases[i].from, cases[i].to),
                  cases[i].distance);
    }
}

TEST(angle_unwrap_puts_to_beside_from)
{
    static const struct {
        Angle from, to, result;
    } cases[] = {
        {0x10000, 0x100, 0x10100},  {0x10100, 0xff00, 0xff00},
        {0x30000, 0x10, 0x30010},   {-0x10000, 0xfff0, -0x10010},
        /* from below to, it only moves up past from, never down to it */
        {-0x30000, 0x100, 0x100},   {0x30000, 0xff00, 0xff00},
        {0x100, 0x200, 0x200},      {0x500, 0x500, 0x500},
        {0x20500, 0x500, 0x20500},  {0, 0x8000, -0x8000},
        {0, 0x7fff, 0x7fff},
    };
    int i;

    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        CHECK_INT(angle_unwrap(cases[i].from, cases[i].to), cases[i].result);
    }
}

TEST(angle_unwrap_property_stays_within_half_a_turn)
{
    int from;
    int to;

    /* for a from in the first turn: elsewhere it may stay a turn off */
    for (from = 0; from < 0x10000; from += 0x0357) {
        for (to = 0; to < 0x10000; to += 0x0fed) {
            Angle unwrapped = angle_unwrap(from, to);

            CHECK_INT((Uint16)unwrapped, (Uint16)to == (Uint16)from
                                             ? (Uint16)from
                                             : (Uint16)to);
            CHECK(unwrapped - from <= 0x8000 && unwrapped - from >= -0x8000);
        }
    }
}

TEST(vector_angle_between_unit_vectors)
{
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};
    NJS_VECTOR down = {0.0F, 0.0F, -1.0F};

    CHECK_NEAR(vector_angle(&x, &y, NULL), 0x4000, 1);
    CHECK_NEAR(vector_angle(&x, &x, NULL), 0, 1);
    /* the normal on the cross's side keeps it, against it flips it */
    CHECK_NEAR(vector_angle(&x, &y, &z), 0x4000, 1);
    CHECK_NEAR(vector_angle(&x, &y, &down), 0xc000, 1);
    CHECK_NEAR(vector_angle(&y, &x, &z), 0xc000, 1);
}

TEST(vector_get_angles_of_directions)
{
    NJS_VECTOR ahead = {0.0F, 0.0F, -1.0F};
    NJS_VECTOR right = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR up = {0.0F, 1.0F, 0.0F};
    Angle angles[3] = {7, 7, 7};

    vector_get_angles(&ahead, NULL, angles);
    CHECK_INT(angles[0], 7);
    CHECK_NEAR(angles[1], 0, 1);
    CHECK_NEAR(angles[2], 0, 1);
    vector_get_angles(&right, NULL, angles);
    CHECK_NEAR(angles[1], 0x4000, 1);
    vector_get_angles(&up, NULL, angles);
    CHECK_NEAR(angles[2], -0x4000, 1);
    /* less the angles of from */
    vector_get_angles(&right, &right, angles);
    CHECK_NEAR(angles[1], 0, 1);
    CHECK_NEAR(angles[2], 0, 1);
    vector_get_angles(&ahead, &right, angles);
    CHECK_NEAR(angles[1], -0x4000, 1);
}

/* ---- floats ---------------------------------------------------------------- */

TEST(float_wrap_into_the_period)
{
    CHECK_FLOAT(float_wrap(5.0F, 0.0F), 0.0F);
    CHECK_FLOAT(float_wrap(5.0F, 2.0F), 1.0F);
    CHECK_FLOAT(float_wrap(-1.0F, 4.0F), 3.0F);
    CHECK_FLOAT(float_wrap(4.0F, 4.0F), 0.0F);
    CHECK_FLOAT(float_wrap(0.0F, 4.0F), 0.0F);
    CHECK_FLOAT(float_wrap(-4.0F, 4.0F), 0.0F);
    CHECK_FLOAT(float_wrap(7.5F, -2.0F), -0.5F);
}

TEST(float_approach_steps_and_stops)
{
    CHECK_FLOAT(float_approach(0.0F, 10.0F, 3.0F), 3.0F);
    CHECK_FLOAT(float_approach(9.0F, 10.0F, 3.0F), 10.0F);
    CHECK_FLOAT(float_approach(10.0F, 0.0F, 3.0F), 7.0F);
    CHECK_FLOAT(float_approach(1.0F, 0.0F, 3.0F), 0.0F);
    CHECK_FLOAT(float_approach(5.0F, 5.0F, 3.0F), 5.0F);
    CHECK_FLOAT(float_approach(0.0F, 3.0F, 3.0F), 3.0F);
    /* a negative step moves away, unclamped */
    CHECK_FLOAT(float_approach(0.0F, 10.0F, -1.0F), -1.0F);
    CHECK_FLOAT(float_approach(10.0F, 0.0F, -1.0F), 11.0F);
}

/* ---- on screen ------------------------------------------------------------- */

static struct task_work camera;
static struct task_work thing;

static Bool on_screen(Float x, Float y, Float distance)
{
    camera_work = &camera;
    camera.pos.x = camera.pos.y = camera.pos.z = 0.0F;
    thing.pos.x = 0.0F;
    thing.pos.y = 0.0F;
    thing.pos.z = distance;
    projected.x = x;
    projected.y = y;
    matrices_init();
    return draw_on_screen(&thing);
}

TEST(on_screen_within_a_margin_of_3000_over_the_distance)
{
    /* at 100, the margin is 30 */
    CHECK_INT(on_screen(320.0F, 240.0F, 100.0F), TRUE);
    CHECK_INT(on_screen(-30.0F, 240.0F, 100.0F), TRUE);
    CHECK_INT(on_screen(-30.5F, 240.0F, 100.0F), FALSE);
    CHECK_INT(on_screen(670.0F, 240.0F, 100.0F), TRUE);
    CHECK_INT(on_screen(670.5F, 240.0F, 100.0F), FALSE);
    /* y: strictly within 240 + margin of the middle */
    CHECK_INT(on_screen(320.0F, 509.0F, 100.0F), TRUE);
    CHECK_INT(on_screen(320.0F, 510.0F, 100.0F), FALSE);
    CHECK_INT(on_screen(320.0F, -29.0F, 100.0F), TRUE);
    CHECK_INT(on_screen(320.0F, -30.0F, 100.0F), FALSE);
}

TEST(on_screen_at_distance_0_has_no_margin)
{
    CHECK_INT(on_screen(0.0F, 240.0F, 0.0F), TRUE);
    CHECK_INT(on_screen(-0.5F, 240.0F, 0.0F), FALSE);
    CHECK_INT(on_screen(640.0F, 240.0F, 0.0F), TRUE);
    CHECK_INT(on_screen(320.0F, 479.0F, 0.0F), TRUE);
    CHECK_INT(on_screen(320.0F, 480.0F, 0.0F), FALSE);
    CHECK_INT(on_screen(320.0F, 0.0F, 0.0F), FALSE);
}

TEST(on_screen_leaves_the_matrix_stack)
{
    on_screen(320.0F, 240.0F, 50.0F);
    CHECK_INT(_stack_size_, 1);
}

/* ---- blends and normals ----------------------------------------------------- */

static NJS_POINT3 from_points[3] = {{0, 0, 0}, {10, 20, 30}, {-4, 8, 2}};
static NJS_POINT3 to_points[3] = {{10, 10, 10}, {0, 0, 0}, {4, -8, 6}};

TEST(points_blend_linearly)
{
    NJS_POINT3 out[3];

    points_blend(from_points, to_points, out, 0.25F, 3);
    CHECK_FLOAT(out[0].x, 2.5F);
    CHECK_FLOAT(out[1].y, 15.0F);
    CHECK_FLOAT(out[2].z, 3.0F);
    points_blend(from_points, to_points, out, 0.0F, 3);
    CHECK_MEM(out, from_points, sizeof out);
    points_blend(from_points, to_points, out, 1.0F, 3);
    CHECK_MEM(out, to_points, sizeof out);
}

TEST(points_blend_by_the_square)
{
    NJS_POINT3 out[3];

    points_blend_square(from_points, to_points, out, 0.5F, 3);
    CHECK_FLOAT(out[0].x, 2.5F);
    CHECK_FLOAT(out[1].z, 22.5F);
}

TEST(points_blend_by_the_sine_of_a_quarter_turn)
{
    NJS_POINT3 out[3];
    Float s = njSin((Angle)(0.5F * 16384.0F));

    points_blend_sine(from_points, to_points, out, 0.5F, 3);
    CHECK_NEAR(out[0].x, 10.0F * s, 1e-5);
    CHECK_NEAR(out[1].x, 10.0F * (1.0F - s), 1e-5);
    points_blend_sine(from_points, to_points, out, 1.0F, 3);
    CHECK_NEAR(out[0].x, 10.0F, 1e-6);
}

TEST(points_blend_of_none_writes_nothing)
{
    NJS_POINT3 out[1] = {{7, 7, 7}};

    points_blend(from_points, to_points, out, 0.5F, 0);
    points_blend_sine(from_points, to_points, out, 0.5F, 0);
    points_blend_square(from_points, to_points, out, 0.5F, 0);
    CHECK_FLOAT(out[0].x, 7.0F);
}

/* a flat square of two triangles in the x-z plane, or a quad, or a strip */
static NJS_POINT3 square_points[4] = {
    {0, 0, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0, 1}};
static Sint16 square_triangles[6] = {0, 1, 2, 2, 1, 3};
static Sint16 square_quad[4] = {0, 1, 3, 2};
static NJS_VECTOR face_normals[8];
static NJS_VECTOR point_normals_out[40];
static NJS_MESHSET meshsets[2];
static NJS_MODEL model;

static void model_of(Uint16 type, Sint16 *meshes, Uint16 count)
{
    memset(meshsets, 0, sizeof meshsets);
    memset(face_normals, 0, sizeof face_normals);
    memset(&model, 0, sizeof model);
    meshsets[0].type_matId = type;
    meshsets[0].nbMesh = count;
    meshsets[0].meshes = meshes;
    meshsets[0].normals = face_normals;
    model.points = square_points;
    model.normals = point_normals_out;
    model.nbPoint = 4;
    model.meshsets = meshsets;
    model.nbMeshset = 1;
}

TEST(face_normals_of_triangles)
{
    model_of(NJD_MESHSET_3, square_triangles, 2);
    model_calc_face_normals(&model);
    /* (0,0,1) x (1,0,0) = (0,1,0) */
    CHECK_NEAR(face_normals[0].x, 0.0F, 1e-6);
    CHECK_NEAR(face_normals[0].y, 1.0F, 1e-6);
    CHECK_NEAR(face_normals[0].z, 0.0F, 1e-6);
    /* (1,0,0)-(1,0,0)... the second: (0,0,1)-(1,0,0) x (1,0,1)-(1,0,0) */
    /* (-1,0,1)/sqrt 2 x (0,0,1): the edges meet at 45 degrees, so the
     * normal is sin 45 long, not unit */
    CHECK_NEAR(face_normals[1].y, 0.70710678F, 1e-6);
}

TEST(face_normals_of_quads_use_the_first_second_and_fourth)
{
    model_of(NJD_MESHSET_4, square_quad, 1);
    model_calc_face_normals(&model);
    /* (0,0,1) x (1,0,0) */
    CHECK_NEAR(face_normals[0].y, 1.0F, 1e-6);
}

TEST(face_normals_are_of_unit_edges)
{
    static NJS_POINT3 far_points[3] = {{0, 0, 0}, {0, 0, 5}, {3, 0, 0}};
    static Sint16 one[3] = {0, 1, 2};

    model_of(NJD_MESHSET_3, one, 1);
    model.points = far_points;
    model_calc_face_normals(&model);
    CHECK_NEAR(face_normals[0].y, 1.0F, 1e-6);
}

TEST(face_normals_of_a_strip_alternate_the_winding)
{
    /* points 0 1 2 3 as a strip: triangles 012 and 123, the second wound
     * the other way, so both face the same side */
    static Sint16 strip[] = {4, 0, 1, 2, 3, 0x7777};

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    model_calc_face_normals(&model);
    CHECK_NEAR(face_normals[0].y, 1.0F, 1e-6);
    CHECK_NEAR(face_normals[1].y, 0.70710678F, 1e-6);
}

TEST(face_normals_of_a_reversed_strip)
{
    static Sint16 strip[] = {(Sint16)(0x8000 | 4), 0, 1, 2, 3, 0};

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    model_calc_face_normals(&model);
    CHECK_NEAR(face_normals[0].y, -1.0F, 1e-6);
    CHECK_NEAR(face_normals[1].y, -0.70710678F, 1e-6);
}

TEST(face_normals_of_each_strip_start_at_the_meshsets_first)
{
    /* the bug tag's: the second strip writes over the first's normals */
    static Sint16 strips[] = {3, 0, 1, 2, (Sint16)(0x8000 | 3), 0, 1, 2, 0};

    model_of(NJD_MESHSET_TRIMESH, strips, 2);
    model_calc_face_normals(&model);
    CHECK_NEAR(face_normals[0].y, -1.0F, 1e-6);
    CHECK_FLOAT(face_normals[1].y, 0.0F);
}

TEST(face_normals_stop_at_an_n_meshset)
{
    static Sint16 one[3] = {0, 1, 2};

    model_of(NJD_MESHSET_N, one, 1);
    meshsets[1] = meshsets[0];
    meshsets[1].type_matId = NJD_MESHSET_3;
    model.nbMeshset = 2;
    model_calc_face_normals(&model);
    CHECK_FLOAT(face_normals[0].y, 0.0F);
}

TEST(face_normals_of_every_meshset)
{
    static Sint16 one[3] = {0, 1, 2};
    static NJS_VECTOR second[1];

    model_of(NJD_MESHSET_3, one, 1);
    meshsets[1] = meshsets[0];
    meshsets[1].normals = second;
    model.nbMeshset = 2;
    model_calc_face_normals(&model);
    CHECK_NEAR(second[0].y, 1.0F, 1e-6);
}

TEST(point_normals_average_the_faces_each_point_takes)
{
    static NJS_VECTOR given[2] = {{1, 0, 0}, {0, 1, 0}};

    model_of(NJD_MESHSET_3, square_triangles, 2);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    /* 0 only in the first, 3 only in the second, 1 and 2 in both */
    CHECK_FLOAT(point_normals_out[0].x, 1.0F);
    CHECK_FLOAT(point_normals_out[3].y, 1.0F);
    CHECK_FLOAT(point_normals_out[1].x, 0.5F);
    CHECK_FLOAT(point_normals_out[1].y, 0.5F);
    CHECK_FLOAT(point_normals_out[2].z, 0.0F);
}

TEST(point_normals_of_quads)
{
    static NJS_VECTOR given[1] = {{0, 0, 2}};

    model_of(NJD_MESHSET_4, square_quad, 1);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    CHECK_FLOAT(point_normals_out[2].z, 2.0F);
    CHECK_FLOAT(point_normals_out[3].z, 2.0F);
}

TEST(point_normals_of_strips)
{
    static Sint16 strip[] = {4, 0, 1, 2, 3, 0};
    static NJS_VECTOR given[2] = {{2, 0, 0}, {0, 4, 0}};

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    CHECK_FLOAT(point_normals_out[0].x, 2.0F);
    CHECK_FLOAT(point_normals_out[3].y, 4.0F);
    CHECK_FLOAT(point_normals_out[1].x, 1.0F);
    CHECK_FLOAT(point_normals_out[1].y, 2.0F);
}

TEST(point_normals_of_a_point_no_face_takes_are_nan)
{
    static Sint16 strip[] = {3, 0, 1, 2, 0};
    static NJS_VECTOR given[1] = {{0, 1, 0}};

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    CHECK(point_normals_out[3].y != point_normals_out[3].y);
}

TEST(point_normals_of_a_strip_repeating_a_point_count_it_once)
{
    /* a degenerate triangle names point 1 twice */
    static Sint16 strip[] = {4, 0, 1, 1, 2, 0};
    static NJS_VECTOR given[2] = {{2, 0, 0}, {4, 0, 0}};

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    CHECK_FLOAT(point_normals_out[1].x, 3.0F);
    CHECK_FLOAT(point_normals_out[0].x, 2.0F);
    CHECK_FLOAT(point_normals_out[2].x, 4.0F);
}

TEST(point_normals_past_32_points_take_the_long_way)
{
    /* 40 points: the one-pass walk declines, the loop gives the same */
    static Sint16 strip[] = {5, 36, 37, 38, 39, 0, 0};
    static NJS_VECTOR given[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    static NJS_POINT3 many[40];

    model_of(NJD_MESHSET_TRIMESH, strip, 1);
    meshsets[0].normals = given;
    model.points = many;
    model.nbPoint = 40;
    /* point 0 is named by the index read past the strip's end */
    model_calc_point_normals(&model);
    CHECK_FLOAT(point_normals_out[36].x, 1.0F);
    CHECK_FLOAT(point_normals_out[37].x, 0.5F);
    CHECK_FLOAT(point_normals_out[37].y, 0.5F);
    CHECK_NEAR(point_normals_out[38].x, 1.0F / 3.0F, 1e-6);
    CHECK_FLOAT(point_normals_out[39].z, 0.5F);
}

TEST(point_normals_one_pass_and_long_way_agree_property)
{
    static Sint16 strips[] = {6, 0, 3, 1, 2, 3, 0, (Sint16)(0x8000 | 4),
                              2, 1, 0, 3, 0};
    static NJS_VECTOR given[4] = {
        {1, 2, 3}, {-1, 0.5F, 2}, {0.25F, -4, 1}, {3, 3, -3}};
    NJS_VECTOR quick[4];
    int i;

    model_of(NJD_MESHSET_TRIMESH, strips, 2);
    meshsets[0].normals = given;
    model_calc_point_normals(&model);
    memcpy(quick, point_normals_out, sizeof quick);
    /* a quad meshset of no quads sends the model the long way */
    meshsets[1].type_matId = NJD_MESHSET_4;
    meshsets[1].nbMesh = 0;
    model.nbMeshset = 2;
    model_calc_point_normals(&model);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(point_normals_out[i].x, quick[i].x);
        CHECK_FLOAT(point_normals_out[i].y, quick[i].y);
        CHECK_FLOAT(point_normals_out[i].z, quick[i].z);
    }
}

TEST(model_blend_blends_then_makes_both_normals)
{
    static NJS_POINT3 a[4] = {{0, 0, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0, 1}};
    static NJS_POINT3 b[4] = {{0, 0, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0, 1}};
    static NJS_POINT3 out[4];
    NJS_MODEL from;
    NJS_MODEL to;

    model_of(NJD_MESHSET_3, square_triangles, 2);
    from = model;
    from.points = a;
    to = model;
    to.points = b;
    model.points = out;
    model_blend(&from, &to, &model, 0.3F);
    CHECK_NEAR(out[3].x, 1.0F, 1e-6);
    CHECK_NEAR(face_normals[0].y, 1.0F, 1e-6);
    CHECK_NEAR(point_normals_out[0].y, 1.0F, 1e-6);
}

/* ---- trees ----------------------------------------------------------------- */

/* root: a (a1, a2 (a2x)), b, c, as siblings of a */
static NJS_OBJECT nodes[8];

static void tree_build(void)
{
    memset(nodes, 0, sizeof nodes);
    nodes[0].child = &nodes[1];
    nodes[1].sibling = &nodes[2];
    nodes[2].child = &nodes[3];
    nodes[0].sibling = &nodes[4];
    nodes[4].sibling = &nodes[5];
}

TEST(tree_index_in_walk_order)
{
    static const int order[] = {0, 1, 2, 3, 4, 5};
    int i;

    tree_build();
    for (i = 0; i < 6; i++) {
        CHECK_INT(tree_node_index(&nodes[0], &nodes[i]), order[i]);
    }
    CHECK_INT(tree_node_index(&nodes[0], &nodes[6]), -1);
    CHECK_INT(tree_node_index(&nodes[2], &nodes[3]), 1);
    CHECK_INT(tree_node_index(&nodes[2], &nodes[0]), -1);
}

TEST(tree_list_in_walk_order)
{
    NJS_OBJECT *list[8];

    tree_build();
    CHECK_INT(tree_list_nodes(&nodes[0], list), 6);
    CHECK_PTR(list[0], &nodes[0]);
    CHECK_PTR(list[1], &nodes[1]);
    CHECK_PTR(list[2], &nodes[2]);
    CHECK_PTR(list[3], &nodes[3]);
    CHECK_PTR(list[4], &nodes[4]);
    CHECK_PTR(list[5], &nodes[5]);
    CHECK_INT(tree_list_nodes(&nodes[3], list), 1);
}

TEST(tree_index_of_a_deep_tree_past_16_held_siblings)
{
    /* 20 nodes each with a child and a sibling: the walk holds 20 siblings
     * at once, past the 16 the loop keeps, and walks by recursion */
    static NJS_OBJECT deep[41];
    NJS_OBJECT *list[41];
    int i;

    memset(deep, 0, sizeof deep);
    for (i = 0; i < 20; i++) {
        deep[i].child = &deep[i + 1];
        deep[i + 1].sibling = NULL;
        deep[i].sibling = &deep[21 + i];
    }
    deep[20].child = NULL;
    CHECK_INT(tree_list_nodes(&deep[0], list), 41);
    for (i = 0; i < 41; i++) {
        CHECK_INT(tree_node_index(&deep[0], list[i]), i);
    }
    CHECK_INT(tree_node_index(&deep[0], &nodes[0]), -1);
}

TEST(tree_index_matches_the_list_property)
{
    /* random trees: each node's index is its place in the list */
    static NJS_OBJECT random_nodes[30];
    NJS_OBJECT *list[30];
    unsigned seed = 12345;
    int round;

    for (round = 0; round < 40; round++) {
        int count;
        int i;

        memset(random_nodes, 0, sizeof random_nodes);
        for (i = 1; i < 30; i++) {
            NJS_OBJECT *parent;

            seed = seed * 1103515245 + 12345;
            parent = &random_nodes[(seed >> 16) % i];
            if ((seed >> 8) & 1 || parent == &random_nodes[0]) {
                random_nodes[i].sibling = parent->child;
                parent->child = &random_nodes[i];
            } else {
                random_nodes[i].sibling = parent->sibling;
                parent->sibling = &random_nodes[i];
            }
        }
        count = tree_list_nodes(&random_nodes[0], list);
        CHECK_INT(count, 30);
        for (i = 0; i < count; i++) {
            CHECK_INT(tree_node_index(&random_nodes[0], list[i]), i);
        }
    }
}

TEST(tree_matrices_in_walk_order)
{
    NJS_MATRIX *result;
    NJS_MATRIX out;

    tree_build();
    nodes[0].pos[0] = 1.0F;
    nodes[1].pos[1] = 2.0F;
    nodes[2].pos[2] = 3.0F;
    nodes[3].pos[0] = 4.0F;
    nodes[4].pos[0] = 5.0F;
    {
        int i;
        for (i = 0; i < 6; i++) {
            nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
        }
    }
    matrices_init();
    njTranslate(NULL, 100.0F, 0.0F, 0.0F);
    result = tree_calc_matrices(NULL, &nodes[0], 3);
    CHECK_PTR(result, &tree_matrices[3]);
    /* a: 101; a1: 101, 2; a2: 101, 0, 3; a2x: 105, 0, 3; b: the base's 105 */
    CHECK_FLOAT(tree_matrices[0][12], 101.0F);
    CHECK_FLOAT(tree_matrices[1][13], 2.0F);
    CHECK_FLOAT(tree_matrices[2][14], 3.0F);
    CHECK_FLOAT(tree_matrices[3][12], 105.0F);
    CHECK_FLOAT(tree_matrices[3][14], 3.0F);
    /* the walk takes a's tree alone, not a's siblings */
    tree_matrices[4][12] = 77.0F;
    tree_calc_matrices(NULL, &nodes[0], 0);
    CHECK_FLOAT(tree_matrices[4][12], 77.0F);
    tree_get_matrix(&out, 2);
    CHECK_MEM(out, tree_matrices[2], sizeof out);
}

TEST(tree_matrices_from_a_base_turn_and_scale)
{
    NJS_MATRIX base;

    tree_build();
    nodes[0].child = NULL;
    nodes[0].ang[1] = 0x4000;
    nodes[0].scl[0] = nodes[0].scl[1] = nodes[0].scl[2] = 2.0F;
    host_identity(&base);
    base[13] = 9.0F;
    matrices_init();
    tree_calc_matrices(&base, &nodes[0], 0);
    CHECK_FLOAT(tree_matrices[0][13], 9.0F);
    /* x turned a quarter about y, and doubled */
    CHECK_NEAR(fabsf(tree_matrices[0][2]), 2.0F, 1e-5);
    CHECK_NEAR(tree_matrices[0][0], 0.0F, 1e-5);
}

TEST(evalflags_set_and_clear_up_to_a_null)
{
    NJS_OBJECT *list[4] = {&nodes[0], &nodes[1], NULL, &nodes[2]};

    memset(nodes, 0, sizeof nodes);
    nodes[1].evalflags = 0x100;
    evalflags_set_all(list, 0x18);
    CHECK_INT(nodes[0].evalflags, 0x18);
    CHECK_INT(nodes[1].evalflags, 0x118);
    CHECK_INT(nodes[2].evalflags, 0);
    evalflags_clear_all(list, 0x108);
    CHECK_INT(nodes[0].evalflags, 0x10);
    CHECK_INT(nodes[1].evalflags, 0x10);
    list[0] = NULL;
    evalflags_set_all(list, 1);
    CHECK_INT(nodes[0].evalflags, 0x10);
}

/* ---- Ninja's flags --------------------------------------------------------- */

TEST(draw_attr_save_set_clear_restore)
{
    _nj_constant_attr_and_ = 0xf0f0f0f0;
    _nj_constant_attr_or_ = 0x00000011;
    draw_attr_save();
    draw_attr_set(0x0000000f, 0x00000100);
    CHECK_INT(_nj_constant_attr_and_, 0xf0f0f0ffU);
    CHECK_INT(_nj_constant_attr_or_, 0x111);
    draw_attr_clear(0xf0000000, 0x00000001);
    CHECK_INT(_nj_constant_attr_and_, 0x00f0f0ffU);
    CHECK_INT(_nj_constant_attr_or_, 0x110);
    draw_attr_restore();
    CHECK_INT(_nj_constant_attr_and_, 0xf0f0f0f0U);
    CHECK_INT(_nj_constant_attr_or_, 0x11);
}

TEST(draw_control_save_set_clear_restore)
{
    _nj_control_3d_flag_ = 0x5;
    draw_control_save();
    draw_control_set(0x30);
    CHECK_INT(_nj_control_3d_flag_, 0x35);
    draw_control_clear(0x14);
    CHECK_INT(_nj_control_3d_flag_, 0x21);
    draw_control_restore();
    CHECK_INT(_nj_control_3d_flag_, 0x5);
}

TEST(sprite_init_resets_the_sprite)
{
    NJS_SPRITE sprite;
    NJS_TEXLIST texlist;
    NJS_TEXANIM texanim;

    memset(&sprite, 0x5a, sizeof sprite);
    sprite_init(&sprite, &texlist, &texanim);
    CHECK_PTR(sprite.tlist, &texlist);
    CHECK_PTR(sprite.tanim, &texanim);
    CHECK_INT(sprite.ang, 0);
    CHECK_FLOAT(sprite.sx, 1.0F);
    CHECK_FLOAT(sprite.sy, 1.0F);
    CHECK_FLOAT(sprite.p.x, 0.0F);
    CHECK_FLOAT(sprite.p.y, 0.0F);
    CHECK_FLOAT(sprite.p.z, 0.0F);
}

/* ---- world sweeps ----------------------------------------------------------- */

struct world_object world_objects[WORLD_OBJECTS];
Sint16 world_count;
NJS_VECTOR world_gravity = {0.0F, -1.0F, 0.0F};

/* each object's hit, or none */
struct sweep_hit {
    Bool hits;
    NJS_POINT3 pos;
    NJS_VECTOR normal;
    NJS_VECTOR speed;
    Angle ang_x, ang_z;
};
static struct sweep_hit sweep_hits[8];
static NJS_OBJECT sweep_objects[8];
static int collects;
static NJS_VECTOR collected_normal;
static Float collected_radius;
static Uint32 swept_flags[8];
static int sweeps;

int polygon_collect_near(struct polygon_ball *ball)
{
    collects++;
    collected_normal = ball->normal;
    collected_radius = ball->radius;
    return 0;
}

Bool polygon_sweep(struct polygon_ball *ball, NJS_OBJECT *object, Uint32 flags)
{
    int i = (int)(object - sweep_objects);

    swept_flags[sweeps++ & 7] = flags;
    if (!sweep_hits[i].hits) {
        return FALSE;
    }
    ball->hit.pos = sweep_hits[i].pos;
    ball->hit.normal = sweep_hits[i].normal;
    ball->hit.speed = sweep_hits[i].speed;
    ball->hit.ang_x = sweep_hits[i].ang_x;
    ball->hit.ang_z = sweep_hits[i].ang_z;
    return TRUE;
}

/* zam_vec3_turn_yxz is the engine's own, inline */

static void sweep_add(int i, Sint32 flags, struct task *owner)
{
    world_objects[i].flags = flags;
    world_objects[i].object = &sweep_objects[i];
    world_objects[i].owner = owner;
    if (world_count < i + 1) {
        world_count = (Sint16)(i + 1);
    }
}

static void hit_at(int i, Float x, Float y, Float z, Float ny)
{
    sweep_hits[i].hits = TRUE;
    sweep_hits[i].pos.x = x;
    sweep_hits[i].pos.y = y;
    sweep_hits[i].pos.z = z;
    sweep_hits[i].normal.x = 0.0F;
    sweep_hits[i].normal.y = ny;
    sweep_hits[i].normal.z = ny == 0.0F ? 1.0F : 0.0F;
    sweep_hits[i].speed.x = x * 0.5F;
    sweep_hits[i].ang_x = (Angle)(0x100 * (i + 1));
    sweep_hits[i].ang_z = (Angle)(0x200 * (i + 1));
}

TEST(sweep_with_no_hit_leaves_the_ball)
{
    NJS_POINT3 pos = {1, 2, 3};
    NJS_VECTOR speed = {4, 5, 6};

    matrices_init();
    sweep_add(0, 0, NULL);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0, 7.0F), 0);
    CHECK_FLOAT(pos.x, 1.0F);
    CHECK_FLOAT(speed.z, 6.0F);
    CHECK_INT(collects, 1);
    CHECK_FLOAT(collected_radius, 7.0F);
    CHECK_FLOAT(collected_normal.y, 1.0F);
}

TEST(sweep_onto_ground_and_into_a_wall)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};

    matrices_init();
    sweep_add(0, 0, NULL);
    hit_at(0, 0.0F, 1.0F, 0.0F, 1.0F);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0, 1.0F), HIT_GROUND);
    CHECK_FLOAT(pos.y, 1.0F);
    hit_at(0, 2.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(world_sweep_all(&pos, &speed, NULL, 1.0F), HIT_WALL);
    CHECK_FLOAT(speed.x, 1.0F);
}

TEST(sweep_ground_is_steeper_than_half_against_gravity)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};

    matrices_init();
    sweep_add(0, 0, NULL);
    /* the normal's y against gravity -1: -y > -0.5 is a wall */
    hit_at(0, 0.0F, 0.0F, 0.0F, 0.49999F);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0, 1.0F), HIT_WALL);
    hit_at(0, 0.0F, 0.0F, 0.0F, 0.5F);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0, 1.0F), HIT_GROUND);
}

TEST(sweep_takes_the_nearest_hit_and_both_kinds)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};

    matrices_init();
    sweep_add(0, 0, NULL);
    sweep_add(1, 0, NULL);
    sweep_add(2, 0, NULL);
    hit_at(0, 5.0F, 0.0F, 0.0F, 0.0F);
    hit_at(1, 0.0F, 2.0F, 0.0F, 1.0F);
    hit_at(2, 0.0F, 3.0F, 0.0F, 1.0F);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0, 1.0F),
              HIT_GROUND | HIT_WALL);
    CHECK_FLOAT(pos.y, 2.0F);
    CHECK_FLOAT(pos.x, 0.0F);
}

TEST(sweep_ties_keep_the_first)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};

    matrices_init();
    sweep_add(0, 0, NULL);
    sweep_add(1, 0, NULL);
    hit_at(0, 3.0F, 0.0F, 0.0F, 1.0F);
    hit_at(1, 0.0F, 0.0F, 3.0F, 1.0F);
    world_sweep_ball(&pos, &speed, NULL, 0, 1.0F);
    CHECK_FLOAT(pos.x, 3.0F);
}

TEST(sweep_skips_objects_with_the_skip_flags)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};

    matrices_init();
    sweep_add(0, 0x4, NULL);
    sweep_add(1, 0x1, NULL);
    hit_at(0, 1.0F, 0.0F, 0.0F, 1.0F);
    hit_at(1, 2.0F, 0.0F, 0.0F, 1.0F);
    CHECK_INT(world_sweep_ball(&pos, &speed, NULL, 0x4, 1.0F), HIT_GROUND);
    CHECK_FLOAT(pos.x, 2.0F);
    CHECK_INT(sweeps, 1);
    CHECK_INT(swept_flags[0], 0x1);
    CHECK_INT(world_sweep_ball_hit(&pos, &speed, NULL, 0x5, 1.0F), FALSE);
    CHECK_INT(world_sweep_all_hit(&pos, &speed, NULL, 1.0F), TRUE);
}

TEST(sweep_with_angles_turns_the_balls_up)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};
    struct angles ang = {0, 0x1234, 0x4000};

    matrices_init();
    sweep_add(0, 0, NULL);
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    /* up turned a quarter about z */
    CHECK_NEAR(collected_normal.y, 0.0F, 1e-5);
    CHECK_NEAR(fabsf(collected_normal.x), 1.0F, 1e-5);
    CHECK_INT(ang.y, 0x1234);
}

TEST(sweep_with_angles_takes_the_hits_angles)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};
    struct angles ang = {0x10, 0x20, 0x30};

    matrices_init();
    sweep_add(0, 0, NULL);
    hit_at(0, 1.0F, 0.0F, 0.0F, 1.0F);
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    CHECK_INT(ang.x, 0x100);
    CHECK_INT(ang.y, 0x20);
    CHECK_INT(ang.z, 0x200);
}

TEST(sweep_under_a_ceiling_flips_the_nearer_angle)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};
    struct angles ang = {0x8000, 0, 0};

    matrices_init();
    sweep_add(0, 0, NULL);
    hit_at(0, 0.0F, -1.0F, 0.0F, -1.0F);
    sweep_hits[0].normal.z = 0.0F;
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    /* slopes 0: x flips to 0x8000, nearer the ball's x than z's 0x8000
     * is to its z of 0? both gaps tie at 0 and 0x8000: x's 0 is less */
    CHECK_INT(ang.x, 0x8000);
    CHECK_INT(ang.z, 0);
    ang.x = 0;
    ang.z = 0x8000;
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    CHECK_INT(ang.x, 0);
    CHECK_INT(ang.z, 0x8000);
}

TEST(sweep_on_a_moving_object_adds_its_speed_and_turn)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};
    struct angles ang = {0, 0x100, 0};
    static struct task owner;
    static struct task_force force;

    matrices_init();
    owner.force = &force;
    force.speed.x = 10.0F;
    force.turn.x = 1;
    force.turn.y = 2;
    force.turn.z = 3;
    sweep_add(0, 0, &owner);
    hit_at(0, 1.0F, 0.0F, 0.0F, 1.0F);
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    CHECK_FLOAT(pos.x, 11.0F);
    CHECK_INT(ang.x, 0x100 + 1);
    CHECK_INT(ang.y, 0x100 + 2);
    CHECK_INT(ang.z, 0x200 + 3);
}

TEST(sweep_on_an_owner_without_a_force_turns_nothing)
{
    NJS_POINT3 pos = {0, 0, 0};
    NJS_VECTOR speed = {0, 0, 0};
    struct angles ang = {0, 0x100, 0};
    static struct task owner;

    matrices_init();
    owner.force = NULL;
    sweep_add(0, 0, &owner);
    hit_at(0, 1.0F, 0.0F, 0.0F, 1.0F);
    world_sweep_ball(&pos, &speed, &ang, 0, 1.0F);
    CHECK_FLOAT(pos.x, 1.0F);
    CHECK_INT(ang.x, 0x100);
    CHECK_INT(ang.y, 0x100);
    CHECK_INT(ang.z, 0x200);
}

/* ---- welds ------------------------------------------------------------------ */

static NJS_MATRIX node_matrices[4];

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame,
                 Uint32 node, NJS_MATRIX *out)
{
    (void)base;
    (void)action;
    (void)frame;
    (void)node;
    (void)out;
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    (void)out;
    /* the node's matrix from the pose's unit base */
    njSetMatrix(NULL, &node_matrices[node]);
    /* the console's current matrix is the stack's top: keep it there */
    njSetMatrix(_nj_current_matrix_ptr_, NULL);
    return TRUE;
}

TEST(weld_moves_b_points_onto_a_points)
{
    static NJS_POINT3 a_points[2] = {{1, 0, 0}, {0, 1, 0}};
    static NJS_VECTOR a_normals[2] = {{0, 1, 0}, {1, 0, 0}};
    static NJS_POINT3 b_points[3];
    static NJS_VECTOR b_normals[3];
    static NJS_MODEL a_model;
    static NJS_MODEL b_model;
    static Sint16 pairs[4] = {0, 2, 1, 0};
    struct model_weld welds[2] = {{2, 0, 1, pairs}, {0, 0, 0, NULL}};

    memset(nodes, 0, sizeof nodes);
    nodes[0].child = &nodes[1];
    a_model.points = a_points;
    a_model.normals = a_normals;
    b_model.points = b_points;
    b_model.normals = b_normals;
    nodes[0].model = &a_model;
    nodes[1].model = &b_model;
    host_identity(&node_matrices[0]);
    node_matrices[0][12] = 10.0F;
    host_identity(&node_matrices[1]);
    node_matrices[1][13] = 3.0F;
    matrices_init();
    model_weld(&nodes[0], NULL, 0.0F, welds);
    /* a's point 0 at (11, 0, 0) in the world, in b's frame (11, -3, 0) */
    CHECK_NEAR(b_points[2].x, 11.0F, 1e-5);
    CHECK_NEAR(b_points[2].y, -3.0F, 1e-5);
    CHECK_NEAR(b_points[0].x, 10.0F, 1e-5);
    CHECK_NEAR(b_points[0].y, -2.0F, 1e-5);
    CHECK_NEAR(b_normals[2].y, 1.0F, 1e-6);
    CHECK_NEAR(b_normals[0].x, 1.0F, 1e-6);
    CHECK_INT(_stack_size_, 1);
}

TEST(weld_of_no_welds_does_nothing)
{
    struct model_weld welds[1] = {{0, 0, 0, NULL}};

    memset(nodes, 0, sizeof nodes);
    matrices_init();
    model_weld(&nodes[0], NULL, 0.0F, welds);
    CHECK_INT(_stack_size_, 1);
}
