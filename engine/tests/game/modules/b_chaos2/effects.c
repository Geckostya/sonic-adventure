/* modules/b_chaos2/effects.c: the flash, the ball sprite, and the fade of
 * the land's objects in the camera's way */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/effects.c"

#include "system/port.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work eye, hero;
static struct land_entry entries[FADE_OBJECTS + 1];
static NJS_ARGB color;
static int destroyed, sprites, sprite_frame, trees, saved;
static NJS_SPRITE *sprite;
static NJS_POINT3 at, ahead;
static NJS_OBJECT *shown[FADE_OBJECTS];
static Float alphas[FADE_OBJECTS], hero_x, entry_x;

struct land_table chaos2_land;

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE);
    sprite = sp;
    sprite_frame = n;
    at = placed(0.0F, 0.0F, 0.0F);
    ahead = placed(0.0F, 0.0F, 1.0F);
    sprites++;
}

void draw_control_save(void)
{
    saved++;
}

void draw_control_restore(void)
{
    saved--;
}

void draw_attr_save(void)
{
    saved += 10;
}

void draw_attr_restore(void)
{
    saved -= 10;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(trees < FADE_OBJECTS);
    CHECK_INT(saved, 11);
    alphas[trees] = color.a;
    shown[trees++] = object;
}

/* the screen's x of either is what the test says */
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    CHECK_PTR(m, NULL);
    p2->x = p3 == &hero.pos ? hero_x : entry_x;
    p2->y = 1000.0F;
}

static void begin(void (*step)(struct task *task))
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    memset(&hero, 0, sizeof hero);
    memset(entries, 0, sizeof entries);
    camera_work = &eye;
    player_work[0] = &hero;
    _nj_screen_.dist = 320.0F;
    frame_step = 0;
    frame_redrawing = FALSE;
    destroyed = sprites = trees = saved = 0;
    hero.pos.z = 100.0F;
    hero_x = entry_x = 0.0F;
    /* the land has them in another order, after one that never fades */
    for (i = 0; i < FADE_OBJECTS; i++) {
        entries[FADE_OBJECTS - i].object = fade_objects[i];
        entries[FADE_OBJECTS - i].center.z = 200.0F;
    }
    chaos2_land.entries = entries;
    chaos2_land.count = FADE_OBJECTS + 1;
    task_create(TASK_WORK, 1, step);
}

#define FADING(i) entries[FADE_OBJECTS - (i)]

static void step(int count)
{
    while (count-- > 0) {
        trees = 0;
        STEP_CHILD(0);
    }
}

TEST(the_flash_plays_eight_frames)
{
    int i;

    begin(chaos2_flash_step);
    CHILD(0)->pos.x = 10.0F;
    eye.ang.y = 0x4000;
    for (i = 1; i < 30; i++) {
        STEP_CHILD(0);
        CHECK_INT(sprites, i);
        if (i % 15 != 0) { /* where the sum may round either way */
            CHECK_INT(sprite_frame, i * 8 / 30);
        }
    }
    CHECK_PTR(sprite, &flash_sprite);
    CHECK_AT(at, 10.0F, 0.0F, 0.0F);
    CHECK_AT(ahead, 11.0F, 0.0F, 0.0F);
    CHECK_INT(destroyed, 0);
    STEP_CHILD(0);
    if (destroyed == 0) {
        STEP_CHILD(0);
    }
    CHECK_INT(destroyed, 1);
}

TEST(the_ball_sprite_draws_where_the_matrix_is)
{
    begin(chaos2_flash_step);
    VARS(CHILD(0))->frame = 5.9F;
    CHILD(0)->pos.x = 10.0F; /* which its caller applies */
    eye.ang.x = 0x4000;
    chaos2_ball_sprite_draw(CHILD(0));
    CHECK_PTR(sprite, &ball_sprite);
    CHECK_INT(sprite_frame, 5);
    CHECK_AT(at, 0.0F, 0.0F, 0.0F);
    CHECK_AT(ahead, 0.0F, -1.0F, 0.0F);
}

