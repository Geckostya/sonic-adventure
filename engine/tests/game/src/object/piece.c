/* src/object/piece.c: a piece of the master emerald, where it lies and as
 * Knuckles takes it, and the blink over a target */
#include <stdlib.h>

static int randoms[8];
static int randoms_taken;

static int test_rand(void)
{
    return randoms[randoms_taken++ & 7];
}

#include "check.h"

#define rand test_rand
#include "object/piece.c"
#undef rand

#include "src/object/objects.h"

static Bool paused;
static Bool found = TRUE;
static int activity;
static NJS_MODEL piece_model;
static NJS_MATERIAL piece_material;
static NJS_ARGB color;
static int markers;
static int untimed;
static struct unit the_camera;
static NJS_POINT3 sparkle_at;
static NJS_VECTOR sparkle_speed;

/* the piece's look at each draw */
static struct look {
    Uint32 flags;
    int alpha;
    Float material;
    int untimed;
} looks[DRAWS];

static struct sprite_drawn {
    const NJS_SPRITE *sprite;
    NJS_ARGB color;
    NJS_POINT3 p;
    Float scale;
    int texanim;
    struct drawn axes;
} sprites[8];
static int sprites_drawn;

Bool stage_paused(void)
{
    return paused;
}

Bool knuckles_find_piece(int id, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &WORK->pos);
    say("find %d;", id);
    return found;
}

Bool knuckles_mark_piece(int id, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &WORK->pos);
    say("mark %d;", id);
    return TRUE;
}

Bool knuckles_take_piece(int id, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &WORK->pos);
    say("take %d;", id);
    return TRUE;
}

int knuckles_get_activity(int player)
{
    CHECK_INT(player, 0);
    return activity;
}

void sparkle_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale, Angle spin)
{
    sparkle_at = *pos;
    sparkle_speed = *speed;
    CHECK_FLOAT(scale, 0.08F);
    CHECK_INT(spin, NJM_DEG_ANG(5));
    say("sparkle;");
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color.a = a;
    color.r = r;
    color.g = g;
    color.b = b;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njControl3D(Uint32 flags)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    color = *mat;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    struct look *look = &looks[draws < DRAWS ? draws : DRAWS - 1];

    CHECK_PTR(object, &emerald_piece_object);
    look->flags = piece_material.attrflags;
    look->alpha = piece_material.diffuse.argb.a;
    look->material = color.a;
    look->untimed = untimed;
    note_draw(object);
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &piece_marker);
    CHECK_INT(n, 3);
    markers++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    struct sprite_drawn *sprite = &sprites[sprites_drawn++];
    int before = draws;

    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    sprite->sprite = sp;
    sprite->color = color;
    sprite->p = sp->p;
    sprite->scale = sp->sx;
    sprite->texanim = n;
    note_draw(sp);
    sprite->axes = drawn[before];
    draws = before;
}

/* a place of a kind with a piece's id, and Knuckles far from it. no glints
 * start */
static void begin(int kind, int id)
{
    int i;

    world_begin();
    character = CHARACTER_KNUCKLES;
    PLAYER_VARS(PLAYER(0))->character = CHARACTER_KNUCKLES;
    WORK->ang.x = kind;
    WORK->ang.z = id;
    emerald_piece_object.model = &piece_model;
    piece_model.mats = &piece_material;
    unit_init(&the_camera);
    camera_work = &the_camera.body.work;
    for (i = 0; i < 8; i++) {
        randoms[i] = 0x7000;
    }
}

#define BURIED (PIECE_BURIED | 3)

static void started(int id)
{
    begin(PIECE_PLACE, id);
    piece_start(SELF);
    world_log[0] = 0;
}

static void step(void)
{
    SELF->step(SELF);
}

TEST(a_place_starts_only_with_its_piece_there)
{
    begin(PIECE_PLACE, 0x15);
    piece_start(SELF);
    CHECK_LOG("find 21;");
    CHECK(SELF->step == piece_step);
    SELF->destructor(SELF);
    SELF->step = NULL;
    found = FALSE;
    piece_start(SELF);
    CHECK_LOG("find 21;placement kill;");
    CHECK(SELF->step == NULL);
}

TEST(a_mark_notes_its_place_and_goes)
{
    begin(PIECE_MARK, 0x15);
    piece_start(SELF);
    CHECK_LOG("mark 21;placement kill;");
    CHECK(SELF->step == NULL);
}

TEST(a_kind_is_the_low_four_bits)
{
    begin(0x10, 0x15);
    piece_start(SELF);
    CHECK_LOG("find 21;");
}

