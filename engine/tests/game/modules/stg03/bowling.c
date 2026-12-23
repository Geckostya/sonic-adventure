/* modules/stg03/bowling.c: Twinkle Park's bowling lane, whose pins knock each
 * other down, its gate and its platform of rings, and the ball that rolls off
 * at a player's touch, with its walls, its fall and its end */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "src/smoke/wide.h"

#include "stg03/bowling.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

static char fight_log[4096];
static NJS_MATRIX stack[16];
static struct task_work hero;
static struct collision_work toucher;
static int stage, character;
static Bool editing, leaves, redraws;
static Float floor_level;
static struct sides_query walls;
static NJS_POINT3 asked;
static NJS_MATERIAL plate[14], turner[2];
static NJS_MESHSET sets[13];
static NJS_COLOR uvs[13][3];
static NJS_MODEL plate_model, turner_model;
static NJS_OBJECT turner_object;

#define DRAWS 32
static struct draw {
    const void *what;
    NJS_POINT3 at, ahead;
} draws[DRAWS];
static int drawn;
static Uint32 seen[TEXTURED + 1];
static int seen_v[13];

#define ROOT (&children[0].task)
#define BODY CHILD(0)
#define PIN_CHILD(n) (n)
#define GATE_CHILD 11
#define PLATFORM_CHILD 12

static void say(const char *format, ...)
{
    size_t used = strlen(fight_log);
    va_list list;

    va_start(list, format);
    vsnprintf(fight_log + used, sizeof fight_log - used, format, list);
    va_end(list);
}

#define CHECK_LOG(text)                                                        \
    do {                                                                       \
        CHECK_STR(fight_log, (text));                                          \
        fight_log[0] = 0;                                                      \
    } while (0)

/* ---- the fakes ---------------------------------------------------------- */

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    int first = made;

    for (; spec->step != NULL; spec++) {
        struct task *task = task_create(spec->create, 7, spec->step);
        struct task_work *work = task->work;

        task->parent = parent;
        work->flags = spec->flags;
        work->pos = parent->work->pos;
        njAddVector(&work->pos, &spec->pos);
        work->ang.x = parent->work->ang.x + spec->ang.x;
        work->ang.y = parent->work->ang.y + spec->ang.y;
        work->ang.z = parent->work->ang.z + spec->ang.z;
        work->vars.l[0] = spec->var;
    }
    return &children[first].task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, ROOT);
    say("orphans;");
}

void task_destroy(struct task *task)
{
    (void)task;
    CHECK(FALSE);
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, ROOT);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaves;
}

int present_drawing(const struct task *task)
{
    CHECK(task != NULL);
    return redraws;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    say("sound %d;", se);
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_FLOAT(x, hero.pos.x);
    CHECK_FLOAT(y, hero.pos.y);
    CHECK_FLOAT(z, hero.pos.z);
    say("sound %d at %d;", se, volume);
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK(id != 0);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    CHECK(x == x && y == y && z == z);
    say("loop %d;", se);
    return 0;
}

void ring_scatter(Float x, Float y, Float z, int count)
{
    CHECK_FLOAT(x, CHILD(PLATFORM_CHILD)->pos.x);
    CHECK_FLOAT(y, CHILD(PLATFORM_CHILD)->pos.y);
    CHECK_FLOAT(z, CHILD(PLATFORM_CHILD)->pos.z);
    say("rings %d;", count);
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 3);
    CHECK_INT(freq, 7);
    CHECK_INT(time, 0);
    say("shake;");
}

struct task *twinkle_reflect(struct task *task)
{
    CHECK(task != NULL);
    say("mirrored;");
    return NULL;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK(work != NULL);
    CHECK_FLOAT(scale, 2.0F);
    return floor_level;
}

Bool ground_find_sides(struct sides_query *result)
{
    asked = result->pos;
    memcpy(result->sides, walls.sides, sizeof walls.sides);
    return TRUE;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_attr_save(void)
{
    say("save;");
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT(and_attr, 0);
    CHECK_INT(or_attr, NJD_FLAG_USE_ALPHA);
}

void draw_attr_restore(void)
{
    say("restore;");
}

static void note(const void *what)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 ahead = {1.0F, 0.0F, 0.0F};
    struct draw *draw;

    if (drawn++ >= DRAWS) {
        return; /* a long run only counts */
    }
    draw = &draws[drawn - 1];
    draw->what = what;
    njCalcPoint(NULL, &origin, &draw->at);
    njCalcPoint(NULL, &ahead, &draw->ahead);
}

void draw_tree(NJS_OBJECT *object)
{
    note(object);
}

