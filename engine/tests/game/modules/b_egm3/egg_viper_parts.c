/* modules/b_egm3/egg_viper.c: the Egg Viper's needles and tail, his lasers
 * and the energy ball, Eggman in his back and his nose, the pillars of his
 * end, the arena and the flashes of the palette */
#include "check.h"

#include "b_egm3/egg_viper.c"

#include "modules/b_egm3/viper.h"

static NJS_POINT3 blast_at, player_put;
static int blasts, downs, placed, objects_drawn;

void egg_viper_blast_create(struct blast_params *params)
{
    CHECK_PTR(params, &laser_blast);
    blast_at = *params->pos;
    blasts++;
}

void player_down(int player)
{
    CHECK_INT(player, 0);
    downs++;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    player_put.x = x;
    player_put.y = y;
    player_put.z = z;
    placed++;
}

void njDrawObject(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    objects_drawn++;
}

static int fog_off; /* how often it was put off and not back on */

void njFogDisable(void)
{
    fog_off++;
}

void njFogEnable(void)
{
    fog_off--;
}

static void begin(void)
{
    viper_begin(VIPER_WAIT);
    blasts = downs = placed = objects_drawn = 0;
    joint_light_step = -16;
    smoke_wait = 0;
}

/* step the child until it kills itself */
static int until_killed(int child)
{
    int steps = 0, before = killed;

    while (killed == before) {
        STEP_CHILD(child);
        CHECK(++steps < 5000);
    }
    return steps;
}

/* ---- the needles --------------------------------------------------------- */

static int needle_until(int i, int mode)
{
    int steps = 0;

    do {
        egg_viper_needle_step(NEEDLE(i));
        CHECK(++steps < 1000);
    } while (NEEDLE_BODY(i)->mode != mode);
    return steps;
}

static void needles_begin(int side)
{
    int i;

    begin();
    own.side = side;
    egg_viper_matrices[NODE_PART][12] = -50.0F;
    egg_viper_matrices[NODE_PART + 1][12] = 50.0F;
    egg_viper_matrices[NODE_PART][13] = egg_viper_matrices[NODE_PART + 1][13] =
        80.0F;
    for (i = 0; i < EGG_VIPER_NEEDLES; i++) {
        CHECK_INT(needle_until(i, PART_FOLDED), 2);
        CHECK_FLOAT(NEEDLE_BODY(i)->pos.x, i ? 50.0F : -50.0F);
        CHECK_INT(NEEDLE_BODY(i)->ang.z, i ? 0xc000 : 0x4000);
        CHECK_INT(needle_own[i].spin, i ? 0x200 : -0x200);
    }
}

TEST(a_needle_unfolds_ahead_and_below)
{
    int i;

    for (i = 0; i < EGG_VIPER_NEEDLES; i++) {
        needles_begin(0);
        egg_viper_needle_step(NEEDLE(i));
        CHECK_INT(NEEDLE_BODY(i)->mode, PART_FOLDED);
        needle_own[i].flags = PART_GO;
        CHECK_INT(needle_until(i, PART_UNFOLD), 1);
        CHECK_INT(needle_until(i, PART_HOLD), 16 + 10 + 10 + 32 + 10);
        CHECK_LOG(i ? "" : "held 1f4;"); /* one for both */
        CHECK_INT(needle_own[i].flags, 0);
        CHECK_INT(needle_own[i].spin, i ? 0x400 : -0x400);
        CHECK_INT(NEEDLE_BODY(i)->ang.z, 0);
        CHECK_FLOAT(NEEDLE_BODY(i)->pos.y, 40.0F);
        CHECK_FLOAT(NEEDLE_BODY(i)->pos.z, -100.0F);
        CHECK_FLOAT(children[1 + i].shapes[0].size_y, 10.0F);
        CHECK_PTR(children[FIRST].task.step, part_top_step);
        CHECK_INT(CHILD(FIRST)->tick, i);
        egg_viper_needle_step(NEEDLE(i)); /* and there it stays */
        CHECK_FLOAT(NEEDLE_BODY(i)->pos.y, 40.0F);
        CHECK_FLOAT(NEEDLE_BODY(i)->pos.z, -100.0F);
    }
    needles_begin(1); /* the other way */
    needle_own[0].flags = PART_GO;
    needle_until(0, PART_HOLD);
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.z, 100.0F);
}

