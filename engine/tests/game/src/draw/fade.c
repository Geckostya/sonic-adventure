/* src/draw/fade.c: the fades, the game over, the coming soon screen and the
 * cover */
#include <stdio.h>
#include <string.h>

#include "check.h"

#include "draw/fade.c"

static struct polygon {
    NJS_POINT2 p[4];
    NJS_COLOR col[4];
    NJS_COLOR uv[4];
    int texture;
    Float depth;
    Uint32 attr;
} polygons[16];
static int drawn;
static int texture = -1;
static char calls[256];
static NJS_COLOR back;
static void (*layer)(enum present_picture picture, Uint32 value);
static Uint32 layer_value;

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    struct polygon *polygon = &polygons[drawn++ & 15];

    CHECK_INT(n, 4);
    if (p->p != NULL) {
        memcpy(polygon->p, p->p, sizeof polygon->p);
        memcpy(polygon->col, p->col, sizeof polygon->col);
        if (attr & NJD_USE_TEXTURE) {
            memcpy(polygon->uv, p->tex, sizeof polygon->uv);
        }
    }
    polygon->texture = attr & NJD_USE_TEXTURE ? texture : -1;
    polygon->depth = pri;
    polygon->attr = attr;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CALL(texlist == &game_over_texlist ? "" : "other;");
    return 0;
}

Sint32 njSetTextureNum(Uint32 n)
{
    texture = (int)n;
    return 0;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    CALL(texlist == &game_over_texlist ? "release;" : "release other;");
    return 0;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CALL("load %s;", name);
}

void stream_destroy(void)
{
    CALL("streams;");
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    CHECK_INT(col1, col2);
    CHECK_INT(col1, col3);
    back.color = col1;
}

void present_layer(void (*emit)(enum present_picture picture, Uint32 value),
                   Uint32 value, Int most)
{
    CHECK_INT(most, 1);
    layer = emit;
    layer_value = value;
    emit(PICTURE_SHIPPED, value);
}

static struct task task;
static struct task_work work;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 0);
    task.step = step;
    return &task;
}

void task_kill(struct task *killed)
{
    CALL("kill;");
}

/* the last draw covers the screen in black at an alpha */
static void check_black(int alpha)
{
    static const NJS_POINT2 corners[4] = {
        {0.0F, 0.0F}, {640.0F, 0.0F}, {640.0F, 480.0F}, {0.0F, 480.0F}};
    const struct polygon *polygon = &polygons[(drawn - 1) & 15];
    int i;

    CHECK(drawn > 0);
    for (i = 0; i < 4; i++) {
        CHECK_FLOAT(polygon->p[i].x, corners[i].x);
        CHECK_FLOAT(polygon->p[i].y, corners[i].y);
        CHECK_INT(polygon->col[i].color, (Uint32)alpha << 24);
    }
    CHECK_FLOAT(polygon->depth, -0.1F);
    CHECK_INT(polygon->attr, SEE_THROUGH);
}

static void set_cover(Uint32 color)
{
    NJS_COLOR cover;

    cover.color = color;
    fade_set_cover(&cover);
}

static Uint32 get_cover(void)
{
    NJS_COLOR cover;

    fade_get_cover(&cover);
    return cover.color;
}

TEST(a_fade_in_holds_five_steps_then_lifts)
{
    int i;

    set_cover(0xff123456);
    fade_in_start();
    CHECK_CALLS("streams;");
    CHECK_INT(drawn, 1);
    check_black(255);
    for (i = 0; i < 5; i++) {
        CHECK_INT(fade_in_step(), -1);
        check_black(255);
    }
    CHECK_INT(get_cover(), 0xff123456);
    /* six more at black */
    for (i = 0; i < 48; i++) {
        int level = 291 - (i * 6);

        CHECK_INT(fade_in_step(), 0);
        check_black(level > 255 ? 255 : level);
        CHECK_INT(get_cover(), 0);
    }
    CHECK_INT(drawn, 54);
    CHECK_INT(fade_in_step(), 0);
    CHECK_INT(drawn, 54);
    CHECK_INT(fade_in_step(), -1);
}