void draw_model(NJS_MODEL *model)
{
    int i;

    note(model);
    if (model == &plate_model) {
        for (i = 0; i < TEXTURED; i++) {
            seen[i] = plate[platform_textured[i]].attr_texId;
        }
        seen[TEXTURED] = turner[1].attr_texId;
        for (i = 0; i < 13; i++) {
            seen_v[i] = uvs[i][2].tex.v;
        }
    }
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void (*step)(struct task *task))
{
    int i;

    children_begin();
    memset(&hero, 0, sizeof hero);
    memset(&toucher, 0, sizeof toucher);
    memset(plate, 0, sizeof plate);
    memset(turner, 0, sizeof turner);
    memset(uvs, 0, sizeof uvs);
    memset(seen, 0, sizeof seen);
    njInitMatrix(stack, 16, 0);
    fight_log[0] = 0;
    drawn = 0;
    editing = leaves = redraws = FALSE;
    edit_mode = 0;
    frame_step = 0;
    frame_redrawing = FALSE;
    floor_level = 0.0F;
    stage = STAGE_ACT(STAGE_TWINKLE, 1);
    character = CHARACTER_BIG;
    player_work[0] = &hero;
    hero.pos.z = 500.0F;
    roll_all(0.5F);
    for (i = 0; i < 13; i++) {
        sets[i].vertuv = uvs[i];
    }
    for (i = 0; i < SIDES; i++) {
        walls.sides[i].level =
            i == SIDE_MINUS_X || i == SIDE_BELOW || i == SIDE_MINUS_Z
                ? -GROUND_FAR
                : GROUND_FAR;
    }
    plate_model.mats = plate;
    plate_model.meshsets = sets;
    turner_model.mats = turner;
    turner_object.model = &turner_model;
    turner_object.pos[1] = 7.0F;
    bowling_platform_object.model = &plate_model;
    bowling_platform_object.child = &turner_object;
    task_create(TASK_WORK, 1, step);
}

/* a lane whose children have taken their first step */
static void begin_lane(void)
{
    begin(bowling_step);
    ROOT->step(ROOT);
    CHECK_INT(made, 13);
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, LANE_WAIT);
    CHECK_LOG("");
}

/* a ball that waits at the start */
static void begin_ball(void)
{
    begin(bowling_ball_step);
    ROOT->step(ROOT);
    CHECK_INT(made, 3);
    ROOT->step(ROOT);
    fight_log[0] = 0;
    drawn = 0;
}

static void touch(int child, int kind)
{
    toucher.kind = (Uint8)kind;
    CHILD(child)->collision->flags |= COLLISION_HIT;
    CHILD(child)->collision->hit = &toucher;
}

/* ---- the lane ----------------------------------------------------------- */

TEST(the_lane_sets_ten_pins_in_rows)
{
    static const struct {
        Float x, z;
    } spots[10] = {{0, 0},    {-6, -10},  {6, -10},  {-12, -20}, {0, -20},
                   {12, -20}, {-18, -30}, {-6, -30}, {6, -30},   {18, -30}};
    int i;

    begin_lane();
    CHECK_PTR(ROOT->destructor, parent_destroy);
    for (i = 0; i < 10; i++) {
        CHECK_PTR(children[i + 1].task.step, pin_step);
        CHECK_FLOAT(CHILD(i + 1)->pos.x, spots[i].x);
        CHECK_FLOAT(CHILD(i + 1)->pos.z, spots[i].z);
        CHECK_INT(CHILD(i + 1)->mode, PIN_STANDING);
        CHECK_INT(TASK_TIMER(CHILD(i + 1)), 1 << i);
        CHECK_INT(CHILD(i + 1)->flags, 0);
        CHECK_FLOAT(children[i + 1].collision.radius, 20.0F);
        CHECK_PTR(children[i + 1].task.draw, pin_draw);
    }
    CHECK_PTR(children[GATE_CHILD].task.step, gate_step);
    CHECK_FLOAT(CHILD(GATE_CHILD)->pos.z, -110.0F);
    CHECK_PTR(children[PLATFORM_CHILD].task.step, platform_step);
    CHECK_FLOAT(CHILD(PLATFORM_CHILD)->pos.z, -200.0F);
    ROOT->destructor(ROOT);
    CHECK_LOG("orphans;");
}

