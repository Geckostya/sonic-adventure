/* modules/stg03/buyon.c: the buyon of Twinkle Park, which hops about home,
 * swells once player 0 is near, chases, shrinks back and bursts when hurt;
 * the five parts that draw it; and the dents player 0 leaves in its skin */
#include "check.h"

#include "stg03/buyon.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/reckon.h"

static NJS_MATRIX stack[16];
static struct lockon_target state;
/* SPEED takes only a variable named record: its member has that name too */
#define PACE (*(Float *)&state.motion.record)
static struct player hero_state;
static struct collision_work hero_collision;
static struct task *buyon;
static struct task_work *body;
static Bool leaves, on_wall, posed;
static NJS_VECTOR pose_at; /* where every action's node 0 lies */
static int trees, draws, families_ended, families_stepped, collided;
static NJS_ACTION *drawn_action;
static Float drawn_frame;
static NJS_POINT3 drawn_at;

/* part 1's points, by row and column, and those the last draw saw */
static NJS_POINT3 skin[36], drawn_skin[36];
static NJS_MODEL skin_model = {.points = skin, .nbPoint = 36};
static NJS_OBJECT skin_object = {.model = &skin_model};
static NJS_MOTION sixty = {NULL, 60, 0, 0};

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id | priority | volume, 0);
    CHECK_FLOAT(x, body->pos.x);
    CHECK_FLOAT(y, body->pos.y);
    CHECK_FLOAT(z, body->pos.z);
    say("sound %d;", se);
    return 0;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, buyon);
    CHECK_FLOAT(range, 1000000.0F);
    return leaves;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, buyon);
    say("gone;");
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    (void)object;
    trees++;
    njCalcPoint(NULL, &origin, &drawn_at);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    draws++;
    drawn_action = action;
    drawn_frame = frame;
    njCalcPoint(NULL, &origin, &drawn_at);
    memcpy(drawn_skin, skin, sizeof skin);
}

/* every action moves its node 0 by pose_at, on top of nothing */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    (void)base;
    (void)frame;
    CHECK(action != NULL);
    CHECK_INT(node, 0);
    if (!posed) {
        return FALSE;
    }
    njUnitMatrix(out);
    njTranslate(out, pose_at.x, pose_at.y, pose_at.z);
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    CHECK_INT(node, 0);
    njUnitMatrix(out);
    njTranslate(out, pose_at.x, pose_at.y, pose_at.z);
    return TRUE;
}

/* the inverse of a turn and a move, all this file inverts */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *a = (Float *)m;
    Float b[16] = {a[0], a[4], a[8],  0.0F, a[1], a[5], a[9], 0.0F,
                   a[2], a[6], a[10], 0.0F, 0.0F, 0.0F, 0.0F, 1.0F};
    int i;

    for (i = 0; i < 3; i++) {
        b[12 + i] = -((a[12] * b[i]) + (a[13] * b[4 + i]) + (a[14] * b[8 + i]));
    }
    memcpy(a, b, sizeof b);
    return TRUE;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &state.motion;
    return &state;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *record)
{
    CHECK_PTR(task, buyon);
    CHECK_PTR(work, body);
    CHECK_PTR(record, &state);
    say("end;");
}

void enemy_collide(struct task_work *work, struct lockon_target *record)
{
    CHECK_PTR(work, body);
    collided++;
    record->flags &= ~ENEMY_ON_WALL;
    if (on_wall) {
        record->flags |= ENEMY_ON_WALL;
    }
}

void enemy_scatter_debris(struct task_work *work, Uint8 count)
{
    CHECK_PTR(work, body);
    CHECK_INT(count, DEBRIS_COUNT);
    say("debris;");
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    say("blast %g %g %g %g;", x, y, z, scale);
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    (void)unused;
    say("animal %g %g %g;", x, y, z);
}

void score_add_bonus(int points)
{
    say("score %d;", points);
}

void vibration_start(int pad, int power, int freq, int time)
{
    say("shake %d %d %d %d;", pad, power, freq, time);
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    CHECK_PTR(spec, buyon_parts);
    CHECK_PTR(parent, buyon);
    say("parts;");
    return NULL;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, buyon);
    families_ended++;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, buyon);
    families_stepped++;
}

/* ---- the setting --------------------------------------------------------- */

static NJS_ACTION *const all_actions[] = {
    &buyon_part_0_wander, &buyon_part_0_grow,   &buyon_part_0_chase,
    &buyon_part_0_shrink, &buyon_part_1_grow,   &buyon_part_1_chase,
    &buyon_part_1_shrink, &buyon_part_2_grow,   &buyon_part_2_chase,
    &buyon_part_2_shrink, &buyon_part_3_grow,   &buyon_part_3_chase,
    &buyon_part_3_shrink, &buyon_part_4_wander, &buyon_part_4_grow,
    &buyon_part_4_chase,  &buyon_part_4_shrink,
};

