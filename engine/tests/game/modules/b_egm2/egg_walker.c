/* modules/b_egm2/egg_walker.c: the Egg Walker's intro, his choice of attack
 * and of a place to walk to, his walk, his turret and his drawing */
#include "check.h"

#include "b_egm2/egg_walker.c"

#include "modules/b_egm2/walker.h"

#define ROBO (&children[0].task)
#define BODY CHILD(0)
#define RECORD ((struct egg_walker *)children[0].record.room)

static PDS_PERIPHERAL pad;
static struct task_work swing_target;
static Bool legs_blending;
static int trees, shadows;
static NJS_ACTION *drawn;

/* the calls that only need to be made, each by name */
#define TOLD(name, args)                                                       \
    void name args                                                             \
    {                                                                          \
        say(#name ";");                                                        \
    }
TOLD(egg_walker_leg_copies_init, (void))
TOLD(egg_walker_cannons_init, (void))
TOLD(egg_walker_flames_init, (void))
TOLD(egg_walker_glows_init, (void))
TOLD(egg_walker_smoke_reset, (void))
TOLD(egm2_cars_create, (void))
TOLD(time_stop, (void))
TOLD(time_start, (void))
TOLD(pad_disable, (void))
TOLD(pad_enable, (void))
TOLD(egg_walker_hint_end, (void))
TOLD(egg_walker_jump, (struct task * task))
TOLD(egg_walker_cannons, (struct task * task))
TOLD(egg_walker_flames, (struct task * task))
TOLD(egg_walker_bombs, (struct task * task))
TOLD(egg_walker_close, (struct task * task))
TOLD(egg_walker_defeat, (struct task * task))
TOLD(egg_walker_legs_walk, (void))
TOLD(egg_walker_legs_rest, (void))

void egg_walker_shapes_init(struct task *task)
{
    CHECK_PTR(task, ROBO);
    BODY->collision = &boss_collision;
}

int egg_walker_all_legs_blending(void)
{
    return legs_blending;
}

/* a stride carries his body 40 along z while his work waits */
void egg_walker_parts_update(struct task *task)
{
    Float along = RECORD->motion.frame * (40.0F / 49.0F);

    CHECK_PTR(task, ROBO);
    part_at[0] = BODY->pos;
    part_at[0].y = 30.0F;
    if (RECORD->walk == WALK_LOWER_Z && !legs_blending) {
        part_at[0].z -= along;
    } else if (RECORD->walk == WALK_HIGHER_Z && !legs_blending) {
        part_at[0].z += along;
    }
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int swing_steps)
{
    CHECK_PTR(work, &swing_target);
    say("swing %.0f %.0f %d;", height, distance, swing_steps);
}

struct task_work *egg_walker_camera_target_create(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &BODY->pos);
    return &swing_target;
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(mode, CAMERA_MODE_CHAOS_STINIT);
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
}

void life_gauge_create(int x, int y, int units)
{
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);
    say("gauge %d;", units);
}

void egg_walker_camera_start(NJS_POINT3 *pos, struct angles *ang)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_PTR(ang, &BODY->ang);
    say("camera;");
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_FLOAT(frame, RECORD->motion.frame);
    drawn = action;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    trees++;
}

void shadow_draw_at(struct angles *ang, NJS_POINT3 *pos, Float scale)
{
    CHECK_PTR(ang, &BODY->ang);
    CHECK_FLOAT(pos->y, STAND_Y);
    CHECK_FLOAT(scale, 1.7F);
    shadows++;
}

/* ---- the fight ----------------------------------------------------------- */

static void step(void)
{
    ROBO->step(ROBO);
}

static void begin(void)
{
    int i;

    walker_begin(0);
    for (i = EGG_WALKER_ACTION_STAND; i <= EGG_WALKER_ACTION_WALK_HIGHER_Z;
         i++) {
        egg_walker_actions[i].blend = 1.0F;
    }
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    frame_step = 0;
    camera_swing_done = 0;
    legs_blending = FALSE;
    trees = shadows = 0;
    moves_since_attack = 0;
    egg_walker_create();
}

