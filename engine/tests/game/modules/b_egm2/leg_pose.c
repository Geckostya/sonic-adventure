/* modules/b_egm2/leg_pose.c: the Egg Walker's stomps, his fall and the hits
 * he takes, and the copies of his legs that raise, lower and walk */
#include "check.h"

#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>

#include "b_egm2/camera.h"
#include "b_egm2/egg_walker.h"
#include "b_egm2/hints.h"
#include "b_egm2/leg_pose.h"
#include "b_egm2/legs.h"
#include "b_egm2/parts.h"
#include "collision/collision.h"
#include "draw/model.h"
#include "draw/motion.h"
#include "effect/bomb.h"
#include "player/player.h"
#include "sound/sound.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/util.h"

/* the disc's angles, which a test sets */
#define const
#include "b_egm2/leg_pose.c"
#undef const

#include "modules/b_egm2/walker.h"

NJS_OBJECT dat_0c910078, dat_0c90e934, dat_0c90d1f0, dat_0c90baac;

#define NODES 7
static NJS_OBJECT limbs[LEGS][NODES];
static NJS_MODEL leg_model;
static PDS_PERIPHERAL pad;
static Bool camera_beyond;
static int models;
static int look_past, smoke_held;

void egg_walker_voice(Uint8 line)
{
    say("voice %d;", line);
}

void egg_walker_count_fall(void)
{
    say("fall;");
}

void egg_walker_smoke_hold(void)
{
    smoke_held++;
}

void egg_walker_stomp_create(int foot)
{
    say("stomp %d;", foot);
}

Bool egg_walker_camera_beyond_boss(void)
{
    return camera_beyond;
}

void egg_walker_camera_look_past(void)
{
    look_past++;
}

NJS_MATRIX *egg_walker_body_matrix(void)
{
    return (NJS_MATRIX *)&_unit_matrix_;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK(pos != NULL);
    say("bomb %g;", scale);
}

void egg_walker_aim_turret(struct task *task)
{
    CHECK_PTR(task, &boss);
}

int egg_walker_legs_spent(struct task *task)
{
    int i;

    CHECK_PTR(task, &boss);
    for (i = 0; i < LEGS; i++) {
        if (walker.legs[i] == LEG_GLOW || walker.legs[i] == LEG_SELECTED) {
            return FALSE;
        }
    }
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    CHECK_PTR(model, &leg_model);
    models++;
}

/* a leg as the disc has it: down three nodes, the third's sibling, and down
 * three more, with a sibling of the top that is none of it */
static void grow_leg(int leg)
{
    NJS_OBJECT *top = leg_models[leg], *node = limbs[leg];
    int i, j;

    memset(node, 0, sizeof limbs[leg]);
    memset(top, 0, sizeof *top);
    for (i = 0; i < NODES; i++) {
        for (j = 0; j < 3; j++) {
            node[i].ang[j] = (leg * 1000) + (i * 100) + j;
            node[i].pos[j] = (Float)((leg * 10) + i + j);
            node[i].scl[j] = 1.0F;
        }
    }
    top->scl[0] = top->scl[1] = top->scl[2] = 1.0F;
    top->model = &leg_model;
    top->sibling = &node[6];
    top->child = &node[0];
    node[0].child = &node[1];
    node[1].child = &node[2];
    node[2].sibling = &node[3];
    node[3].child = &node[4];
    node[4].child = &node[5];
    node[4].model = &leg_model;
}

static void begin(void)
{
    int i, j;

    walker_begin(EGG_WALKER_CLOSE);
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    camera_beyond = FALSE;
    models = look_past = smoke_held = 0;
    for (i = 0; i < LEGS; i++) {
        grow_leg(i);
        fold_angles[i].first_z = 4000 + (400 * i);
        fold_angles[i].second_z = -8000;
        fold_angles[i].third_x = 1200;
        for (j = 0; j < 12; j++) {
            walk_poses[i][j / 3][j % 3] = (Float)((i * 150) + (j * 15));
        }
    }
    egg_walker_leg_copies_init();
    walker_shapes[PART_COCKPIT].levels = SHAPE_GUARD;
}

/* a step of his close attack, his legs after it, and no hit left over */
static void step(void)
{
    int i;

    egg_walker_close(&boss);
    egg_walker_leg_pose_step();
    for (i = 0; i < PARTS_IN_ALL; i++) {
        walker_shapes[i].levels &= ~SHAPE_HURT;
    }
}