TEST(standing_on_the_lane_starts_it)
{
    static const struct {
        Float x, y, z;
        int turn, flags;
        Bool starts;
    } cases[] = {
        {0.0F, 1.0F, 50.0F, 0, PLAYER_ON_LAND, TRUE},
        {0.0F, 1.0F, 50.0F, 0, PLAYER_ON_TASK, FALSE},
        {52.5F, 1.0F, 50.0F, 0, PLAYER_ON_LAND, TRUE},
        {53.5F, 1.0F, 50.0F, 0, PLAYER_ON_LAND, FALSE},
        {-53.5F, 1.0F, 50.0F, 0, PLAYER_ON_LAND, FALSE},
        {0.0F, 10.5F, 50.0F, 0, PLAYER_ON_LAND, TRUE},
        {0.0F, 11.5F, 50.0F, 0, PLAYER_ON_LAND, FALSE},
        {0.0F, -8.5F, 50.0F, 0, PLAYER_ON_LAND, TRUE},
        {0.0F, -9.5F, 50.0F, 0, PLAYER_ON_LAND, FALSE},
        {0.0F, 1.0F, 99.5F, 0, PLAYER_ON_LAND, TRUE},
        {0.0F, 1.0F, 100.5F, 0, PLAYER_ON_LAND, FALSE},
        {0.0F, 1.0F, -29.5F, 0, PLAYER_ON_LAND, TRUE},
        {0.0F, 1.0F, -30.5F, 0, PLAYER_ON_LAND, FALSE},
        /* turned a quarter, the lane runs along x */
        {90.0F, 1.0F, 0.0F, 0x4000, PLAYER_ON_LAND, TRUE},
        {-90.0F, 1.0F, 0.0F, 0x4000, PLAYER_ON_LAND, FALSE},
    };
    int i;

    for (i = 0; i < 15; i++) {
        begin_lane();
        BODY->pos.x = 1000.0F;
        BODY->pos.y = 30.0F;
        BODY->pos.z = -70.0F;
        BODY->ang.y = cases[i].turn;
        hero.pos.x = 1000.0F + cases[i].x;
        hero.pos.y = 30.0F + cases[i].y;
        hero.pos.z = -70.0F + cases[i].z;
        hero.flags = (Sint16)cases[i].flags;
        ROOT->step(ROOT);
        CHECK_INT(BODY->mode, cases[i].starts ? LANE_ACTIVE : LANE_WAIT);
    }
}

TEST(the_lane_stays_active_for_122_steps)
{
    int i;

    begin_lane();
    BODY->mode = LANE_ACTIVE;
    for (i = 0; i < 121; i++) {
        ROOT->step(ROOT);
    }
    CHECK_INT(BODY->mode, LANE_ACTIVE);
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, LANE_CLEAR);
    /* without a pin down there is no sound, and the pins sink in turn */
    CHECK(strstr(fight_log, "sound") == NULL);
    CHECK_INT(CHILD(1)->mode, PIN_SINKING);
}

TEST(a_pin_down_clears_the_lane_from_either_mode)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin_lane();
        BODY->mode = i ? LANE_ACTIVE : LANE_WAIT;
        BODY->flags = PIN(8);
        ROOT->step(ROOT);
        CHECK_INT(BODY->mode, LANE_CLEAR);
        CHECK(strncmp(fight_log, "sound 70;", 9) == 0);
    }
    begin_lane();
    edit_mode = 1;
    BODY->flags = PIN(8);
    hero.pos.z = 0.0F;
    hero.pos.y = 1.0F;
    hero.flags = PLAYER_ON_LAND;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, LANE_WAIT); /* nothing starts in the edit mode */
}

TEST(an_idle_lane_steps_nothing)
{
    begin_lane();
    BODY->mode = LANE_IDLE;
    registered = 0;
    ROOT->step(ROOT);
    CHECK_INT(registered, 0);
}

TEST(the_editor_draws_the_lanes_corners)
{
    begin(bowling_step);
    editing = TRUE;
    BODY->pos.x = 100.0F;
    BODY->ang.y = 0x8000;
    ROOT->step(ROOT);
    CHECK_INT(made, 1);
    CHECK_INT(drawn, 3);
    CHECK_PTR(draws[0].what, &bowling_pin_object);
    CHECK_NEAR(draws[0].at.x, 100.0F, 1e-3F);
    CHECK_NEAR(draws[1].at.x, 82.0F, 1e-2F);
    CHECK_NEAR(draws[1].at.z, 30.0F, 1e-2F);
    CHECK_NEAR(draws[2].at.x, 118.0F, 1e-2F);
    CHECK_NEAR(draws[2].at.z, 30.0F, 1e-2F);
}

/* ---- the pins ----------------------------------------------------------- */

TEST(each_pin_takes_down_those_behind_it)
{
    static const int falls[10] = {
        ALL_PINS,
        PIN(2) | PIN(4) | PIN(5) | PIN(7) | PIN(8) | PIN(9),
        PIN(3) | PIN(5) | PIN(6) | PIN(8) | PIN(9) | PIN(10),
        PIN(4) | PIN(7) | PIN(8),
        PIN(5) | PIN(8) | PIN(9),
        PIN(6) | PIN(9) | PIN(10),
        PIN(7),
        PIN(8),
        PIN(9),
        PIN(10),
    };
    int i, n;

    for (n = 1; n <= 10; n++) {
        begin_lane();
        touch(n, COLLISION_PLAYER);
        ROOT->step(ROOT);
        CHECK_INT(BODY->flags, falls[n - 1]);
        for (i = 1; i <= 10; i++) {
            CHECK_INT(CHILD(i)->mode,
                      falls[n - 1] & PIN(i) ? PIN_FLYING : PIN_STANDING);
        }
        /* the lane sees them on its next step, and the rest sink */
        fight_log[0] = 0;
        ROOT->step(ROOT);
        CHECK_INT(BODY->mode, LANE_CLEAR);
        ROOT->step(ROOT);
        for (i = 1; i <= 10; i++) {
            CHECK_INT(CHILD(i)->mode,
                      falls[n - 1] & PIN(i) ? PIN_FLYING : PIN_SINKING);
        }
    }
}

