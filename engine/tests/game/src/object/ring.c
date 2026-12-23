/* src/object/ring.c: placed rings, and scattered ones */
#include <stdlib.h>

static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/ring.c"
#undef rand

#include "src/object/objects.h"

static Float ground; /* the ground's height, or -GROUND_FAR */
static struct angles slope;
static int probes;
static Float probed_from;
static int rings_held;
static Bool paused;
static int clock_now;
static Float shadow_height;
static int shadows;
static struct task_work camera;
static NJS_POINT3 pulled_to;
static Float pull;

Float ground_below(Float x, Float y, Float z, struct angles *angles)
{
    probes++;
    probed_from = y;
    *angles = slope;
    return ground;
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

void ring_add(int count)
{
    say("rings %d;", count);
}

int ring_count(void)
{
    return rings_held;
}

void ring_reset(void)
{
    say("no rings;");
}

void player_down(int player)
{
    say("down %d;", player);
}

Bool stage_paused(void)
{
    return paused;
}

int play_time_get(void)
{
    return clock_now;
}

void shadow_draw_at_height(struct task_work *work, Float height)
{
    shadows++;
    shadow_height = height;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &ring_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_VFLIP | NJD_SPRITE_ANGLE);
    note_draw(sprite);
    say("frame %d;", (int)n);
}

void njColorBlendingMode(Int target, Int mode)
{
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &ring_texlist);
    return 1;
}

void point_toward(NJS_POINT3 *start, NJS_POINT3 *target, Float distance,
                  NJS_POINT3 *out)
{
    CHECK_PTR(start, out);
    pulled_to = *target;
    pull = distance;
}

/* a scattered ring's task, as it's asked for */
static void check_lost(int i)
{
    CHECK_PTR(MADE(i)->task.step, lost_ring_step);
    CHECK_INT(MADE(i)->flags, TASK_WORK | TASK_EXTRA);
    CHECK_INT(MADE(i)->level, 2);
}

static void begin(void)
{
    world_begin();
    camera_work = &camera;
    camera.pos = WORK->pos;
}

/* a placed ring that has run its first step */
static void begin_ring(Float scl_x)
{
    begin();
    WORK->scl.x = scl_x;
    ring_step(SELF);
    CHECK_INT(WORK->mode, RING_WAIT);
}

static void take(struct task *by)
{
    touch(&units[0].collision, by);
}

TEST(a_ring_starts_waiting)
{
    ground = 12.0F;
    begin_ring(0.0F);
    CHECK_INT(WORK->submode, -1);
    CHECK_INT(WORK->id, RING_ID);
    CHECK_FLOAT(WORK->scl.y, 12.0F);
    CHECK_FLOAT(WORK->scl.x, -2.0F);
    CHECK_FLOAT(WORK->scl.z, -4.0F);
    CHECK_INT(units[0].collision.kind, COLLISION_RING);
    CHECK_FLOAT(units[0].shapes[0].radius, 5.0F);
    CHECK_PTR(ring_sprite.tlist, &ring_texlist);
    CHECK_FLOAT(ring_sprite.sx, 1.0F);
    CHECK_PTR(SELF->draw, ring_draw);
    SELF->destructor(SELF);
    CHECK_INT(draws, 0);
}

TEST(a_ring_leaves_and_says_so)
{
    begin();
    leaves = TRUE;
    ring_step(SELF);
    CHECK_INT(RING(WORK)->gone, 1);
    CHECK_INT(WORK->mode, RING_INIT);
}

TEST(a_waiting_ring_turns_and_registers)
{
    begin_ring(0.0F);
    ring_step(SELF);
    ring_step(SELF);
    CHECK_INT(WORK->ang.y, 2 * NJM_DEG_ANG(2));
    CHECK_INT(registers, 2);
    CHECK_INT(probes, 1);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &ring_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_POPPED();
}