static int until(int submode)
{
    int steps = 0;

    while (boss_body.submode != submode) {
        step();
        CHECK(++steps < 2000);
    }
    return steps;
}

static Bool hidden(int leg)
{
    int i, count = (leg_models[leg]->evalflags & NJD_EVAL_HIDE) != 0;

    for (i = 0; i < 6; i++) {
        count += (limbs[leg][i].evalflags & NJD_EVAL_HIDE) != 0;
    }
    CHECK(count == 0 || count == 7); /* all of it or none */
    CHECK_INT(limbs[leg][6].evalflags, 0);
    return count != 0;
}

/* ---- the copies ---------------------------------------------------------- */

TEST(a_copy_is_as_its_leg)
{
    struct leg_pose *pose;
    int i, j;

    begin();
    CHECK_INT(allocated, LEGS * 7); /* the top's sibling is not of it */
    for (i = 0; i < LEGS; i++) {
        pose = &leg_copies[i].pose;
        for (j = 0; j < 3; j++) {
            CHECK_INT(pose->ang0[j], limbs[i][0].ang[j]);
            CHECK_INT(pose->ang1[j], limbs[i][1].ang[j]);
            CHECK_INT(pose->ang2[j], limbs[i][4].ang[j]);
            CHECK_FLOAT(pose->pos[j], limbs[i][5].pos[j]);
        }
        CHECK_PTR(leg_copies[i].root->sibling, NULL);
        CHECK(!hidden(i));
    }
}

TEST(only_shown_copies_are_drawn)
{
    begin();
    egg_walker_leg_copies_draw(&boss);
    CHECK_INT(models, 0);
    leg_copies[1].shown = leg_copies[3].shown = 1;
    match_legs_to_copies();
    egg_walker_leg_copies_draw(&boss);
    CHECK_INT(models, 4); /* two models each */
    CHECK(hidden(1));
    CHECK(!hidden(2));
    CHECK(hidden(3));
    leg_copies[1].shown = 0;
    match_legs_to_copies();
    CHECK(!hidden(1));
}

TEST(the_pad_raises_and_lowers_all)
{
    int i;

    begin();
    pad.press = PDD_DGT_KU;
    egg_walker_leg_copies_draw(&boss);
    CHECK_INT(pose_mode, POSE_RAISE);
    for (i = 0; i < 40; i++) {
        egg_walker_leg_pose_step();
    }
    CHECK_INT(leg_copies[3].pose.ang0[2], 3002 + 5200);
    pad.press = PDD_DGT_KD;
    egg_walker_leg_copies_draw(&boss);
    CHECK_INT(pose_mode, POSE_LOWER);
    for (i = 0; i < 20; i++) {
        egg_walker_leg_pose_step();
    }
    CHECK_INT(leg_copies[3].pose.ang0[2], 3002);
}

TEST(a_leg_folds_in_40_steps_and_lowers_in_20)
{
    struct leg_pose *pose = &leg_copies[2].pose;
    int i;

    begin();
    raise_leg(2);
    for (i = 0; i < 40; i++) {
        CHECK_INT(blend_left, 40 - i);
        egg_walker_leg_pose_step();
    }
    CHECK_INT(blend_left, 0);
    CHECK_INT(pose->ang0[2], 2002 + 4800);
    CHECK_INT(pose->ang1[2], 2102 - 8000);
    CHECK_INT(pose->ang2[0], 2400 + 1200);
    CHECK_INT(pose->ang0[0], 2000);
    CHECK_INT(leg_copies[2].blending, 0);
    egg_walker_leg_pose_step();
    CHECK_INT(pose->ang0[2], 2002 + 4800);
    lower_leg(2);
    for (i = 0; i < 20; i++) {
        egg_walker_leg_pose_step();
    }
    CHECK_INT(pose->ang0[2], 2002);
    CHECK_INT(pose->ang1[2], 2102);
    CHECK_INT(pose->ang2[0], 2400);
    CHECK_INT(leg_copies[1].pose.ang0[2], 1002);
}

static Float rise_of(int part)
{
    memset(walker_shapes, 0, sizeof walker_shapes);
    egg_walker_leg_shapes_lift(&boss_body);
    return walker_shapes[part].center.y;
}