TEST(a_fades_last_steps)
{
    fade_start();
    fade_hold = 0;
    fade_level = FADE_RATE;
    set_cover(0xff123456);
    CHECK_INT(fade_in_step(), 0);
    CHECK_INT(fading, 0);
    CHECK_INT(drawn, 0);
    CHECK_INT(get_cover(), 0);
    fade_start();
    fade_level = 255 - FADE_RATE;
    CHECK_INT(fade_out_step(), 0);
#ifdef SA_US
    CHECK_INT(fading, 1);
    CHECK_INT(fade_level, 255);
#else
    CHECK_INT(fading, 0);
    CHECK_INT(fade_level, 255 - FADE_RATE);
#endif
}

TEST(a_stopped_fade_in_is_done)
{
    fade_in_start();
    fade_hold = 0;
    fade_stop();
    CHECK_INT(fade_in_step(), -1);
    CHECK_INT(drawn, 1);
}

TEST(a_fade_out_darkens_to_black)
{
    int steps = 0;

    fade_out_start();
    CHECK_CALLS("streams;");
    check_black(0);
    CHECK_INT(fade_out_step(), 0);
    CHECK_INT(drawn, 1);
    CHECK_INT(fade_out_step(), 0);
    check_black(0);
    CHECK_INT(fade_out_step(), 0);
    check_black(6);
    while (fade_out_step() == 0) {
        steps++;
    }
#ifdef SA_US
    CHECK_INT(steps, 42);
    check_black(255);
#else
    /* it ends short of the whole black, which the cover then takes */
    CHECK_INT(steps, 41);
    check_black(252);
#endif
    CHECK_INT(get_cover(), 0xff000000);
    CHECK_INT(back.color, 0xff000000);
}

TEST(a_fade_out_starts_from_the_cover)
{
    set_cover(0x80ffffff);
    fade_out_start();
    check_black(0x80);
    fade_stop();
    CHECK_INT(fade_out_step(), 0);
    CHECK_INT(fade_out_step(), -1);
    CHECK_INT(get_cover(), 0xff000000);
}

/* the second picture of a split frame shows a fade halfway to its next
 * level */
static void check_layer(int was, Bool lifts, int now, int first, int second)
{
    Uint32 value = (Uint32)was | (lifts ? 0x10000 : 0);

    fade_level = now;
    fade_layer(PICTURE_FIRST, value);
    check_black(first);
    fade_layer(PICTURE_SECOND, value);
    check_black(second);
    fade_layer(PICTURE_SHIPPED, value);
    check_black(now > 255 ? 255 : now);
}

TEST(a_fades_second_picture_is_halfway)
{
    check_layer(100, TRUE, 94, 100, 97);
    check_layer(94, FALSE, 100, 94, 97);
    check_layer(291, TRUE, 285, 255, 255);
    check_layer(261, TRUE, 249, 255, 252);
    /* the next step of a fade that lifts so far draws nothing */
    check_layer(12, TRUE, 6, 12, 6);
    check_layer(13, TRUE, 7, 13, 10);
    check_layer(11, TRUE, 6, 11, 5);
    /* a level past the most counts as the most */
    check_layer(256, FALSE, 254, 255, 254);
    check_layer(260, FALSE, 254, 255, 254);
    check_layer(254, FALSE, 256, 254, 254);
    check_layer(254, FALSE, 260, 254, 254);
    check_layer(0, FALSE, 6, 0, 3);
    fade_in_start();
    fade_in_step();
    CHECK(layer == fade_layer);
    CHECK_INT(layer_value, 291 | 0x10000);
    fade_hold = 0;
    fade_level = 50;
    fade_in_step();
    CHECK_INT(layer_value, 50 | 0x10000);
    fade_level = 50;
    fade_out_step();
    CHECK_INT(layer_value, 50);
}

/* the game over */

