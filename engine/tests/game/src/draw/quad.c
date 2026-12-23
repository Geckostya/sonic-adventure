/* src/draw/quad.c: a turned, flipped and colored part of a texture */
#include "check.h"

#include "draw/quad.c"

#include "fakes/dreamcast_memory.h"

static NJS_TEXNAME names[2];
static NJS_TEXLIST texlist = {names, 2};
static NJS_TEXTURE_VTX drawn[4];
static int draws, drawn_index, drawn_alpha;

void njDrawTexture(NJS_TEXTURE_VTX *corners, Int count, Int index, Int flag)
{
    CHECK_INT(count, 4);
    memcpy(drawn, corners, sizeof drawn);
    drawn_index = index;
    drawn_alpha = flag;
    draws++;
}

static struct quad setup(void)
{
    /* below 4 GB, as texaddr holds 32 bits of its address */
    static NJS_TEXMEMLIST *records;
    struct quad quad = {0};

    if (records == NULL) {
        records = (NJS_TEXMEMLIST *)dreamcast_map(0x0c100000U, 0x10000);
    }
    names[1].texaddr = (Uint32)(size_t)&records[1];
    records[1].globalIndex = 55;
    draws = 0;
    quad.texlist = &texlist;
    quad.texture = 1;
    quad.uv[1].x = quad.uv[1].y = 1.0F;
    quad.size[0] = 20.0F;
    quad.size[1] = 40.0F;
    quad.pos[0] = 100.0F;
    quad.pos[1] = 200.0F;
    quad.depth = -2.0F;
    return quad;
}

static void check_corner(int corner, Float x, Float y)
{
    CHECK_NEAR(drawn[corner].x, x, 0.001F);
    CHECK_NEAR(drawn[corner].y, y, 0.001F);
}

TEST(null_draws_nothing)
{
    setup();
    quad_draw(NULL);
    CHECK_INT(draws, 0);
}

TEST(a_plain_quad)
{
    struct quad quad = setup();
    int i;

    quad.colors[0] = 0x12345678; /* unread without NJD_SPRITE_COLOR */
    quad_draw(&quad);
    CHECK_INT(draws, 1);
    CHECK_INT(drawn_index, 55);
    CHECK_INT(drawn_alpha, FALSE);
    check_corner(0, 100.0F, 200.0F);
    check_corner(1, 100.0F, 240.0F);
    check_corner(2, 120.0F, 200.0F);
    check_corner(3, 120.0F, 240.0F);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(drawn[i].u, (Float)(i >> 1));
        CHECK_FLOAT(drawn[i].v, (Float)(i & 1));
        CHECK_INT(drawn[i].col, 0xffffffff);
        CHECK_FLOAT(drawn[i].z, 0.5F);
    }
}

TEST(it_turns_round_its_center)
{
    struct quad quad = setup();

    quad.center[0] = 0.5F;
    quad.center[1] = 0.25F;
    quad_draw(&quad);
    check_corner(0, 90.0F, 190.0F);
    check_corner(3, 110.0F, 230.0F);
    quad.ang = 0x4000;
    quad_draw(&quad); /* no NJD_SPRITE_ANGLE, no turn */
    check_corner(0, 90.0F, 190.0F);
    quad.flags = NJD_SPRITE_ANGLE;
    quad_draw(&quad);
    check_corner(0, 110.0F, 190.0F);
    check_corner(1, 70.0F, 190.0F);
    check_corner(2, 110.0F, 210.0F);
    check_corner(3, 70.0F, 210.0F);
}

