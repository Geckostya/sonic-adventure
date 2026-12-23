/* src/draw/screen.c: textures drawn flat on the screen. the fakes keep what
 * each call hands ninja. a texture's record sits below 4 GB, as texaddr
 * holds 32 bits of its address */
#include <stdarg.h>
#include <stdio.h>

#include "check.h"

#include "draw/screen.c"

#include "fakes/dreamcast_memory.h"

#define RECORDS 0x0c100000U
#define TEXTURES 3
#define DRAWS 8

struct drawn {
    NJS_TEXTURE_VTX corners[4];
    int index;
    int translucent;
};

static NJS_TEXNAME names[TEXTURES];
static NJS_TEXLIST texlist = {names, TEXTURES};
static NJS_TEXMEMLIST *records;
static struct drawn draws[DRAWS];
static int draw_count;
static NJS_POLYGON_VTX polygon[4];
static int polygons;
static int blends[8][2], blend_count;
static char printed[8][64];
static int prints;
static Int print_at[8];
static Int clamp;
static Uint16 print_size;
static Uint16 printed_size[8];

/* math.src's, whose C is the port's: each pair of channels as fractions of
 * 1 multiplied and rounded */
Uint32 color_multiply(Uint32 color, Uint32 by)
{
    Uint32 out = 0;
    int shift;

    for (shift = 0; shift < 32; shift += 8) {
        double product = (double)((color >> shift) & 0xff) *
                         (double)((by >> shift) & 0xff) / 255.0;

        out |= (Uint32)(product + 0.5) << shift;
    }
    return out;
}

void color_to_argb(Uint32 color, NJS_ARGB *argb)
{
    argb->a = (Float)(color >> 24);
    argb->r = (Float)((color >> 16) & 0xff);
    argb->g = (Float)((color >> 8) & 0xff);
    argb->b = (Float)(color & 0xff);
}

Uint32 color_from_argb(NJS_ARGB *argb)
{
    return ((Uint32)argb->a << 24) | ((Uint32)argb->r << 16) |
           ((Uint32)argb->g << 8) | (Uint32)argb->b;
}

/* no matrix here: a point's x and y as they are, 100 along x */
void point_calc_xy(NJS_MATRIX *matrix, NJS_POINT3 *point, Float *out)
{
    out[0] = point->x + 100.0F;
    out[1] = point->y;
}

void njGetTranslation(NJS_MATRIX *matrix, NJS_POINT3 *point)
{
    point->x = point->y = 0.0F;
    point->z = 4.0F;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    _nj_current_texlist = list;
    return 1;
}

void njDrawTexture(NJS_TEXTURE_VTX *corners, Int count, Int index, Int flag)
{
    CHECK_INT(count, 4);
    CHECK(draw_count < DRAWS);
    memcpy(draws[draw_count].corners, corners, sizeof draws[0].corners);
    draws[draw_count].index = index;
    draws[draw_count].translucent = flag;
    draw_count++;
}

void njDrawPolygon(NJS_POLYGON_VTX *corners, Int count, Int flag)
{
    CHECK_INT(count, 4);
    CHECK_INT(flag, TRUE);
    memcpy(polygon, corners, sizeof polygon);
    polygons++;
}

void njColorBlendingMode(Int target, Int mode)
{
    blends[blend_count & 7][0] = target;
    blends[blend_count++ & 7][1] = mode;
}

void njTextureClampMode(Int mode)
{
    clamp = mode;
}

void njPrintSize(Uint16 size)
{
    print_size = size;
}

void njPrint(Int loc, const char *format, ...)
{
    va_list args;

    CHECK(prints < 8);
    print_at[prints] = loc;
    printed_size[prints] = print_size;
    va_start(args, format);
    vsnprintf(printed[prints++], sizeof printed[0], format, args);
    va_end(args);
}