TEST(a_needle_strikes_where_player_0_stood)
{
    needles_begin(0);
    needle_own[0].flags = PART_GO;
    needle_until(0, PART_HOLD);
    hero.pos.x = -50.0F;
    hero.pos.y = 90.0F;
    hero.pos.z = -300.0F;
    fight_log[0] = 0;
    needle_own[0].flags = PART_GO;
    CHECK_INT(needle_until(0, PART_STRIKE), 1);
    while (fight_log[0] == 0) { /* back first */
        egg_viper_needle_step(NEEDLE(0));
    }
    CHECK_LOG("sound 1f3;");
    CHECK_NEAR(NEEDLE_BODY(0)->pos.z, -30.0F, 0.1F);
    hero.pos.z = -900.0F; /* too late to turn it */
    while (NEEDLE_BODY(0)->submode != 5) {
        egg_viper_needle_step(NEEDLE(0));
    }
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.y, 30.0F);
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.z, -300.0F);
    needle_until(0, PART_HOLD);
    CHECK_INT(needle_own[0].flags, 0);
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.y, 40.0F);
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.z, -100.0F);
}

TEST(a_needle_folds_as_it_was)
{
    int i, before;

    for (i = 0; i < EGG_VIPER_NEEDLES; i++) {
        needles_begin(0);
        needle_own[i].flags = PART_GO;
        needle_until(i, PART_HOLD);
        fight_log[0] = 0;
        needle_own[i].flags = PART_RETURN;
        before = registered;
        CHECK_INT(needle_until(i, PART_FOLD), 1);
        needle_until(i, PART_READY);
        CHECK_INT(registered, before + 1); /* touches none till it's in */
        CHECK_LOG("stop;destroy children;");
        CHECK_INT(needle_own[i].spin, i ? 0x200 : -0x200);
        CHECK_INT(NEEDLE_BODY(i)->ang.z, i ? 0xc000 : 0x4000);
        CHECK_NEAR(NEEDLE_BODY(i)->pos.y, 80.0F, 1e-3F);
        CHECK_NEAR(NEEDLE_BODY(i)->pos.z, 0.0F, 1e-3F);
        CHECK_FLOAT(children[1 + i].shapes[0].size_y, 5.0F);
    }
}

TEST(the_needles_fall_one_after_another)
{
    int i;

    needles_begin(0);
    task_create(TASK_WORK, 2, parts_fall_step);
    STEP_CHILD(FIRST);
    CHECK_INT(needle_own[0].flags, FALL);
    for (i = 0; i < 29; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(needle_own[1].flags, 0);
    CHECK_INT(killed, 0);
    STEP_CHILD(FIRST);
    CHECK_INT(needle_own[1].flags, FALL);
    CHECK_INT(killed, 1);
    egg_viper_needle_step(NEEDLE(0));
    CHECK_INT(NEEDLE_BODY(0)->mode, PART_FALL);
    CHECK_INT(needle_own[0].flags, 0);
    egg_viper_needle_step(NEEDLE(0));
    CHECK_INT(bombs, 1);
    CHECK_FLOAT(bomb_at.y, 80.0F);
    CHECK_FLOAT(NEEDLE_BODY(0)->pos.y, 80.0F + 3.0F - GRAVITY);
    i = registered;
    while (killed == 1) {
        egg_viper_needle_step(NEEDLE(0));
    }
    CHECK(NEEDLE_BODY(0)->pos.y < -200.0F);
    CHECK_INT(bombs, 1);
    CHECK(registered > i);
}

TEST(held_off_a_needle_touches_none)
{
    needles_begin(0);
    registered = saved = 0;
    egg_viper_needle_step(NEEDLE(0));
    CHECK_INT(registered, 1);
    CHECK_INT(saved, 1);
    own.flags = VIPER_HELD_OFF;
    egg_viper_needle_step(NEEDLE(0));
    CHECK_INT(registered, 1);
}

TEST(player_0_rides_a_needle_round)
{
    needles_begin(0);
    needle_own[0].flags = PART_GO;
    needle_until(0, PART_HOLD);
    STEP_CHILD(FIRST);
    CHECK_FLOAT(children[FIRST].shapes[0].center.y, 5.0F); /* on its top */
    CHECK_FLOAT(CHILD(FIRST)->pos.x, -50.0F);
    CHECK_INT(placed, 0);
    own.flags = VIPER_RIDDEN;
    STEP_CHILD(FIRST);
    CHECK_INT(own.flags, 0);
    hero.pos.x = -40.0F; /* 10 off its middle */
    hero.pos.z = -100.0F;
    hero.ang.y = 0x1000;
    NEEDLE_BODY(0)->pos.x = -30.0F; /* it has moved 20 */
    CHILD(FIRST)->flags = COLLISION_UNDER;
    STEP_CHILD(FIRST);
    CHECK_INT(own.flags, VIPER_RIDDEN);
    CHECK_NEAR(player_put.x, -30.0F + (10.0F * njCos(0x400)), 1e-3F);
    CHECK_NEAR(player_put.z, -100.0F + (10.0F * njSin(0x400)), 1e-3F);
    CHECK_NEAR(player_put.y, 40.0F + 5.0F + 5.0F - 0.1F, 1e-3F);
    CHECK_INT(hero.ang.y, 0x1400);
    CHECK_INT(hero_motion.aim.y, 0x1400);
    CHECK_INT(CHILD(FIRST)->flags, 0);
    CHECK_INT(placed, 1);
}

/* ---- the tail ------------------------------------------------------------ */

#define SEGMENT(i) (FIRST + (i))
static struct egg_viper_record segment_own[EGG_VIPER_SEGMENTS];

static void segments_begin(int count, int kind)
{
    int i;

    begin();
    memset(segment_own, 0, sizeof segment_own);
    for (i = 0; i < count; i++) {
        task_create(TASK_WORK, 2, egg_viper_segment_step);
        children[SEGMENT(i)].task.extra = &segment_own[i];
        CHILD(SEGMENT(i))->tick = i | kind;
        egg_viper_segments[i] = &children[SEGMENT(i)].task;
        egg_viper_segment_pos[i] = &CHILD(SEGMENT(i))->pos;
        egg_viper_segment_ang[i] = &CHILD(SEGMENT(i))->ang;
    }
    egg_viper_anchor_matrix[13] = 50.0F;
}

static void step_segments(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        STEP_CHILD(SEGMENT(i));
    }
}