static void check_polygon(int i, int its_texture, Float left, Float top,
                          Float right, Float bottom, Float depth)
{
    const struct polygon *polygon = &polygons[i];

    CHECK_INT(polygon->texture, its_texture);
    CHECK_FLOAT(polygon->p[0].x, left);
    CHECK_FLOAT(polygon->p[0].y, top);
    CHECK_FLOAT(polygon->p[1].x, right);
    CHECK_FLOAT(polygon->p[1].y, top);
    CHECK_FLOAT(polygon->p[2].x, right);
    CHECK_FLOAT(polygon->p[2].y, bottom);
    CHECK_FLOAT(polygon->p[3].x, left);
    CHECK_FLOAT(polygon->p[3].y, bottom);
    CHECK_FLOAT(polygon->depth, depth);
}

static void check_color(int i, Uint32 color)
{
    int corner;

    for (corner = 0; corner < 4; corner++) {
        CHECK_INT(polygons[i].col[corner].color, color);
    }
}

static void game_over_shown(int phase, int choice)
{
    fade_hold = 0;
    fade_level = 255;
    game_over_phase = (Sint8)phase;
    drawn = 0;
    CHECK_INT(game_over_step(choice), 0);
    CHECK_INT(drawn, 9);
}

TEST(the_game_over_draws_its_banner_and_choices)
{
    int i;

    game_over_shown(0, 0);
    check_polygon(0, -1, 0.0F, 0.0F, 640.0F, 480.0F, -1.05F);
    check_color(0, 0xff000000);
    check_polygon(1, GAME_OVER_BANNER, 192.0F, 160.0F, 448.0F, 208.0F, -1.04F);
    CHECK_INT(polygons[1].attr, SOLID_TEXTURED);
    check_polygon(2, GAME_OVER_CONTINUE, 160.0F, 368.0F, 288.0F, 400.0F, -1.0F);
    check_polygon(3, GAME_OVER_BACK, 160.0F, 368.0F, 288.0F, 400.0F, -1.02F);
    check_polygon(4, GAME_OVER_QUIT, 352.0F, 368.0F, 480.0F, 400.0F, -1.0F);
    check_polygon(5, GAME_OVER_BACK, 352.0F, 368.0F, 480.0F, 400.0F, -1.02F);
    check_polygon(6, GAME_OVER_CURSOR, 160.0F, 352.0F, 288.0F, 416.0F, -1.01F);
    check_polygon(7, GAME_OVER_FRAME, 160.0F, 352.0F, 288.0F, 416.0F, -1.02F);
    check_polygon(8, GAME_OVER_FRAME, 352.0F, 352.0F, 480.0F, 416.0F, -1.02F);
    for (i = 1; i < 9; i++) {
        CHECK_INT(polygons[i].uv[0].color, polygons[1].uv[0].color);
        CHECK_INT(polygons[i].uv[1].tex.u, 255);
        CHECK_INT(polygons[i].uv[1].tex.v, 0);
        CHECK_INT(polygons[i].uv[2].tex.u, 255);
        CHECK_INT(polygons[i].uv[2].tex.v, 255);
        CHECK_INT(polygons[i].uv[3].tex.u, 0);
        CHECK_INT(polygons[i].uv[3].tex.v, 255);
        if (i > 1) {
            CHECK_INT(polygons[i].attr, SEE_THROUGH_TEXTURED);
        }
        if (i < 6) {
            check_color(i, 0xffffffff);
        }
    }
}

TEST(the_chosen_one_glows_and_pulses)
{
    game_over_shown(0, 0);
    CHECK_INT(game_over_phase, 4);
    check_color(6, 0xffec9800);
    check_color(7, 0xffff0000);
    check_color(8, 0xff0000ff);
    game_over_shown(64, 1);
    check_polygon(6, GAME_OVER_CURSOR, 352.0F, 352.0F, 480.0F, 416.0F, -1.01F);
    check_color(6, 0xfff5c100);
    check_color(7, 0xff0000ff);
    check_color(8, 0xff7f007f);
    /* the pulse comes back down through the negative half */
    game_over_shown(-64, 1);
    check_color(8, 0xff7f007f);
    game_over_shown(124, 0);
    CHECK_INT(game_over_phase, -128);
    game_over_shown(-128, 0);
    check_color(6, 0xffffeb00);
    check_color(7, 0xff0000ff);
}