TEST(damage_knocks_a_pin_down_too)
{
    begin_lane();
    CHILD(7)->flags |= COLLISION_DAMAGED;
    ROOT->step(ROOT);
    CHECK_INT(BODY->flags, PIN(7));
    CHECK_LOG("shake;");
}

TEST(a_pin_flies_away_from_player_0)
{
    struct task_work *pin = CHILD(10);

    begin_lane();
    hero.pos.x = 10.0F;
    hero.pos.z = 34.0F;
    roll_all(0.5F);
    touch(10, COLLISION_ATTACK);
    ROOT->step(ROOT);
    CHECK_LOG("shake;");
    CHECK_FLOAT(pin->scl.x, 1.0F);
    CHECK_NEAR(pin->scl.y, 2.7F, 1e-3F);
    CHECK_FLOAT(pin->scl.z, -8.0F);
    CHECK_INT(pin->ang.x, 0x8000);
    CHECK_INT(pin->ang.y, 0x8000);
    CHECK_INT(pin->ang.z, 0x8000);
    ROOT->step(ROOT);
    CHECK_NEAR(pin->scl.x, 0.95F, 1e-4F);
    CHECK_NEAR(pin->scl.y, 2.65F, 1e-3F);
    CHECK_NEAR(pin->scl.z, -7.6F, 1e-4F);
    CHECK_NEAR(pin->pos.x, 18.95F, 1e-3F);
    CHECK_NEAR(pin->pos.y, 2.65F, 1e-3F);
    CHECK_NEAR(pin->pos.z, -37.6F, 1e-3F);
    CHECK_INT(pin->ang.x, 0x9000);
    CHECK_INT(pin->ang.y, 0x8500);
    CHECK_INT(pin->ang.z, 0x8500);
    leaves = TRUE;
    ROOT->step(ROOT);
    CHECK_INT(pin->ang.x, 0x9000);
}

TEST(a_pins_start_upward_is_random)
{
    begin_lane();
    roll_all(0.0F);
    touch(10, COLLISION_ATTACK);
    ROOT->step(ROOT);
    CHECK_NEAR(CHILD(10)->scl.y, 1.2F, 1e-3F);
    CHECK_INT(CHILD(10)->ang.x, 0);
}

TEST(a_sinking_pin_fades)
{
    begin_lane();
    CHILD(1)->mode = PIN_SINKING;
    drawn = 0;
    children[1].task.step(&children[1].task);
    CHECK_FLOAT(CHILD(1)->pos.y, -1.0F);
    CHECK_INT(drawn, 1);
    CHECK_LOG("save;restore;");
    leaves = TRUE;
    children[1].task.step(&children[1].task);
    CHECK_FLOAT(CHILD(1)->pos.y, -1.0F);
    CHECK_LOG("");
    CHILD(1)->mode = PIN_IDLE;
    children[1].task.step(&children[1].task);
    CHECK_INT(drawn, 1);
    /* the second picture fades it in the draw itself */
    CHILD(1)->mode = PIN_SINKING;
    frame_redrawing = TRUE;
    pin_draw(&children[1].task);
    CHECK_LOG("save;restore;");
    CHECK_INT(drawn, 2);
    CHILD(1)->mode = PIN_STANDING;
    pin_draw(&children[1].task);
    CHECK_LOG("");
}

TEST(only_a_flying_pin_draws_tilted)
{
    begin_lane();
    CHILD(1)->pos.x = 5.0F;
    CHILD(1)->ang.z = 0x4000;
    drawn = 0;
    pin_draw(&children[1].task);
    CHECK_PTR(draws[0].what, &bowling_pin_object);
    CHECK_FLOAT(draws[0].at.x, 5.0F);
    CHECK_NEAR(draws[0].ahead.x, 6.0F, 1e-4F);
    CHILD(1)->mode = PIN_FLYING;
    pin_draw(&children[1].task);
    CHECK_NEAR(draws[1].ahead.x, 5.0F, 1e-4F);
    CHECK_NEAR(draws[1].ahead.y, 1.0F, 1e-4F);
    frame_step = 1;
    pin_draw(&children[1].task);
    CHECK_INT(drawn, 2);
}

/* ---- the gate ----------------------------------------------------------- */