TEST(his_tail_trails_20_apart)
{
    int i;

    segments_begin(3, EGG_VIPER_PLAIN);
    VIPER_BODY->ang.y = 0x4000;
    step_segments(3);
    CHECK_FLOAT(CHILD(SEGMENT(0))->pos.y, 50.0F);
    CHECK_NEAR(CHILD(SEGMENT(2))->pos.x, -40.0F, 1e-3F);
    CHECK_INT(children[SEGMENT(0)].collision.kind, COLLISION_OBJECT);
    for (i = 0; i < 100; i++) {
        egg_viper_anchor_matrix[14] += 5.0F; /* he turns along z */
        step_segments(3);
    }
    CHECK_NEAR(CHILD(SEGMENT(2))->pos.x, 0.0F, 0.5F);
    CHECK_NEAR(CHILD(SEGMENT(2))->pos.z, 500.0F - 60.0F, 0.5F);
    CHECK_NEAR((Sint16)CHILD(SEGMENT(2))->ang.y, 0, 0x200);
    CHECK_INT(registered, 0); /* only joints touch */
}

TEST(a_tail_straight_up_turns_as_the_one_before)
{
    segments_begin(1, EGG_VIPER_TAIL);
    step_segments(1);
    VIPER_BODY->ang.y = 0x1234;
    CHILD(SEGMENT(0))->pos.y = 20.0F; /* right under him */
    step_segments(1);
    CHECK_INT(CHILD(SEGMENT(0))->ang.x & 0xffff, 0xc000);
    CHECK_INT(CHILD(SEGMENT(0))->ang.y, 0x1234);
    CHECK_FLOAT(CHILD(SEGMENT(0))->pos.y, 30.0F);
    CHILD(SEGMENT(0))->pos.y = 50.0F; /* right on him */
    step_segments(1);
    CHECK_FLOAT(CHILD(SEGMENT(0))->pos.z, 20.0F);
}

TEST(a_still_tail_hangs_as_he_gathers)
{
    int i;

    segments_begin(1, EGG_VIPER_PLAIN);
    step_segments(1);
    step_segments(1);
    CHILD(SEGMENT(0))->pos.z = -20.0F;
    step_segments(1);
    step_segments(1);
    CHECK_FLOAT(CHILD(SEGMENT(0))->pos.y, 50.0F);
    own.flags = VIPER_SEGMENTS_HANG;
    for (i = 0; i < 20; i++) {
        step_segments(1);
    }
    CHECK(CHILD(SEGMENT(0))->pos.y < 50.0F);
    CHECK_NEAR(CHILD(SEGMENT(0))->pos.x, 0.0F, 1e-3F);
}

TEST(a_joint_fires_over_the_top_of_his_arc)
{
    int above;

    for (above = 0; above < 2; above++) {
        Float y = above ? 50.0F : -300.0F;

        segments_begin(1, EGG_VIPER_JOINT);
        egg_viper_anchor_matrix[13] = y;
        step_segments(1);
        own.flags = VIPER_FIRING;
        egg_viper_anchor_matrix[13] = y + 40.0F;
        step_segments(1);
        CHECK(segment_own[0].moved.y > 0.0F);
        CHECK_INT(made, SEGMENT(1));
        egg_viper_anchor_matrix[13] = y - 20.0F;
        step_segments(1);
        CHECK(segment_own[0].moved.y < 0.0F);
        CHECK_INT(made, SEGMENT(1) + above); /* none from under the floor */
        step_segments(1);
        CHECK_INT(made, SEGMENT(1) + above); /* falling, no more */
    }
    CHECK_PTR(children[SEGMENT(1)].task.step, laser_step);
    CHECK_INT(CHILD(SEGMENT(1))->tick, LASER_JOINT);
}