TEST(the_editor_starts_either)
{
    begin(PIECE_MARK, 0x15);
    edit_mode = TRUE;
    piece_start(SELF);
    CHECK_LOG("");
    CHECK(SELF->step == piece_step);
}

TEST(a_lying_piece_draws_and_waits)
{
    started(0x15);
    step();
    CHECK_INT(draws, 5);
    CHECK_LOG("find 21;");
#ifdef SA_US
    draws = 0;
    SELF->draw(SELF);
    CHECK_INT(draws, 5);
#endif
}

TEST(knuckles_takes_it_within_10_of_his_middle)
{
    started(0x15);
    place(&PLAYER(0)->pos, 10.0F, 25.0F, 30.0F);
    step();
    CHECK_LOG("find 21;");
    PLAYER(0)->pos.y = 24.9F;
    step();
    CHECK_LOG("find 21;take 21;placement kill;");
    CHECK_INT(draws, 5);
    PLAYER(0)->pos.y = 5.1F;
    step();
    CHECK_LOG("find 21;take 21;placement kill;");
}

TEST(a_buried_piece_is_dug_up_within_30)
{
    started(BURIED);
    place(&PLAYER(0)->pos, 10.0F, 20.0F, 59.0F);
    step();
    CHECK_LOG("find 35;");
    CHECK_INT(draws, 0);
    activity = KNUCKLES_DIGGING_UP;
    step();
    CHECK_LOG("find 35;take 35;placement kill;");
    PLAYER(0)->pos.z = 60.0F;
    step();
    CHECK_LOG("find 35;");
#ifdef SA_US
    CHECK_PTR(SELF->draw, NULL);
#endif
}

TEST(a_place_goes_without_knuckles_or_its_piece)
{
    started(0x15);
    found = FALSE;
    step();
    CHECK_LOG("find 21;placement kill;");
    found = TRUE;
    character = CHARACTER_SONIC;
    step();
    CHECK_LOG("placement kill;");
    character = CHARACTER_KNUCKLES;
    player_work[0] = NULL;
    step();
    CHECK_LOG("placement kill;");
    leaves = TRUE;
    step();
    CHECK_LOG("");
    CHECK_INT(draws, 0);
}

/* whether the editor's place draws in the first and the next 16 steps */
static int edited(int kind, int id)
{
    int first, next;

    begin(kind, id);
    edit_mode = TRUE;
    WORK->mode = 0;
    TASK_TIMER(WORK) = 0;
    piece_start(SELF);
    draws = 0;
    step();
    first = draws / 5;
    TASK_TIMER(WORK) = 15;
    draws = 0;
    step();
    next = draws / 5;
    CHECK_LOG("");
    return (first * 10) + next;
}

TEST(the_editor_blinks_a_bad_place)
{
    CHECK_INT(edited(PIECE_PLACE, PIECE_ID_FIRST), 11);
    CHECK_INT(edited(PIECE_PLACE, PIECE_ID_LAST), 11);
    CHECK_INT(edited(PIECE_PLACE, PIECE_ID_FIRST - 1), 10);
    CHECK_INT(edited(PIECE_PLACE, PIECE_ID_LAST + 1), 10);
    CHECK_INT(edited(2, PIECE_ID_FIRST), 10);
    CHECK_INT(markers, 0);
    CHECK_INT(edited(PIECE_MARK, PIECE_ID_FIRST), 11);
    CHECK_INT(markers, 2);
}

/* the draw */

TEST(a_piece_draws_with_four_growing_glows)
{
    Float scale = 2.0F;
    Angle ang = 0x0f00;
    int i;

    begin(0, 0);
#ifndef SA_US
    ang = 0x0e00;
#endif
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(ang, 0x1000);
    CHECK_INT(draws, 5);
    for (i = 0; i < 5; i++) {
        CHECK_VEC(drawn[i].at, 10.0F, 20.0F, 30.0F, 1e-4F);
        CHECK_NEAR(drawn[i].y.y, scale, 1e-3F);
        CHECK_NEAR(drawn[i].x.x, scale * 0.92388F, 1e-3F);
        CHECK_NEAR(drawn[i].x.z, scale * -0.382683F, 1e-3F);
        CHECK_NEAR(drawn[i].z.z, scale * 0.92388F, 1e-3F);
        scale *= 1.12F;
        CHECK_FLOAT(looks[i].material, i == 0 ? 0.0F : 0.2F);
        if (i > 0) {
            CHECK_INT(looks[i].flags, PIECE_GLOWING);
            CHECK_INT(looks[i].alpha, 10);
        }
    }
    CHECK_INT(piece_material.attrflags, PIECE_SOLID);
    CHECK_INT(piece_material.diffuse.argb.a, 204);
    CHECK_FLOAT(color.a, 0.0F);
    CHECK_INT(made, 1);
    CHECK_POPPED();
}