TEST(all_sixteen_draw_opaque_until_asked)
{
    int i;

    begin(chaos2_land_fade_step);
    chaos2_land_fade_on = 1;
    STEP_CHILD(0);
    CHECK_INT(trees, 0);
    CHECK_INT(chaos2_land_fade_on, 0);
    FADING(3).center.z = 1.0F;
    step(3);
    CHECK_INT(trees, FADE_OBJECTS);
    for (i = 0; i < FADE_OBJECTS; i++) {
        CHECK_PTR(shown[i], fade_objects[i]);
        CHECK_FLOAT(alphas[i], 1.0F);
    }
    CHECK_INT(saved, 0);
    CHECK_FLOAT(color.a, 1.0F);
}

TEST(one_by_the_camera_fades_by_half_and_back)
{
    int i;

    begin(chaos2_land_fade_step);
    step(1);
    chaos2_land_fade_on = 1;
    FADING(3).center.z = 14.9F;
    FADING(4).center.z = 15.1F;
    entry_x = 1000.0F;
    for (i = 1; i < 9; i++) {
        step(1);
        CHECK_NEAR(alphas[3], i < 5 ? 1.0F - (0.1F * (Float)i) : 0.5F, 1e-5F);
        CHECK_FLOAT(alphas[4], 1.0F);
        CHECK_FLOAT(alphas[2], 1.0F);
    }
    chaos2_land_fade_on = 0;
    for (i = 1; i < 9; i++) {
        step(1);
        CHECK_NEAR(alphas[3], i < 5 ? 0.5F + (0.1F * (Float)i) : 1.0F, 1e-5F);
    }
}

TEST(one_before_the_player_fades_if_they_overlap)
{
    /* the player's size on the screen is 16 at 100 off, and an object's 96
     * at 50 off */
    static const struct {
        Float z, hero, entry;
        Bool fades;
    } cases[] = {
        {50.0F, 60.0F, 51.0F, TRUE},    {50.0F, 60.0F, 53.0F, FALSE},
        {50.0F, -60.0F, 51.0F, TRUE},   {50.0F, -60.0F, 53.0F, FALSE},
        {50.0F, 60.0F, -53.0F, FALSE},  {25.0F, 60.0F, 53.0F, TRUE},
        {99.0F, 0.0F, 0.0F, TRUE},      {101.0F, 0.0F, 0.0F, FALSE},
        {50.0F, 300.0F, 300.0F, FALSE}, /* a known bug: they do overlap */
    };
    int i;

    for (i = 0; i < 9; i++) {
        begin(chaos2_land_fade_step);
        step(1);
        chaos2_land_fade_on = 1;
        FADING(15).center.z = cases[i].z;
        hero_x = cases[i].hero;
        entry_x = cases[i].entry;
        step(1);
        CHECK_NEAR(alphas[15], cases[i].fades ? 0.9F : 1.0F, 1e-5F);
        CHECK_FLOAT(alphas[14], 1.0F);
    }
}

TEST(a_second_picture_shows_half_a_step_on)
{
    begin(chaos2_land_fade_step);
    step(1);
    chaos2_land_fade_on = 1;
    FADING(3).center.z = 1.0F;
    step(1);
    frame_redrawing = TRUE;
    trees = 0;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(alphas[3], 0.85F, 1e-5F);
    CHECK_FLOAT(alphas[2], 1.0F);
    trees = 0;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(alphas[3], 0.85F, 1e-5F);
    frame_redrawing = FALSE;
    step(1);
    CHECK_NEAR(alphas[3], 0.8F, 1e-5F);
    frame_step = 1; /* a step without a picture */
    step(1);
    CHECK_INT(trees, 0);
    CHECK_NEAR(fade_alphas[3], 0.8F, 1e-5F);
}