TEST(a_hit_joint_throws_player_0_up_and_rests)
{
    int i;

    segments_begin(1, EGG_VIPER_JOINT);
    step_segments(1);
    CHECK_INT(registered, 1);
    CHILD(SEGMENT(0))->flags = COLLISION_DAMAGED;
    step_segments(1);
    CHECK_FLOAT(thrown.y, 3.5F);
    CHECK_LOG("sound 1f8;");
    CHECK_INT(bombs, 1);
    CHECK_NEAR(bomb_at.y, CHILD(SEGMENT(0))->pos.y + 15.0F, 1e-3F);
    CHECK_INT(registered, 1);
    threw = FALSE;
    for (i = 0; i < 59; i++) {
        step_segments(1);
    }
    CHECK_INT(registered, 1);
    CHECK(CHILD(SEGMENT(0))->flags & COLLISION_DAMAGED);
    step_segments(1);
    CHECK_INT(CHILD(SEGMENT(0))->flags, 0);
    CHECK_INT(registered, 2);
    CHECK(!threw);
    step_segments(1);
    CHECK_INT(children[SEGMENT(0)].collision.kind, COLLISION_ITEM);
}

TEST(his_tail_falls_from_its_end)
{
    int i, steps = 0;

    segments_begin(EGG_VIPER_SEGMENTS, EGG_VIPER_PLAIN);
    step_segments(EGG_VIPER_SEGMENTS);
    i = made;
    task_create(TASK_WORK, 2, segments_fall_step);
    while (!(segment_own[12].flags & FALL)) {
        STEP_CHILD(i);
        steps++;
    }
    CHECK_INT(steps, 20);
    CHECK_INT(segment_own[11].flags, 0);
    CHECK_INT(steps + until_killed(i), 13 * 20);
    CHECK_INT(segment_own[0].flags, FALL);
    STEP_CHILD(SEGMENT(0));
    STEP_CHILD(SEGMENT(0));
    CHECK_INT(bombs, 1);
    CHECK_FLOAT(bomb_scale, 1.5F);
    until_killed(SEGMENT(0));
    CHECK(CHILD(SEGMENT(0))->pos.y < -200.0F);
}

/* ---- the lasers ---------------------------------------------------------- */

#define LASER ((struct laser *)children[FIRST].task.extra)

static void fire(int kind, Float z)
{
    NJS_POINT3 pos = {0.0F, 165.0F, 0.0F};

    pos.z = z;
    laser_create(&pos, kind);
    CHECK_INT(CHILD(FIRST)->tick, kind);
    STEP_CHILD(FIRST);
}

TEST(an_aimed_laser_leads_player_0_while_there_is_floor)
{
    int kind;

    for (kind = LASER_JOINT; kind <= LASER_AIMED; kind++) {
        begin();
        hero_motion.speed.z = 4.0F;
        fire(kind, 0.0F);
        CHECK_FLOAT(LASER->target.x, 100.0F);
        CHECK_FLOAT(LASER->target.y, 15.0F);
        CHECK_FLOAT(LASER->target.z, 40.0F); /* 10 steps on */
        begin();
        hero_motion.speed.z = 4.0F;
        floor_to = 79.0F; /* but the floor is looked for 20 on */
        fire(kind, 0.0F);
        CHECK_FLOAT(LASER->target.z, 0.0F);
        CHECK_LOG("sound 1e9;");
    }
}

TEST(a_passing_laser_reaches_300_along)
{
    begin();
    hero_motion.speed.z = 4.0F;
    fire(LASER_PASSING, 0.0F);
    CHECK_FLOAT(LASER->target.z, 0.0F); /* no lead */
    begin();
    fire(LASER_PASSING, 301.0F);
    CHECK_FLOAT(LASER->target.z, 1.0F);
    begin();
    fire(LASER_PASSING, -400.0F);
    CHECK_FLOAT(LASER->target.z, -100.0F);
}

TEST(a_laser_with_no_floor_ends_at_once)
{
    begin();
    floor_to = floor_from - 1.0F;
    fire(LASER_JOINT, 0.0F);
    CHECK_LOG("");
    CHECK_INT(until_killed(FIRST), 1);
    CHECK_INT(made, FIRST + 1);
}