TEST(the_open_editor_holds_a_ring)
{
    begin_ring(0.0F);
    edit_mode = 1;
    take(&players[0].task);
    ring_step(SELF);
    CHECK_INT(WORK->mode, RING_WAIT);
    CHECK_INT(WORK->ang.y, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 1);
}

TEST(a_ring_draws_its_shadow_only_over_ground)
{
    ground = 12.0F;
    begin_ring(0.0F);
    ring_draw(SELF);
    CHECK_INT(shadows, 1);
    CHECK_FLOAT(shadow_height, 12.0F);
    WORK->tick = 50;
    ring_draw(SELF);
    CHECK_INT(shadows, 1);
    WORK->tick = 0;
    WORK->scl.y = -GROUND_FAR;
    ring_draw(SELF);
    CHECK_INT(shadows, 1);
    CHECK_INT(draws, 3);
    out_of_view = TRUE;
    ring_draw(SELF);
    CHECK_INT(draws, 3);
}

/* a second picture draws a ring only where its last step waited */
TEST(a_redraw_leaves_out_a_taken_ring)
{
    begin_ring(0.0F);
    frame_redrawing = 1;
    ring_draw(SELF);
    CHECK_INT(draws, 1);
    WORK->mode = RING_SPARKLE;
    ring_draw(SELF); /* taken this step: it still draws */
    CHECK_INT(draws, 2);
    WORK->scl.z += 0.8F;
    ring_draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(a_touch_takes_a_ring)
{
    begin_ring(0.0F);
    take(&players[0].task);
    ring_step(SELF);
    CHECK_LOG("rings 1;sound %d;", SE_RING);
    CHECK_INT(WORK->mode, RING_SPARKLE);
#ifdef SA_US
    CHECK_PTR(SELF->draw, ring_draw_sparkle_paused);
#endif
}

TEST(a_falling_player_gets_nothing)
{
    begin_ring(0.0F);
    their_records[0].effects = PLAYER_FALLING;
    take(&players[0].task);
    ring_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->mode, RING_SPARKLE);
}

/* playing Tails, the rival's rings don't count. anyone else's do */
TEST(player_1s_rings)
{
    begin_ring(0.0F);
    present[1] = TRUE;
    character = CHARACTER_TAILS;
    take(&players[1].task);
    ring_step(SELF);
    CHECK_LOG("%s", "");
    WORK->mode = RING_WAIT;
    take(&players[0].task);
    ring_step(SELF);
    CHECK_LOG("rings 1;sound %d;", SE_RING);
    WORK->mode = RING_WAIT;
    character = CHARACTER_SONIC;
    take(&players[1].task);
    ring_step(SELF);
    CHECK_LOG("rings 1;sound %d;", SE_RING);
}

TEST(the_sparkles_play_one_after_another)
{
    int seen[8] = {0};
    int steps;
    int i;
    char *at;

    begin_ring(0.0F);
    WORK->mode = RING_SPARKLE;
    for (steps = 0; WORK->mode == RING_SPARKLE; steps++) {
        CHECK(steps < 30);
        world_log[0] = 0;
        ring_step(SELF);
        for (at = world_log; (at = strstr(at, "frame ")) != NULL; at++) {
            i = atoi(at + 6);
            CHECK(i >= 0 && i < 7);
            seen[i]++;
        }
    }
    CHECK(steps == 15 || steps == 16);
    for (i = 0; i < 7; i++) {
        CHECK(seen[i] >= 3); /* each sparkle draws each frame */
    }
    CHECK_INT(WORK->mode, RING_DONE);
    CHECK_POPPED();
}

TEST(a_sparkle_faces_the_camera_and_grows)
{
    begin_ring(0.0F);
    RING(WORK)->spin = 5.5F;
    WORK->scl.x = 1.5F;
    WORK->scl.z = -9.0F;
    camera.ang.y = 0x4000;
    ring_draw_sparkle(WORK);
    CHECK_LOG("frame 6;frame 2;");
    CHECK_VEC(drawn[0].at, 10.0F, 19.1F, 30.0F, 1.0e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -0.3F, 1.0e-4F);
    CHECK_VEC(drawn[1].at, 8.0F, 19.7F, 28.0F, 1.0e-4F);
}