TEST(a_spin_steps_0x200_a_draw)
{
    Angle ang = 0;

    begin(0, 0);
    piece_draw(&WORK->pos, &ang);
#ifdef SA_US
    CHECK_INT(ang, 0x100);
    ang = -0x100;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(ang, 0);
    paused = TRUE;
    ang = 0x700;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(ang, 0x700);
#else
    CHECK_INT(ang, 0x200);
    /* a first add that leaves 0 skips the second */
    ang = -0x100;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(ang, 0);
#endif
}

TEST(step_1_draws_only_a_later_picture)
{
    Angle ang = 0x0f00;

    begin(0, 0);
    frame_step = 1;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(draws, 0);
    frame_later_draws = TRUE;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(draws, 5);
    CHECK_INT(ang, 0x0f00);
    CHECK_INT(looks[0].untimed, 1);
    CHECK_INT(untimed, 0);
    /* turned half a draw past the spin */
    CHECK_NEAR(drawn[0].x.x, 2.0F * 0.92388F, 1e-3F);
    CHECK_NEAR(drawn[4].y.y, 2.0F * 1.573519F, 1e-3F);
    CHECK_INT(looks[1].flags, PIECE_GLOWING);
    CHECK_INT(looks[4].alpha, 10);
    CHECK_FLOAT(looks[1].material, 0.2F);
    CHECK_INT(piece_material.attrflags, PIECE_SOLID);
    CHECK_INT(piece_material.diffuse.argb.a, 204);
    CHECK_INT(randoms_taken, 0);
    CHECK_POPPED();
}

TEST(a_tenth_of_the_draws_start_a_glint)
{
    Angle ang = 0;
    struct task_work *glint;

    begin(0, 0);
    place(&camera_work->pos, 100.0F, 0.0F, 30.0F);
    randoms[0] = 3277;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(made, 1);
    randoms_taken = 0;
    randoms[0] = 3276;
    randoms[1] = 0;
    randoms[2] = 0x4000;
    randoms[3] = 0x4000;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(made, 2);
    glint = &MADE(0)->body.work;
    CHECK(MADE(0)->task.step == piece_glint_step);
    CHECK_INT(MADE(0)->flags, TASK_WORK);
    CHECK_INT(MADE(0)->level, 6);
    CHECK_VEC(glint->pos, 15.0F, 23.5F, 30.0F, 1e-3F);
    CHECK_NEAR(glint->scl.x, 0.75F, 1e-5F);
    /* on the camera's side */
    place(&camera_work->pos, -100.0F, 0.0F, 30.0F);
    randoms_taken = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_VEC(MADE(1)->body.work.pos, 5.0F, 23.5F, 30.0F, 1e-3F);
    /* across z too */
    place(&camera_work->pos, 10.0F, 0.0F, -100.0F);
    randoms_taken = 0;
    randoms[1] = 0x2000;
    piece_draw(&WORK->pos, &ang);
    CHECK_VEC(MADE(2)->body.work.pos, 10.0F, 23.5F, 25.0F, 1e-3F);
    /* a camera between the piece and the origin, then at the piece */
    place(&camera_work->pos, 5.0F, 0.0F, 25.0F);
    randoms_taken = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_VEC(MADE(3)->body.work.pos, 10.0F, 23.5F, 25.0F, 1e-3F);
    randoms_taken = 0;
    randoms[1] = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_VEC(MADE(4)->body.work.pos, 5.0F, 23.5F, 30.0F, 1e-3F);
    place(&camera_work->pos, 10.0F, 0.0F, 30.0F);
    randoms_taken = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_VEC(MADE(5)->body.work.pos, 15.0F, 23.5F, 30.0F, 1e-3F);
    no_tasks = TRUE;
    randoms_taken = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(made, 7);
#ifdef SA_US
    no_tasks = FALSE;
    paused = TRUE;
    randoms_taken = 0;
    piece_draw(&WORK->pos, &ang);
    CHECK_INT(made, 7);
#endif
}

