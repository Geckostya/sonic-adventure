/* modules/b_robo/arms.c: ZERO's thrown hand and his spread arms: their
 * flight out and home, the springs of a dragged chain, the lay of a spread
 * one, the spheres that hurt along it, and the light that runs over it */
#include "check.h"

#include "b_robo/arms.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#define CHILD_SHAPES 32
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/reckon.h"

#define SPHERES (&children[0])
#define LIGHT (&children[1])
#define NODE(arm, n) (&chains[arm][n])

static union {
    void *pointer;
    Uint8 bytes[0x10000];
} models;
Uint8 *erobo_models = models.bytes;
static NJS_TEXLIST textures;
NJS_TEXLIST *erobo_textures = &textures;
NJS_OBJECT erobo_arm0_object, erobo_arm1_object;

static NJS_MATRIX stack[16];
static NJS_POINT3 arm_end[2], lock, shape_at[2], shadow_at;
static Angle facing;
static int lost, shaped, shadows, links, hands, puffed, chained, drawn_sprites,
    stepped, sets;
static NJS_POINT3 link_from[32], link_to[32], hand_at, hand_ahead, puff_at[8];
static NJS_VECTOR puff_speed;
static Float shadow_scale;

/* ---- the fakes ---------------------------------------------------------- */

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, hand_pos[0].x);
    CHECK_FLOAT(y, hand_pos[0].y);
    CHECK_FLOAT(z, hand_pos[0].z);
    say("sound %d at;", se);
    return 0;
}

void erobo_get_arm_end(int arm, NJS_POINT3 *pos)
{
    *pos = arm_end[arm];
}

Angle erobo_get_heading(void)
{
    return facing;
}

void erobo_set_hand_shape(int hand, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &hand_pos[hand]);
    shape_at[hand] = *pos;
    shaped++;
}

void erobo_marker_get_lock(NJS_POINT3 *out)
{
    *out = lock;
}

void erobo_marker_lose(void)
{
    lost++;
}

void erobo_sparkles_set_points(NJS_POINT3 *points)
{
    CHECK_PTR(points, hand_pos);
    say("sparkles;");
}

void erobo_spark_set(struct sprite *sprite, NJS_POINT3 *pos, Float scale,
                     int flags)
{
    CHECK(sprite != NULL);
    CHECK(pos != NULL);
    CHECK_FLOAT(scale, 0.3F);
    CHECK_INT(flags, 0);
    sets++;
}

void erobo_chain_draw(NJS_POINT3 *from, NJS_POINT3 *to, int frame, int count,
                      Float scale)
{
    CHECK_PTR((struct chain_spark *)to, (struct chain_spark *)from + 1);
    CHECK_INT(frame, LIGHT->body.work.timer);
    CHECK_INT(count, 1);
    CHECK_FLOAT(scale, 1.0F);
    chained++;
}

void sprite_draw_at(struct sprite *sprite, NJS_POINT3 *pos)
{
    CHECK(sprite != NULL);
    CHECK(pos != NULL);
    drawn_sprites++;
}

int sprite_step(struct sprite *sprite)
{
    CHECK(sprite != NULL);
    stepped++;
    return 0;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    CHECK(puffed < 8);
    puff_at[puffed++] = *pos;
    puff_speed = *speed;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &textures);
    return 0;
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F}, one = {0.0F, 1.0F, 0.0F}, top;

    CHECK_PTR(object, shadow_object);
    njCalcPoint(NULL, &middle, &shadow_at);
    njCalcPoint(NULL, &one, &top);
    shadow_scale = top.y - shadow_at.y;
    shadows++;
}

/* a link's object reaches from its middle to 10 along -x */
void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F}, end = {-10.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 0.0F, 0.0F};

    if (object == (NJS_OBJECT *)(models.bytes + LINK_OBJECT)) {
        CHECK(links < 32);
        njCalcPoint(NULL, &middle, &link_from[links]);
        njCalcPoint(NULL, &end, &link_to[links++]);
        return;
    }
    CHECK(object == &erobo_arm0_object || object == &erobo_arm1_object);
    /* it shows while it is drawn apart from him */
    CHECK(!(*(Uint32 *)(models.bytes +
                        hand_objects[object == &erobo_arm1_object][0]) &
            NJD_EVAL_HIDE));
    njCalcPoint(NULL, &middle, &hand_at);
    njCalcPoint(NULL, &one, &hand_ahead);
    hands++;
}