#ifdef SA_US
TEST(a_pause_holds_the_sparkles)
{
    begin_ring(0.0F);
    paused = TRUE;
    RING(WORK)->spin = 3.0F;
    ring_draw_sparkle_paused(SELF);
    CHECK_FLOAT(RING(WORK)->spin, 3.0F);
    CHECK_LOG("frame 3;");
    paused = FALSE;
    frame_step = 1;
    ring_draw_sparkle_paused(SELF);
    CHECK_FLOAT(RING(WORK)->spin, 3.8F);
    CHECK_LOG("%s", "");
}
#endif

TEST(a_done_ring_goes)
{
    begin();
    WORK->mode = RING_DONE;
    ring_step(SELF);
    SELF->placement = (struct placement *)&placed_by;
    ring_step(SELF);
    CHECK_LOG("kill;placement kill;");
}

TEST(following_rings_take_turns_to_look)
{
    int i;

    begin();
    for (i = 0; i <= RING_PROBE_COUNT + 1; i++) {
        WORK->mode = RING_INIT;
        WORK->scl.x = -1.0F;
        ring_step(SELF);
        CHECK_INT(WORK->submode, i % (RING_PROBE_COUNT + 1));
    }
    ring_reset_stagger();
    CHECK_INT(ring_stagger, 0);
}

TEST(a_ring_follows_the_ground)
{
    int i;

    ground = 12.0F;
    begin_ring(-1.0F); /* its count starts at 0 */
    ground = 19.9F;
    ring_step(SELF);
    CHECK_FLOAT(WORK->scl.y, 19.9F);
    CHECK_NEAR(WORK->pos.y, 27.9F, 1.0e-5F);
    CHECK_INT(WORK->submode, RING_PROBE_COUNT);
    ground = 14.0F;
    for (i = 0; i < RING_PROBE_COUNT; i++) {
        ring_step(SELF);
        CHECK_NEAR(WORK->pos.y, 27.9F, 1.0e-5F);
    }
    ring_step(SELF);
    CHECK_NEAR(WORK->pos.y, 22.0F, 1.0e-4F);
}

TEST(a_ring_far_from_the_camera_doesnt_look)
{
    begin_ring(-1.0F);
    ground = 5.0F;
    camera.pos.x += 400.0F;
    ring_step(SELF);
    CHECK_INT(probes, 1);
    CHECK_INT(WORK->submode, RING_PROBE_COUNT);
    camera.pos.x -= 1.0F;
    WORK->submode = 0;
    ring_step(SELF);
    CHECK_INT(probes, 2);
}

TEST(a_ring_falls_when_its_ground_goes)
{
    begin_ring(-1.0F);
    next_random = (RAND_MAX + 1) / 4;
    ground = -8.0F;
    ring_step(SELF);
    CHECK_INT(WORK->mode, RING_DONE);
    CHECK_INT(made, 2);
    check_lost(0);
    CHECK_VEC(MADE(0)->body.work.pos, 10.0F, 10.0F, 30.0F, 0.0F);
    CHECK_NEAR(MADE(0)->body.work.ang.y, 0x4000, 1);
    no_tasks = TRUE;
    WORK->mode = RING_WAIT;
    WORK->submode = 0;
    ring_step(SELF);
    CHECK_INT(WORK->mode, RING_DONE);
    CHECK_INT(made, 2);
}

/* a magnetic barrier */
static void begin_pull(Float off)
{
    begin_ring(0.0F);
    their_records[0].effects = PLAYER_MAGNETIC_BARRIER;
    PLAYER(0)->pos = WORK->pos;
    PLAYER(0)->pos.x += off;
}

