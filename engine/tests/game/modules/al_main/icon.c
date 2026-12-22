/* modules/al_main/icon.c: the ball over a Chao's head, and the symbols that
 * spring up from it */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/icon.c"
#undef rand

#include "pet.h"

static struct chao_icon *const icon = &pet.icon;
static Uint32 texture, textures[2];
static Uint32 color;
static NJS_POINT3 corners[2];

Sint32 njSetTextureNum(Uint32 n)
{
    texture = n;
    return 1;
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int count, Uint32 attr)
{
    CHECK_INT(count, 4);
    CHECK_INT(p->num, 4);
    CHECK_INT(attr, ICON_ATTR);
    if (draws < 2) {
        textures[draws] = texture;
        corners[0] = p->p[0];
        corners[1] = p->p[2];
    }
    color = p->col[3].color;
    CHECK_INT(p->col[0].color, color);
    CHECK_INT(p->tex[0].tex.u | p->tex[0].tex.v, 0);
    CHECK_INT(p->tex[2].tex.u & p->tex[2].tex.v, 255);
    CHECK_INT(p->tex[1].tex.v & p->tex[3].tex.u, 255);
    note_draw(p);
}

static void begin(int kind)
{
    pet_begin();
    memset(icon, 0, sizeof *icon);
    memset(&pet_record, 0, sizeof pet_record);
    icon->kind = kind;
    icon->symbol.frames = icon->ball.frames = 11;
    pet.scale = 1.0F;
    draws = 0;
}

static void steps(int count)
{
    while (count--) {
        draws = 0;
        alife_icon_step(PET, &pet);
    }
}

TEST(clear_leaves_the_ball)
{
    begin(ICON_HURT);
    icon->symbol.state = 2;
    alife_icon_clear(PET, &pet);
    CHECK_INT(icon->kind, ICON_BALL);
    CHECK_INT(icon->unk_06, 0xffff);
    CHECK_INT(icon->symbol.state, 2);
}

TEST(a_ball_pulses)
{
    begin(ICON_BALL);
    steps(1);
    CHECK_INT(textures[0], TEX_BALL);
    CHECK_INT(textures[1], TEX_NONE);
    CHECK_FLOAT(icon->ball.size.x, 1.0F);
    CHECK_VEC(icon->symbol.pos, 0.0F, 2.5F, 0.0F, 0.0F);
    CHECK_FLOAT(icon->symbol.size.y, 3.5F);
    icon->phase = 0x4000;
    steps(1);
    CHECK_NEAR(icon->ball.size.x, 1.15F, 1e-5F);
    CHECK_NEAR(icon->ball.size.y, 0.85F, 1e-5F);
    CHECK_INT(icon->phase, 0x4c00);
    CHECK_INT(icon->symbol.frames, 13);
    CHECK_INT(icon->ball.frames, 13);
}

/* how each symbol springs up, and what it settles at. hurt's height feels
 * two springs, one toward 0.5 in x, which stays at 0 */
static const struct {
    int kind, texture;
    Float x, z, wide, tall, high; /* as it starts, and as it settles */
    Float ball; /* the ball's width under it */
    Float ball_tall;
    int away; /* the steps it takes to go */
} symbols[] = {
    {ICON_GLAD_1, 2, 0.0F, 0.01F, 3.0F, 3.0F, 2.2F, 1.0F, 1.0F, 6},
    {ICON_GLAD, 2, 0.0F, 0.01F, 3.0F, 3.0F, 2.2F, 1.0F, 1.0F, 6},
    {ICON_GLAD_3, 2, 0.0F, 0.01F, 3.0F, 3.0F, 2.2F, 1.0F, 1.0F, 6},
    {ICON_SYMBOL_3, 3, 0.0F, 0.01F, 3.5F, 3.5F, 2.5F, 1.0F, 1.0F, 7},
    {ICON_SYMBOL_4, 4, -0.2F, 0.01F, 3.5F, 3.5F, 1.8F, 1.5F, 1.05F, 8},
    {ICON_SYMBOL_5, 5, 0.0F, -0.01F, 3.3F, 3.1F, 1.0F, 1.0F, 1.0F, 8},
    {ICON_HURT, 6, 0.0F, -0.01F, 3.8F, 3.8F, -1.0F, 1.0F, 1.0F, 10},
};