TEST(the_gate_rises_after_a_delay)
{
    struct task *task = &children[GATE_CHILD].task;
    struct task_work *gate = CHILD(GATE_CHILD);
    int i;

    begin_lane();
    CHECK_INT(gate->mode, GATE_WAIT);
    CHECK_FLOAT(children[GATE_CHILD].collision.radius, 90.0F);
    task->step(task);
    CHECK_INT(gate->mode, GATE_WAIT);
    BODY->mode = LANE_ACTIVE;
    task->step(task);
    CHECK_INT(gate->mode, GATE_DELAY);
    for (i = 0; i < 121; i++) {
        task->step(task);
    }
    CHECK_INT(gate->mode, GATE_DELAY);
    task->step(task);
    CHECK_INT(gate->mode, GATE_RISE);
    CHECK_LOG("");
    CHECK_FLOAT(gate->pos.y, 0.0F);
    task->step(task);
    CHECK_LOG("loop 88;");
    for (i = 1; i < 180; i++) {
        task->step(task);
    }
    CHECK_INT(gate->mode, GATE_RISE);
    CHECK_NEAR(gate->pos.y, 85.0F, 0.01F);
    fight_log[0] = 0;
    registered = drawn = 0;
    task->step(task);
    CHECK_INT(gate->mode, GATE_OPEN);
    CHECK_LOG("");
    CHECK_INT(registered, 1);
    CHECK_INT(drawn, 1);
    task->step(task);
    CHECK_INT(registered, 1); /* an open gate is gone */
    CHECK_INT(drawn, 1);
}