TEST(a_barrier_pulls_a_ring_to_its_middle)
{
    begin_pull(49.0F);
    ring_step(SELF);
    CHECK_VEC(pulled_to, 59.0F, 27.0F, 30.0F, 1.0e-4F);
    CHECK_NEAR(pull, 49.0F * 0.026F, 1.0e-4F);
    CHECK_INT(WORK->timer, 1);
    CHECK_INT(WORK->ang.y, 0); /* its caller doesn't turn it */
    CHECK_FLOAT(RING(WORK)->spin, 3.0F);
    CHECK_INT(registers, 1);
    /* once started, it pulls from any distance, as from 50 */
    PLAYER(0)->pos.x += 1000.0F;
    ring_step(SELF);
    CHECK_NEAR(pull, 1.3F, 1.0e-4F);
    CHECK_INT(WORK->timer, 2);
}

TEST(a_barrier_leaves_a_ring_past_50)
{
    begin_pull(50.0F);
    ring_step(SELF);
    CHECK_INT(WORK->timer, 0);
    CHECK_FLOAT(pull, 0.0F);
    CHECK_FLOAT(RING(WORK)->spin, 3.0F); /* its sparkle's frame still moves */
    CHECK_INT(registers, 1);
}

TEST(a_near_pull_has_a_least_and_grows_with_speed)
{
    begin_pull(1.0F);
    ring_step(SELF);
    CHECK_NEAR(pull, 0.85F, 1.0e-5F);
    place(&their_records[0].speed, 3.0F, 4.0F, 0.0F);
    ring_step(SELF);
    CHECK_NEAR(pull, 0.85F * 3.5F, 1.0e-4F);
}

TEST(the_pull_aims_up_the_players_own_y)
{
    begin_pull(10.0F);
    PLAYER(0)->ang.z = 0x4000;
    ring_step(SELF);
    CHECK_VEC(pulled_to, 13.0F, 20.0F, 30.0F, 1.0e-3F);
    CHECK_POPPED();
}

TEST(nothing_pulls_without_a_player_or_barrier)
{
    begin_pull(10.0F);
    CHECK_INT(ring_attract(WORK), TRUE);
    their_records[0].effects = 0;
    CHECK_INT(ring_attract(WORK), FALSE);
    their_records[0].effects = PLAYER_MAGNETIC_BARRIER;
    present[0] = FALSE;
    CHECK_INT(ring_attract(WORK), FALSE);
}

/* a taken ring that felt the barrier 3 or more steps never draws its first
 * sparkle */
TEST(the_pull_spends_the_first_sparkle)
{
    int i;

    begin_pull(10.0F);
    for (i = 0; i < 3; i++) {
        ring_step(SELF);
    }
    WORK->mode = RING_SPARKLE;
    world_log[0] = 0;
    ring_step(SELF);
    CHECK_LOG("%s", "");
}