TEST(a_laser_flies_15_steps_and_strikes)
{
    int i;

    begin();
    fire(LASER_PASSING, 0.0F);
    CHECK_PTR(children[FIRST + 1].task.step, flash_step);
    CHECK_NEAR(LASER->tip.x, 100.0F / 15.0F, 1e-4F);
    CHECK_NEAR(LASER->tip.y, 155.0F, 1e-3F);
    CHECK_FLOAT(CHILD(FIRST)->pos.x, 0.0F); /* its tail stays */
    CHECK_INT(CHILD(FIRST)->ang.y & 0xffff, 0x4000);
    for (i = 1; i < 15; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_NEAR(LASER->length, njSqrt(32500.0F) * LASER_SCALE, 1e-2F);
    CHECK_INT(made, FIRST + 2);
    STEP_CHILD(FIRST);
    CHECK_PTR(children[FIRST + 2].task.step, impact_step);
    CHECK_FLOAT(CHILD(FIRST)->pos.x, 100.0F); /* now the tail follows */
    CHECK_FLOAT(CHILD(FIRST)->pos.y, 15.0F);
    CHECK_INT(blasts, 0);
    CHECK_INT(until_killed(FIRST), 15);
    CHECK_NEAR(LASER->length, 0.0F, 1e-3F);
}

TEST(an_aimed_laser_blasts)
{
    int i;

    begin();
    fire(LASER_AIMED, 0.0F);
    CHECK_INT(made, FIRST + 1); /* the charge was its flash */
    for (i = 0; i < 15; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(blasts, 1);
    CHECK_FLOAT(blast_at.x, 100.0F);
    CHECK_PTR(children[FIRST + 1].task.step, blast_flash_step);
    CHECK_LOG("sound 1e9;sound 1f2;");
}

/* ---- the small effects --------------------------------------------------- */

TEST(the_small_effects_end_themselves)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct angles ang = {4, 5, 6};

    begin();
    flash_create(&pos, &ang);
    CHECK_FLOAT(CHILD(FIRST)->pos.z, 3.0F);
    CHECK_INT(CHILD(FIRST)->ang.y, 5);
    CHECK_NEAR(until_killed(FIRST), 10, 1);
    begin();
    charge_create(&pos, &ang);
    CHECK_INT(until_killed(FIRST), 19); /* from 20 down to 1 */
    begin();
    impact_create(&pos);
    CHECK_INT(until_killed(FIRST), 5);
    CHECK_INT(registered, 4); /* it hurts until then */
    CHECK_LOG("sound 1ea;");
    CHECK_PTR(children[FIRST + 1].task.step, scorch_step);
    CHECK_NEAR(until_killed(FIRST + 1), 21, 1);
}

TEST(sprites_play_round_or_once)
{
    struct egg_viper_record record;

    begin();
    memset(&record, 0, sizeof record);
    record.sprite = &effect_sprite; /* 5 frames */
    record.speed = 1.5F;
    CHECK_INT(sprite_play(&record), 0);
    CHECK_INT(sprite_play(&record), 0);
    CHECK_INT(sprite_play(&record), 1);
    CHECK_FLOAT(record.frame, 4.0F);
    record.frame = 2.5F;
    CHECK_INT(sprite_loop(&record), 0); /* 4 itself is shown */
    CHECK_INT(sprite_loop(&record), 1);
    CHECK_FLOAT(record.frame, 1.5F);
    record.motion = &motion_of_11;
    record.frame = 9.0F;
    CHECK_INT(motion_play(&record), 1);
    CHECK_FLOAT(record.frame, 10.0F);
    CHECK_INT(motion_rewind(&record), 0);
    record.frame = 1.0F;
    CHECK_INT(motion_rewind(&record), 1);
    CHECK_FLOAT(record.frame, 0.0F);
}

TEST(the_ball_homes_until_near_and_then_flies_on)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    struct egg_viper_record *ball;
    int steps = 0;

    begin();
    hero.pos.x = 0.0F;
    hero.pos.z = 400.0F;
    ball_create(&pos);
    ball = children[FIRST].task.extra;
    while (CHILD(FIRST)->mode != 2) {
        STEP_CHILD(FIRST);
        CHECK(++steps < 20);
    }
    CHECK_NEAR(steps, 10, 1);
    CHECK_FLOAT(ball->scale, 1.0F);
    CHECK_LOG("sound 1f1;");
    STEP_CHILD(FIRST);
    CHECK_NEAR(CHILD(FIRST)->pos.z, 0.1F, 1e-4F); /* 0.1 faster a step */
    STEP_CHILD(FIRST);
    CHECK_NEAR(CHILD(FIRST)->pos.z, 0.3F, 1e-4F);
    while (CHILD(FIRST)->mode == 2) {
        STEP_CHILD(FIRST);
        CHECK(++steps < 500);
    }
    CHECK(CHILD(FIRST)->pos.z >= 250.0F);
    CHECK(CHILD(FIRST)->pos.z < 260.0F);
    hero.pos.z = -400.0F; /* it doesn't turn back */
    until_killed(FIRST);
    CHECK(CHILD(FIRST)->pos.z > 500.0F);
}