TEST(a_game_over_darkens_loads_then_draws)
{
    int steps = 0;

    game_over_start();
    CHECK(task.step == fade_task_to_black);
    while (game_over_step(0) == 0) {
        steps++;
    }
    CHECK_INT(steps, 42);
    CHECK_INT(drawn, 0);
    CHECK_CALLS("");
    CHECK_INT(game_over_step(0), 0);
    CHECK_CALLS("streams;load GAMEOVER;");
    CHECK_INT(back.color, 0xff000000);
    CHECK_INT(drawn, 9);
    CHECK_INT(game_over_step(0), 0);
    CHECK_CALLS("");
    CHECK_INT(drawn, 18);
    game_over_end();
    CHECK_CALLS("release;");
    CHECK_INT(fade_level, 255);
    CHECK_INT(fade_hold, 0);
}

#ifdef SA_US
TEST(another_language_loads_the_english_textures)
{
    int language;

    for (language = 1; language < 5; language++) {
        us_language_8c754bfc = language;
        fade_hold = 1;
        fade_stop();
        game_over_step(0);
        CHECK_CALLS("streams;load GAMEOVER_E;");
    }
}
#else
static int sprites_drawn;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp->tlist, &coming_soon_texlist);
    CHECK_PTR(sp->tanim, coming_soon_texanims);
    CHECK_INT(n, sprites_drawn % 6);
    CHECK_FLOAT(sp->p.x, 320.0F);
    CHECK_FLOAT(sp->p.y, 0.0F);
    CHECK_FLOAT(sp->sx, 1.0F);
    CHECK_FLOAT(sp->sy, 1.0F);
    CHECK_FLOAT(pri, -10.0F);
    CHECK_INT(attr, 0);
    sprites_drawn++;
}

TEST(coming_soon_shows_for_120_steps)
{
    int i;

    coming_soon_start();
    CHECK_CALLS("streams;load COMESOON;other;");
    CHECK_INT(sprites_drawn, 6);
    for (i = 0; i < 119; i++) {
        CHECK_INT(coming_soon_step(), 0);
        calls[0] = 0;
    }
    CHECK_INT(sprites_drawn, 120 * 6);
    CHECK_INT(coming_soon_step(), -1);
    CHECK_CALLS("release other;");
    CHECK_INT(sprites_drawn, 120 * 6);
    CHECK_INT(back.color, 0xff000000);
}
#endif

/* the fade tasks */

#ifdef SA_US
#define RATE 6
/* the US release scales the alpha by 1 / 255 and then takes a whole number
 * of 255ths, so its tasks draw at an alpha of 0, or of 1 at full black */
#define SHOWN(alpha) ((alpha) >= 255 ? 1 : 0)
#else
#define RATE 4
#define SHOWN(alpha) (alpha)
#endif

static void task_begin(void)
{
    task.work = &work;
    memset(&work, 0, sizeof work);
    task.draw = NULL;
    drawn = 0;
    calls[0] = 0;
}

TEST(a_task_fades_from_black)
{
    int i;

    task_begin();
    for (i = 0; i <= 255 / RATE; i++) {
        fade_task_from_black(&task);
        CHECK_INT(drawn, i + 1);
        check_black(SHOWN(255 - (i * RATE)));
        CHECK(work.mode == (i == 255 / RATE ? FADE_END : FADE_RUN));
    }
    CHECK(task.draw == fade_task_draw);
    CHECK_FLOAT(VARS(&work)->alpha, 0.0F);
    CHECK_CALLS("");
    fade_task_from_black(&task);
    CHECK_CALLS("kill;");
    task.destructor(&task);
}