/* a buyon at the middle, not yet stepped, with player 0 too high to be near */
static void begin(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&state, 0, sizeof state);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&hero_collision, 0, sizeof hero_collision);
    hero_collision.kind = COLLISION_PLAYER;
    hero.pos.y = 500.0F;
    leaves = on_wall = FALSE;
    posed = TRUE;
    pose_at.x = pose_at.y = pose_at.z = 0.0F;
    trees = draws = families_ended = families_stepped = collided = 0;
    drawn_action = NULL;
    edit_mode = 0;
    frame_step = 0;
    for (i = 0; i < (int)(sizeof all_actions / sizeof all_actions[0]); i++) {
        all_actions[i]->object = &skin_object;
        all_actions[i]->motion = &sixty;
    }
    for (i = 0; i < 36; i++) {
        buyon_vertices[i / 6][i % 6] = (Uint32)i;
        skin[i].x = 100.0F + i;
        skin[i].y = 200.0F;
        skin[i].z = 300.0F;
    }
    for (i = 0; i < BUYON_SHAPES; i++) {
        memset(&buyon_shapes[i], 0, sizeof buyon_shapes[i]);
        buyon_shapes[i].center.y = 10.0F * i;
    }
    buyon = task_create(TASK_WORK, 1, buyon_step);
    body = buyon->work;
}

/* one set up and in mode, which nothing touches */
static void begin_in(int mode)
{
    int i;

    begin();
    buyon->step(buyon);
    body->mode = (Sint8)mode;
    for (i = 0; i < BUYON_SHAPES; i++) {
        body->collision->shapes[i].hit_shape = -1;
    }
    body->collision->hit = &hero_collision;
    body->ang.y = 0;
    fight_log[0] = 0;
}

static struct task *part_of(void (*step)(struct task *task))
{
    struct task *part = task_create(TASK_WORK, 1, step);

    part->parent = buyon;
    return part;
}

/* ---- setting up ------------------------------------------------------------
 */

TEST(its_first_step_sets_it_up_facing_a_target_near_home)
{
    begin();
    body->pos.x = 40.0F;
    body->pos.y = 7.0F;
    rolls[0] = 0.75F;
    rolls[1] = 0.25F;
    buyon->step(buyon);
    CHECK_INT(body->mode, BUYON_WANDER);
    CHECK_FLOAT(RATE(body), 1.0F);
    CHECK_LOG("parts;");
    CHECK_INT(body->collision->kind, COLLISION_ENEMY);
    CHECK_INT(body->collision->count, BUYON_SHAPES);
    CHECK_FLOAT(body->collision->radius, 30.0F);
    CHECK_INT(body->collision->shapes[0].flags, SHAPE_OFF);
    CHECK_INT(body->collision->shapes[1].flags, 0);
    CHECK_INT(body->collision->shapes[2].flags, SHAPE_OFF);
    CHECK_INT(body->collision->shapes[3].flags, SHAPE_OFF);
    CHECK_FLOAT(state.home.x, 40.0F);
    CHECK_FLOAT(state.last_pos.x, 40.0F);
    CHECK_NEAR(state.target.x, 45.0F, 1e-3F);
    CHECK_FLOAT(state.target.y, 7.0F);
    CHECK_NEAR(state.target.z, -5.0F, 1e-3F);
    CHECK_NEAR((Float)(Uint16)body->ang.y, (Float)0x6000, 2.0F);
    CHECK_INT(state.turn_speed, NJM_DEG_ANG(1));
    CHECK_INT(state.flags & ENEMY_SHADOW, ENEMY_SHADOW);
    CHECK_FLOAT(state.radius, 5.0F);
    CHECK_FLOAT(state.top, 10.0F);
    CHECK_FLOAT(state.bottom, -4.7656F);
    CHECK_FLOAT(state.step_down, 31.8415F);
    CHECK_FLOAT(state.wall_bounce, 0.5F);
    CHECK_FLOAT(state.floor_bounce, 0.8F);
    CHECK_FLOAT(state.shadow_ratio, 0.8F);
    CHECK_FLOAT(PACE, 0.0F);
}

TEST(one_left_behind_does_nothing)
{
    begin();
    leaves = TRUE;
    buyon->step(buyon);
    CHECK_INT(body->mode, BUYON_INIT);
    CHECK_LOG("");
}