/* ---- the setting -------------------------------------------------------- */

/* ZERO faces +x, his arms' ends 10 to each side over the deck */
static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&models, 0, sizeof models);
    memset(chains, 0, sizeof chains);
    memset(hand_pos, 0, sizeof hand_pos);
    memset(hand_velocity, 0, sizeof hand_velocity);
    memset(hand_ang, 0, sizeof hand_ang);
    arm_end[0].x = arm_end[1].x = 0.0F;
    arm_end[0].y = arm_end[1].y = 800.0F;
    arm_end[0].z = -10.0F;
    arm_end[1].z = 10.0F;
    lock.x = 150.0F;
    lock.y = 800.0F;
    lock.z = -10.0F;
    facing = 0;
    floor_near = floor_far = DECK_FLOOR_Y;
    frame_step = 0;
    frame_redrawing = 0;
    lost = shaped = shadows = links = hands = puffed = chained = 0;
    drawn_sprites = stepped = sets = 0;
    link_length = 0.0F;
    roll_all(0.5F); /* no jitter */
    erobo_arms_start();
}

static void step(int count)
{
    while (count-- > 0) {
        erobo_arms_step();
    }
}

static Bool hidden(int arm)
{
    int i, count = 0;

    for (i = 0; i < HAND_OBJECTS; i++) {
        count += (*(Uint32 *)(models.bytes + hand_objects[arm][i]) &
                  NJD_EVAL_HIDE) != 0;
    }
    CHECK(count == 0 || count == HAND_OBJECTS);
    return count != 0;
}

static void spread_fully(void)
{
    erobo_arms_set_mode(EROBO_ARMS_SPREAD);
    step(63);
}

/* ---- the start ---------------------------------------------------------- */

TEST(the_arms_start_idle_with_two_tasks)
{
    begin();
    CHECK_INT(erobo_arms_get_mode(), EROBO_ARMS_IDLE);
    CHECK_INT(made, 2);
    CHECK_INT(SPHERES->collision.count, 32);
    CHECK_FLOAT(SPHERES->collision.radius, 1000.0F);
    CHECK_FLOAT(SPHERES->body.work.pos.z, -385.89F);
    CHECK_INT(sets, 32);
    CHECK_PTR(LIGHT->task.draw, sparks_draw);
    step(5);
    erobo_arms_draw();
    erobo_arms_end();
    CHECK_INT(shaped + whirls + hands + links, 0);
    CHECK_LOG("");
}

TEST(without_tasks_the_arms_still_move)
{
    begin();
    no_tasks = TRUE;
    erobo_arms_start();
    CHECK_PTR(shapes_task, NULL);
    CHECK_PTR(sparks_task, NULL);
    spread_fully();
    CHECK_INT(erobo_arms_get_mode(), ARMS_SPREAD);
}

TEST(the_tasks_forget_themselves_as_they_go)
{
    begin();
    shapes_active = TRUE;
    sparks_lit = 5;
    SPHERES->task.destructor(&SPHERES->task);
    LIGHT->task.destructor(&LIGHT->task);
    CHECK_PTR(shapes_task, NULL);
    CHECK_INT(shapes_active, FALSE);
    CHECK_PTR(sparks_task, NULL);
    CHECK_INT(sparks_lit, 0);
}

/* ---- the throw ---------------------------------------------------------- */

