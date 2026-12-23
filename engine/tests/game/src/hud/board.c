/* the board stages' hud, src/hud/board.c: the score's five digits, its
 * clamp, the depths it alternates and its colors, the two labels, and
 * which stages are board and cart stages */
#include "check.h"

#include <string.h>

#include "hud/board.c"

static struct {
    Sint16 texid;
    Float x, y, pri;
    Uint32 attr;
    const NJS_SPRITE *sprite;
} draws[16];
static int draw_count;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 0);
    draws[draw_count].texid = (Sint16)score_digit_texanim.texid;
    draws[draw_count].x = sp->p.x;
    draws[draw_count].y = sp->p.y;
    draws[draw_count].pri = pri;
    draws[draw_count].attr = attr;
    draws[draw_count++ & 15].sprite = sp;
}

static NJS_ARGB materials[4];
static int material_count;

void njSetConstantMaterial(NJS_ARGB *mat)
{
    materials[material_count++ & 3] = *mat;
}

static Int filters[4];
static int filter_count;

void njTextureFilterMode(Int mode)
{
    filters[filter_count++ & 3] = mode;
}

static Int blend[2] = {-1, -1};

void njColorBlendingMode(Int target, Int mode)
{
    blend[0] = target;
    blend[1] = mode;
}

static Uint16 stage_act_now;

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

static void check_score(int score, const char *digits)
{
    int i;

    draw_count = 0;
    hud_draw_board_score(score);
    CHECK_INT(draw_count, 5);
    for (i = 0; i < 5; i++) {
        CHECK_INT(draws[i].texid, digits[i] - '0');
        CHECK_FLOAT(draws[i].x, 92.0F + (16.0F * i));
        CHECK_FLOAT(draws[i].y, 33.0F);
        CHECK_FLOAT(draws[i].pri, (i & 1) ? -2.0F : -2.001F);
        CHECK_INT(draws[i].attr, NJD_SPRITE_ALPHA);
        CHECK_PTR(draws[i].sprite, &score_digit_sprite);
    }
}

TEST(the_score_in_five_digits)
{
    check_score(12345, "12345");
    check_score(0, "00000");
    check_score(7, "00007");
    check_score(10000, "10000");
    check_score(90909, "90909");
    check_score(99999, "99999");
}

TEST(the_score_clamps_at_99999)
{
    check_score(100000, "99999");
    check_score(0x7fffffff, "99999");
}

TEST(a_negative_score_draws_negative_digits)
{
    int i;

    draw_count = 0;
    hud_draw_board_score(-12345);
    for (i = 0; i < 5; i++) {
        CHECK_INT(draws[i].texid, -(i + 1));
    }
}

TEST(the_scores_colors_and_filters)
{
    hud_draw_board_score(1);
    CHECK_INT(blend[0], NJD_SOURCE_COLOR);
    CHECK_INT(blend[1], NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(material_count, 2);
    CHECK_FLOAT(materials[0].a, 1.0F);
    CHECK_FLOAT(materials[0].r, 1.0F);
    CHECK_FLOAT(materials[0].g, 1.0F);
    CHECK_FLOAT(materials[0].b, 1.0F);
    CHECK_FLOAT(materials[1].a, 0.0F);
    CHECK_FLOAT(materials[1].r, 0.0F);
    CHECK_FLOAT(materials[1].g, 0.0F);
    CHECK_FLOAT(materials[1].b, 0.0F);
    CHECK_INT(filter_count, 2);
    CHECK_INT(filters[0], NJD_TEXTUREFILTER_POINT_SAMPLE);
    CHECK_INT(filters[1], NJD_TEXTUREFILTER_BILINEAR);
}

TEST(the_labels)
{
    hud_draw_board_labels();
    CHECK_INT(draw_count, 2);
    CHECK_PTR(draws[0].sprite, &score_label_sprite);
    CHECK_FLOAT(draws[0].pri, -2.001F);
    CHECK_PTR(draws[1].sprite, &rings_label_sprite);
    CHECK_FLOAT(draws[1].pri, -2.0F);
    CHECK_INT(draws[0].attr, NJD_SPRITE_ALPHA);
    CHECK_INT(draws[1].attr, NJD_SPRITE_ALPHA);
}

TEST(board_stages)
{
    static const struct {
        int stage, act, mode;
        Bool active;
    } cases[] = {
        {STAGE_SUNABOARD, 0, GAME_MODE_TRIAL, TRUE},
        {STAGE_SUNABOARD, 1, 0, TRUE},
        {STAGE_SUNABOARD, 5, GAME_MODE_TRIAL, TRUE},
        {STAGE_ICECAP, 2, GAME_MODE_TRIAL, TRUE},
        {STAGE_ICECAP, 2, GAME_MODE_TRIAL + 1, FALSE},
        {STAGE_ICECAP, 2, GAME_MODE_TRIAL - 1, FALSE},
        {STAGE_ICECAP, 1, GAME_MODE_TRIAL, FALSE},
        {STAGE_ICECAP, 3, GAME_MODE_TRIAL, FALSE},
        {STAGE_CART, 2, GAME_MODE_TRIAL, FALSE},
        {STAGE_ICECAP - 1, 2, GAME_MODE_TRIAL, FALSE},
        {STAGE_ICECAP + 1, 2, GAME_MODE_TRIAL, FALSE},
    };
    int i;

    for (i = 0; i < 11; i++) {
        stage_act_now = (Uint16)STAGE_ACT(cases[i].stage, cases[i].act);
        game_mode = cases[i].mode;
        CHECK_INT(board_active(), cases[i].active);
    }
}

TEST(cart_stages)
{
    static const int stages[] = {STAGE_CART, STAGE_SUNABOARD, STAGE_ICECAP,
                                 STAGE_CART - 1, STAGE_CART + 1};
    int i;

    for (i = 0; i < 5; i++) {
        int act;

        for (act = 0; act < 3; act++) {
            stage_act_now = (Uint16)STAGE_ACT(stages[i], act);
            CHECK_INT(cart_active(), i == 0);
        }
    }
}
