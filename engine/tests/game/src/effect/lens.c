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

static NJS_POINT3 light;
static NJS_VECTOR shines; /* the way the light shines */
static Bool with_way;

static void draw(NJS_POINT3 *pos)
{
    if (with_way) {
        lens_draw_facing(pos, &shines);
    } else {
        lens_draw(pos);
    }
}

/* a light at an angle off the view along z, and one ghost */
static void look(Angle off)
{
    memset(&camera, 0, sizeof camera);
    camera_work = &camera;
    camera.pos.x = 7.0F;
    camera.pos.y = 11.0F;
    camera.pos.z = 13.0F;
    light.x = 7.0F + (100.0F * njSin(off));
    light.y = 11.0F;
    light.z = 13.0F - (100.0F * njCos(off));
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
    draw(&light);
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
    look(0);
    lens_ghosts[0].shrink = -9.0F;
    draw_count = 0;
    lens_draw(&light);
    CHECK_FLOAT(draws[2].sprite.sx, 0.0F);
}

TEST(the_camera_turns_the_view)
{
    NJS_POINT3 pos = {-100.0F, 0.0F, 0.0F};

    look(0);
    camera.pos.x = camera.pos.y = camera.pos.z = 0.0F;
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

/* a light right across the view isn't ahead, and one just at the glare's
 * edge has none */
TEST(a_light_at_the_edges)
{
    NJS_POINT3 pos = {0.0F, 100.0F, 0.0F};
    NJS_VECTOR way;
    int i;

    look(0);
    camera.pos.x = camera.pos.y = camera.pos.z = 0.0F;
    draw_count = 0;
    lens_draw(&pos);
    shines.x = shines.z = 0.0F;
    shines.y = -1.0F;
    lens_draw_facing(&pos, &shines);
    CHECK_INT(draw_count, 0);
    pos.y = 0.0F;
    pos.z = -100.0F;
    shines.y = 0.0F;
    shines.z = GLARE_FACING;
    lens_draw_facing(&pos, &shines);
    CHECK_INT(draw_count, 1);
    for (i = 0; i < 4000; i++) {
        pos.x = 14.24F + ((Float)i * 0.00001F);
        way = pos;
        njUnitVector(&way);
        if (-way.z == GLARE_FACING) {
            break;
        }
    }
    CHECK(i < 4000);
    draw_count = 0;
    lens_draw(&pos);
    CHECK_INT(draw_count, 2);
}

#ifdef SA_US
TEST(a_skipped_frame_draws_nothing)
{
    look(0);
    frame_step = 1;
    lens_draw(&light);
    lens_draw_facing(&light, &shines);
    CHECK_INT(draw_count, 3);
}
#endif

/* between head on and the glare's edge, both sizes follow the angle */
static void check_partly_off(void)
{
    /* the cosine of 5 degrees, and for a light that has a way, of a way
     * straight at the camera too */
    Float facing = njCos(NJM_DEG_ANG(5));
    Float glare = (facing - 0.98F) * 50.0F;
    Float glow = (facing - 0.6F) * 3.0F;
    int first = with_way ? 1 : 2;

    glare *= glare;
    glow *= glow;
    glow *= glow;
    CHECK_INT(draw_count, first + 1);
    CHECK_INT(draws[0].texture, LENS_GLARE);
    CHECK_NEAR(draws[0].alpha, 0.9F * glare, 0.01F);
    CHECK_NEAR(draws[0].sprite.sx, 20.0F * glare, 0.1F);
    CHECK_NEAR(draws[0].sprite.sy, 20.0F * glare, 0.1F);
    CHECK_FLOAT(draws[0].sprite.p.x, on_screen.x);
    CHECK_FLOAT(draws[0].sprite.p.y, on_screen.y);
    CHECK_FLOAT(draws[0].pri, -2.0F);
    CHECK_NEAR(draws[first].alpha, 0.25F * glow, 0.01F);
    CHECK_NEAR(draws[first].sprite.sx, 4.0F * (1.0F - ((1.0F - glow) * 0.5F)),
               0.05F);
    CHECK_FLOAT(draws[first].sprite.sy, draws[first].sprite.sx);
    CHECK_NEAR(draws[first].sprite.p.x, SCREEN_MIDDLE_X + 100.0F, 0.01F);
    CHECK_NEAR(draws[first].sprite.p.y, SCREEN_MIDDLE_Y - 50.0F, 0.01F);
    CHECK_FLOAT(draws[first].pri, -5.0F);
    CHECK_INT(draws[first].texture, 3);
    CHECK_FLOAT(lens_sprite.p.x, 0.0F);
    CHECK_FLOAT(lens_sprite.p.y, 0.0F);
    CHECK_FLOAT(lens_sprite.sx, 1.0F);
    CHECK_FLOAT(lens_sprite.sy, 1.0F);
    CHECK_FLOAT(material, 0.0F);
}

TEST(a_little_off_the_view)
{
    look(NJM_DEG_ANG(5));
    check_partly_off();
}

/* a light with a way it shines draws no light of its own, and none seen
 * from behind */
TEST(a_light_that_faces_a_way)
{
    with_way = TRUE;
    shines.x = -njSin(NJM_DEG_ANG(5));
    shines.y = 0.0F;
    shines.z = njCos(NJM_DEG_ANG(5));
    look(NJM_DEG_ANG(5));
    check_partly_off();
    look(NJM_DEG_ANG(40)); /* the ghosts alone, faint */
    CHECK_INT(draw_count, 1);
    look(NJM_DEG_ANG(80));
    CHECK_INT(draw_count, 1);
    CHECK_FLOAT(draws[0].alpha, 0.0F);
    CHECK_FLOAT(draws[0].sprite.sx, 2.0F);
    lens_ghosts[0].shrink = 2.0F;
    draw(&light);
    CHECK_FLOAT(draws[1].sprite.sx, 0.0F);
    shines.z = -shines.z;
    look(0);
    CHECK_INT(draw_count, 0);
}

static struct task made;
static struct task_work made_work;
static Bool no_task;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 4);
    made.work = &made_work;
    made.step = step;
    return no_task ? NULL : &made;
}

TEST(a_flares_task_draws_from_its_second_step)
{
    look(0);
    lens_create(&light);
    CHECK_FLOAT(made_work.pos.x, light.x);
    CHECK_FLOAT(made_work.pos.y, light.y);
    CHECK_FLOAT(made_work.pos.z, light.z);
    draw_count = 0;
    made.step(&made);
    CHECK_INT(draw_count, 0);
    made.step(&made);
    CHECK_INT(draw_count, 3);
    made.destructor(&made);
    no_task = TRUE;
    made_work.pos.x = 0.0F;
    lens_create(&light);
    CHECK_FLOAT(made_work.pos.x, 0.0F);
}