TEST(each_symbol_springs_up_and_goes)
{
    int i;

    for (i = 0; i < 7; i++) {
        Float start;

        begin(symbols[i].kind);
        icon->timer = 1000;
        steps(1);
        CHECK_INT(textures[0], TEX_BALL);
        CHECK_INT(textures[1], symbols[i].texture);
        CHECK_INT(icon->symbol.state, SYMBOL_WAITING);
        CHECK_VEC(icon->symbol.pos, symbols[i].x, 0.0F, symbols[i].z, 0.0F);
        start = icon->symbol.size.x;
        CHECK_FLOAT(start, i < 5 ? 0.5F : 0.0F);
        CHECK_FLOAT(icon->symbol.size.y, i < 5 ? 0.2F : 0.0F);
        steps(1);
        CHECK_INT(icon->symbol.state, SYMBOL_UP);
        CHECK_NEAR(icon->ball.size.x, 0.95F, 1e-6F);
        CHECK_NEAR(icon->ball.size.y, 1.05F, 1e-6F);
        steps(1);
        CHECK(icon->symbol.size.x > start);
        CHECK(icon->symbol.pos.y > 0.0F);
        steps(7);
        CHECK_INT(icon->ball.state, BALL_SQUASH);
        steps(1);
        CHECK_INT(icon->ball.state, BALL_SPRING);
        CHECK(icon->ball.size.x < 0.5F);
        steps(991);
        CHECK_INT(icon->symbol.state, SYMBOL_UP);
        CHECK_NEAR(icon->symbol.size.x, symbols[i].wide, 1e-3F);
        CHECK_NEAR(icon->symbol.size.y, symbols[i].tall, 1e-3F);
        if (symbols[i].high >= 0.0F) {
            CHECK_NEAR(icon->symbol.pos.y, symbols[i].high, 1e-3F);
            CHECK_FLOAT(icon->symbol.pos.x, symbols[i].x);
        }
        CHECK_NEAR(icon->ball.size.x, symbols[i].ball, 1e-3F);
        CHECK_NEAR(icon->ball.size.y, symbols[i].ball_tall, 1e-3F);
        steps(1); /* the timer runs out */
        CHECK_INT(icon->symbol.state, SYMBOL_AWAY);
        steps(symbols[i].away - 1);
        CHECK_INT(icon->kind, symbols[i].kind);
        steps(1);
        CHECK_INT(icon->kind, ICON_BALL);
        CHECK_INT(icon->symbol.state | icon->timer, 0);
        CHECK_INT(icon->ball.state, BALL_SQUASH); /* started anew */
        CHECK(icon->symbol.size.x >= 0.0F && icon->symbol.size.y >= 0.0F);
    }
}

/* its spring on x adds to its height, whose pull grows with x's 0.5 */
TEST(a_hurt_symbol_s_x_spring_lifts_it)
{
    begin(ICON_HURT);
    icon->timer = 1000;
    steps(900);
    CHECK_FLOAT(icon->symbol.pos.x, 0.0F);
    CHECK(fabsf(icon->symbol.pos.y - 2.2F) > 0.1F);
}

TEST(a_symbol_waits_eleven_frames_of_65536)
{
    begin(ICON_GLAD);
    icon->timer = 5;
    icon->symbol.frames = 0;
    steps(11);
    CHECK_INT(icon->symbol.state, SYMBOL_WAITING);
    steps(1);
    CHECK_INT(icon->symbol.state, SYMBOL_UP);
}

TEST(a_kind_to_hold_stands_still)
{
    int kind;

    for (kind = ICON_HOLD; kind <= ICON_HOLD_2; kind++) {
        begin(kind);
        icon->ball.size.x = 0.7F;
        steps(20);
        CHECK_INT(draws, 2);
        CHECK_FLOAT(icon->ball.size.x, 0.7F);
        CHECK_INT(icon->ball.state | icon->symbol.state, 0);
        CHECK_INT(icon->ball.frames, 31);
    }
}

TEST(both_parts_draw_from_its_place_and_scale)
{
    begin(ICON_HOLD);
    place(&icon->pos, 5.0F, 6.0F, 7.0F);
    place(&icon->ball.pos, 1.0F, 2.0F, 3.0F);
    place(&icon->ball.size, 0.5F, 4.0F, 9.0F);
    place(&icon->symbol.pos, -1.0F, -2.0F, 0.0F);
    place(&icon->symbol.size, 3.0F, 6.0F, 9.0F);
    icon->ball.texture = 1;
    icon->symbol.texture = 6;
    pet.scale = 2.0F;
    alife_icon_draw(PET, &pet);
    CHECK_INT(draws, 2);
    CHECK_VEC(drawn[0].at, 7.0F, 2.0F, 13.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].y, 0.0F, -8.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[1].at, 3.0F, 10.0F, 7.0F, 1e-5F);
    CHECK_VEC(drawn[1].x, 6.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_INT(textures[1], 6);
    CHECK_VEC(corners[0], -0.5F, 0.5F, -0.4F, 0.0F);
    CHECK_VEC(corners[1], 0.5F, -0.5F, -0.4F, 0.0F);
    CHECK_INT(icon->ball.frames, 12);
    CHECK_POPPED();
}

TEST(its_color_is_its_own_by_its_type_s_tint)
{
    begin(ICON_HOLD);
    pet_record.type = CHAO_RUN;
    icon_tints[CHAO_RUN].r = 255;
    icon_tints[CHAO_RUN].g = 128;
    icon_tints[CHAO_RUN].b = 0;
    icon->red = 200;
    icon->green = 100;
    icon->blue = 50;
    alife_icon_draw(PET, &pet);
    CHECK_INT(color, 0xff000000U | 200 << 16 | 50 << 8);
}

TEST(a_chaos_chao_s_is_a_ring_of_light)
{
    begin(ICON_BALL);
    pet_record.type = CHAO_CHAOS;
    place(&icon->pos, 5.0F, 6.0F, 7.0F);
    pet.scale = 1.5F;
    DICE(0.0);
    steps(1);
    CHECK_INT(draws, 1);
    CHECK_INT(textures[0], TEX_RING);
    CHECK_INT(color, RING_COLOR);
    CHECK_VEC(drawn[0].x, 3.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].y, 0.0F, -3.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].at, 5.0F, 6.0F, 7.0F, 1e-5F);
    CHECK_POPPED();
    DICE(0.5, 0.25);
    draws = 0;
    alife_icon_draw(PET, &pet);
    CHECK_VEC(drawn[0].x, 0.0F, -3.0F, 0.0F, 1e-2F);
    CHECK_INT(icon->symbol.frames, 13);
}