TEST(a_raised_leg_lifts_its_shapes)
{
    int i;

    begin();
    leg_copies[1].shown = 1;
    CHECK_FLOAT(rise_of(3), 0.0F);
    pose_mode = POSE_ALL;
    CHECK_FLOAT(rise_of(3), 0.0F);
    pose_mode = POSE_RAISE;
    blend_left = 40;
    CHECK_FLOAT(rise_of(3), 0.0F);
    blend_left = 20;
    CHECK_FLOAT(rise_of(3), 17.5F);
    CHECK_FLOAT(rise_of(7), 17.5F);
    CHECK_FLOAT(rise_of(11), 17.5F);
    for (i = 0; i < PARTS_IN_ALL; i++) {
        if (i != 3 && i != 7 && i != 11) {
            CHECK_FLOAT(rise_of(i), 0.0F);
        }
    }
    blend_left = 0;
    CHECK_FLOAT(rise_of(3), 35.0F);
    pose_mode = POSE_LOWER;
    CHECK_FLOAT(rise_of(3), 0.0F);
    blend_left = 20;
    CHECK_FLOAT(rise_of(3), 35.0F);
    blend_left = 10;
    CHECK_FLOAT(rise_of(3), 17.5F);
}

TEST(all_legs_walk_and_rest_in_15_steps)
{
    struct leg_pose *pose = &leg_copies[1].pose;
    int i;

    begin();
    walk_poses[1][0][0] = 65536.0F - 500.0F; /* 1500 back from 1000 */
    egg_walker_legs_walk();
    CHECK(egg_walker_all_legs_blending());
    for (i = 0; i < LEGS; i++) {
        CHECK(hidden(i));
    }
    for (i = 0; i < 14; i++) {
        egg_walker_leg_pose_step();
        CHECK(egg_walker_all_legs_blending());
    }
    CHECK_INT(pose->ang0[0], 1000 - 1400);
    egg_walker_leg_pose_step();
    CHECK(!egg_walker_all_legs_blending());
    CHECK_INT(pose->ang0[0], -500);
    CHECK_NEAR(pose->ang1[1], 150 + 60, 15);
    CHECK_NEAR(pose->ang2[2], 150 + 120, 15);
    CHECK_NEAR(pose->pos[2], 150.0F + 165.0F, 0.01F);
    for (i = 0; i < LEGS; i++) {
        CHECK(!hidden(i)); /* the action goes on from there */
    }
    egg_walker_legs_rest();
    CHECK(hidden(2));
    for (i = 0; i < 15; i++) {
        egg_walker_leg_pose_step();
    }
    CHECK_INT(pose->ang0[0], 1000);
    CHECK_NEAR(pose->ang1[1], 1101, 15);
    CHECK_NEAR(pose->pos[2], 17.0F, 0.01F);
    CHECK_INT(pose_mode, POSE_IDLE);
}

/* ---- his stomps ---------------------------------------------------------- */

TEST(more_legs_stomp_as_he_weakens)
{
    static const int counts[6] = {3, 3, 2, 2, 1, 1};
    int health, i, chosen;

    for (health = 0; health <= 5; health++) {
        begin();
        walker.health = (Float)health;
        rolls[0] = 0.6F; /* the first's side, then any two */
        rolls[1] = 0.0F;
        rolls[2] = 0.3F;
        rolls[3] = 0.9F;
        CHECK_INT(choose_legs(&walker), counts[health]);
        for (i = chosen = 0; i < LEGS; i++) {
            chosen += walker.legs[i] == LEG_SELECTED;
        }
        CHECK_INT(chosen, counts[health]);
        CHECK_INT(walker.legs[0], LEG_SELECTED);
    }
}

TEST(the_first_leg_is_on_the_cameras_side)
{
    int beyond, side, i;

    for (beyond = 0; beyond < 2; beyond++) {
        for (side = 0; side < 2; side++) {
            begin();
            camera_beyond = beyond;
            roll_all(side ? 0.49F : 0.5F);
            choose_legs(&walker);
            for (i = 0; i < LEGS; i++) {
                CHECK_INT(walker.legs[i],
                          i == (beyond * 2) + side ? LEG_SELECTED : LEG_NONE);
            }
        }
    }
}

/* strong, he stomps leg 1 and waits */
static void stomp(void)
{
    roll_all(0.25F);
    until(CLOSE_WAIT_HITS);
    CHECK_LOG("voice 0;sound 1d8;camera 3;stomp 1;");
}