static void setup(void)
{
    int i;

    if (records == NULL) {
        records = (NJS_TEXMEMLIST *)dreamcast_map(RECORDS, 0x10000);
    }
    memset(records, 0, sizeof *records * TEXTURES);
    for (i = 0; i < TEXTURES; i++) {
        names[i].texaddr = (Uint32)(size_t)&records[i];
        records[i].globalIndex = 100 + i;
        records[i].texinfo.texsurface.nWidth = 32;
        records[i].texinfo.texsurface.nHeight = 64;
        records[i].texinfo.texsurface.PixelFormat = 0x08000000; /* RGB565 */
    }
    screen_box_textures[0].texaddr = names[0].texaddr;
    screen_box_textures[1].texaddr = names[1].texaddr;
    screen_box_texlist.textures = screen_box_textures;
    screen_box_texlist.nbTexture = 2;
    _nj_current_texlist = &texlist;
    draw_count = polygons = blend_count = prints = 0;
    clamp = -1;
    memset(screen_corners, 0xff, sizeof screen_corners);
    screen_cover_color = 0x12345678;
    screen_quad_init();
    CHECK_INT(screen_cover_color, 0);
}

/* every corner of the last draw holds z, and the whole texture, turned over
 * by flip's two bits */
static void check_depth_and_texture(Float z, int flip)
{
    const NJS_TEXTURE_VTX *c = draws[draw_count - 1].corners;
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(c[i].z, z);
        CHECK_FLOAT(c[i].u, (Float)((i >> 1) ^ (flip >> 1)));
        CHECK_FLOAT(c[i].v, (Float)((i & 1) ^ (flip & 1)));
    }
}

/* the last draw's edges */
static void check_edges(Float left, Float top, Float right, Float bottom)
{
    const NJS_TEXTURE_VTX *c = draws[draw_count - 1].corners;

    CHECK(draw_count > 0);
    CHECK_FLOAT(c[0].x, left);
    CHECK_FLOAT(c[0].y, top);
    CHECK_FLOAT(c[1].x, left);
    CHECK_FLOAT(c[1].y, bottom);
    CHECK_FLOAT(c[2].x, right);
    CHECK_FLOAT(c[2].y, top);
    CHECK_FLOAT(c[3].x, right);
    CHECK_FLOAT(c[3].y, bottom);
}

TEST(a_place_says_where_the_point_lies)
{
    /* left and top of a 32 by 64 texture placed at 100, 200 */
    static const Float edges[9][2] = {
        {100.0F, 200.0F}, {84.0F, 200.0F}, {68.0F, 200.0F},
        {100.0F, 168.0F}, {84.0F, 168.0F}, {68.0F, 168.0F},
        {100.0F, 136.0F}, {84.0F, 136.0F}, {68.0F, 136.0F},
    };
    int i;

    setup();
    for (i = 0; i < 9; i++) {
        Float left = edges[i][0], top = edges[i][1];

        draw_count = 0;
        screen_quad_draw(1 | (i << 24), 100.0F, 200.0F, 2.0F);
        check_edges(left, top, left + 32.0F, top + 64.0F);
        check_depth_and_texture(0.5F, 0);
        CHECK_INT(draws[0].index, 101);
        screen_quad_draw_sized(1 | (i << 24), 100.0F, 200.0F, 4.0F, 32.0F,
                               64.0F);
        check_edges(left, top, left + 32.0F, top + 64.0F);
        check_depth_and_texture(0.25F, 0);
        screen_quad_draw_scaled(1 | (i << 24), 100.0F, 200.0F, 8.0F, 1.0F,
                                1.0F);
        check_edges(left, top, left + 32.0F, top + 64.0F);
        check_depth_and_texture(0.125F, 0);
        CHECK_INT(draw_count, 3);
        /* twice as wide and a quarter as high, from the same point */
        left = 100.0F - ((100.0F - left) * 2.0F);
        top = 200.0F - ((200.0F - top) * 0.25F);
        screen_quad_draw_scaled(1 | (i << 24), 100.0F, 200.0F, 1.0F, 2.0F,
                                0.25F);
        check_edges(left, top, left + 64.0F, top + 16.0F);
    }
}