TEST(flips_and_colors)
{
    struct quad quad = setup();
    int i;

    quad.uv[0].x = 0.25F;
    quad.uv[0].y = 0.5F;
    quad.flags = NJD_SPRITE_HFLIP;
    quad_draw(&quad);
    CHECK_FLOAT(drawn[0].u, 1.0F);
    CHECK_FLOAT(drawn[2].u, 0.25F);
    CHECK_FLOAT(drawn[0].v, 0.5F);
    quad.flags = NJD_SPRITE_VFLIP | NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA;
    for (i = 0; i < 4; i++) {
        quad.colors[i] = 0x100 + i;
    }
    quad_draw(&quad);
    CHECK_FLOAT(drawn[0].u, 0.25F);
    CHECK_FLOAT(drawn[0].v, 1.0F);
    CHECK_FLOAT(drawn[1].v, 0.5F);
    for (i = 0; i < 4; i++) {
        CHECK_INT(drawn[i].col, 0x100 + i);
    }
    CHECK_INT(drawn_alpha, TRUE);
}

TEST(uv_and_depth_are_clamped)
{
    static const Float depths[][2] = {
        {-1.0F, 1.0F},
        {-0.5F, 1.0F},
        {5.0F, 1.0F},
        {0.0F, 1.0F},
        {-4.0F, 0.25F},
        {-65535.0F, 1.0F / 65535.0F},
        {-1e6F, 1.0F / 65535.0F},
    };
    struct quad quad = setup();
    int i;

    quad.uv[0].x = -1.0F;
    quad.uv[0].y = 2.0F;
    quad.uv[1].x = 1.5F;
    quad.uv[1].y = -0.5F;
    quad_draw(&quad);
    CHECK_FLOAT(drawn[0].u, 0.0F);
    CHECK_FLOAT(drawn[0].v, 1.0F);
    CHECK_FLOAT(drawn[3].u, 1.0F);
    CHECK_FLOAT(drawn[3].v, 0.0F);
    for (i = 0; i < 7; i++) {
        quad.depth = depths[i][0];
        quad_draw(&quad);
        CHECK_FLOAT(drawn[3].z, depths[i][1]);
    }
}

TEST(any_angle_and_any_part)
{
    struct quad quad = setup();
    Float sine = njSin(0x1500);
    Float cosine = njCos(0x1500);
    int i;

    for (i = 0; i < 2; i++) { /* the second draw keeps nothing of the first */
        quad.uv[0].x = 0.125F + ((Float)i * 0.0625F);
        quad.uv[0].y = 0.25F + ((Float)i * 0.0625F);
        quad.uv[1].x = 0.5F + ((Float)i * 0.0625F);
        quad.uv[1].y = 0.75F + ((Float)i * 0.0625F);
        quad.center[0] = 0.25F;
        quad.center[1] = 0.75F;
        quad.flags = NJD_SPRITE_ANGLE;
        quad.ang = 0x1500;
        quad_draw(&quad);
        check_corner(0, 100.0F + (cosine * -5.0F) - (sine * -30.0F),
                     200.0F + (sine * -5.0F) + (cosine * -30.0F));
        check_corner(1, 100.0F + (cosine * -5.0F) - (sine * 10.0F),
                     200.0F + (sine * -5.0F) + (cosine * 10.0F));
        check_corner(2, 100.0F + (cosine * 15.0F) - (sine * -30.0F),
                     200.0F + (sine * 15.0F) + (cosine * -30.0F));
        check_corner(3, 100.0F + (cosine * 15.0F) - (sine * 10.0F),
                     200.0F + (sine * 15.0F) + (cosine * 10.0F));
        CHECK_FLOAT(drawn[0].u, quad.uv[0].x);
        CHECK_FLOAT(drawn[1].u, quad.uv[0].x);
        CHECK_FLOAT(drawn[2].u, quad.uv[1].x);
        CHECK_FLOAT(drawn[3].u, quad.uv[1].x);
        CHECK_FLOAT(drawn[0].v, quad.uv[0].y);
        CHECK_FLOAT(drawn[1].v, quad.uv[1].y);
        CHECK_FLOAT(drawn[2].v, quad.uv[0].y);
        CHECK_FLOAT(drawn[3].v, quad.uv[1].y);
    }
}