TEST(a_hit_scatters_the_rings_round)
{
    int i;

    begin();
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    rings_held = 4;
    next_random = (RAND_MAX + 1) / 8; /* 45 degrees */
    ring_lose(0);
    CHECK_LOG("no rings;sound %d;", SE_RINGS_LOST);
    CHECK_INT(made, 5);
    for (i = 0; i < 4; i++) {
        check_lost(i);
        CHECK_VEC(MADE(i)->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
        CHECK_NEAR(MADE(i)->body.work.ang.y, 0x2000 + (i * 0x4000), 1);
    }
}

/* the headings' whole degrees: 6 sevenths of a turn is 308, and a lone
 * ring's is 0 */
TEST(the_headings_round_down)
{
    begin();
    rings_held = 7;
    ring_lose(0);
    CHECK_NEAR(MADE(6)->body.work.ang.y, 308.0F * ANGLE_PER_DEGREE, 1.0F);
    made = 1;
    rings_held = 1;
    ring_lose(0);
    CHECK_INT(MADE(0)->body.work.ang.y, 0);
    made = 1;
    next_random = (RAND_MAX + 1) / 8; /* 45 degrees more */
    ring_scatter(0.0F, 0.0F, 0.0F, 7);
    check_lost(0);
    CHECK_NEAR(MADE(0)->body.work.ang.y, 45.0F * ANGLE_PER_DEGREE, 1.0F);
    CHECK_NEAR(MADE(6)->body.work.ang.y, 353.0F * ANGLE_PER_DEGREE, 1.0F);
}

TEST(no_more_than_20_scatter)
{
    begin();
    rings_held = 20;
    ring_lose(0);
    CHECK_INT(made, 21);
    made = 1;
    rings_held = 999;
    ring_lose(0);
    CHECK_INT(made, 21);
}

TEST(a_hit_with_no_rings_downs_the_player)
{
    begin();
    ring_lose(0);
    CHECK_LOG("down 0;sound %d;", SE_DOWN);
    character = CHARACTER_E102;
    ring_lose(0);
    CHECK_LOG("down 0;sound %d;", SE_E102_DOWN);
    CHECK_INT(made, 1);
}

TEST(player_1_loses_nothing)
{
    begin();
    rings_held = 9;
    ring_lose(1);
    CHECK_LOG("%s", "");
    CHECK_INT(made, 1);
}

TEST(a_full_pool_loses_the_rings_all_the_same)
{
    begin();
    no_tasks = TRUE;
    rings_held = 9;
    ring_lose(0);
    CHECK_LOG("no rings;sound %d;", SE_RINGS_LOST);
    ring_scatter(0.0F, 0.0F, 0.0F, 5);
    CHECK_INT(made, 1);
}

TEST(scatter_spreads_count_rings)
{
    begin();
    ring_scatter(1.0F, 2.0F, 3.0F, 3);
    CHECK_INT(made, 4);
    CHECK_VEC(MADE(2)->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(MADE(0)->body.work.ang.y, 0);
    CHECK_NEAR(MADE(1)->body.work.ang.y, 0x5555, 1);
    CHECK_NEAR(MADE(2)->body.work.ang.y, 0xaaaa, 1);
    ring_scatter(0.0F, 0.0F, 0.0F, 0);
    CHECK_INT(made, 4);
}

/* a scattered ring that has run its first step, from the origin */
#define EXTRA ((struct lost_ring_extra *)SELF->extra)

static void begin_lost(void)
{
    begin();
    place(&WORK->pos, 0.0F, 0.0F, 0.0F);
    lost_ring_step(SELF);
    CHECK_INT(WORK->mode, LOST_RING_FLY);
}

static void begin_lost_again(void)
{
    WORK->mode = LOST_RING_INIT;
    begin_lost();
}

static void begin_flight(void);

static void begin_flight_again(void)
{
    WORK->mode = LOST_RING_INIT;
    WORK->ang.x = WORK->ang.z = 0;
    begin_flight();
}

/* a flying ring, with no look for the ground soon, headed an eighth of a
 * turn off z */
static void begin_flight(void)
{
    begin_lost();
    EXTRA->probe = 5.0F;
    EXTRA->ground = -100.0F;
    WORK->ang.y = 0x2000;
    place(&WORK->pos, 0.0F, 0.0F, 0.0F);
}

TEST(a_ring_slows_and_lies)
{
    begin_flight();
    LOST_RING(WORK)->speed = 0.5F;
    lost_ring_step(SELF);
    CHECK_NEAR(WORK->pos.x, 0.106066F, 1.0e-5F);
    CHECK_NEAR(WORK->pos.z, 0.106066F, 1.0e-5F);
    LOST_RING(WORK)->speed = LOST_RING_LIE_SPEED; /* it flies at just this */
    lost_ring_step(SELF);
    CHECK_INT(WORK->mode, LOST_RING_FLY);
    begin_flight_again();
    LOST_RING(WORK)->speed = 0.1F;
    LOST_RING(WORK)->slow = 1.92F;
    lost_ring_step(SELF);
    CHECK_INT(WORK->mode, LOST_RING_LIE);
    CHECK_NEAR(WORK->pos.x, 0.212132F * 0.15F, 1.0e-5F);
    CHECK_NEAR(WORK->pos.z, 0.212132F * 0.15F, 1.0e-5F);
    begin_flight_again();
    LOST_RING(WORK)->speed = 0.1F;
    LOST_RING(WORK)->slow = just_before(2.4F, 0.08F); /* too slow to move */
    lost_ring_step(SELF);
    CHECK_FLOAT(WORK->pos.x, 0.0F);
    CHECK_FLOAT(WORK->scl.z, 0.0F);
    begin_flight_again();
    LOST_RING(WORK)->speed = 0.1F;
    LOST_RING(WORK)->slow = just_before(13.0F, 0.08F);
    WORK->ang.x = 0x4000; /* its up lies along z */
    lost_ring_step(SELF);
    CHECK_NEAR(WORK->scl.x, 0.0F, 1.0e-4F);
    CHECK_NEAR(WORK->scl.z, 6.88F, 1.0e-4F);
    CHECK_POPPED();
}

TEST(a_rings_rise_ends_at_0)
{
    begin_flight();
    WORK->scl.y = 0.0F;
    WORK->timer = 2;
    lost_ring_step(SELF);
    CHECK_NEAR(WORK->pos.y, -1.0F / 3.0F, 1.0e-5F);
}

/* a slope whose up is just 0.7 up doesn't turn it */
TEST(a_slope_at_the_bound)
{
    static const NJS_VECTOR up = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR turned;
    int z, x, found = 0;

    begin_flight();
    for (z = 0; z < 0x1c00 && !found; z++) {
        int near = (int)(acosf(0.7F / njCos(z)) * ANGLE_PER_RADIAN);

        for (x = near - 1; x <= near + 2 && !found; x++) {
            njPushMatrix(&_unit_matrix_);
            njRotateZ(NULL, z);
            njRotateX(NULL, x);
            njCalcVector(NULL, (NJS_VECTOR *)&up, &turned);
            njPopMatrix(1);
            if (turned.y == 0.7F) {
                WORK->ang.x = x;
                WORK->ang.z = z;
                found = 1;
            }
        }
    }
    CHECK(found);
    lost_ring_step(SELF);
    CHECK_INT(WORK->ang.y, 0x2000);
}

TEST(a_scattered_ring_starts_10_up)
{
    ring_stagger = RING_PROBE_COUNT - 1;
    begin_lost();
    CHECK_INT(ring_stagger, RING_PROBE_COUNT);
    next_random = (RAND_MAX + 1) / 4;
    begin_lost_again();
    CHECK_NEAR(LOST_RING(WORK)->spin, 16384.0F, 1.0F);
    CHECK_FLOAT(EXTRA->probe, 8.0F);
    CHECK_INT(ring_stagger, 0);
    CHECK_FLOAT(EXTRA->ground, -100.0F);
    CHECK_FLOAT(WORK->pos.y, 10.0F);
    CHECK_FLOAT(WORK->scl.y, 4.6F);
    CHECK_FLOAT(LOST_RING(WORK)->speed, 1.0F);
    CHECK_INT(WORK->id, RING_ID);
    SELF->destructor(SELF);
}

TEST(a_scattered_ring_flies_out_along_its_heading)
{
    ground = -100.0F;
    begin_lost();
    lost_ring_step(SELF);
    CHECK_VEC(WORK->pos, 0.0F, 10.0F + ((4.6F - (1.0F / 3.0F)) / 3.0F), 0.3F,
              1.0e-5F);
    WORK->ang.y = 0x4000;
    lost_ring_step(SELF);
    CHECK_NEAR(WORK->pos.x, 0.3F, 1.0e-5F);
    CHECK_NEAR(WORK->pos.z, 0.3F, 1.0e-5F);
    CHECK_INT(registers, 0);
}

TEST(a_scattered_ring_looks_for_the_ground_every_9_steps)
{
    int i;

    ground = -GROUND_FAR;
    begin_lost();
    lost_ring_step(SELF);
    CHECK_INT(probes, 1);
    CHECK_NEAR(probed_from, 16.88F, 1.0e-5F);
    /* with none, it takes the ground to be 100 below it */
    CHECK_FLOAT(EXTRA->ground, -90.0F);
    for (i = 0; i < 8; i++) {
        lost_ring_step(SELF);
    }
    CHECK_INT(probes, 1);
    lost_ring_step(SELF);
    CHECK_INT(probes, 2);
}

TEST(a_scattered_ring_bounces_lies_and_goes)
{
    int landed = 0;
    int steps;

    begin_lost(); /* over ground at 0 */
    for (steps = 1; WORK->mode == LOST_RING_FLY; steps++) {
        CHECK(steps < 2000);
        lost_ring_step(SELF);
        CHECK_INT(registers,
                  steps > LOST_RING_FLY_STEPS && WORK->mode == LOST_RING_FLY
                      ? steps - LOST_RING_FLY_STEPS
                      : registers);
        landed += WORK->timer == 0;
        if (registers > 0 && WORK->mode == LOST_RING_FLY) {
            CHECK_INT(WORK->submode, LOST_RING_FLY_STEPS + 1);
            CHECK_NEAR(registered_at.y, WORK->pos.y + 3.44F, 1.0e-5F);
        }
    }
    CHECK(landed == 20 || landed == 21); /* 0.04 slower each time, to 0.2 */
    CHECK_INT(WORK->mode, LOST_RING_LIE);
    CHECK_FLOAT(WORK->scl.x, 0.0F);
    CHECK_FLOAT(WORK->scl.z, 0.0F);
    CHECK_FLOAT(LOST_RING(WORK)->speed, 0.0F); /* the ground's height now */
    CHECK_FLOAT(LOST_RING(WORK)->slow, 1.08F);
    CHECK_NEAR(WORK->pos.y, 0.0F, 1.0F);
    draws = 0;
    clock_now = 2;
    for (steps = WORK->timer; steps < LOST_RING_LIE_STEPS; steps++) {
        CHECK_INT(WORK->mode, LOST_RING_LIE);
        lost_ring_step(SELF);
    }
    CHECK_INT(WORK->mode, LOST_RING_KILL);
    CHECK(draws >= 2 * 99);
    CHECK_LOG("%s", "");
    lost_ring_step(SELF);
    CHECK_LOG("destroy;");
    CHECK_POPPED();
}

TEST(a_lying_ring_blinks_by_the_clock)
{
    begin_lost();
    WORK->mode = LOST_RING_LIE;
    WORK->scl.x = 2.0F;
    WORK->scl.z = 3.0F;
    place(&WORK->pos, 5.0F, 6.0F, 7.0F);
    clock_now = 1;
    lost_ring_step(SELF);
    CHECK_INT(draws, 0);
    CHECK_VEC(registered_at, 7.0F, 9.44F, 10.0F, 1.0e-5F);
    CHECK_VEC(WORK->pos, 5.0F, 6.0F, 7.0F, 0.0F);
    clock_now = 2;
    lost_ring_step(SELF);
    CHECK_INT(draws, 2);
}

static void check_taken(int mode)
{
    begin_lost();
    WORK->mode = (Sint8)mode;
    WORK->pos.y = 1.0F;
    LOST_RING(WORK)->spin = 77.0F;
    take(&players[0].task);
    lost_ring_step(SELF);
    CHECK_LOG("rings 1;sound %d;", SE_RING);
    CHECK_INT(WORK->mode, LOST_RING_SPARKLE);
    CHECK_FLOAT(LOST_RING(WORK)->spin, 0.0F);
    CHECK_FLOAT(WORK->scl.x, -2.0F);
    CHECK_FLOAT(WORK->scl.z, -4.0F);
    CHECK_FLOAT(WORK->pos.y, 4.44F);
    CHECK_INT(units[0].collision.flags & COLLISION_HIT, 0);
    WORK->mode = (Sint8)mode;
    their_records[0].effects = PLAYER_FALLING;
    take(&players[0].task);
    lost_ring_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->mode, LOST_RING_SPARKLE);
}

TEST(a_flying_ring_can_be_taken)
{
    check_taken(LOST_RING_FLY);
}

TEST(a_lying_ring_can_be_taken)
{
    check_taken(LOST_RING_LIE);
}

/* the US plays the whole sparkle. JP's scattered ring sparkles for a step */
TEST(a_scattered_rings_sparkle)
{
    int steps;

    begin_lost();
    WORK->mode = LOST_RING_SPARKLE;
    WORK->scl.x = -2.0F;
    WORK->scl.z = -4.0F;
    LOST_RING(WORK)->spin = 0.0F;
    for (steps = 0; WORK->mode != LOST_RING_KILL; steps++) {
        CHECK(steps < 30);
        lost_ring_step(SELF);
    }
#ifdef SA_US
    CHECK(steps == 15 || steps == 16);
#else
    CHECK_INT(steps, 1);
#endif
    world_log[0] = 0;
    lost_ring_step(SELF);
    CHECK_LOG("destroy;");
}

/* on ground past about 45 degrees, it turns to run downhill */
TEST(a_steep_slope_turns_a_scattered_ring)
{
    begin_lost();
    slope.x = -0x3000; /* the ground's up leans to -z */
    WORK->ang.y = 0;
    lost_ring_step(SELF);
    CHECK_NEAR((Uint16)WORK->ang.y, 0x8000, 2);
    WORK->ang.y = 0;
    slope.x = -0x1000;
    EXTRA->probe = 0.0F;
    lost_ring_step(SELF);
    CHECK_INT(WORK->ang.y, 0);
}

TEST(a_scattered_rings_shadow_shrinks_with_height)
{
    begin_lost();
    place(&WORK->pos, 1.0F, 100.0F, 3.0F);
    LOST_RING(WORK)->spin = 85.0F;
    lost_ring_draw(SELF, 0.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[0].what, shadow_object);
    CHECK_VEC(drawn[0].at, 1.0F, 0.4F, 3.0F, 1.0e-5F);
    CHECK_NEAR(drawn[0].y.y, 0.25F, 1.0e-5F);
    CHECK_PTR(drawn[1].what, &ring_model);
    CHECK_VEC(drawn[1].at, 1.0F, 103.44F, 3.0F, 1.0e-4F);
    CHECK_VEC(drawn[1].x, 0.0F, 0.0F, -1.0F, 1.0e-3F); /* 90 degrees */
    CHECK_POPPED();
    lost_ring_draw(SELF, 50.0F, 0.0F, 0.0F);
    CHECK_NEAR(drawn[2].y.y, 0.4F, 1.0e-5F);
}

#ifdef SA_US
TEST(scattered_rings_draw_while_paused)
{
    begin_lost();
    paused = TRUE;
    LOST_RING(WORK)->spin = 10.0F;
    EXTRA->ground = -7.0F;
    lost_ring_draw_flying(SELF);
    CHECK_NEAR(drawn[0].at.y, -6.6F, 1.0e-5F);
    CHECK_FLOAT(LOST_RING(WORK)->spin, 10.0F);
    LOST_RING(WORK)->speed = 4.0F;
    lost_ring_draw_lying(SELF);
    CHECK_NEAR(drawn[2].at.y, 4.4F, 1.0e-5F);
}
#endif
