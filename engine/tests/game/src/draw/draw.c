/* src/draw/draw.c: the constant material, lines, and the highlight */
#include <string.h>

#include "check.h"

#include "draw/draw.c"

static NJS_ARGB color;
static int materials;
static NJS_POINT3 ends[2];
static NJS_COLOR colors[2];
static int character;
static Bool near_player;

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    color = *mat;
    materials++;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    CHECK_INT(p->num, 2);
    CHECK_PTR(p->tex, NULL);
    memcpy(ends, p->p, sizeof ends);
    memcpy(colors, p->col, sizeof colors);
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_FLOAT(radius, 20.0F);
    CHECK_FLOAT(pos->x, 7.0F);
    return near_player;
}

static void check_color(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(color.a, a);
    CHECK_FLOAT(color.r, r);
    CHECK_FLOAT(color.g, g);
    CHECK_FLOAT(color.b, b);
}

static void check_line(Uint32 from, Uint32 to)
{
    CHECK_FLOAT(ends[0].x, 1.0F);
    CHECK_FLOAT(ends[0].y, 2.0F);
    CHECK_FLOAT(ends[0].z, 3.0F);
    CHECK_FLOAT(ends[1].x, 4.0F);
    CHECK_FLOAT(ends[1].y, 5.0F);
    CHECK_FLOAT(ends[1].z, 6.0F);
    CHECK_INT(colors[0].color, from);
    CHECK_INT(colors[1].color, to);
}

TEST(a_material_takes_its_four_parts)
{
    draw_set_material(0.1F, 0.2F, 0.3F, 0.4F);
    check_color(0.1F, 0.2F, 0.3F, 0.4F);
}

TEST(a_line_fades_from_white_to_blue_gray)
{
    NJS_POINT3 from = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 to = {4.0F, 5.0F, 6.0F};

    draw_line(1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F);
    check_line(0xffffffff, 0xff8888bb);
    memset(ends, 0, sizeof ends);
    memset(colors, 0, sizeof colors);
    draw_line_v(&from, &to);
    check_line(0xffffffff, 0xff8888bb);
}

TEST(a_line_takes_its_ends_colors)
{
    NJS_COLOR first, second;

    first.color = 0x12345678;
    second.color = 0x9abcdef0;
    draw_line_colored(1.0F, 2.0F, 3.0F, &first, 4.0F, 5.0F, 6.0F, &second);
    check_line(0x12345678, 0x9abcdef0);
}

TEST(only_its_characters_see_a_highlight)
{
    struct task_work work = {0};

    work.pos.x = 7.0F;
    character = CHARACTER_BIG;
    near_player = TRUE;
    draw_highlight_near(&work, 1 << CHARACTER_BIG);
    check_color(0.0F, 0.5F, 0.5F, 0.5F);
    near_player = FALSE;
    draw_highlight_near(&work, ALL_CHARACTERS);
    check_color(0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(materials, 2);
    /* for another character, the material is left as it was */
    draw_highlight_near(&work, ALL_CHARACTERS & ~(1 << CHARACTER_BIG));
    CHECK_INT(materials, 2);
}