TEST(a_scale_and_a_size_stretch_from_the_place)
{
    setup();
    screen_quad_draw_scaled(QUAD_BOTTOM_RIGHT, 100.0F, 200.0F, 1.0F, 2.0F,
                            0.5F);
    check_edges(36.0F, 168.0F, 100.0F, 200.0F);
    screen_quad_draw_scaled(QUAD_CENTERED, 100.0F, 200.0F, 1.0F, 2.0F, 0.5F);
    check_edges(68.0F, 184.0F, 132.0F, 216.0F);
    screen_quad_draw_sized(QUAD_CENTERED, 100.0F, 200.0F, 1.0F, 5.0F, 3.0F);
    check_edges(97.5F, 198.5F, 102.5F, 201.5F);
}

TEST(an_odd_texture_loses_a_pixel_when_centered)
{
    setup();
    records[0].texinfo.texsurface.nWidth = 33;
    records[0].texinfo.texsurface.nHeight = 7;
    screen_quad_draw(QUAD_CENTERED, 0.0F, 0.0F, 1.0F);
    check_edges(-16.0F, -3.0F, 16.0F, 3.0F);
    screen_quad_draw(QUAD_TOP_LEFT, 0.0F, 0.0F, 1.0F);
    check_edges(0.0F, 0.0F, 33.0F, 7.0F);
    screen_quad_draw_scaled(QUAD_CENTERED, 0.0F, 0.0F, 1.0F, 2.0F, 2.0F);
    check_edges(-32.0F, -6.0F, 32.0F, 6.0F);
}