TEST(a_throw_flies_at_the_lock_and_home)
{
    int steps;

    begin();
    erobo_arms_set_mode(EROBO_ARMS_THROW);
    step(1);
    CHECK_INT(erobo_arms_get_mode(), ARMS_THROWN);
    CHECK(hidden(0));
    CHECK(!hidden(1));
    CHECK_FLOAT(hand_velocity[0].x, 4.0F);
    CHECK_FLOAT(NODE(0, 7)->pos.z, -10.0F);
    CHECK_INT(whirls, 1);
    for (steps = 0; erobo_arms_get_mode() == ARMS_THROWN; steps++) {
        CHECK(steps < 100);
        step(1);
    }
    CHECK_INT(steps, 37); /* 148 of the 150 */
    CHECK_NEAR(hand_pos[0].x, 148.0F, 1e-2F);
    CHECK_NEAR(shape_at[0].x, 144.0F, 1e-2F); /* set ahead of the move */
    CHECK_INT(erobo_arms_get_mode(), ARMS_RECALLED);
    CHECK_LOG("");
    for (steps = 0; erobo_arms_get_mode() == ARMS_RECALLED; steps++) {
        CHECK(steps < 300);
        CHECK(hidden(0));
        step(1);
    }
    CHECK(steps > 50);
    CHECK_LOG("sound 763 at;");
    CHECK_INT(erobo_arms_get_mode(), EROBO_ARMS_IDLE);
    CHECK(!hidden(0));
    CHECK_NEAR(hand_pos[0].x, 0.0F, 2.0F);
    CHECK_FLOAT(hand_velocity[0].x, 0.0F);
}

TEST(a_throw_turns_back_at_its_reach)
{
    int steps;

    begin();
    lock.x = 1000.0F;
    erobo_arms_set_mode(EROBO_ARMS_THROW);
    step(1);
    for (steps = 0; erobo_arms_get_mode() == ARMS_THROWN; steps++) {
        CHECK(steps < 100);
        step(1);
    }
    CHECK(steps == 50 || steps == 51);
    CHECK_NEAR(hand_pos[0].x, 202.0F, 2.1F);
}

TEST(a_lock_at_the_hand_loses_the_marker_and_flies_all_the_same)
{
    begin();
    lock = arm_end[0];
    lock.x += 0.005F;
    erobo_arms_set_mode(EROBO_ARMS_THROW);
    step(1);
    CHECK_INT(lost, 1);
    CHECK_INT(erobo_arms_get_mode(), ARMS_THROWN);
    CHECK_NEAR(hand_velocity[0].x, 1.0F, 1e-3F); /* not at its speed */
    step(1);
    CHECK_INT(erobo_arms_get_mode(), ARMS_RECALLED);
    CHECK_NEAR(hand_pos[0].x, 4.0F, 1e-3F);
}

TEST(a_flying_hand_steers_toward_the_lock)
{
    begin();
    hand_pos[0] = arm_end[0];
    hand_velocity[0].x = 4.0F;
    lock.x = 0.0F;
    lock.z = 90.0F;
    CHECK(!hand_fly(0));
    /* 0.825 along x to 0.175 along z */
    CHECK_NEAR(hand_velocity[0].x, 3.913F, 1e-3F);
    CHECK_NEAR(hand_velocity[0].z, 0.830F, 1e-3F);
    CHECK_NEAR(hand_pos[0].x, 3.913F, 1e-3F);
    CHECK_NEAR((Sint16)hand_ang[0].y, -2181, 2.0F);
    CHECK_FLOAT(NODE(0, 0)->pos.x, hand_pos[0].x); /* the chain's ends */
    CHECK_FLOAT(NODE(0, 15)->pos.x, 0.0F);
    /* one at rest sets out along x */
    hand_pos[0] = arm_end[0];
    memset(&hand_velocity[0], 0, sizeof hand_velocity[0]);
    CHECK(!hand_fly(0));
    CHECK_NEAR(hand_velocity[0].x, 3.913F, 1e-3F);
}

TEST(a_flying_hand_keeps_over_the_deck_and_its_floor)
{
    begin();
    hand_pos[0].x = 50.0F;
    hand_pos[0].y = 753.0F;
    hand_velocity[0].y = -4.0F;
    lock.y = 0.0F;
    arm_end[0].y = 760.0F;
    hand_floor[0] = NO_FLOOR;
    CHECK(!hand_fly(0));
    CHECK_FLOAT(hand_pos[0].y, DECK_FLOOR_Y);
    hand_floor[0] = 770.0F;
    CHECK(!hand_fly(0));
    CHECK_FLOAT(hand_pos[0].y, 770.0F);
    hand_return(0);
    CHECK_FLOAT(hand_pos[0].y, 770.0F);
    hand_floor[0] = NO_FLOOR;
    hand_pos[0].y = 700.0F;
    hand_return(0);
    CHECK_FLOAT(hand_pos[0].y, DECK_FLOOR_Y);
}