TEST(a_stomp)
{
    begin();
    roll_all(0.25F);
    CHECK_INT(until(CLOSE_WAIT_RAISE), 2);
    CHECK_INT(walker.legs[1], LEG_SELECTED);
    CHECK(hidden(1));
    CHECK_INT(until(CLOSE_HOLD_RAISED), 40);
    CHECK_INT(until(CLOSE_LOWER), RAISED_HOLD + 1);
    CHECK_INT(until(CLOSE_WAIT_LOWER), 1);
    CHECK_INT(until(CLOSE_WAIT_HITS), 20);
    CHECK_LOG("voice 0;sound 1d8;camera 3;stomp 1;");
    CHECK_INT(walker.legs[1], LEG_GLOW);
    CHECK(!hidden(1));
}

TEST(weak_he_stomps_three_different_legs)
{
    begin();
    walker.health = 1.0F;
    camera_beyond = TRUE;
    rolls[0] = 0.6F; /* leg 2 */
    rolls[1] = 0.5F; /* that again, so another */
    rolls[2] = 0.0F;
    rolls[3] = 0.3F;
    rolls[4] = 0.5F; /* he starts with 2 */
    rolls[5] = 0.0F; /* then 0 */
    rolls[6] = 0.1F; /* 0 has gone */
    rolls[7] = 0.25F; /* and 1 */
    until(CLOSE_WAIT_HITS);
    CHECK_LOG("voice 0;sound 1d8;camera 3;stomp 2;"
              "voice 0;sound 1d8;camera 3;stomp 0;"
              "voice 0;sound 1d8;camera 3;stomp 1;");
}

TEST(unhit_he_walks_off_dropping_bombs)
{
    int far_side;

    for (far_side = 0; far_side < 2; far_side++) {
        begin();
        stomp();
        boss_body.pos.z = far_side ? 1199.0F : 1200.0F;
        CHECK_INT(until(MODE_DONE), HIT_WAIT + 1);
        CHECK_INT(boss_next_mode, EGG_WALKER_BOMBS);
        CHECK_INT(boss_last_mode, EGG_WALKER_CLOSE);
        CHECK_INT(walker.legs[1], LEG_NONE);
        CHECK_FLOAT(walker.target.z, far_side ? WALK_Z_MAX : WALK_Z_MIN);
        CHECK_FLOAT(walker.target.x, -440.0F);
        CHECK_INT(walker.alternate_target_x, 1);
        CHECK_FLOAT(walker.last_alternate_z, boss_body.pos.z);
        CHECK_INT(walker.walk, WALK_START);
    }
}

TEST(already_weaving_he_only_walks)
{
    begin();
    stomp();
    walker.alternate_target_x = 1;
    until(MODE_DONE);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
    CHECK_INT(walker.walk, WALK_STOPPED);
}

/* ---- his fall ------------------------------------------------------------ */

static void hurt(int part)
{
    walker_shapes[part].levels |= SHAPE_HURT;
}

TEST(only_a_glowing_leg_can_be_hit)
{
    begin();
    roll_all(0.25F);
    until(CLOSE_LOWER);
    hurt(PART_LEGS + 1);
    step();
    CHECK_INT(walker.legs[1], LEG_SELECTED);
    until(CLOSE_WAIT_HITS);
    hurt(PART_LEGS + 2);
    step();
    CHECK_INT(boss_body.submode, CLOSE_WAIT_HITS);
    CHECK_INT(smoke_held, 0);
    fight_log[0] = 0;
    hurt(PART_LEGS + 1);
    step();
    CHECK_LOG("bomb 0.25;");
    CHECK_INT(smoke_held, 1);
    CHECK_INT(walker.legs[1], LEG_FADE);
    CHECK_INT(boss_body.submode, CLOSE_FALL);
}

/* he falls by a hit to the leg and lies there */
static void fall(void)
{
    stomp();
    hurt(PART_LEGS + 1);
    step();
    step();
    CHECK_LOG("bomb 0.25;sound 1d6;voice 1;fall;");
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_FALL_01);
    CHECK_INT(walker_shapes[PART_COCKPIT].levels & SHAPE_GUARD, 0);
    walker.motion.current = EGG_WALKER_ACTION_FALL_01;
    walker.motion.frame = 48.0F;
    step();
    CHECK_INT(boss_body.submode, CLOSE_FALLING);
}

TEST(his_falling_body_hurts_those_under_it)
{
    begin();
    fall();
    CHECK_INT(walker_shapes[0].levels & SHAPE_ATTACK, SHAPE_ATTACK);
    hero.pos.y = 31.0F;
    step();
    CHECK_INT(walker_shapes[0].levels & SHAPE_ATTACK, 0);
    hero.pos.y = 0.0F;
    step();
    walker.motion.frame = 49.0F;
    step();
    CHECK_INT(walker_shapes[0].levels & SHAPE_ATTACK, 0);
    CHECK_LOG("sound 1df;");
    CHECK_INT(boss_body.submode, CLOSE_EXPOSED);
}