TEST(in_the_set_editor_it_only_draws)
{
    begin();
    edit_mode = 1;
    body->pos.x = 3.0F;
    body->pos.y = 2.0F;
    buyon->step(buyon);
    CHECK_INT(body->mode, BUYON_INIT);
    CHECK_INT(trees, 2);
    CHECK_NEAR(drawn_at.x, 3.0F, 1e-5F);
    CHECK_NEAR(drawn_at.y, 6.7656F, 1e-4F);
}

TEST(an_inactive_one_keeps_only_its_last_place)
{
    begin_in(BUYON_INACTIVE);
    body->pos.x = 9.0F;
    buyon->step(buyon);
    CHECK_FLOAT(state.last_pos.x, 9.0F);
    CHECK_INT(families_stepped, 0);
    CHECK_INT(registered, 0);
}

/* ---- its moves --------------------------------------------------------------
 */

TEST(it_hops_as_its_frame_reaches_fourteen)
{
    static const struct {
        Float frame, speed, lift;
    } cases[] = {{13.0F, 0.0F, 0.0F},
                 {13.1F, 1.6F, 2.0F},
                 {14.0F, 1.5F, 2.0F},
                 {14.9F, 1.5F, 2.0F},
                 {15.0F, 0.0F, 0.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_in(BUYON_WANDER);
        body->ang.y = 0x4000;
        VARS(body)->frame = cases[i].frame;
        buyon_move(buyon);
        CHECK_NEAR(PACE, cases[i].speed, 1e-5F);
        CHECK_NEAR(state.motion.speed.y, cases[i].lift - GRAVITY, 1e-5F);
        CHECK_NEAR(body->pos.x, cases[i].speed, 1e-3F);
        CHECK_NEAR(body->pos.z, 0.0F, 1e-3F);
        CHECK_NEAR(body->pos.y, cases[i].lift - GRAVITY, 1e-5F);
    }
}

TEST(a_hop_slows_to_a_stop_until_frame_thirty)
{
    static const struct {
        Float frame, from, to;
    } cases[] = {{16.0F, 1.0F, 0.9F},  {16.0F, -1.0F, -0.9F},
                 {16.0F, 0.09F, 0.0F}, {16.0F, -0.09F, 0.0F},
                 {30.0F, 1.0F, 0.9F},  {30.1F, 1.0F, 1.0F},
                 {12.0F, 1.0F, 1.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_in(BUYON_WANDER);
        VARS(body)->frame = cases[i].frame;
        PACE = cases[i].from;
        buyon_move(buyon);
        CHECK_NEAR(PACE, cases[i].to, 1e-5F);
        CHECK_NEAR(body->pos.z, cases[i].to, 1e-3F);
    }
}

TEST(turning_it_hops_in_place_until_it_faces_its_target)
{
    begin_in(BUYON_TURN);
    state.aim_y = 0x4000;
    VARS(body)->frame = 13.5F;
    buyon_move(buyon);
    CHECK_NEAR(state.motion.speed.y, 1.7F, 1e-5F);
    CHECK_INT(body->ang.y, 0); /* no turn before frame 14 */
    VARS(body)->frame = 14.0F;
    buyon_move(buyon);
    CHECK_INT(body->ang.y, NJM_DEG_ANG(1));
    VARS(body)->frame = 30.0F;
    buyon_move(buyon);
    CHECK_INT(body->ang.y, 2 * NJM_DEG_ANG(1));
    VARS(body)->frame = 30.5F;
    buyon_move(buyon);
    CHECK_INT(body->ang.y, 2 * NJM_DEG_ANG(1));
    CHECK_INT(body->mode, BUYON_TURN);
    PACE = 1.0F;
    body->ang.y = 0x4000 - NJM_DEG_ANG(30);
    buyon_move(buyon);
    CHECK_INT(body->mode, BUYON_TURN);
    body->ang.y += 1;
    buyon_move(buyon);
    CHECK_INT(body->mode, BUYON_WANDER);
    CHECK_FLOAT(PACE, 0.0F);
}

TEST(chasing_it_gains_speed_but_for_its_footsteps)
{
    static const struct {
        Float frame, from, to;
    } cases[] = {{8.0F, 0.1F, 0.12F},        {9.0F, 0.5F, 0.3F},
                 {15.0F, 0.1F, 0.0F},        {15.5F, 0.1F, 0.12F},
                 {38.0F, 0.2F, CHASE_SPEED}, {39.0F, 0.5F, 0.3F},
                 {45.0F, 0.5F, 0.3F},        {45.5F, 0.1F, 0.12F}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_in(BUYON_CHASE);
        hero.pos.x = 0.0F;
        hero.pos.z = 50.0F;
        VARS(body)->frame = cases[i].frame;
        PACE = cases[i].from;
        buyon_move(buyon);
        CHECK_NEAR(PACE, cases[i].to, 1e-5F);
        CHECK_FLOAT(state.target.z, 50.0F);
    }
}

TEST(chasing_it_turns_toward_the_player_and_brakes_till_it_faces_them)
{
    begin_in(BUYON_CHASE);
    hero.pos.z = 0.0F; /* along x, a quarter turn off */
    VARS(body)->frame = 2.0F;
    PACE = 0.3F;
    buyon_move(buyon);
    CHECK_INT(body->ang.y, NJM_DEG_ANG(1));
    CHECK_NEAR(PACE, 0.1F, 1e-5F);
    buyon_move(buyon);
    CHECK_FLOAT(PACE, 0.0F);
}

TEST(its_two_footsteps_sound_once_each_a_turn_of_its_action)
{
    static const struct {
        Float frame;
        int step;
        const char *log;
    } cases[] = {{9.0F, 0, ""},  {9.5F, 1, "sound 80;"},  {20.0F, 1, ""},
                 {39.0F, 1, ""}, {39.5F, 2, "sound 80;"}, {50.0F, 2, ""},
                 {1.0F, 0, ""},  {10.0F, 1, "sound 80;"}};
    int i;

    begin_in(BUYON_CHASE);
    for (i = 0; i < 8; i++) {
        VARS(body)->frame = cases[i].frame;
        buyon_move(buyon);
        CHECK_INT(VARS(body)->footstep, cases[i].step);
        CHECK_LOG(cases[i].log);
    }
}

/* ---- what it meets
 * ------------------------------------------------------------ */

TEST(a_wall_or_an_attack_sends_a_wandering_one_back)
{
    static struct collision_work attack = {.kind = COLLISION_ATTACK};
    int k;

    for (k = 0; k < 4; k++) {
        begin_in(k == 3 ? BUYON_GROW : BUYON_WANDER);
        body->pos.x = 30.0F;
        PACE = 1.0F;
        on_wall = k == 0 || k == 3;
        if (k == 1 || k == 2) {
            body->collision->flags |= COLLISION_HIT;
            body->collision->hit = k == 1 ? &attack : &hero_collision;
        }
        rolls[0] = 0.0F;
        roll = 0;
        buyon_resolve_contact(buyon);
        CHECK_INT(collided, 1);
        CHECK_INT(body->mode, k < 2    ? BUYON_TURN
                              : k == 2 ? BUYON_WANDER
                                       : BUYON_GROW);
        CHECK_FLOAT(body->pos.x, k < 2 ? 0.0F : 30.0F);
        CHECK_FLOAT(PACE, k < 2 ? 0.0F : 1.0F);
        if (k < 2) {
            CHECK_NEAR(state.target.x, -10.0F, 1e-3F);
        }
    }
}

TEST(its_shapes_follow_its_parts)
{
    int mode, i;

    for (mode = BUYON_WANDER; mode <= BUYON_SHRINK; mode++) {
        begin_in(mode);
        pose_at.x = 3.0F;
        pose_at.y = 0.5F;
        buyon_update_collision(buyon);
        for (i = 1; i < BUYON_SHAPES; i++) {
            CHECK_FLOAT(body->collision->shapes[i].center.x, 3.0F);
            CHECK_FLOAT(body->collision->shapes[i].center.y, 10.0F * i + 0.5F);
        }
        CHECK_FLOAT(body->collision->shapes[0].center.x, 0.0F);
        posed = FALSE;
        pose_at.x = 7.0F;
        buyon_update_collision(buyon);
        CHECK_FLOAT(body->collision->shapes[1].center.x, 3.0F);
    }
}

TEST(a_player_that_hurts_it_hops_up_as_it_bursts)
{
    begin_in(BUYON_WANDER);
    body->flags |= COLLISION_DAMAGED;
    buyon_push_player(buyon);
    CHECK_INT(body->mode, BUYON_BURST);
    CHECK_INT(body->submode, BUYON_WANDER);
    CHECK(threw);
    CHECK_FLOAT(thrown.x, 0.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK_INT(body->tick, 0);
    CHECK_LOG("sound 51;shake 0 4 15 0;");

    /* anything else that hurts it doesn't burst it */
    begin_in(BUYON_WANDER);
    body->flags |= COLLISION_DAMAGED;
    hero_collision.kind = COLLISION_ATTACK;
    buyon_push_player(buyon);
    CHECK_INT(body->mode, BUYON_WANDER);
    CHECK(!threw);
}

TEST(swollen_it_throws_off_a_player_who_touches_it)
{
    int mode, shape;

    for (mode = BUYON_WANDER; mode <= BUYON_SHRINK; mode++) {
        for (shape = 1; shape <= 3; shape++) {
            Bool throws = mode >= BUYON_GROW && shape >= 2;

            begin_in(mode);
            hero.pos.x = 3.0F;
            hero.pos.y = 10.0F * shape + 4.0F; /* 3, 4: 5 from its center */
            hero.pos.z = 0.0F;
            state.motion.speed.x = 0.1F;
            state.motion.speed.z = 0.2F;
            body->collision->shapes[shape].hit_shape = 0;
            buyon_push_player(buyon);
            CHECK_INT(threw, throws);
            if (throws) {
                CHECK_NEAR(thrown.x, 2.0F * (1.2F + 0.1F), 1e-4F);
                CHECK_NEAR(thrown.y, 2.0F * 1.6F, 1e-4F);
                CHECK_NEAR(thrown.z, 2.0F * -0.2F, 1e-4F);
                CHECK_INT(body->collision->shapes[2].hit_shape, -1);
                CHECK_LOG("sound 51;shake 0 4 15 0;");
            }
        }
    }
}

TEST(a_throw_down_turns_up_and_only_players_are_thrown)
{
    begin_in(BUYON_CHASE);
    hero.pos.x = 3.0F;
    hero.pos.y = 16.0F; /* 4 below shape 2's center */
    body->collision->shapes[2].hit_shape = 0;
    buyon_push_player(buyon);
    CHECK_NEAR(thrown.y, 2.0F * 1.6F, 1e-4F);

    begin_in(BUYON_CHASE);
    body->collision->shapes[2].hit_shape = 0;
    body->collision->shapes[3].hit_shape = 0;
    hero_collision.kind = COLLISION_ENEMY;
    buyon_push_player(buyon);
    CHECK(!threw);
}

/* a defect of the game's: the distance is held to the squared ranges, so the
 * player is near as far off as 10000 */
TEST(the_player_is_near_by_height_and_far_across)
{
    begin_in(BUYON_WANDER);
    hero.pos.x = 9999.0F;
    hero.pos.y = 0.0F;
    CHECK_INT(buyon_player_near(buyon), 1);
    hero.pos.x = 10000.0F;
    CHECK_INT(buyon_player_near(buyon), 0);
    hero.pos.x = 5.0F;
    hero.pos.y = 29.9F;
    CHECK_INT(buyon_player_near(buyon), 1);
    hero.pos.y = 30.0F;
    CHECK_INT(buyon_player_near(buyon), 0);
    hero.pos.y = -30.0F;
    CHECK_INT(buyon_player_near(buyon), 0);
}

/* ---- its life
 * ----------------------------------------------------------------- */

static void check_size(Bool grown)
{
    int off = grown ? 0 : SHAPE_OFF;

    CHECK_INT(body->collision->shapes[2].flags & SHAPE_OFF, off);
    CHECK_INT(body->collision->shapes[3].flags & SHAPE_OFF, off);
    CHECK_FLOAT(body->collision->radius, grown ? 50.0F : 30.0F);
    CHECK_FLOAT(state.probe_offset.y, grown ? 7.57F : 4.7656F);
    CHECK_FLOAT(state.top, grown ? 37.0F : 10.0F);
    CHECK_FLOAT(state.radius, grown ? GROWN_RADIUS : 5.0F);
    CHECK_FLOAT(state.bottom, grown ? -7.57F : -4.7656F);
    CHECK_FLOAT(state.shadow_size, 1.0F);
}

TEST(near_the_player_it_grows_chases_shrinks_and_wanders_again)
{
    int from;

    for (from = BUYON_WANDER; from <= BUYON_TURN; from++) {
        int i;

        begin_in(from);
        state.aim_y = 0x8000;
        PACE = 1.0F;
        buyon->step(buyon);
        CHECK_INT(body->mode, from);
        check_size(FALSE);
        CHECK_INT(families_stepped, 1);
        CHECK_INT(registered, 1);
        hero.pos.y = 0.0F;
        buyon->step(buyon);
        CHECK_INT(body->mode, BUYON_GROW);
        CHECK_FLOAT(PACE, 0.0F);
        check_size(TRUE);
        for (i = 0; i < GROW_STEPS; i++) {
            buyon->step(buyon);
            CHECK_INT(body->mode, BUYON_GROW);
        }
        CHECK_INT(whirls, GROW_STEPS);
        VARS(body)->footstep = 2;
        buyon->step(buyon);
        CHECK_INT(body->mode, BUYON_CHASE);
        CHECK_INT(VARS(body)->footstep, 0);
        CHECK_FLOAT(RATE(body), 1.5F);
        for (i = 0; i < CHASE_STEPS; i++) {
            buyon->step(buyon);
        }
        CHECK_INT(body->mode, BUYON_CHASE);
        check_size(TRUE);
        buyon->step(buyon);
        CHECK_INT(body->mode, BUYON_SHRINK);
        CHECK_FLOAT(RATE(body), 1.0F);
        CHECK_FLOAT(state.motion.speed.x, 0.0F);
        check_size(FALSE);
        for (i = 0; i < SHRINK_STEPS; i++) {
            buyon->step(buyon);
        }
        CHECK_INT(body->mode, BUYON_SHRINK);
        rolls[0] = 1.0F;
        roll = 0;
        buyon->step(buyon);
        CHECK_INT(body->mode, BUYON_WANDER);
        CHECK_INT(body->timer, 0);
        CHECK_NEAR(state.target.x, 10.0F, 1e-3F);
        CHECK_INT(registered, families_stepped);
    }
}

TEST(it_bursts_with_a_second_blast_from_the_chase)
{
    int k;

    for (k = 0; k < 2; k++) {
        begin_in(BUYON_BURST);
        body->submode = k ? BUYON_CHASE : BUYON_GROW;
        body->pos.x = 1.0F;
        body->pos.y = 2.0F;
        body->pos.z = 3.0F;
        buyon->step(buyon);
        CHECK_LOG(k ? "blast 1 32 3 1.4;animal 1 32 3;blast 1 7 3 1.4;"
                      "debris;score 100;end;gone;"
                    : "animal 1 17 3;blast 1 7 3 1.4;"
                      "debris;score 100;end;gone;");
        CHECK_INT(families_ended, 1);
    }
}

/* ---- its parts
 * ---------------------------------------------------------------- */

static const struct part {
    void (*step)(struct task *task);
    NJS_ACTION *wander, *grow, *chase, *shrink;
    Bool always; /* it draws as the buyon wanders too */
} parts[] = {
    {buyon_part_0_step, &buyon_part_0_wander, &buyon_part_0_grow,
     &buyon_part_0_chase, &buyon_part_0_shrink, TRUE},
    {buyon_part_1_step, &buyon_part_1_grow, &buyon_part_1_grow,
     &buyon_part_1_chase, &buyon_part_1_shrink, FALSE},
    {buyon_part_2_step, &buyon_part_2_grow, &buyon_part_2_grow,
     &buyon_part_2_chase, &buyon_part_2_shrink, FALSE},
    {buyon_part_3_step, NULL, &buyon_part_3_grow, &buyon_part_3_chase,
     &buyon_part_3_shrink, FALSE},
    {buyon_part_4_step, &buyon_part_4_wander, &buyon_part_4_grow,
     &buyon_part_4_chase, &buyon_part_4_shrink, TRUE},
};

TEST(each_part_follows_the_buyons_modes_a_step_behind)
{
    int p, back;

    for (p = 0; p < 5; p++) {
        for (back = BUYON_WANDER; back <= BUYON_TURN; back++) {
            struct task *part;
            struct task_work *work;

            begin_in(BUYON_WANDER);
            part = part_of(parts[p].step);
            work = part->work;
            body->pos.x = 6.0F;
            body->ang.y = 0x1234;
            part->step(part);
            CHECK_FLOAT(work->pos.x, 6.0F);
            CHECK_INT(work->ang.y, 0x1234);
            CHECK_INT(work->mode, BUYON_WANDER);
            CHECK_PTR(VARS(work)->animation.action, parts[p].wander);
            CHECK_INT(draws, 0);
            CHECK(part->destructor != NULL);
            CHECK_INT(part->draw != NULL, parts[p].always);
            part->destructor(part);

            part->step(part);
            CHECK_INT(draws, parts[p].always);
            CHECK_FLOAT(VARS(work)->frame, parts[p].always ? 1.0F : 0.0F);
            VARS(work)->frame = 5.0F;
            body->mode = BUYON_GROW;
            part->step(part);
            CHECK_INT(work->mode, BUYON_GROW);
            CHECK_PTR(VARS(work)->animation.action, parts[p].grow);
            CHECK_FLOAT(VARS(work)->frame, 0.0F);
            CHECK(part->draw != NULL);

            draws = 0;
            part->step(part);
            CHECK_INT(draws, 1);
            CHECK_PTR(drawn_action, parts[p].grow);
            CHECK_FLOAT(VARS(work)->frame, 1.0F);
            body->mode = BUYON_CHASE;
            part->step(part);
            CHECK_INT(work->mode, BUYON_CHASE);
            CHECK_PTR(VARS(work)->animation.action, parts[p].chase);
            CHECK_FLOAT(VARS(work)->frame, 0.0F);

            RATE(body) = 1.5F;
            part->step(part);
            CHECK_FLOAT(VARS(work)->frame, 1.5F);
            body->mode = BUYON_SHRINK;
            part->step(part);
            CHECK_INT(work->mode, BUYON_SHRINK);
            CHECK_PTR(VARS(work)->animation.action, parts[p].shrink);
            CHECK_FLOAT(VARS(work)->frame, 0.0F);

            part->step(part);
            CHECK_INT(work->mode, BUYON_SHRINK);
            body->mode = (Sint8)back;
            part->step(part);
            CHECK_INT(work->mode, BUYON_WANDER);
            CHECK_FLOAT(VARS(work)->frame, 0.0F);
            CHECK_INT(part->draw != NULL, parts[p].always);
            if (parts[p].always) {
                CHECK_PTR(VARS(work)->animation.action, parts[p].wander);
            }

            /* it never turns, and does nothing inactive */
            draws = 0;
            work->mode = BUYON_TURN;
            part->step(part);
            work->mode = BUYON_INACTIVE;
            part->step(part);
            CHECK_INT(draws, 0);
        }
    }
}

TEST(parts_nought_and_four_tell_the_buyon_their_frames)
{
    struct task *part;

    begin_in(BUYON_WANDER);
    part = part_of(buyon_part_4_step);
    part->step(part);
    VARS(part->work)->frame = 21.0F;
    part->step(part);
    CHECK_FLOAT(VARS(body)->frame, 22.0F);
    part = part_of(buyon_part_0_step);
    part->step(part);
    VARS(part->work)->frame = 11.0F;
    part->step(part);
    CHECK_FLOAT(VARS(body)->animation.part_frame, 12.0F);
    CHECK_FLOAT(VARS(body)->frame, 22.0F);
}

TEST(a_parts_frame_starts_over_at_its_motions_end)
{
    struct task *part;

    begin_in(BUYON_WANDER);
    part = part_of(buyon_part_0_step);
    part->step(part);
    VARS(part->work)->frame = 58.0F;
    part->step(part);
    CHECK_FLOAT(VARS(part->work)->frame, 59.0F);
    part->step(part);
    CHECK_FLOAT(VARS(part->work)->frame, 0.0F);
    CHECK_FLOAT(drawn_frame, 59.0F);
    part = part_of(buyon_part_1_step);
    part->step(part);
    part->work->mode = BUYON_GROW;
    body->mode = BUYON_GROW;
    VARS(part->work)->frame = 59.0F;
    part->step(part);
    CHECK_FLOAT(VARS(part->work)->frame, 0.0F);
}

TEST(parts_draw_only_in_a_frames_first_step)
{
    int p;

    for (p = 0; p < 2; p++) {
        struct task *part;

        begin_in(BUYON_GROW);
        part = part_of(parts[p].step);
        part->step(part);
        part->work->mode = BUYON_GROW;
        frame_step = 1;
        part->step(part);
        CHECK_INT(draws, 0);
        CHECK_FLOAT(VARS(part->work)->frame, 1.0F);
        frame_step = 0;
    }
}

/* ---- its skin
 * ------------------------------------------------------------------ */

/* part 1 in mode at frame, posed by a move of 2 along y, drawn */
static struct task *draw_skin(int mode, Float frame)
{
    struct task *part = part_of(buyon_part_1_step);

    part->step(part);
    part->work->mode = (Sint8)mode;
    VARS(part->work)->frame = frame;
    draws = 0;
    buyon_deformed_draw(part);
    return part;
}

TEST(rows_of_its_skin_hang_by_mode_and_frame)
{
    static const struct {
        int mode;
        Float frame;
        int rows;
    } cases[] = {{BUYON_GROW, 0.0F, 1},    {BUYON_GROW, 39.9F, 1},
                 {BUYON_GROW, 40.0F, 2},   {BUYON_GROW, 49.9F, 2},
                 {BUYON_GROW, 50.0F, 3},   {BUYON_CHASE, 0.0F, 3},
                 {BUYON_SHRINK, 20.0F, 3}, {BUYON_SHRINK, 20.1F, 2},
                 {BUYON_SHRINK, 25.0F, 2}, {BUYON_SHRINK, 25.1F, 1}};
    int i, k;

    for (i = 0; i < 10; i++) {
        begin_in(cases[i].mode);
        pose_at.y = 2.0F;
        draw_skin(cases[i].mode, cases[i].frame);
        CHECK_INT(draws, 1);
        for (k = 0; k < 36; k++) {
            CHECK_NEAR(drawn_skin[k].y,
                       200.0F - (k / 6 < cases[i].rows ? HANG_DROP : 0.0F),
                       1e-3F);
            /* and the model is as it was, for the next buyon */
            CHECK_FLOAT(skin[k].x, 100.0F + k);
            CHECK_FLOAT(skin[k].y, 200.0F);
            CHECK_FLOAT(skin[k].z, 300.0F);
        }
    }
}

TEST(its_skin_is_drawn_as_it_is_without_a_pose_and_not_as_it_wanders)
{
    begin_in(BUYON_CHASE);
    posed = FALSE;
    draw_skin(BUYON_CHASE, 3.0F);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(drawn_skin[0].y, 200.0F);
    draw_skin(BUYON_WANDER, 3.0F);
    CHECK_INT(draws, 0);
}

static void put(int row, int column, Float x, Float y, Float z)
{
    NJS_POINT3 *point = &skin[(row * 6) + column];

    point->x = x;
    point->y = y;
    point->z = z;
}

static void check_drawn(int row, int column, Float x, Float y, Float z)
{
    const NJS_POINT3 *point = &drawn_skin[(row * 6) + column];

    CHECK_NEAR(point->x, x, 1e-3F);
    CHECK_NEAR(point->y, y, 1e-3F);
    CHECK_NEAR(point->z, z, 1e-3F);
}

/* shape 2's center lies 20 up. player 0's middle is 8 along x from it */
TEST(the_player_dents_the_point_by_their_middle_and_its_neighbours)
{
    begin_in(BUYON_GROW);
    hero.pos.x = 8.0F;
    hero.pos.y = 16.0F;
    hero.pos.z = 0.0F;
    hero_state.consts.center_y = 4.0F;
    put(3, 0, 6.0F, 20.0F, 0.0F); /* 2 from the middle */
    put(2, 0, 0.0F, 40.0F, 0.0F);
    put(4, 0, 0.0F, -20.0F, 0.0F);
    put(3, 5, 0.0F, 20.0F, 20.0F); /* column 0's neighbour the other way */
    put(3, 1, 0.0F, 20.0F, -20.0F);
    put(3, 2, 0.0F, 20.0F, -30.0F);
    draw_skin(BUYON_GROW, 0.0F);
    check_drawn(3, 0, 3.0F, 20.0F, 0.0F); /* 5 short of the middle */
    check_drawn(2, 0, 0.0F, 37.0F, 0.0F);
    check_drawn(4, 0, 0.0F, -14.0F, 0.0F);
    check_drawn(3, 5, 0.0F, 20.0F, 17.0F);
    check_drawn(3, 1, 0.0F, 20.0F, -17.0F);
    check_drawn(3, 2, 0.0F, 20.0F, -30.0F);
    CHECK_FLOAT(skin[18].x, 6.0F); /* put back */
}

TEST(a_dent_turns_and_moves_with_it)
{
    begin_in(BUYON_GROW);
    body->pos.x = 100.0F;
    body->ang.y = 0x4000;
    pose_at.y = 1.0F;
    hero.pos.x = 100.0F;
    hero.pos.y = 21.0F;
    hero.pos.z = -8.0F; /* its x points along -z */
    put(3, 3, 6.0F, 20.0F, 0.0F);
    draw_skin(BUYON_GROW, 0.0F);
    check_drawn(3, 3, 3.0F, 20.0F, 0.0F);
}

TEST(rows_at_its_ends_are_no_neighbours_and_dent_by_no_one)
{
    begin_in(BUYON_GROW);
    hero.pos.x = 8.0F;
    hero.pos.y = 20.0F;
    put(1, 5, 6.0F, 20.0F, 0.0F);
    put(5, 5, 6.0F, 20.0F, 0.0F);
    put(1, 0, 0.0F, 20.0F, 20.0F);
    draw_skin(BUYON_GROW, 0.0F);
    check_drawn(1, 5, 3.0F, 20.0F, 0.0F);
    check_drawn(1, 0, 0.0F, 20.0F, 17.0F);
    check_drawn(5, 5, 6.0F, 20.0F, 0.0F);
    CHECK_NEAR(drawn_skin[5].y, 200.0F - HANG_DROP, 1e-3F);
    CHECK_NEAR(drawn_skin[5].x, 105.0F, 1e-3F);
}

TEST(only_a_player_beside_it_dents_it)
{
    static const struct {
        Float x, y;
        Bool dents;
    } cases[] = {{8.0F, 20.0F, TRUE},    {10.6F, 20.0F, TRUE},
                 {10.62F, 20.0F, FALSE}, {8.0F, -0.9F, TRUE},
                 {8.0F, -1.0F, FALSE},   {8.0F, 32.8F, TRUE},
                 {8.0F, 32.9F, FALSE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_in(BUYON_GROW);
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        hero_state.consts.center_y = 20.0F - cases[i].y;
        put(2, 2, 6.0F, 20.0F, 0.0F);
        draw_skin(BUYON_GROW, 0.0F);
        CHECK_INT(drawn_skin[14].x != 6.0F, cases[i].dents);
    }
}