/* in his walk, still, at z, with player 0 at hero_z */
static void begin_walk(Float z, Float hero_z, Float health)
{
    begin();
    step();
    camera_swing_done = 1;
    step();
    CHECK_INT(BODY->mode, EGG_WALKER_WALK);
    BODY->pos.x = -440.0F;
    BODY->pos.z = z;
    part_at[0].x = -440.0F;
    part_at[0].z = z;
    hero.pos.x = -440.0F;
    hero.pos.z = hero_z;
    RECORD->health = health;
    fight_log[0] = 0;
}

static int until_mode(int mode)
{
    int steps = 0;

    while (BODY->mode != mode) {
        step();
        CHECK(++steps < 5000);
    }
    return steps;
}

TEST(no_task_or_record_no_boss)
{
    walker_begin(0);
    no_tasks = TRUE;
    egg_walker_create();
    CHECK_INT(made, 0);
    begin();
    no_memory = TRUE;
    step();
    CHECK_LOG("");
    CHECK_INT(BODY->mode, EGG_WALKER_INIT);
    no_memory = FALSE;
    step(); /* he tries again */
    CHECK_INT(BODY->mode, EGG_WALKER_INTRO);
}

TEST(his_intro)
{
    begin();
    step();
    CHECK_LOG("egg_walker_leg_copies_init;swing 20 90 180;pad_disable;"
              "egg_walker_cannons_init;egg_walker_flames_init;"
              "egg_walker_glows_init;egg_walker_smoke_reset;egm2_cars_create;"
              "time_stop;");
    CHECK_FLOAT(BODY->pos.x, -430.0F);
    CHECK_FLOAT(BODY->pos.z, 1380.0F);
    CHECK_INT(RECORD->cannon_pitch, NJM_DEG_ANG(-25));
    CHECK_FLOAT(life_gauge_health, 5.0F);
    step();
    step();
    CHECK_LOG("time_stop;time_stop;");
    CHECK_INT(BODY->mode, EGG_WALKER_INTRO);
    camera_swing_done = 1;
    step();
    CHECK_LOG("time_stop;gauge 5;camera;pad_enable;time_start;");
    CHECK_INT(BODY->mode, EGG_WALKER_WALK);
    CHECK_INT(boss_last_mode, EGG_WALKER_INTRO);
}

/* ---- his choice ---------------------------------------------------------- */

TEST(his_attack_goes_by_the_distance)
{
    static const struct {
        Float distance;
        int mode;
    } attacks[] = {
        {81.0F, EGG_WALKER_CLOSE},    {99.0F, EGG_WALKER_CLOSE},
        {101.0F, EGG_WALKER_FLAMES},  {199.0F, EGG_WALKER_FLAMES},
        {201.0F, EGG_WALKER_CANNONS}, {900.0F, EGG_WALKER_CANNONS},
    };
    size_t i;

    for (i = 0; i < sizeof attacks / sizeof attacks[0]; i++) {
        begin_walk(1200.0F, 1200.0F, 5.0F);
        hero.pos.x += attacks[i].distance;
        CHECK_INT(until_mode(attacks[i].mode), PICK_TIME + 2);
        CHECK_INT(boss_last_mode, EGG_WALKER_WALK);
        CHECK_INT(BODY->submode, 0);
    }
}

TEST(very_near_he_attacks_at_once)
{
    begin_walk(1200.0F, 1279.0F, 5.0F);
    step();
    CHECK_INT(BODY->mode, EGG_WALKER_CLOSE);
    begin_walk(1200.0F, 1279.0F, 5.0F);
    legs_blending = TRUE; /* but not as his legs settle */
    step();
    CHECK_INT(BODY->mode, EGG_WALKER_WALK);
    legs_blending = FALSE;
    RECORD->walk = WALK_LOWER_Z; /* nor as he walks */
    RECORD->target.z = 1000.0F;
    step();
    CHECK_INT(BODY->mode, EGG_WALKER_WALK);
}