TEST(a_glint_draws_three_frames_then_goes)
{
    int i;

    begin(0, 0);
    WORK->scl.x = 0.5F;
    for (i = 1; i <= 3; i++) {
        piece_glint_step(SELF);
        CHECK_INT(sprites_drawn, i);
        CHECK_INT(sprites[i - 1].texanim, i);
        CHECK_LOG("");
    }
    CHECK_PTR(sprites[0].sprite, &piece_glint_sprite);
    CHECK_VEC(sprites[0].axes.at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(sprites[0].axes.x, 0.5F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(sprites[0].axes.y, 0.0F, 0.5F, 0.0F, 1e-4F);
    CHECK_FLOAT(sprites[0].color.a, 0.5F);
    CHECK_FLOAT(color.a, 1.0F);
    CHECK_INT(leave_asks, 3);
    CHECK_POPPED();
    piece_glint_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(sprites_drawn, 3);
}

TEST(a_glint_ends_on_its_last_frame)
{
    begin(0, 0);
    GLINT(WORK)->frame = just_before(4.0F, 16.0F / 15.0F);
    piece_glint_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(sprites_drawn, 0);
}

#ifdef SA_US
TEST(a_paused_glint_holds_its_frame)
{
    begin(0, 0);
    piece_glint_step(SELF);
    CHECK(SELF->draw == piece_glint_step);
    paused = TRUE;
    piece_glint_step(SELF);
    piece_glint_step(SELF);
    CHECK_INT(sprites_drawn, 3);
    CHECK_INT(sprites[2].texanim, 1);
    CHECK_INT(leave_asks, 1);
}
#endif

/* the taken piece */

TEST(a_taken_piece_rises_then_flies)
{
    int steps = 0;

    begin(0, 0);
    place(&PLAYER(0)->pos, 0.0F, 10.0F, 0.0F);
    piece_taken_step(SELF);
    CHECK_INT(WORK->mode, TAKEN_RISE);
    CHECK_VEC(WORK->scl, 0.0F, 2.0F, 0.0F, 0.0F);
    CHECK_INT(draws, 5);
    piece_taken_step(SELF);
    CHECK_NEAR(WORK->pos.y, 21.9F, 1e-4F);
    while (WORK->mode == TAKEN_RISE) {
        piece_taken_step(SELF);
        steps++;
    }
    CHECK(steps == 19 || steps == 20);
    CHECK_NEAR(WORK->pos.y, 39.0F, 1e-3F);
    CHECK_VEC(WORK->scl, 10.0F, 9.0F, 30.0F, 1e-3F);
    PLAYER(0)->pos.x = 100.0F;
    piece_taken_step(SELF);
    CHECK_VEC(WORK->pos, 109.5F, 38.55F, 28.5F, 1e-3F);
    CHECK_INT(TASK_TIMER(WORK), 1);
}

TEST(a_rise_that_just_stops_flies_from_knuckles)
{
    begin(0, 0);
    WORK->mode = TAKEN_RISE;
    WORK->scl.y = 0.1F;
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    piece_taken_step(SELF);
    CHECK_INT(WORK->mode, TAKEN_FLY);
    CHECK_VEC(WORK->scl, 9.0F, 18.0F - TAKEN_ABOVE, 27.0F, 1e-4F);
}

TEST(a_sparkle_flies_from_the_piece)
{
    const Float part = 0.57735F;

    begin(0, 0);
    WORK->mode = TAKEN_FLY;
    TASK_TIMER(WORK) = 61;
    randoms[0] = randoms[1] = 0x6000;
    randoms[2] = 0x2000;
    piece_taken_step(SELF);
    CHECK_LOG("sparkle;");
    CHECK_VEC(sparkle_speed, part, part, -part, 1e-4F);
    CHECK_VEC(sparkle_at, WORK->pos.x - (part * 5.0F),
              WORK->pos.y - (part * 5.0F), WORK->pos.z + (part * 5.0F), 1e-3F);
}

TEST(a_flying_piece_sparkles_on_two_steps_of_four)
{
    begin(0, 0);
    WORK->mode = TAKEN_FLY;
    TASK_TIMER(WORK) = 57;
    piece_taken_step(SELF);
    piece_taken_step(SELF);
    piece_taken_step(SELF);
    CHECK_INT(draws, 15);
    CHECK_LOG("");
    piece_taken_step(SELF);
    CHECK_INT(draws, 20);
    /* 62 and 63 */
    randoms_taken = 0;
    randoms[0] = 0x4000;
    randoms[1] = 0x6000;
    randoms[2] = 0x4000;
    piece_taken_step(SELF);
    CHECK_LOG("sparkle;");
    CHECK_VEC(sparkle_speed, 0.0F, 1.0F, 0.0F, 1e-5F);
    CHECK_VEC(sparkle_at, WORK->pos.x, WORK->pos.y - 5.0F, WORK->pos.z, 1e-3F);
    randoms_taken = 0;
    randoms[1] = 0x4000;
    piece_taken_step(SELF);
    CHECK_LOG("sparkle;");
    CHECK_VEC(sparkle_speed, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(draws, 20);
    piece_taken_step(SELF);
    CHECK_INT(draws, 25);
}

TEST(a_flight_ends_past_120)
{
    begin(0, 0);
    WORK->mode = TAKEN_FLY;
    TASK_TIMER(WORK) = 119;
    piece_taken_step(SELF);
    CHECK_LOG("");
    piece_taken_step(SELF);
    CHECK_LOG("kill;");
}

TEST(a_taken_piece_goes_without_knuckles)
{
    begin(0, 0);
    PLAYER_VARS(PLAYER(0))->character = CHARACTER_SONIC;
    piece_taken_step(SELF);
    CHECK_LOG("kill;");
    player_work[0] = NULL;
    piece_taken_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 0);
}

/* the blink */

static void blink_at(Uint32 phase)
{
    BLINK(WORK)->phase = phase;
    sprites_drawn = 0;
    blink_draw(SELF);
}

TEST(a_blink_starts_and_steps_its_phase)
{
    begin(0, 0);
    target_blink_start(SELF);
    CHECK(SELF->draw == blink_draw);
    step();
    step();
    CHECK_INT(BLINK(WORK)->phase, 0x888);
    CHECK_INT(sprites_drawn, 2);
}

TEST(a_blink_keeps_its_size_and_drops_its_bottom)
{
    int notch;

    begin(0, 0);
    blink_at(0);
    CHECK_INT(sprites_drawn, 1);
    CHECK_INT(sprites[0].texanim, 0);
    CHECK_NEAR(sprites[0].scale, 0.3F, 1e-6F);
    CHECK_NEAR(sprites[0].p.y, 4.125F, 1e-4F);
    CHECK_FLOAT(sprites[0].p.z, 10.0F);
    CHECK_FLOAT(sprites[0].color.a, 1.0F);
    CHECK_FLOAT(sprites[0].color.r, 1.0F);
    CHECK_FLOAT(sprites[0].color.g, 1.0F);
    CHECK_FLOAT(sprites[0].color.b, 0.0F);
    for (notch = 1; notch < 4; notch++) {
        blink_at(0x4000 + (notch * 0x1000));
        CHECK_INT(sprites_drawn, 2);
        CHECK_INT(sprites[1].texanim, 1);
        CHECK_NEAR(sprites[1].p.y, 4.125F - (notch * 1.125F), 1e-4F);
        CHECK_FLOAT(sprites[1].color.g, 1.0F);
        /* the top is red while the sine is far enough from 0 */
        CHECK_FLOAT(sprites[0].color.g, notch < 3 ? 0.0F : 1.0F);
    }
    blink_at(0xc000);
    CHECK_INT(sprites_drawn, 1);
    CHECK_FLOAT(sprites[0].color.g, 0.0F);
}

TEST(a_blink_faces_the_camera)
{
    begin(0, 0);
    camera_work->ang.y = 0x4000;
    blink_at(0);
    CHECK_VEC(sprites[0].axes.at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(sprites[0].axes.x, 0.0F, 0.0F, -1.0F, 1e-4F);
    camera_work->ang.y = 0;
    camera_work->ang.x = 0x4000;
    blink_at(0);
    CHECK_VEC(sprites[0].axes.y, 0.0F, 0.0F, 1.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(a_blink_draws_between_depths_1_and_500)
{
    static const Float depths[4] = {1.0F, 1.1F, 499.0F, 500.0F};
    int i;

    begin(0, 0);
    for (i = 0; i < 4; i++) {
        WORK->pos.z = depths[i];
        blink_at(0);
        CHECK_INT(sprites_drawn, i == 1 || i == 2);
        njInitMatrix(stack, 16, 0);
    }
#ifdef SA_US
    WORK->pos.z = 30.0F;
    frame_step = 1;
    blink_at(0);
    CHECK_INT(sprites_drawn, 0);
#endif
}

/* off the screen, the JP blink leaves the matrix it pushed */
TEST(a_blink_off_screen_and_its_matrix)
{
    NJS_MATRIX left;

    begin(0, 0);
    WORK->pos.z = -5.0F;
    njPushMatrix(NULL);
    njTranslate(NULL, 7.0F, 0.0F, 0.0F);
    blink_at(0);
    njPopMatrix(1);
    njGetMatrix(&left);
#ifdef SA_US
    CHECK_FLOAT(left[12], 0.0F);
#else
    CHECK_FLOAT(left[12], 7.0F);
#endif
}