TEST(a_task_fades_to_black)
{
    int i;

    task_begin();
    for (i = 0; i <= 255 / RATE; i++) {
        fade_task_to_black(&task);
        CHECK_INT(drawn, i + 1);
        check_black(SHOWN(i * RATE));
        CHECK(work.mode == (i == 255 / RATE ? FADE_END : FADE_RUN));
    }
    CHECK(task.draw == fade_task_draw);
    CHECK_FLOAT(VARS(&work)->alpha, 255.0F);
    drawn = 0;
    fade_task_to_black(&task);
    CHECK_CALLS("kill;");
#ifdef SA_US
    CHECK_INT(drawn, 1);
    check_black(1);
#else
    CHECK_INT(drawn, 0);
#endif
}

/* an alpha of just the most or of none takes another step */
TEST(a_task_at_the_ends_of_its_fade)
{
    task_begin();
    work.mode = FADE_RUN;
    VARS(&work)->alpha = 255.0F - FADE_TASK_RATE;
    fade_task_to_black(&task);
    CHECK_FLOAT(VARS(&work)->alpha, 255.0F);
    CHECK_INT(work.mode, FADE_RUN);
    VARS(&work)->alpha = FADE_TASK_RATE;
    fade_task_from_black(&task);
    CHECK_FLOAT(VARS(&work)->alpha, 0.0F);
    CHECK_INT(work.mode, FADE_RUN);
    work.mode = FADE_BACK_DARKEN;
    VARS(&work)->alpha = 255.0F - FADE_TASK_RATE;
    fade_task_black_and_back(&task);
    CHECK_INT(work.mode, FADE_BACK_DARKEN);
    work.mode = FADE_BACK_LIGHTEN;
    VARS(&work)->alpha = FADE_TASK_RATE;
    fade_task_black_and_back(&task);
    CHECK_INT(work.mode, FADE_BACK_LIGHTEN);
}

TEST(a_task_fades_to_black_and_back)
{
    int i;

    task_begin();
    for (i = 0; i <= 255 / RATE; i++) {
        CHECK(work.mode != FADE_BACK_HOLD);
        fade_task_black_and_back(&task);
    }
    CHECK_INT(work.mode, FADE_BACK_HOLD);
    CHECK_INT(drawn, i);
    drawn = 0;
    for (i = 0; i < 62; i++) {
        CHECK_INT(work.mode, FADE_BACK_HOLD);
        fade_task_black_and_back(&task);
    }
    CHECK_INT(work.mode, FADE_BACK_LIGHTEN);
#ifdef SA_US
    CHECK_INT(drawn, 62);
#else
    CHECK_INT(drawn, 0);
#endif
    task.draw(&task);
    check_black(SHOWN(255));
    drawn = 0;
    for (i = 0; i <= 255 / RATE; i++) {
        CHECK_INT(work.mode, FADE_BACK_LIGHTEN);
        fade_task_black_and_back(&task);
        check_black(SHOWN(255 - (i * RATE)));
    }
    CHECK_INT(work.mode, FADE_BACK_END);
    CHECK_CALLS("");
    drawn = 0;
    fade_task_black_and_back(&task);
    CHECK_CALLS("kill;");
    CHECK_INT(drawn, 0);
}

TEST(a_cover_draws_unless_it_is_clear)
{
    int i;

    set_cover(0x00ffffff);
    fade_draw_cover();
    CHECK_INT(drawn, 0);
    set_cover(0x01234567);
    fade_draw_cover();
    CHECK_INT(drawn, 1);
    CHECK_FLOAT(polygons[0].depth, -1.01F);
    CHECK_INT(polygons[0].attr, NJD_FILL | NJD_TRANSPARENT);
    for (i = 0; i < 4; i++) {
        CHECK_INT(cover_colors[i].color, 0x01234567);
    }
    CHECK_INT(get_cover(), 0x01234567);
    fade_get_cover(NULL);
}