TEST(weak_he_walks_before_each_attack)
{
    begin_walk(1200.0F, 1350.0F, 3.0F);
    while (BODY->submode != PICK_MOVE) {
        step();
        CHECK_INT(BODY->mode, EGG_WALKER_WALK);
    }
    step();
    CHECK_INT(BODY->submode, PICK_MOVING);
    CHECK_FLOAT(RECORD->target.z, 1350.0F);
    CHECK_NEAR(RECORD->target.x, TARGET_X, 0.01F);
    hero.pos.x += 500.0F;
    until_mode(EGG_WALKER_CANNONS); /* this time no walk */
    CHECK_INT(moves_since_attack, 0);
}

TEST(his_walks_keep_him_on_the_road)
{
    static const struct {
        Float z, hero_z, target;
    } walks[] = {
        {1200.0F, 1090.0F, 1090.0F}, /* to a far player 0 */
        {1200.0F, 1100.0F, 1100.0F}, /* 100 off, so far */
        {1200.0F, 1150.0F, 1100.0F}, /* past a near one */
        {1050.0F, 1000.0F, 1150.0F}, /* but not off the end */
        {1200.0F, 1250.0F, 1300.0F}, {1350.0F, 1380.0F, 1250.0F},
        {1200.0F, 1200.0F, 1300.0F},
    };
    size_t i;

    for (i = 0; i < sizeof walks / sizeof walks[0]; i++) {
        begin_walk(walks[i].z, walks[i].hero_z, 3.0F);
        BODY->submode = PICK_MOVE;
        roll_all(0.0F);
        egg_walker_walk(ROBO, BODY);
        CHECK_FLOAT(RECORD->target.z, walks[i].target);
        CHECK_NEAR(RECORD->target.x, TARGET_X - TARGET_SWAY, 0.01F);
        CHECK_INT(RECORD->walk, WALK_START);
    }
    begin_walk(1200.0F, 1250.0F, 3.0F);
    BODY->submode = PICK_MOVE;
    RECORD->walk = WALK_LOWER_Z; /* a walk he is on ends first */
    egg_walker_walk(ROBO, BODY);
    CHECK_INT(BODY->submode, PICK_MOVE);
}

/* ---- his walk ------------------------------------------------------------ */

static void walk_to(Float z)
{
    RECORD->target.x = -440.0F;
    RECORD->target.z = z;
    RECORD->walk = WALK_START;
    BODY->mode = boss_next_mode = EGG_WALKER_IDLE;
}

TEST(his_pace_goes_by_his_health)
{
    static const Float paces[6] = {1.5F, 1.5F, 1.1F, 1.1F, 0.7F, 0.7F};
    int health;

    for (health = 0; health <= 5; health++) {
        begin_walk(1300.0F, 1000.0F, (Float)health);
        walk_to(1100.0F);
        step();
        CHECK_FLOAT(RECORD->pace, paces[health]);
        CHECK_INT(RECORD->walk, WALK_LOWER_Z);
        CHECK_INT(RECORD->motion.wanted, EGG_WALKER_ACTION_WALK_LOWER_Z);
        CHECK_LOG("egg_walker_legs_walk;");
    }
}