TEST(a_place_past_the_last_draws_nothing)
{
    setup();
    screen_quad_draw(0x09000000, 0.0F, 0.0F, 1.0F);
    screen_quad_draw_sized(0x0f000000, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
    screen_quad_draw_scaled(0x0a000000, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
    CHECK_INT(draw_count, 0);
}

TEST(flips_turn_the_texture_over)
{
    int flip;

    setup();
    for (flip = 0; flip < 4; flip++) {
        draw_count = 0;
        screen_quad_draw((int)((Uint32)flip << 30), 0.0F, 0.0F, 1.0F);
        check_depth_and_texture(1.0F, flip);
        /* with a place, and through each of the others */
        memset(screen_corners, 0xff, sizeof screen_corners);
        screen_quad_draw_sized((int)(((Uint32)flip << 30) | QUAD_CENTERED),
                               0.0F, 0.0F, 1.0F, 2.0F, 2.0F);
        check_edges(-1.0F, -1.0F, 1.0F, 1.0F);
        check_depth_and_texture(1.0F, flip);
        memset(screen_corners, 0xff, sizeof screen_corners);
        screen_quad_draw_scaled((int)(((Uint32)flip << 30) | QUAD_CENTERED),
                                0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        check_edges(-16.0F, -32.0F, 16.0F, 32.0F);
        check_depth_and_texture(1.0F, flip);
        memset(screen_corners, 0xff, sizeof screen_corners);
        screen_quad_draw((int)(((Uint32)flip << 30) | QUAD_CENTERED), 0.0F,
                         0.0F, 1.0F);
        check_edges(-16.0F, -32.0F, 16.0F, 32.0F);
        check_depth_and_texture(1.0F, flip);
    }
}

TEST(alpha_in_the_color_or_the_format_draws_translucent)
{
    static const struct {
        Uint32 format;
        Bool translucent;
    } formats[] = {
        {0x00000000, TRUE},  {0x08000000, FALSE}, {0x10000000, TRUE},
        {0x18000000, FALSE}, {0x20000000, FALSE},
    };
    int i;

    setup();
    for (i = 0; i < 5; i++) {
        records[0].texinfo.texsurface.PixelFormat = formats[i].format | 0xff;
        draw_count = 0;
        screen_quad_draw(0, 0.0F, 0.0F, 1.0F);
        screen_quad_draw_sized(0, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        screen_quad_draw_scaled(0, 0.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        screen_quad_draw_matrix(0, NULL);
        CHECK_INT(draws[0].translucent, formats[i].translucent);
        CHECK_INT(draws[1].translucent, formats[i].translucent);
        CHECK_INT(draws[2].translucent, formats[i].translucent);
        CHECK_INT(draws[3].translucent, formats[i].translucent);
    }
    records[0].texinfo.texsurface.PixelFormat = 0x08000000;
    draw_count = 0;
    screen_quad_color(0xfeffffff);
    screen_quad_draw(0, 0.0F, 0.0F, 1.0F);
    CHECK_INT(draws[0].translucent, TRUE);
    screen_quad_color(0xff000000);
    screen_quad_draw(0, 0.0F, 0.0F, 1.0F);
    CHECK_INT(draws[1].translucent, FALSE);
    screen_quad_color(0xffffffff);
    CHECK_INT(screen_translucent, FALSE);
    screen_quad_set_translucent(TRUE);
    screen_quad_draw(0, 0.0F, 0.0F, 1.0F);
    CHECK_INT(draws[2].translucent, TRUE);
}

TEST(colors_take_the_tint)
{
    Uint32 colors[4];

    setup();
    screen_quad_tint(0xff80ff00);
    CHECK_INT(screen_quad_get_tint(), 0xff80ff00);
    CHECK_INT(screen_quad_get_colors(colors), 0xff80ff00);
    CHECK_INT(colors[3], 0xff80ff00);
    screen_quad_colors(0xffffffff, 0xff0000ff, 0xffff0000, 0x80ffffff);
    CHECK_INT(screen_quad_get_colors(colors), 0xff80ff00);
    CHECK_INT(colors[1], 0xff000000);
    CHECK_INT(colors[2], 0xff800000);
    CHECK_INT(colors[3], 0x8080ff00);
    CHECK_INT(screen_quad_get_colors(NULL), 0xff80ff00); /* the first */
    CHECK_INT(screen_translucent, TRUE); /* one clear corner is enough */
    screen_quad_colors(0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
    CHECK_INT(screen_translucent, FALSE);
    CHECK_INT(screen_quad_get_colors(NULL), 0xff80ff00);
}

TEST(a_tint_multiplies_the_colors_already_set)
{
    setup();
    screen_quad_color(0xff808080);
    screen_quad_tint(0x80ffffff);
    CHECK_INT(screen_quad_get_colors(NULL), 0x80808080);
    CHECK_INT(screen_translucent, TRUE);
    screen_quad_tint(0xffffffff); /* which the next tint doesn't undo */
    CHECK_INT(screen_quad_get_colors(NULL), 0x80808080);
    screen_quad_init();
    CHECK_INT(screen_quad_get_colors(NULL), COLOR_WHITE);
    CHECK_INT(screen_translucent, FALSE);
}

TEST(a_matrix_places_each_corner)
{
    setup();
    screen_quad_draw_matrix(2, NULL);
    check_edges(100.0F, 0.0F, 132.0F, 64.0F);
    check_depth_and_texture(0.25F, 0);
    CHECK_INT(draws[0].index, 102);
}

TEST(a_picture_draws_each_part_in_its_place)
{
    static struct {
        Sint16 count;
        struct screen_part parts[3];
    } picture;

    setup();
    picture.count = 2;
    picture.parts[0].x = 5;
    picture.parts[1].texture = 1;
    picture.parts[1].y = -6;
    picture.parts[2].texture = 2;
    screen_parts_draw((const struct screen_parts *)&picture, 10.0F, 20.0F,
                      1.0F);
    CHECK_INT(draw_count, 2);
    CHECK_FLOAT(draws[0].corners[0].x, 15.0F);
    CHECK_FLOAT(draws[0].corners[0].y, 20.0F);
    CHECK_FLOAT(draws[1].corners[0].x, 10.0F);
    CHECK_FLOAT(draws[1].corners[0].y, 14.0F);
    CHECK_INT(draws[1].index, 101);
    picture.count = 0;
    screen_parts_draw((const struct screen_parts *)&picture, 0.0F, 0.0F, 1.0F);
    CHECK_INT(draw_count, 2);
}

TEST(sizes_and_indexes_of_a_texture)
{
    Uint32 width = 7, height = 7;

    setup();
    screen_texture_size(&texlist, 1, &width, &height);
    CHECK_INT(width, 32);
    CHECK_INT(height, 64);
    records[2].texinfo.texsurface.nWidth = 8;
    screen_texture_size(NULL, 2, &width, NULL);
    CHECK_INT(width, 8);
    screen_texture_size(NULL, 2, NULL, &height);
    CHECK_INT(height, 64);
    CHECK_INT(screen_texture_index(&texlist, 1), 101);
    CHECK_INT(screen_texture_index(NULL, 2), 102);
}

TEST(blends)
{
    setup();
    screen_blend_alpha();
    CHECK_INT(blends[0][0], NJD_SOURCE_COLOR);
    CHECK_INT(blends[0][1], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1][0], NJD_DESTINATION_COLOR);
    CHECK_INT(blends[1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
    screen_blend(3, 4);
    CHECK_INT(blends[2][1], 3);
    CHECK_INT(blends[3][1], 4);
}

TEST(a_color_mix_weighs_its_second_by_the_share)
{
    CHECK_INT(screen_color_mix(0, 0xff102030, 0x00000000, 0.0F), 0xff102030);
    CHECK_INT(screen_color_mix(0, 0xff102030, 0x01020304, 1.0F), 0x01020304);
    CHECK_INT(screen_color_mix(5, 0x80402000, 0x00000080, 0.5F), 0x40201040);
}

TEST(a_box_is_four_corners_two_sides_and_a_middle)
{
    int i;

    setup();
    records[0].texinfo.texsurface.nWidth = 16;
    records[0].texinfo.texsurface.nHeight = 16;
    screen_quad_colors(0xff000000, 0xff646464, 0, 0);
    screen_box_draw(10.0F, 20.0F, 1.0F, 100.0F, 64.0F);
    CHECK_INT(draw_count, 7);
    CHECK_PTR(_nj_current_texlist, &screen_box_texlist);
    CHECK_FLOAT(draws[0].corners[0].x, 10.0F);
    CHECK_FLOAT(draws[1].corners[3].x, 110.0F);
    CHECK_FLOAT(draws[2].corners[3].y, 84.0F);
    CHECK_FLOAT(draws[3].corners[0].x, 94.0F);
    CHECK_FLOAT(draws[3].corners[0].y, 68.0F);
    CHECK_FLOAT(draws[4].corners[0].y, 36.0F);
    CHECK_FLOAT(draws[4].corners[3].y, 68.0F);
    CHECK_FLOAT(draws[5].corners[0].x, 94.0F);
    CHECK_FLOAT(draws[6].corners[0].x, 26.0F);
    CHECK_FLOAT(draws[6].corners[3].x, 94.0F);
    CHECK_FLOAT(draws[6].corners[3].y, 84.0F);
    CHECK_INT(draws[0].index, 100);
    CHECK_INT(draws[1].index, 100);
    CHECK_INT(draws[2].index, 100);
    CHECK_INT(draws[3].index, 100);
    CHECK_INT(draws[4].index, 101);
    CHECK_INT(draws[5].index, 101);
    CHECK_INT(draws[6].index, 101);
    CHECK_INT(clamp, NJD_TEXTURECLAMP_CLAMP_UV);
    for (i = 0; i < 7; i++) {
        static const Float boxes[7][4] = {
            {10.0F, 20.0F, 26.0F, 36.0F}, {94.0F, 20.0F, 110.0F, 36.0F},
            {10.0F, 68.0F, 26.0F, 84.0F}, {94.0F, 68.0F, 110.0F, 84.0F},
            {10.0F, 36.0F, 26.0F, 68.0F}, {94.0F, 36.0F, 110.0F, 68.0F},
            {26.0F, 20.0F, 94.0F, 84.0F}};
        /* the corners' texture turned over to face outward */
        static const int flips[7] = {0, 2, 1, 3, 0, 0, 0};
        /* and the shades at their tops and bottoms */
        static const Uint32 shades[7][2] = {
            {0xff000000, 0xff191919}, {0xff000000, 0xff191919},
            {0xff4b4b4b, 0xff646464}, {0xff4b4b4b, 0xff646464},
            {0xff191919, 0xff4b4b4b}, {0xff191919, 0xff4b4b4b},
            {0xff000000, 0xff646464}};

        draw_count = i + 1;
        check_edges(boxes[i][0], boxes[i][1], boxes[i][2], boxes[i][3]);
        check_depth_and_texture(1.0F, flips[i]);
        CHECK_INT(draws[i].corners[0].col, shades[i][0]);
        CHECK_INT(draws[i].corners[1].col, shades[i][1]);
        CHECK_INT(draws[i].corners[2].col, shades[i][0]);
        CHECK_INT(draws[i].corners[3].col, shades[i][1]);
    }
    /* its color runs evenly from the top to the bottom */
    CHECK_INT(draws[0].corners[0].col, 0xff000000);
    CHECK_INT(draws[0].corners[1].col, 0xff191919);
    CHECK_INT(draws[4].corners[1].col, 0xff4b4b4b);
    CHECK_INT(draws[2].corners[1].col, 0xff646464);
    CHECK_INT(draws[6].corners[3].col, 0xff646464);
}

static void check_polygon(Float left, Float top, Float right, Float bottom,
                          Float z)
{
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(polygon[i].x, i >> 1 ? right : left);
        CHECK_FLOAT(polygon[i].y, i & 1 ? bottom : top);
        CHECK_FLOAT(polygon[i].z, z);
    }
}

TEST(a_band_fades_to_clear_rightward)
{
    setup();
    screen_band_draw(1.0F, 2.0F, 2.0F, 30.0F, 4.0F);
    CHECK_INT(polygons, 1);
    check_polygon(1.0F, 2.0F, 31.0F, 6.0F, 0.5F);
    CHECK_INT(blends[0][0], NJD_SOURCE_COLOR);
    CHECK_INT(blends[0][1], NJD_COLOR_BLENDING_SRCCOLOR);
    CHECK_INT(blends[1][0], NJD_DESTINATION_COLOR);
    CHECK_INT(blends[1][1], NJD_COLOR_BLENDING_INVDESTCOLOR);
    CHECK_INT(blends[2][1], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(polygon[0].col, 0xff007014);
    CHECK_INT(polygon[1].col, 0xff007014);
    CHECK_INT(polygon[2].col, 0x00007014);
    CHECK_INT(polygon[3].col, 0x00007014);
    CHECK_INT(blends[blend_count - 1][1], NJD_COLOR_BLENDING_INVSRCALPHA);
}

TEST(the_cover)
{
    setup();
    screen_cover_draw(1.0F);
    CHECK_INT(polygons, 0);
    screen_cover_set_color(0x00204060);
    screen_cover_show(TRUE);
    screen_cover_draw(1.0F);
    CHECK_INT(polygon[0].col, 0xff204060);
    check_polygon(0.0F, 0.0F, SCREEN_WIDTH, SCREEN_HEIGHT, 1.0F);
    CHECK_INT(polygon[1].col, 0xff204060);
    CHECK_INT(polygon[2].col, 0xff204060);
    CHECK_INT(polygon[3].col, 0xff204060);
    screen_cover_draw(0.5F);
    CHECK_INT(polygon[2].col, 0x7f204060);
    screen_cover_draw(9.0F); /* held at opaque */
    CHECK_INT(polygon[1].col, 0xff204060);
    screen_cover_draw(1.006F); /* 256, just past it */
    CHECK_INT(polygon[1].col, 0xff204060);
    screen_cover_show(FALSE);
    screen_cover_draw(1.0F);
    CHECK_INT(polygons, 4);
}

TEST(a_bitmap_draws_at_two_thirds)
{
    static NJS_TEXNAME name;
    struct bitmap bitmap = {0};
    int i;

    setup();
    screen_bitmap_draw(NULL, 1.0F);
    screen_bitmap_draw(&bitmap, 1.0F);
    bitmap.texlist.textures = &name;
    screen_bitmap_draw(&bitmap, 1.0F);
    CHECK_INT(draw_count, 0);
    bitmap.texlist.nbTexture = 1;
    bitmap.x = 10;
    bitmap.y = -20;
    bitmap.texture_width = 300;
    bitmap.texture_height = 150;
    bitmap.text_color.color = 0x80112233;
    bitmap.index = 77;
    screen_bitmap_draw(&bitmap, 4.0F);
    CHECK_INT(draw_count, 1);
    check_depth_and_texture(0.25F, 0);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(draws[0].corners[i].x, i >> 1 ? 210.0F : 10.0F, 0.01F);
        CHECK_NEAR(draws[0].corners[i].y, i & 1 ? 80.0F : -20.0F, 0.01F);
        CHECK_INT(draws[0].corners[i].col, 0x80112233);
    }
    CHECK_INT(draws[0].index, 77);
    CHECK_INT(draws[0].translucent, TRUE);
}

static struct task viewer;
static struct task_work viewer_work;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    memset(&viewer_work, 0xff, sizeof viewer_work);
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 0);
    memset(&viewer_work.vars, 0, sizeof viewer_work.vars);
    VARS(&viewer_work)->player = 9;
    viewer.work = &viewer_work;
    viewer.step = step;
    return &viewer;
}

TEST(the_viewer_pages_round_the_textures)
{
    struct screen_viewer_place place = {1, 16.0F, 8.0F};
    int i;

    setup();
    records[2].texinfo.texsurface.fSurfaceFlags = 0xabc;
    CHECK_PTR(screen_viewer_create(&texlist, &place), &viewer);
    viewer.step(&viewer);
    CHECK_INT(draws[0].index, 100);
    CHECK_STR(printed[0], "NO. 0");
    CHECK_STR(printed[1], "GINDEX : 00000064(100)");
    CHECK_STR(printed[2], "SIZE   : 32 x 64");
    CHECK_STR(printed[3], "FORMAT : RGB565");
    CHECK_INT(print_at[0], NJM_LOCATION(2, 9));
    CHECK_INT(printed_size[0], 8);
    CHECK_INT(printed_size[4], 8);
    CHECK_INT(print_size, 16);
    CHECK_INT(print_at[4], NJM_LOCATION(2, 13));
    prints = 0;
    pad_press_repeat[0] = PDD_DGT_KR; /* another player's pad */
    viewer.step(&viewer);
    CHECK_STR(printed[0], "NO. 0");
    pad_press_repeat[1] = PDD_DGT_KL;
    prints = 0;
    VARS(&viewer_work)->texture = 1; /* back to the first */
    viewer.step(&viewer);
    CHECK_STR(printed[0], "NO. 0");
    prints = 0;
    viewer.step(&viewer);
    CHECK_STR(printed[0], "NO. 2");
    CHECK_STR(printed[4], "SURFACE: 00000ABC");
    pad_press_repeat[1] = PDD_DGT_KR;
    for (i = 0; i < 4; i++) {
        prints = 0;
        viewer.step(&viewer);
    }
    CHECK_STR(printed[0], "NO. 0"); /* 2 wraps to 0, and round again */
    pad_press_repeat[0] = pad_press_repeat[1] = 0;
}

TEST(the_viewer_with_no_place_and_no_textures)
{
    setup();
    screen_viewer_create(NULL, NULL);
    CHECK_FLOAT(viewer_work.pos.x, 0.0F);
    CHECK_FLOAT(viewer_work.pos.y, 0.0F);
    CHECK_INT(VARS(&viewer_work)->player, 0);
    viewer.step(&viewer);
    CHECK_INT(draw_count, 0);
    CHECK_INT(prints, 0);
}

TEST(a_gray_palette_runs_down_from_white)
{
    setup();
    memset(draw_palettes, 0, sizeof draw_palettes);
    screen_palette_grays(1);
    CHECK_INT(draw_palettes[0][0], 0);
    CHECK_INT(draw_palettes[1][0], 0xffffffff);
    CHECK_INT(draw_palettes[2][0], 0); /* no entry past its last */
    screen_palettes_grays();
    CHECK_INT(draw_palettes[0][0], 0xffffffff);
    CHECK_INT(draw_palettes[0][2], 0xfffefefe);
    CHECK_INT(draw_palettes[DRAW_PALETTES - 1][(DRAW_PALETTE_ENTRIES - 1) * 2],
              0xff000000 + ((256 - DRAW_PALETTE_ENTRIES) * 0x010101));
}