TEST(he_lies_three_seconds_and_jumps_away)
{
    begin();
    fall();
    walker.motion.frame = 49.0F;
    step();
    fight_log[0] = 0;
    CHECK_INT(until(CLOSE_RECOVER), EXPOSED_WAIT + 1);
    CHECK(look_past > EXPOSED_WAIT);
    step();
    CHECK_LOG("sound 1df;");
    CHECK_INT(walker_shapes[PART_COCKPIT].levels & SHAPE_GUARD, SHAPE_GUARD);
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_RISE_01);
    walker.motion.current = EGG_WALKER_ACTION_RISE_01;
    step();
    CHECK_INT(boss_body.submode, CLOSE_RECOVERING);
    walker.motion.current = EGG_WALKER_ACTION_STAND;
    step();
    CHECK_INT(boss_body.submode, MODE_DONE);
    CHECK_INT(boss_next_mode, EGG_WALKER_JUMP);
    CHECK_FLOAT(walker.health, 5.0F);
}

TEST(a_hit_to_the_cockpit)
{
    begin();
    fall();
    walker.motion.frame = 49.0F;
    step();
    fight_log[0] = 0;
    hurt(PART_COCKPIT);
    step();
    CHECK_LOG("voice 2;sound 1e0;bomb 0.5;");
    CHECK_FLOAT(walker.health, 4.0F);
    CHECK(threw);
    CHECK_FLOAT(thrown.x, 0.0F);
    CHECK_FLOAT(thrown.y, 0.5F);
    CHECK_FLOAT(thrown.z, 0.0F);
    CHECK_INT(walker_shapes[PART_COCKPIT].levels & SHAPE_GUARD, SHAPE_GUARD);
    CHECK_INT(boss_body.submode, CLOSE_RECOVER);
    step();
    walker.motion.current = EGG_WALKER_ACTION_STAND;
    fight_log[0] = 0;
    step();
    CHECK_INT(boss_next_mode, EGG_WALKER_JUMP);
    CHECK_LOG("");
}

TEST(hit_as_he_falls_he_rises_at_once)
{
    begin();
    fall();
    walker.health = 2.0F;
    hurt(PART_COCKPIT);
    step();
    CHECK_FLOAT(walker.health, 1.0F);
    walker.motion.frame = 49.0F;
    step();
    CHECK_INT(boss_body.submode, CLOSE_EXPOSED);
    step();
    CHECK_INT(boss_body.submode, CLOSE_RECOVER);
    step();
    walker.motion.current = EGG_WALKER_ACTION_STAND;
    fight_log[0] = 0;
    step();
    CHECK_LOG("voice 4;"); /* his last */
    CHECK_INT(boss_next_mode, EGG_WALKER_JUMP);
}

TEST(the_last_hit)
{
    int falling;

    for (falling = 0; falling < 2; falling++) {
        begin();
        fall();
        walker.health = 1.0F;
        if (!falling) {
            walker.motion.frame = 49.0F;
            step();
        }
        hurt(PART_COCKPIT);
        step();
        CHECK_FLOAT(walker.health, 0.0F);
        if (falling) { /* he ends once he is down */
            CHECK_INT(boss_next_mode, EGG_WALKER_CLOSE);
            walker.motion.frame = 49.0F;
            step();
        }
        CHECK_INT(boss_body.submode, MODE_DONE);
        CHECK_INT(boss_next_mode, EGG_WALKER_DEFEAT);
        CHECK_INT(boss_last_mode, EGG_WALKER_CLOSE);
    }
}

TEST(legs_2_and_3_fall_the_other_way)
{
    begin();
    camera_beyond = TRUE;
    roll_all(0.75F);
    rolls[0] = 0.49F; /* leg 3 */
    until(CLOSE_WAIT_HITS);
    hurt(PART_LEGS + 3);
    step();
    step();
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_FALL_23);
    walker.motion.current = EGG_WALKER_ACTION_FALL_01;
    walker.motion.frame = 49.0F;
    step();
    CHECK_INT(boss_body.submode, CLOSE_FALLING); /* not that one */
    walker.motion.current = EGG_WALKER_ACTION_FALL_23;
    step();
    until(CLOSE_RECOVERING);
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_RISE_23);
}