TEST(he_walks_to_his_target)
{
    int steps, legs = 0;

    begin_walk(1050.0F, 1000.0F, 1.0F);
    walk_to(1300.0F);
    step();
    CHECK_INT(RECORD->walk, WALK_HIGHER_Z);
    CHECK_INT(RECORD->motion.wanted, EGG_WALKER_ACTION_WALK_HIGHER_Z);
    fight_log[0] = 0;
    legs_blending = TRUE;
    step();
    step();
    CHECK_FLOAT(RECORD->motion.frame, 0.0F); /* till the legs are ready */
    legs_blending = FALSE;
    while (BODY->pos.z == 1050.0F) {
        step();
    }
    CHECK_LOG("sound 1d7;shake 3;camera 1;sound 1d7;shake 3;camera 1;");
    CHECK_NEAR(BODY->pos.z, 1090.0F, 2.0F); /* a stride on */
    for (steps = 0; RECORD->walk != WALK_STOPPED; steps++) {
        step();
        CHECK(steps < 1000);
        legs++;
    }
    CHECK_NEAR(BODY->pos.z, 1250.0F, 10.0F); /* within 60 */
    CHECK_INT(RECORD->motion.wanted, EGG_WALKER_ACTION_STAND);
    CHECK_STR(fight_log + strlen(fight_log) - 21, "egg_walker_legs_rest;");
}

TEST(he_stops_at_the_ends_of_the_road)
{
    begin_walk(1050.0F, 1000.0F, 5.0F);
    walk_to(500.0F);
    while (RECORD->walk != WALK_STOPPED) {
        step();
    }
    CHECK_NEAR(BODY->pos.z, WALK_Z_MIN, 1.5F);
    begin_walk(1350.0F, 1000.0F, 5.0F);
    walk_to(2000.0F);
    while (RECORD->walk != WALK_STOPPED) {
        step();
    }
    CHECK_NEAR(BODY->pos.z, WALK_Z_MAX, 1.5F);
    begin_walk(990.0F, 1000.0F, 5.0F); /* from beyond one he may come back */
    walk_to(1200.0F);
    step();
    step();
    CHECK_INT(RECORD->walk, WALK_HIGHER_Z);
}

TEST(he_turns_a_hundredth_to_his_target)
{
    begin_walk(1200.0F, 1000.0F, 5.0F);
    RECORD->target.x = -340.0F;
    RECORD->target.z = 1100.0F;
    BODY->ang.y = 0;
    CHECK_INT(face_target(ROBO), WALK_LOWER_Z);
    CHECK_NEAR(BODY->ang.y, 0x2000 / 100, 1);
    RECORD->target.z = 1300.0F; /* walking back, he turns the other way */
    BODY->ang.y = 0;
    CHECK_INT(face_target(ROBO), WALK_HIGHER_Z);
    CHECK_NEAR(BODY->ang.y, -0x2000 / 100, 1);
    RECORD->target.z = 1200.0F; /* as far is higher */
    CHECK_INT(face_target(ROBO), WALK_HIGHER_Z);
}

TEST(alternating_he_weaves)
{
    begin_walk(1200.0F, 1000.0F, 5.0F);
    RECORD->target.x = TARGET_X;
    RECORD->alternate_target_x = 1;
    RECORD->last_alternate_z = 1249.0F;
    RECORD->walk = WALK_LOWER_Z;
    alternate_target(ROBO);
    CHECK_FLOAT(RECORD->target.x, TARGET_X);
    RECORD->last_alternate_z = 1251.0F;
    alternate_target(ROBO);
    CHECK_FLOAT(RECORD->target.x, TARGET_X + TARGET_SWAY);
    CHECK_FLOAT(RECORD->last_alternate_z, 1200.0F);
    RECORD->last_alternate_z = 1149.0F;
    alternate_target(ROBO);
    CHECK_FLOAT(RECORD->target.x, TARGET_X - TARGET_SWAY);
    CHECK_INT(RECORD->alternate_target_x, 1);
    RECORD->walk = WALK_STOPPED;
    alternate_target(ROBO);
    CHECK_INT(RECORD->alternate_target_x, 0);
}

