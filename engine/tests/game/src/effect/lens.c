/* src/effect/lens.c: a light's flare over the screen */
#include "check.h"

#include "effect/lens.c"

#include "fakes/xmtrx.h"

#define DRAWS 16

static struct task_work camera;
static NJS_POINT2 on_screen;
static struct drawn {
    NJS_SPRITE sprite;
    Int texture;
    Float pri;
    Float alpha;
} draws[DRAWS];
static int draw_count;
static Float material;
static int fog;

void njProjectScreen(NJS_MATRIX *matrix, NJS_POINT3 *point, NJS_POINT2 *out)
{
    *out = on_screen;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int texture, Float pri, Uint32 attr)
{
    CHECK(draw_count < DRAWS);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    draws[draw_count].sprite = *sprite;
    draws[draw_count].texture = texture;
    draws[draw_count].pri = pri;
    draws[draw_count++].alpha = material;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material = a;
}

void njFogEnable(void)
{
    fog++;
}

void njFogDisable(void)
{
    fog--;
}

/* a light at an angle off the view along z, and one ghost */
static void look(Angle off)
{
    NJS_POINT3 pos;

    memset(&camera, 0, sizeof camera);
    camera_work = &camera;
    camera.pos.x = 7.0F;
    pos.x = 7.0F + (100.0F * njSin(off));
    pos.y = 0.0F;
    pos.z = -100.0F * njCos(off);
    lens_ghosts[0].texture = 3;
    lens_ghosts[0].along = 2.0F;
    lens_ghosts[0].size = 4.0F;
    lens_ghosts[0].shrink = 0.5F;
    lens_ghosts[0].alpha = 0.25F;
    lens_ghosts[0].depth = -5.0F;
    lens_ghosts[1].texture = GHOST_END;
    on_screen.x = SCREEN_MIDDLE_X - 100.0F;
    on_screen.y = SCREEN_MIDDLE_Y + 50.0F;
    draw_count = fog = 0;
#ifdef SA_US
    frame_step = 0;
#endif
    lens_draw(&pos);
}

TEST(head_on_the_glare_the_light_and_the_ghosts_draw)
{
    look(0);
    CHECK_INT(draw_count, 3);
    CHECK_INT(draws[0].texture, LENS_GLARE);
    CHECK_NEAR(draws[0].alpha, 0.9F, 0.001F);
    CHECK_NEAR(draws[0].sprite.sx, 20.0F, 0.01F);
    CHECK_FLOAT(draws[0].pri, -2.0F);
    CHECK_INT(draws[1].texture, LENS_LIGHT);
    CHECK_FLOAT(draws[1].sprite.sx, 1.0F);
    CHECK_FLOAT(draws[1].sprite.p.x, on_screen.x);
    CHECK_FLOAT(draws[1].pri, -3.0F);
    /* the ghost lies past the middle, as far as the light is before it */
    CHECK_INT(draws[2].texture, 3);
    CHECK_NEAR(draws[2].sprite.p.x, SCREEN_MIDDLE_X + 100.0F, 0.01F);
    CHECK_NEAR(draws[2].sprite.p.y, SCREEN_MIDDLE_Y - 50.0F, 0.01F);
    CHECK_NEAR(draws[2].alpha, 0.25F * 2.0736F, 0.001F);
    CHECK_NEAR(draws[2].sprite.sx, 4.0F * 1.5368F, 0.01F);
    CHECK_FLOAT(draws[2].pri, -5.0F);
    CHECK_INT(fog, 0);
    /* and the sprite is left as it was */
    CHECK_FLOAT(lens_sprite.p.x, 0.0F);
    CHECK_FLOAT(lens_sprite.sx, 1.0F);
}

TEST(off_the_view_the_flare_fades)
{
    look(NJM_DEG_ANG(20));
    CHECK_INT(draw_count, 2); /* no glare */
    look(NJM_DEG_ANG(60));
    CHECK_INT(draw_count, 2);
    CHECK_FLOAT(draws[1].alpha, 0.0F);
    CHECK_FLOAT(draws[1].sprite.sx, 2.0F); /* shrunk by its half */
    look(NJM_DEG_ANG(120));
    CHECK_INT(draw_count, 0);
    CHECK_INT(fog, 1);
}

TEST(a_ghost_never_shrinks_below_nothing)
{
    NJS_POINT3 pos = {7.0F, 0.0F, -100.0F};

    look(0);
    lens_ghosts[0].shrink = -9.0F;
    draw_count = 0;
    lens_draw(&pos);
    CHECK_FLOAT(draws[2].sprite.sx, 0.0F);
}

TEST(the_camera_turns_the_view)
{
    NJS_POINT3 pos = {-100.0F, 0.0F, 0.0F};

    look(0);
    camera.pos.x = 0.0F;
    camera.ang.y = 0x4000; /* -z turns to -x */
    draw_count = 0;
    lens_draw(&pos);
    CHECK_INT(draw_count, 3);
    pos.x = 0.0F;
    pos.y = 100.0F;
    camera.ang.y = 0;
    camera.ang.x = 0x4000; /* and to y */
    lens_draw(&pos);
    CHECK_INT(draw_count, 6);
}

#ifdef SA_US
TEST(a_skipped_frame_draws_nothing)
{
    NJS_POINT3 pos = {7.0F, 0.0F, -100.0F};

    look(0);
    frame_step = 1;
    lens_draw(&pos);
    CHECK_INT(draw_count, 3);
}
#endif