TEST(a_gate_stands_only_in_act_1_and_the_balls_not_for_sonic)
{
    static const struct {
        int act, character, flags;
        Bool dies;
    } cases[] = {{1, CHARACTER_BIG, BALL_GATE, FALSE},
                 {1, CHARACTER_SONIC, BALL_GATE, TRUE},
                 {1, CHARACTER_SONIC, 0, FALSE},
                 {2, CHARACTER_BIG, 0, TRUE},
                 {0, CHARACTER_BIG, BALL_GATE, TRUE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_lane();
        stage = STAGE_ACT(STAGE_TWINKLE, cases[i].act);
        character = cases[i].character;
        CHILD(GATE_CHILD)->flags = (Sint16)cases[i].flags;
        drawn = 0;
        gate_step(&children[GATE_CHILD].task);
        CHECK_INT(killed, cases[i].dies);
        CHECK_INT(drawn, 1); /* its last step runs on */
    }
}

TEST(a_gate_draws_in_place_and_in_the_edit_mode)
{
    NJS_MODEL model;

    begin(bowling_step);
    ROOT->step(ROOT);
    bowling_gate_object.model = &model;
    edit_mode = 1;
    gate_step(&children[GATE_CHILD].task);
    CHECK_INT(CHILD(GATE_CHILD)->mode, GATE_INIT);
    CHECK_INT(drawn, 1);
    CHECK_PTR(draws[0].what, &model);
    CHECK_NEAR(draws[0].at.z, -110.0F, 1e-3F);
    CHECK_NEAR(draws[0].ahead.x, -1.0F, 1e-3F);
    frame_step = 1;
    gate_step(&children[GATE_CHILD].task);
    CHECK_INT(drawn, 1);
}

/* ---- the platform ------------------------------------------------------- */

#define PLATFORM (&children[PLATFORM_CHILD].task)

/* step the platform into PLATFORM_REWARD, with pins down */
static void reward(int pins)
{
    int i;

    begin_lane();
    BODY->flags = (Sint16)pins;
    BODY->mode = LANE_ACTIVE;
    PLATFORM->step(PLATFORM);
    CHECK_INT(CHILD(PLATFORM_CHILD)->mode, PLATFORM_SPIN);
    for (i = 0; i < 89; i++) {
        PLATFORM->step(PLATFORM);
    }
    CHECK_INT(CHILD(PLATFORM_CHILD)->mode, PLATFORM_SPIN);
    PLATFORM->step(PLATFORM);
    CHECK_INT(CHILD(PLATFORM_CHILD)->mode, PLATFORM_REWARD);
    CHECK_INT(VARS(CHILD(PLATFORM_CHILD))->turn, 90 * 0x100);
}

TEST(the_foremost_row_down_sets_the_rounds)
{
    static const struct {
        int pins, rounds;
    } cases[] = {{ALL_PINS, 6},         {PIN(1), 6},  {PIN(2), 4},
                 {PIN(3) | PIN(10), 4}, {PIN(4), 2},  {PIN(6) | PIN(7), 2},
                 {PIN(7), 1},           {PIN(10), 1}, {0, 0}};
    int i;

    for (i = 0; i < 9; i++) {
        reward(cases[i].pins);
        CHECK_INT(CHILD(PLATFORM_CHILD)->submode, cases[i].rounds);
        CHECK_LOG(cases[i].rounds == 6 ? "sound 66 at 96;" : "");
    }
}

TEST(each_round_of_rings_takes_62_steps)
{
    static const int marks[6] = {5, 4, 3, 1, 2, 0};
    int i, k, rounds;

    reward(PIN(1));
    fight_log[0] = 0;
    /* the marks go out from material 2 on: 2, 7, 5, 8, 10 and 13 */
    for (rounds = 6; rounds >= 0; rounds--) {
        for (i = 0; i < 61; i++) {
            PLATFORM->step(PLATFORM);
            CHECK_LOG("loop 71;");
            CHECK_INT(CHILD(PLATFORM_CHILD)->submode, rounds);
            for (k = 0; k < 6; k++) {
                CHECK_INT(seen[marks[k]],
                          k < rounds ? ROUND_TEXTURE : NO_ROUND_TEXTURE);
            }
            /* a flash for the first half of each round. its count rises
             * before the draw */
            CHECK_INT(seen[6], i < 30 ? FLASH_TEXTURE : PLAIN_TEXTURE);
            CHECK_INT(seen[7], i < 30 ? FLASH_TEXTURE : PLAIN_TEXTURE);
            CHECK_INT(plate[3].attr_texId, PLAIN_TEXTURE);
            CHECK_INT(turner[1].attr_texId, PLAIN_TEXTURE);
        }
        PLATFORM->step(PLATFORM);
        CHECK_LOG(rounds ? "rings 8;loop 71;" : "loop 71;");
    }
    CHECK_INT(CHILD(PLATFORM_CHILD)->mode, PLATFORM_DONE);
    PLATFORM->step(PLATFORM);
    CHECK_LOG("");
}

TEST(a_finished_platform_goes_on_flashing)
{
    int i;

    reward(0);
    CHILD(PLATFORM_CHILD)->mode = PLATFORM_DONE;
    for (i = 0; i < 124; i++) {
        PLATFORM->step(PLATFORM);
        CHECK_INT(seen[6],
                  i % 62 < 30 || i % 62 == 61 ? FLASH_TEXTURE : PLAIN_TEXTURE);
        CHECK_INT(plate[3].attr_texId, PLAIN_TEXTURE);
    }
    CHECK_INT(VARS(CHILD(PLATFORM_CHILD))->turn, (90 + 124) * 0x100);
}

TEST(the_platforms_lights_scroll_for_the_draw_alone)
{
    static const int scrolls[13] = {1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 1};
    int i, k, v;

    reward(0);
    for (i = 1; i <= 33; i++) {
        PLATFORM->step(PLATFORM);
        v = i * 8 % 256;
        for (k = 0; k < 13; k++) {
            CHECK_INT(seen_v[k], scrolls[k] ? v : 0);
            CHECK_INT(uvs[k][0].tex.v, 0);
            CHECK_INT(uvs[k][1].tex.v, 0);
            CHECK_INT(uvs[k][2].tex.v, 0);
        }
    }
}

TEST(the_second_picture_dresses_the_platform_and_undresses_it)
{
    struct task_work *work;
    int i;

    reward(PIN(4));
    work = CHILD(PLATFORM_CHILD);
    PLATFORM->step(PLATFORM);
    for (i = 0; i < 14; i++) {
        plate[i].attr_texId = 200 + i;
    }
    turner[1].attr_texId = 300;
    frame_redrawing = TRUE;
    platform_draw(PLATFORM);
    CHECK_INT(seen[5], ROUND_TEXTURE);
    CHECK_INT(seen[4], ROUND_TEXTURE);
    CHECK_INT(seen[3], NO_ROUND_TEXTURE);
    CHECK_INT(seen[6], FLASH_TEXTURE);
    CHECK_INT(seen_v[4], 8);
    work->mode = PLATFORM_DONE;
    platform_draw(PLATFORM);
    CHECK_INT(seen_v[4], 0);
    CHECK_INT(seen[5], ROUND_TEXTURE);
    for (i = 0; i < 14; i++) {
        CHECK_INT(plate[i].attr_texId, 200 + i);
    }
    CHECK_INT(turner[1].attr_texId, 300);
    CHECK_INT(uvs[4][0].tex.v, 0);
    /* a spinning one draws the marks as they are */
    work->mode = PLATFORM_SPIN;
    platform_draw(PLATFORM);
    CHECK_INT(seen[5], 213);
}

TEST(the_platforms_child_turns_on_it)
{
    begin(bowling_step);
    ROOT->step(ROOT);
    edit_mode = 1;
    bowling_platform_object.pos[0] = 3.0F;
    VARS(CHILD(PLATFORM_CHILD))->turn = 0x8000;
    PLATFORM->step(PLATFORM);
    bowling_platform_object.pos[0] = 0.0F;
    CHECK_INT(CHILD(PLATFORM_CHILD)->mode, PLATFORM_INIT);
    CHECK_INT(drawn, 2);
    CHECK_PTR(draws[0].what, &plate_model);
    CHECK_FLOAT(draws[0].at.x, 3.0F);
    CHECK_FLOAT(draws[0].at.y, 0.5F);
    CHECK_FLOAT(draws[0].at.z, -200.0F);
    CHECK_PTR(draws[1].what, &turner_model);
    CHECK_FLOAT(draws[1].at.x, 0.0F);
    CHECK_FLOAT(draws[1].at.y, 7.5F);
    CHECK_NEAR(draws[1].ahead.x, -1.0F, 1e-3F);
    frame_step = 1;
    PLATFORM->step(PLATFORM);
    CHECK_INT(drawn, 2);
}

/* ---- the ball ----------------------------------------------------------- */

#define BALL (&children[1].task)
#define BALL_BODY CHILD(1)

/* a ball rolling along +x */
static void begin_roll(void)
{
    begin_ball();
    BALL_BODY->mode = BALL_ROLLING;
    BALL_BODY->ang.x = 0x4000;
}

TEST(the_ball_waits_for_a_player)
{
    begin_ball();
    CHECK_INT(BODY->mode, BALL_WAIT);
    CHECK_INT(BALL_BODY->mode, BALL_WAIT);
    CHECK_FLOAT(BALL_BODY->pos.y, 6.0F);
    CHECK_FLOAT(VARS(BALL_BODY)->speed, 1.0F);
    CHECK_FLOAT(BALL_BODY->scl.y, -0.5F);
    CHECK_INT(children[1].collision.kind, COLLISION_ATTACK);
    CHECK_FLOAT(children[1].collision.radius, 9.0F);
    touch(1, COLLISION_ATTACK);
    ROOT->step(ROOT);
    CHECK_INT(BALL_BODY->mode, BALL_WAIT);
    CHECK_INT(BODY->mode, BALL_WAIT);
    hero.pos.x = -10.0F;
    hero.pos.z = 0.0F;
    touch(1, COLLISION_PLAYER);
    ROOT->step(ROOT);
    CHECK_INT(BALL_BODY->mode, BALL_ROLLING);
    CHECK_INT(BODY->mode, BALL_ROLLING);
    CHECK_NEAR(BALL_BODY->ang.x, 0x4000, 1.0F); /* away from player 0 */
    CHECK_INT(BALL_BODY->ang.y, BALL_BODY->ang.x + 0x4000);
    CHECK(children[1].shapes[0].flags & SHAPE_OFF);
    CHECK_INT(children[1].shapes[1].levels & SHAPE_ATTACK, 3);
    CHECK_INT(children[1].shapes[1].levels & ~SHAPE_ATTACK,
              ball_shapes[1].levels & ~SHAPE_ATTACK);
}

TEST(the_ball_reflects_in_act_2_alone)
{
    int act;

    for (act = 0; act < 3; act++) {
        begin(bowling_ball_step);
        stage = STAGE_ACT(STAGE_TWINKLE, act);
        ROOT->step(ROOT);
        ROOT->step(ROOT);
        CHECK_LOG(act == 2 ? "mirrored;" : "");
        CHECK_INT(killed, act != 1); /* the gate's */
    }
}

TEST(the_balls_gate_opens_as_it_rolls)
{
    begin_ball();
    ROOT->step(ROOT);
    CHECK_INT(CHILD(2)->mode, GATE_WAIT);
    BODY->mode = BALL_ROLLING;
    ROOT->step(ROOT);
    CHECK_INT(CHILD(2)->mode, GATE_DELAY);
}

TEST(a_rolling_ball_goes_its_way)
{
    begin_roll();
    floor_level = -100.0F;
    registered = 0;
    BALL->step(BALL);
    CHECK_LOG("loop 83;");
    CHECK_NEAR(BALL_BODY->pos.x, 1.0F, 1e-4F);
    CHECK_NEAR(asked.x, 1.0F, 1e-4F);
    CHECK_NEAR(BALL_BODY->pos.z, 0.0F, 1e-4F);
    CHECK_NEAR(BALL_BODY->ang.x, 0x4000, 1.0F);
    CHECK_INT(BALL_BODY->ang.y, BALL_BODY->ang.x + 0x4000);
    CHECK_INT(BALL_BODY->ang.z, 1738);
    CHECK_FLOAT(BALL_BODY->pos.y, 5.0F);
    CHECK_FLOAT(VARS(BALL_BODY)->speed, 1.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(drawn, 1);
    leaves = TRUE;
    BALL->step(BALL);
    CHECK_NEAR(BALL_BODY->pos.x, 1.0F, 1e-4F);
}

TEST(the_ball_falls_to_rest_on_the_floor)
{
    begin_roll();
    BALL_BODY->pos.y = 8.0F;
    ball_fall(BALL);
    CHECK_FLOAT(BALL_BODY->pos.y, 7.0F);
    CHECK_FLOAT(BALL_BODY->scl.y, -1.0F);
    ball_fall(BALL);
    CHECK_FLOAT(BALL_BODY->pos.y, 6.0F); /* held at the floor plus 6 */
    CHECK_FLOAT(BALL_BODY->scl.y, -0.5F);
    floor_level = 20.0F;
    ball_fall(BALL);
    CHECK_FLOAT(BALL_BODY->pos.y, 26.0F);
}

TEST(each_wall_stops_the_ball_and_takes_a_tenth)
{
    static const struct {
        int side;
        Float level;
        int heading;
        Float x, z;
    } cases[] = {{SIDE_PLUS_X, 6.5F, 0x4000, 0.5F, 0.0F},
                 {SIDE_MINUS_X, -6.5F, 0xc000, -0.5F, 0.0F},
                 {SIDE_PLUS_Z, 6.5F, 0, 0.0F, 0.5F},
                 {SIDE_MINUS_Z, -6.5F, 0x8000, 0.0F, -0.5F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_roll();
        BALL_BODY->ang.x = cases[i].heading;
        walls.sides[cases[i].side].level = cases[i].level;
        ball_roll(BALL);
        CHECK_NEAR(BALL_BODY->pos.x, cases[i].x, 1e-3F);
        CHECK_NEAR(BALL_BODY->pos.z, cases[i].z, 1e-3F);
        CHECK_NEAR(VARS(BALL_BODY)->speed, 0.9F, 1e-5F);
        CHECK_INT(BALL_BODY->ang.z, 1564); /* rolled by what is left */
    }
}

TEST(the_ball_slides_along_a_wall)
{
    begin_roll();
    BALL_BODY->ang.x = 0x2000;
    walls.sides[SIDE_PLUS_X].level = 6.0F; /* flush with it */
    ball_roll(BALL);
    CHECK_FLOAT(BALL_BODY->pos.x, 0.0F);
    CHECK_NEAR(BALL_BODY->pos.z, 0.7071F, 1e-3F);
    CHECK_INT(BALL_BODY->ang.x, 0); /* along the wall now */
}

TEST(a_ball_held_in_place_turns_at_random)
{
    static const struct {
        Float share;
        int turn;
    } cases[] = {{0.5F, 0}, {0.0F, -165660}, {0.75F, 82830}};
    int i;

    for (i = 0; i < 3; i++) {
        begin_roll();
        VARS(BALL_BODY)->speed = 1.0F;
        BALL_BODY->ang.x = 0x2000;
        walls.sides[SIDE_PLUS_X].level = 6.0F;
        walls.sides[SIDE_PLUS_Z].level = 6.0F;
        roll_all(cases[i].share);
        ball_roll(BALL);
        CHECK_NEAR(BALL_BODY->ang.x, 0x2000 + cases[i].turn, 1.0F);
        CHECK_NEAR(VARS(BALL_BODY)->speed, 0.81F, 1e-5F);
    }
}

TEST(a_slow_ball_sinks)
{
    begin_roll();
    VARS(BALL_BODY)->speed = 0.1F;
    ball_roll(BALL);
    CHECK_INT(BALL_BODY->mode, BALL_ROLLING);
    VARS(BALL_BODY)->speed = 0.099F;
    ball_roll(BALL);
    CHECK_INT(BALL_BODY->mode, BALL_SINKING);
    fight_log[0] = 0;
    BALL_BODY->pos.y = 6.0F;
    BALL->step(BALL);
    CHECK_FLOAT(BALL_BODY->pos.y, 5.5F);
    CHECK_LOG("save;restore;");
    leaves = TRUE;
    BALL->step(BALL);
    CHECK_FLOAT(BALL_BODY->pos.y, 5.5F);
    CHECK_LOG("");
}

TEST(another_attack_would_sink_the_ball)
{
    begin_roll();
    touch(1, COLLISION_PLAYER);
    BALL->step(BALL);
    CHECK_INT(BALL_BODY->mode, BALL_ROLLING);
    touch(1, COLLISION_ATTACK);
    BALL->step(BALL);
    CHECK_INT(BALL_BODY->mode, BALL_SINKING);
    CHECK_INT(BODY->mode, BALL_SINKING);
}

TEST(the_ball_draws_rolled_and_fades_in_the_second_picture)
{
    begin_ball();
    BALL_BODY->pos.x = 4.0F;
    BALL_BODY->ang.y = 0x4000;
    BALL_BODY->ang.z = 0x4000;
    ball_draw(BALL);
    CHECK_PTR(draws[0].what, &bowling_ball_object);
    CHECK_FLOAT(draws[0].at.x, 4.0F);
    CHECK_NEAR(draws[0].ahead.y, 7.0F, 1e-4F); /* rolled, then turned */
    BALL_BODY->mode = BALL_SINKING;
    ball_draw(BALL);
    CHECK_LOG("");
    redraws = TRUE;
    ball_draw(BALL);
    CHECK_LOG("save;restore;");
    frame_step = 1;
    drawn = 0;
    ball_draw(BALL);
    CHECK_INT(drawn, 0);
}

TEST(in_the_edit_mode_the_ball_only_draws)
{
    begin(bowling_ball_step);
    ROOT->step(ROOT);
    edit_mode = 1;
    ROOT->step(ROOT);
    CHECK_INT(BALL_BODY->mode, BALL_INIT);
    CHECK_INT(drawn, 2);
    CHECK_PTR(draws[0].what, &bowling_ball_object);
}

TEST(the_editor_draws_the_ball_and_in_act_1_its_gate)
{
    int act;

    for (act = 1; act < 3; act++) {
        begin(bowling_ball_step);
        editing = TRUE;
        stage = STAGE_ACT(STAGE_TWINKLE, act);
        BODY->pos.x = 50.0F;
        ROOT->step(ROOT);
        CHECK_INT(made, 1);
        CHECK_INT(drawn, act == 1 ? 2 : 1);
        CHECK_PTR(draws[0].what, &bowling_ball_object);
        CHECK_FLOAT(draws[0].at.x, 50.0F);
        CHECK_FLOAT(draws[0].at.y, 6.0F);
    }
}