TEST(pad_0_calls_him)
{
    begin_walk(1200.0F, 1000.0F, 5.0F);
    BODY->mode = boss_next_mode = EGG_WALKER_IDLE;
    step();
    CHECK_INT(RECORD->walk, WALK_STOPPED);
    pad.press = PDD_DGT_TY;
    step();
    CHECK_INT(RECORD->walk, WALK_START);
    CHECK_FLOAT(RECORD->target.z, 1000.0F);
}

/* ---- the rest ------------------------------------------------------------ */

TEST(his_legs_are_spent_when_none_glows)
{
    int i;

    begin_walk(1200.0F, 1000.0F, 5.0F);
    CHECK(egg_walker_legs_spent(ROBO));
    for (i = 0; i < LEGS; i++) {
        RECORD->legs[i] = LEG_GLOW;
        CHECK(!egg_walker_legs_spent(ROBO));
        RECORD->legs[i] = LEG_SELECTED;
        CHECK(!egg_walker_legs_spent(ROBO));
        RECORD->legs[i] = LEG_FADE;
        CHECK(egg_walker_legs_spent(ROBO));
    }
}

TEST(his_turret_follows_player_0)
{
    int i;

    begin_walk(1200.0F, 1200.0F, 5.0F);
    hero.pos.x += 100.0F;
    BODY->ang.y = 0x1000;
    egg_walker_aim_turret(ROBO);
    CHECK_INT(RECORD->turret_aim, 0x3000);
    CHECK_INT(RECORD->turret_yaw, (int)(0x3000 * AIM_PACE));
    for (i = 0; i < 200; i++) {
        egg_walker_aim_turret(ROBO);
    }
    CHECK_NEAR(RECORD->turret_yaw, 0x3000, 20);
    RECORD->turret_yaw = 0xf000; /* the short way, through 0 */
    egg_walker_aim_turret(ROBO);
    CHECK_INT(RECORD->turret_yaw, 0xf000 + (int)(0x4000 * AIM_PACE));
}

TEST(each_mode_runs_its_own)
{
    static const struct {
        int mode;
        const char *log;
    } modes[] = {
        {EGG_WALKER_IDLE, ""},
        {EGG_WALKER_JUMP, "egg_walker_jump;"},
        {EGG_WALKER_CANNONS, "egg_walker_cannons;"},
        {EGG_WALKER_FLAMES, "egg_walker_flames;"},
        {EGG_WALKER_BOMBS, "egg_walker_bombs;"},
        {EGG_WALKER_CLOSE, "egg_walker_close;"},
        {EGG_WALKER_DEFEAT, "egg_walker_defeat;"},
    };
    size_t i;

    begin_walk(1200.0F, 1000.0F, 4.0F);
    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        BODY->mode = boss_next_mode = modes[i].mode;
        registered = 0;
        step();
        CHECK_LOG(modes[i].log);
        CHECK_INT(registered, 1);
    }
    CHECK_FLOAT(life_gauge_health, 4.0F);
}

TEST(his_drawing)
{
    begin_walk(1200.0F, 1000.0F, 5.0F);
    BODY->mode = boss_next_mode = EGG_WALKER_IDLE;
    step();
    trees = shadows = 0;
    step();
    CHECK_INT(trees, 3); /* the turret, its cannon and its nozzle */
    CHECK_INT(shadows, 4);
    CHECK_PTR(drawn, &shown[EGG_WALKER_ACTION_STAND]);
    RECORD->motion.state = MOTION_BLENDING;
    egg_walker_draw(ROBO);
    CHECK_PTR(drawn, &blending);
    frame_step = 1;
    drawn = NULL;
    egg_walker_draw(ROBO);
    draw_foot_shadows(ROBO);
    CHECK_PTR(drawn, NULL);
    CHECK_INT(shadows, 8);
}

TEST(his_end)
{
    begin_walk(1200.0F, 1000.0F, 5.0F);
    ROBO->destructor(ROBO);
    CHECK_LOG("egg_walker_hint_end;");
    CHECK_INT(freed_motions, 1);
    CHECK_INT(killed, 1);
}