TEST(the_gathering_light_ends_with_his_flag)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    struct angles ang = {0, 0, 0};
    int i;

    begin();
    draw_palettes[0][0] = 0xff102030;
    palette_save();
    own.flags = VIPER_GATHERING;
    gather_create(&pos, &ang);
    for (i = 0; i < 420; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(killed, 0);
    CHECK_FLOAT(((struct egg_viper_record *)children[FIRST].task.extra)->along,
                1.0F);
    CHECK_NEAR(GATHER(CHILD(FIRST))->grown, 420 - 357, 1);
    CHECK((draw_palettes[0][0] & 0xff) >= 0xfd);
    own.flags = 0;
    CHECK_INT(until_killed(FIRST), 1);
    children[FIRST].task.destructor(&children[FIRST].task);
    CHECK_INT(draw_palettes[0][0], 0xff102030);
}

/* ---- the pillars --------------------------------------------------------- */

TEST(three_pillars_grow_where_he_went_down)
{
    NJS_POINT3 pos = {10.0F, -400.0F, 0.0F};
    int i;

    begin();
    memset(pillar_uvs, 0, sizeof pillar_uvs);
    pillars_create(&pos);
    CHECK_INT(made, FIRST + 3);
    CHECK_LOG("held 1fa;");
    CHECK_FLOAT(CHILD(FIRST)->pos.x, 110.0F);
    CHECK_FLOAT(PILLAR_WIDTH(CHILD(FIRST + 1)), 1.4F);
    for (i = 0; i < 8; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(bombs, 1); /* one in 8 steps */
    CHECK_FLOAT(bomb_scale, 3.0F);
    CHECK_FLOAT(bomb_at.x, 110.0F);
    CHECK_FLOAT(bomb_at.y, 0.0F);
    CHECK_INT(pillar_uvs[57].tex.v, 120);
    for (i = 0; i < 10; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(pillar_uvs[0].tex.v, 270 - 256); /* round */
    for (i = 0; i < 100; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(CHILD(FIRST)->timer, 10);
    CHECK_INT(CHILD(FIRST)->mode, 3);
    frame_step = 0;
    objects_drawn = 0;
    pillar_draw(&children[FIRST].task);
    CHECK_INT(objects_drawn, 10); /* 9 whole and the growing one */
    CHILD(FIRST)->timer = 1;
    objects_drawn = 0;
    pillar_draw(&children[FIRST].task);
    CHECK_INT(objects_drawn, 1); /* the first is lost for a while */
}

TEST(the_later_pillars_wait)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    int i;

    begin();
    pillars_create(&pos);
    for (i = 0; i < 30; i++) {
        STEP_CHILD(FIRST + 1);
    }
    CHECK_INT(CHILD(FIRST + 1)->mode, 1);
    STEP_CHILD(FIRST + 1);
    CHECK_INT(CHILD(FIRST + 1)->mode, 2);
}

/* ---- Eggman -------------------------------------------------------------- */

#define EGGMAN CHILD(FIRST)

TEST(eggman_rises_from_his_back_and_goes_back_in)
{
    int i;

    begin();
    own.flags = VIPER_BACK_OPEN | VIPER_GENTLE_THROW;
    egg_viper_matrices[NODE_EGGMAN_RISE][12] = -30.0F;
    eggman_energy_create();
    STEP_CHILD(FIRST);
    CHECK_LOG("sound 1ee;");
    CHECK_FLOAT(push_way, -1.0F);
    for (i = 0; i < 30; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(EGGMAN->mode, 2);
    CHECK_NEAR(EGGMAN->pos.x, -30.0F, 1e-3F);
    for (i = 0; i < 40; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(EGGMAN->mode, 3); /* his motion's end, then back and forth */
    for (i = 0; i < 25; i++) {
        STEP_CHILD(FIRST);
        CHECK(((struct egg_viper_record *)children[FIRST].task.extra)->frame >=
              35.0F);
    }
    own.flags = 0;
    STEP_CHILD(FIRST);
    CHECK_INT(EGGMAN->mode, 4);
    until_killed(FIRST);
}

/* the throw a hit in mode gives */
static void hit_eggman(int mode, Uint32 flags)
{
    begin();
    own.flags = VIPER_BACK_OPEN | flags;
    egg_viper_matrices[NODE_EGGMAN_RISE][12] = 30.0F;
    eggman_energy_create();
    while (EGGMAN->mode != mode) {
        STEP_CHILD(FIRST);
    }
    registered = 0;
    EGGMAN->flags = COLLISION_DAMAGED;
    STEP_CHILD(FIRST);
    CHECK(threw);
    CHECK(own.flags & VIPER_HIT);
    CHECK(own.flags & VIPER_HELD_OFF);
    CHECK_INT(registered, 0);
    CHECK_INT(HIT_PAUSE(EGGMAN), 60);
    threw = FALSE;
    own.flags &= ~VIPER_HIT;
    STEP_CHILD(FIRST);
    CHECK(!threw); /* one hit counts once */
    CHECK_INT(own.flags & VIPER_HIT, 0);
}

TEST(a_hit_on_eggman_throws_player_0_off_his_back)
{
    hit_eggman(1, VIPER_GENTLE_THROW);
    CHECK_FLOAT(thrown.x, 4.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    hit_eggman(2, 0);
    CHECK_FLOAT(thrown.x, 4.0F);
    hit_eggman(3, VIPER_GENTLE_THROW);
    CHECK_FLOAT(thrown.x, 4.0F);
    hit_eggman(3, 0); /* high over the gap to the row */
    CHECK_FLOAT(thrown.x, -7.5F);
    CHECK_FLOAT(thrown.y, 8.0F);
}

TEST(eggman_in_the_nose_takes_a_hit_and_goes_in)
{
    int i;

    begin();
    own.flags = VIPER_FRONT_OPEN;
    egg_viper_node_matrices[EGG_VIPER_EGGMAN_NODE -
                            EGG_VIPER_NODE_MATRICES_FIRST][13] = 12.0F;
    eggman_boom_create();
    for (i = 0; i < 41; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(EGGMAN->mode, 2);
    CHECK_FLOAT(EGGMAN->pos.y, 12.0F);
    EGGMAN->flags = COLLISION_DAMAGED;
    STEP_CHILD(FIRST);
    CHECK_FLOAT(thrown.x, 0.0F);
    CHECK_FLOAT(thrown.y, 3.0F);
    CHECK_INT(own.flags, VIPER_FRONT_OPEN | VIPER_HIT);
    for (i = 0; i < 60; i++) {
        CHECK(EGGMAN->flags & COLLISION_DAMAGED);
        STEP_CHILD(FIRST);
    }
    CHECK_INT(EGGMAN->flags, 0);
    own.flags = 0;
    hit_wait = 5;
    STEP_CHILD(FIRST);
    STEP_CHILD(FIRST);
    CHECK_INT(EGGMAN->mode, 3); /* once the hit is over */
    hit_wait = 0;
    until_killed(FIRST);
}

/* ---- the pads ------------------------------------------------------------ */

TEST(the_pads_stay_off_for_the_time_given)
{
    begin();
    pads_hold(60);
    CHECK_INT(until_killed(FIRST), 60);
    CHECK_INT(pads_off, 60);
    CHECK_INT(pads_on, 0);
    children[FIRST].task.destructor(&children[FIRST].task);
    CHECK_INT(pads_on, 1);
}

/* ---- the arena ----------------------------------------------------------- */

static void arena_begin(void)
{
    begin();
    task_create(TASK_WORK, 2, egg_viper_arena_step);
    joint_light_material[0].diffuse.argb.g = 100;
    arena_smoke_steps[0].u = 100;
    arena_smoke_steps[0].v = 0;
    arena_smoke_steps[1].u = 0;
    arena_smoke_steps[1].v = 100;
    memset(arena_smoke_scroll, 0, sizeof arena_smoke_scroll);
    arena_smoke_uvs[3].color = 0;
}

TEST(player_0_is_down_once_below_the_arena)
{
    arena_begin();
    hero.pos.y = -201.0F;
    STEP_CHILD(FIRST);
    CHECK_INT(downs, 0);
    STEP_CHILD(FIRST);
    STEP_CHILD(FIRST);
    CHECK_INT(downs, 2); /* the first two steps under it */
    STEP_CHILD(FIRST);
    CHECK_INT(downs, 2);
}

TEST(the_joints_light_goes_up_and_down)
{
    int i, least = 255, most = 0, value;

    arena_begin();
    for (i = 0; i < 64; i++) {
        STEP_CHILD(FIRST);
        value = joint_light_material[0].diffuse.argb.g;
        least = value < least ? value : least;
        most = value > most ? value : most;
    }
    CHECK_INT(least, 0);
    CHECK_INT(most, 255);
}

TEST(the_smoke_scrolls_round_and_is_put_back)
{
    int i;

    arena_begin();
    arena_smoke_uvs[3].tex.u = 7;
    for (i = 0; i < 3; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(fog_off, 0);
    CHECK_INT(arena_smoke_scroll[0].tex.u, 300 - 256);
    CHECK_INT(arena_smoke_scroll[1].tex.v, 300 - 256);
    children[FIRST].task.destructor(&children[FIRST].task);
    CHECK_INT(arena_smoke_uvs[3].tex.u, 7);
    CHECK_INT(arena_smoke_uvs[3].tex.v, 0);
}

TEST(a_hit_bursts_round_him_and_his_end_smokes)
{
    int i;

    arena_begin();
    VIPER_BODY->pos.y = 100.0F;
    hit_burst = TRUE;
    hit_wait = 2;
    viper_shown = FALSE;
    STEP_CHILD(FIRST);
    CHECK_INT(bombs, 15);
    CHECK_LOG("sound 1f9;");
    CHECK_INT(hit_burst, FALSE);
    CHECK_INT(viper_shown, FALSE);
    STEP_CHILD(FIRST);
    STEP_CHILD(FIRST);
    CHECK_INT(viper_shown, TRUE);
    CHECK_INT(bombs, 15);
    health = 0;
    for (i = 0; i < 12; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(bombs, 17);
    bomb_at.x -= VIPER_BODY->pos.x;
    bomb_at.y -= VIPER_BODY->pos.y;
    bomb_at.z -= VIPER_BODY->pos.z;
    CHECK_NEAR(njScalor(&bomb_at), 50.0F, 0.01F);
    own.flags = VIPER_GONE;
    for (i = 0; i < 12; i++) {
        STEP_CHILD(FIRST);
    }
    CHECK_INT(bombs, 17);
}

/* ---- the flashes --------------------------------------------------------- */

TEST(the_palette_is_raised_a_channel_at_a_time)
{
    begin();
    draw_palettes[0][0] = 0xff102030;
    draw_palettes[0][1] = 0x11111111; /* an offset color */
    draw_palettes[0][2] = 0xffc02030;
    palette_save();
    palette_raise(0x80, 0xff0000, 16);
    CHECK_INT(draw_palettes[0][0], 0xff802030);
    CHECK_INT(draw_palettes[0][1], 0x11111111);
    CHECK_INT(draw_palettes[0][2], 0xffc02030); /* above it already */
    palette_raise(0x10, 0xff00, 8);
    CHECK_INT(draw_palettes[0][0], 0xff102030); /* back as saved, whole */
}

TEST(the_palette_is_lowered_by_the_saved_words_sign)
{
    begin();
    draw_palettes[0][0] = 0xff102030;
    draw_palettes[0][2] = 0x7f102030;
    palette_save();
    draw_palettes[0][2] = 0x7fff2030;
    palette_lower(0x80, 0xff0000, 16);
    CHECK_INT(draw_palettes[0][0], 0xff802030); /* raised, in fact */
    CHECK_INT(draw_palettes[0][2], 0x7f102030);
}

TEST(a_hits_flash_is_one_at_a_time)
{
    begin();
    draw_palettes[0][0] = 0xff102030;
    palette_save();
    task_create(TASK_WORK, 2, hit_flash_step);
    task_create(TASK_WORK, 2, hit_flash_step);
    STEP_CHILD(FIRST);
    STEP_CHILD(FIRST + 1);
    CHECK_INT(killed, 1);
    CHECK_PTR(children[FIRST + 1].task.destructor, NULL);
    STEP_CHILD(FIRST);
    CHECK_INT(draw_palettes[0][0], 0xffff2030);
    CHECK_INT(until_killed(FIRST), 33);
    CHECK_INT(draw_palettes[0][0], 0xff002030);
    children[FIRST].task.destructor(&children[FIRST].task);
    CHECK_INT(draw_palettes[0][0], 0xff102030);
    CHECK_INT(palette_busy, FALSE);
    task_create(TASK_WORK, 2, hit_flash_step);
    STEP_CHILD(FIRST + 2);
    STEP_CHILD(FIRST + 2);
    own.flags = VIPER_BREAKING; /* it gives way to his end's */
    STEP_CHILD(FIRST + 2);
    CHECK_INT(until_killed(FIRST + 2), 1);
}

TEST(his_end_flashes_till_he_is_gone_and_whitens)
{
    int i;

    begin();
    draw_palettes[0][0] = 0xff102030;
    palette_save();
    palette_busy = TRUE;
    task_create(TASK_WORK, 2, defeat_flash_step);
    STEP_CHILD(FIRST);
    STEP_CHILD(FIRST);
    CHECK_INT(CHILD(FIRST)->mode, 1); /* after the hit's */
    palette_busy = FALSE;
    STEP_CHILD(FIRST);
    for (i = 0; i < 40; i++) {
        STEP_CHILD(FIRST);
        CHECK(FLASH(CHILD(FIRST))->level > 0xc0);
    }
    own.flags = VIPER_GONE;
    STEP_CHILD(FIRST);
    for (i = 0; i < 16; i++) {
        CHECK_INT(CHILD(FIRST)->mode, 3);
        STEP_CHILD(FIRST);
    }
    CHECK_INT(CHILD(FIRST)->mode, 4);
    CHECK_INT(draw_palettes[0][0], 0xffff2030);
    STEP_CHILD(FIRST);
    CHECK_INT(killed, 0); /* white it stays */
}

TEST(a_blast_flashes_up_and_down)
{
    begin();
    draw_palettes[0][0] = 0xff102030;
    palette_save();
    task_create(TASK_WORK, 2, blast_flash_step);
    CHECK_INT(until_killed(FIRST), 1 + 64 + 1 + 64 + 1);
    CHECK_INT(palette_busy, TRUE); /* till it is destroyed */
    task_create(TASK_WORK, 2, blast_flash_step);
    CHECK_INT(until_killed(FIRST + 1), 1);
}