/* ---- the way home ------------------------------------------------------- */

TEST(a_returning_hand_slows_near_home)
{
    static const struct {
        Float x, speed;
        Bool home;
    } cases[] = {{31.0F, 4.0F, FALSE},
                 {29.0F, 1.0F, FALSE},
                 {1.6F, 1.0F, FALSE},
                 {1.4F, 0.0F, TRUE},
                 {0.0F, 0.0F, TRUE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        hand_pos[0] = arm_end[0];
        hand_pos[0].x = cases[i].x;
        hand_velocity[0].x = -4.0F;
        CHECK_INT(hand_return(0), cases[i].home);
        CHECK_NEAR(hand_velocity[0].x, -cases[i].speed, 1e-4F);
        if (!cases[i].home) {
            CHECK_NEAR(hand_pos[0].x, cases[i].x - cases[i].speed, 1e-4F);
            CHECK_NEAR((Sint16)hand_ang[0].y, 0, 1.0F);
        }
    }
}

TEST(a_hand_flying_straight_away_is_lifted_round)
{
    int i;

    begin();
    hand_pos[0] = arm_end[0];
    hand_pos[0].x = 100.0F;
    hand_velocity[0].x = 4.0F;
    CHECK(!hand_return(0));
    CHECK_NEAR(hand_velocity[0].x, 3.968F, 1e-3F);
    CHECK_NEAR(hand_velocity[0].y, 0.504F, 1e-3F);
    /* but one straight over its arm's end flies up for ever */
    hand_pos[0] = arm_end[0];
    hand_pos[0].y += 100.0F;
    hand_velocity[0].x = hand_velocity[0].z = 0.0F;
    hand_velocity[0].y = 4.0F;
    for (i = 0; i < 100; i++) {
        CHECK(!hand_return(0));
    }
    CHECK_NEAR(hand_pos[0].y, 1300.0F, 0.1F);
}

/* ---- the chain dragged -------------------------------------------------- */

TEST(a_dragged_chain_pulls_as_springs)
{
    NJS_POINT3 root = {0.0F, 0.0F, 0.0F}, tip = {8.0F, 0.0F, 0.0F};

    begin();
    NODE(0, 3)->velocity.x = NODE(0, 3)->force.y = 5.0F;
    chain_reset(0, &root);
    CHECK_FLOAT(NODE(0, 3)->velocity.x, 0.0F);
    CHECK_FLOAT(NODE(0, 3)->force.y, 0.0F);
    NODE(0, 0)->pos.x = 4.0F;
    chain_step(0, &root, &tip);
    CHECK_FLOAT(NODE(0, 0)->pos.x, 8.0F);
    CHECK_NEAR(NODE(0, 1)->pos.x, 2.8F, 1e-5F);
    CHECK_FLOAT(NODE(0, 2)->pos.x, 0.0F);
    CHECK_FLOAT(NODE(0, 1)->force.x, 0.0F);
    chain_step(0, &root, &tip);
    CHECK_NEAR(NODE(0, 1)->pos.x, 6.86F, 1e-4F);
    CHECK_NEAR(NODE(0, 1)->velocity.x, 4.06F, 1e-4F);
    CHECK_NEAR(NODE(0, 2)->pos.x, 1.96F, 1e-4F);
    CHECK_FLOAT(NODE(0, 15)->pos.x, 0.0F);
    CHECK_FLOAT(NODE(1, 1)->pos.x, 0.0F); /* the other's stays */
}

/* ---- the spread --------------------------------------------------------- */

TEST(a_spread_lays_both_chains_out_to_the_sides)
{
    begin();
    erobo_arms_set_mode(EROBO_ARMS_SPREAD);
    SPHERES->shapes[31].center.x = 9.0F;
    step(1);
    CHECK_LOG("sparkles;");
    CHECK_INT(erobo_arms_get_mode(), ARMS_UNFURL);
    CHECK(hidden(0) && hidden(1));
    CHECK_FLOAT(SPHERES->shapes[31].center.x, 0.0F);
    CHECK_INT(shapes_active, TRUE);
    CHECK_INT(NODE(0, 14)->ang.y, -0x4000);
    CHECK_INT(NODE(1, 0)->ang.y, 0x4000);
    CHECK_FLOAT(hand_pos[1].z, 10.0F);
    step(1);
    CHECK_INT(shaped, 2);
    CHECK_INT(erobo_arms_get_mode(), ARMS_SPREAD); /* a step is enough */
    CHECK_NEAR(link_length, 14.375F / 60.0F, 1e-5F);
    CHECK_NEAR(hand_pos[0].z, -13.594F, 1e-2F);
    CHECK_INT(shaped, 2);
    step(100);
    CHECK_FLOAT(link_length, 14.375F);
    CHECK_NEAR(hand_pos[0].z, -225.625F, 0.1F);
    CHECK_NEAR(hand_pos[1].z, 225.625F, 0.1F);
    CHECK_NEAR(hand_pos[0].y, 800.0F - 12.1875F, 1e-2F);
    CHECK_NEAR(hand_pos[0].x, 0.0F, 0.1F);
    CHECK_INT((Sint16)hand_ang[0].y, 0x4000);
    CHECK_INT(erobo_arms_get_mode(), ARMS_SPREAD); /* until told */
    CHECK_INT(whirls, 0);
}

TEST(its_spheres_follow_its_nodes)
{
    begin();
    spread_fully();
    /* the arms' ends first, hand 0's and hand 1's in turn */
    CHECK_FLOAT(SPHERES->shapes[0].center.z, -10.0F);
    CHECK_FLOAT(SPHERES->shapes[0].center.y, 795.0F);
    CHECK_FLOAT(SPHERES->shapes[1].center.z, 10.0F);
    CHECK_NEAR(SPHERES->shapes[2].center.z, -24.375F, 0.1F);
    CHECK_NEAR(SPHERES->shapes[30].center.z, hand_pos[0].z, 1e-3F);
    CHECK_NEAR(SPHERES->shapes[31].center.z, hand_pos[1].z, 1e-3F);
    CHECK_NEAR(SPHERES->shapes[31].center.y, hand_pos[1].y - 5.0F, 1e-3F);
}

TEST(a_spread_chain_trails_his_turn)
{
    begin();
    spread_fully();
    NODE(1, 13)->ang.y = NODE(1, 14)->ang.y = 0x4000;
    facing = 0x1000;
    step(1);
    CHECK_NEAR(NODE(1, 15)->ang.y, 0x5000, 1.0F);
    CHECK_NEAR(NODE(1, 14)->ang.y, 0x4400, 1.0F);
    CHECK_NEAR(NODE(1, 13)->ang.y, 0x4100, 1.0F);
    CHECK(NODE(1, 0)->ang.y <= 0x4001);
}

TEST(the_spheres_hurt_only_while_the_arms_are_spread)
{
    begin();
    SPHERES->task.step(&SPHERES->task);
    CHECK_INT(registered, 0);
    spread_fully();
    SPHERES->task.step(&SPHERES->task);
    CHECK_INT(registered, 1);
    frame_step = 1;
    SPHERES->task.step(&SPHERES->task);
    CHECK_INT(registered, 1);
}

TEST(a_return_holds_thirty_steps_then_both_fly_home)
{
    int steps;

    begin();
    spread_fully();
    fight_log[0] = 0;
    erobo_arms_set_mode(EROBO_ARMS_RETURN);
    step(1);
    CHECK_INT(erobo_arms_get_mode(), ARMS_HOLD);
    CHECK_FLOAT(hand_velocity[0].y, 1.0F);
    CHECK_FLOAT(hand_velocity[1].y, 1.0F);
    step(29);
    CHECK_INT(erobo_arms_get_mode(), ARMS_HOLD);
    CHECK_INT(shapes_active, TRUE);
    CHECK_INT(whirls, 0);
    step(1);
    CHECK_INT(erobo_arms_get_mode(), ARMS_HOMING);
    CHECK_INT(shapes_active, FALSE);
    CHECK_INT(sparks_growing, FALSE);
    CHECK_INT(whirls, 1);
    step(1);
    CHECK(hand_velocity[0].y > 3.0F); /* up, at first */
    for (steps = 0; erobo_arms_get_mode() == ARMS_HOMING; steps++) {
        CHECK(steps < 300);
        CHECK(hidden(0) || hidden(1));
        step(1);
    }
    CHECK_LOG("sound 2fb;");
    CHECK(!hidden(0) && !hidden(1));
    CHECK_INT(erobo_arms_get_mode(), EROBO_ARMS_IDLE);
}

TEST(one_hand_home_waits_for_the_other)
{
    begin();
    hand_hide(0);
    hand_hide(1);
    hand_pos[0] = arm_end[0];
    hand_pos[1] = arm_end[1];
    hand_pos[1].x = 100.0F;
    hands_home[0] = hands_home[1] = FALSE;
    arms_mode = ARMS_HOMING;
    step(1);
    CHECK_INT(hands_home[0], TRUE);
    CHECK(!hidden(0));
    CHECK(hidden(1));
    CHECK_INT(erobo_arms_get_mode(), ARMS_HOMING);
    erobo_arms_draw();
    CHECK_INT(hands, 1);
    CHECK_INT(links, 15);
    hand_pos[0].x = 77.0F; /* one at home moves no more */
    step(1);
    CHECK_FLOAT(hand_pos[0].x, 77.0F);
    hand_pos[1] = arm_end[1];
    step(1);
    CHECK_INT(erobo_arms_get_mode(), EROBO_ARMS_IDLE);
}

/* ---- the drawing -------------------------------------------------------- */

TEST(a_thrown_hand_is_drawn_with_its_chain_and_dust)
{
    begin();
    erobo_arms_set_mode(EROBO_ARMS_THROW);
    step(11);
    erobo_arms_draw();
    CHECK_INT(hands, 1);
    CHECK_INT(links, 15);
    CHECK_INT(shadows, 1);
    CHECK_NEAR(hand_at.x, 40.0F, 1e-2F);
    CHECK_NEAR(hand_ahead.x, 41.0F, 1e-2F);
    CHECK_FLOAT(hand_floor[0], DECK_FLOOR_Y + 5.0F);
    CHECK_NEAR(shadow_scale, 1.0F / (1.0F + (47.91F * 0.03F)), 1e-3F);
    CHECK_NEAR(shadow_at.y, DECK_FLOOR_Y + SHADOW_LIFT, 1e-3F);
    /* two puffs, over the 4 it came */
    CHECK_INT(puffed, 2);
    CHECK_NEAR(puff_at[0].x, 40.0F, 1e-2F);
    CHECK_NEAR(puff_at[1].x, 38.0F, 1e-2F);
    CHECK_NEAR(puff_speed.x, -2.0F, 1e-3F);
    CHECK(hidden(0));
    arms_mode = ARMS_RECALLED;
    erobo_arms_draw();
    CHECK_INT(hands, 2);
    CHECK_INT(puffed, 2);
    frame_step = 1;
    erobo_arms_draw();
    CHECK_INT(hands, 2);
}

TEST(a_redrawn_picture_leaves_the_hands_floor)
{
    begin();
    erobo_arms_set_mode(EROBO_ARMS_THROW);
    step(2);
    frame_redrawing = 1;
    erobo_arms_draw();
    CHECK_INT(shadows, 1);
    CHECK_FLOAT(hand_floor[0], NO_FLOOR);
}

TEST(spread_arms_are_both_drawn)
{
    begin();
    spread_fully();
    erobo_arms_draw();
    CHECK_INT(hands, 2);
    CHECK_INT(links, 30);
    CHECK_INT(puffed, 0);
    CHECK_NEAR(link_from[0].z, -225.625F, 0.1F); /* from the hand */
    CHECK_NEAR(link_to[14].z, -10.0F, 0.1F);
    CHECK_NEAR(link_to[29].z, 10.0F, 0.1F);
}

TEST(a_link_spans_its_nodes)
{
    static const NJS_POINT3 to[] = {{3.0F, -4.0F, 0.0F}, {3.0F, 4.0F, 0.0F},
                                    {-3.0F, 1.0F, 5.0F}, {0.0F, 5.0F, 0.0F},
                                    {0.0F, -5.0F, 0.0F}, {0.0F, -2.0F, -7.0F},
                                    {6.0F, 0.0F, 0.0F}};
    int i;

    begin();
    for (i = 0; i < 7; i++) {
        links = 0;
        NODE(0, 0)->pos.x = 1.0F;
        NODE(0, 0)->pos.y = 2.0F;
        NODE(0, 0)->pos.z = 3.0F;
        NODE(0, 1)->pos.x = 1.0F + to[i].x;
        NODE(0, 1)->pos.y = 2.0F + to[i].y;
        NODE(0, 1)->pos.z = 3.0F + to[i].z;
        link_draw(NODE(0, 0), NODE(0, 1));
        CHECK_NEAR(link_from[0].x, 1.0F, 1e-4F);
        CHECK_NEAR(link_to[0].x, 1.0F + to[i].x, 3e-3F);
        CHECK_NEAR(link_to[0].y, 2.0F + to[i].y, 3e-3F);
        CHECK_NEAR(link_to[0].z, 3.0F + to[i].z, 3e-3F);
    }
}

/* ---- the light ---------------------------------------------------------- */

TEST(the_light_grows_a_spark_in_three_steps_and_fades_in_four)
{
    int i;

    begin();
    sparks_growing = TRUE;
    for (i = 1; i <= 60; i++) {
        STEP_CHILD(1);
        CHECK_INT(sparks_lit, i / 3 < 16 ? i / 3 : 16);
    }
    sparks_growing = FALSE;
    for (i = 1; i <= 80; i++) {
        STEP_CHILD(1);
        CHECK_INT(sparks_lit, i / 4 < 16 ? 16 - (i / 4) : 0);
    }
}

TEST(each_lit_spark_plays_and_joins_the_next)
{
    static const struct {
        int lit, drawn, stepped;
    } cases[] = {{0, 0, 0}, {1, 0, 2}, {2, 2, 4}, {15, 28, 28}, {16, 30, 28}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        sparks_lit = cases[i].lit;
        sparks_growing = TRUE;
        STEP_CHILD(1);
        CHECK_INT(chained, cases[i].drawn);
        CHECK_INT(drawn_sprites, cases[i].drawn);
        CHECK_INT(stepped, cases[i].stepped);
        frame_step = 1;
        STEP_CHILD(1); /* it plays, but doesn't draw */
        CHECK_INT(chained, cases[i].drawn);
        CHECK_INT(stepped, 2 * cases[i].stepped);
    }
}

TEST(the_sparks_jitter_off_all_but_the_end_nodes)
{
    begin();
    sparks_lit = 3;
    NODE(1, 0)->pos.x = 1.0F;
    NODE(1, 1)->pos.x = 20.0F;
    NODE(1, 14)->pos.x = 30.0F;
    NODE(1, 15)->pos.x = 40.0F;
    roll_all(0.0F);
    STEP_CHILD(1);
    CHECK_FLOAT(sparks[1][0].pos.x, 1.0F);
    CHECK_NEAR(sparks[1][1].pos.x, 15.0F, 1e-4F);
    CHECK_NEAR(sparks[1][1].pos.y, -5.0F, 1e-4F);
    CHECK_NEAR(sparks[1][1].pos.z, -5.0F, 1e-4F);
    CHECK_NEAR(sparks[1][14].pos.x, 25.0F, 1e-4F);
    CHECK_FLOAT(sparks[1][15].pos.x, 40.0F);
    roll_all(0.75F);
    STEP_CHILD(1);
    CHECK_NEAR(sparks[1][1].pos.x, 22.5F, 1e-3F);
}
