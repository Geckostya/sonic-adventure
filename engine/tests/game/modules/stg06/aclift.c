/* modules/stg06/aclift.c: Sky Deck's aircraft lift: its doors, its platform
 * and its lamp, the aircraft from its ignition to its attack or its climb,
 * its hits, and its missiles from the wing to the blast */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "stg06/aclift.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

static char fight_log[4096];
static NJS_MATRIX stack[16];
static struct task_work hero;
static struct player hero_state;
static struct collision_work hitter;
static struct collision_shape hitter_shapes[4];
static struct lockon_target targets[CHILDREN];
static NJS_MATERIAL lamp_paint[9];
static NJS_MODEL lamp_model;
static Bool leaves, unseen, quiet;
static int turn_off;
static NJS_VECTOR flung;
static Angle flung_ang;

#define DRAWS 16
static struct draw {
    NJS_OBJECT *what;
    NJS_POINT3 at, ahead;
} draws[DRAWS];
static int drawn;
static Uint32 lamp_seen;
static struct dust_params puffs[8], flames[8];
static int puffed, flamed, sprites, explosions;
static NJS_POINT3 sprite_at[2], exploded;
static Float exploded_scale, last_alpha;

#define ROOT (&children[0].task)
#define BODY CHILD(0)
#define R(i) (&targets[i])
#define RECORD R(0)

static void say(const char *format, ...)
{
    size_t used = strlen(fight_log);
    va_list list;

    if (quiet) {
        return;
    }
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

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    if (task != NULL) {
        task->parent = parent;
        task->next = parent->child;
        parent->child = task;
        task->motion = NULL;
    }
    return task;
}

void task_step_children(struct task *task)
{
    struct task *child;

    for (child = task->child; child != NULL; child = child->next) {
        if (child->step != task_destroy) {
            child->step(child);
        }
    }
    say("children;");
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

void missile_spot_step(struct task *task)
{
    CHECK(task != NULL);
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

Angle angle_distance(Angle from, Angle to)
{
    return abs((Sint16)(to - from));
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK(task != NULL);
    CHECK_FLOAT(range, 4000000.0F);
    return leaves;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    struct lockon_target *record = &targets[(struct child *)task - children];

    CHECK_PTR(task->work, work);
    memset(record, 0, sizeof *record);
    task->motion = (struct task_motion *)record;
    return record;
}

#define OF_ENEMY(name, short)                                                  \
    void name(struct task_work *work, struct lockon_target *record)            \
    {                                                                          \
        CHECK(work != NULL);                                                   \
        CHECK(record >= targets && record < targets + CHILDREN);               \
        say(short ";");                                                        \
    }

OF_ENEMY(enemy_collide, "collide")
OF_ENEMY(enemy_set_home, "home")
OF_ENEMY(enemy_save_pos, "keep")

void enemy_spring_scale(struct task_work *work, struct lockon_target *record)
{
    CHECK(record != NULL);
    work->scl.x += 5.0F; /* the draw uses the scale from before */
}

/* turns at once, and reports how far off it was as the test says */
int enemy_turn_to_target(struct task_work *work, struct lockon_target *record)
{
    CHECK(work != NULL);
    CHECK(record != NULL);
    say("turn;");
    return turn_off;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *record)
{
    CHECK_PTR(task->work, work);
    CHECK_PTR(task->motion, record);
    say("end;");
}

void enemy_break(struct task_work *work, NJS_MODEL **models,
                 NJS_TEXLIST *texlist)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(models, aircraft_pieces);
    CHECK_PTR(texlist, &aclift_texlist);
    say("break;");
}

void enemy_scatter_debris(struct task_work *work, Uint8 count)
{
    CHECK_PTR(work, BODY);
    CHECK_INT(count, DEBRIS_COUNT);
    say("debris;");
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    CHECK_INT(unused, 3);
    say("animal %g %g %g;", x, y, z);
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    exploded.x = x;
    exploded.y = y;
    exploded.z = z;
    exploded_scale = scale;
    explosions++;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 60);
    CHECK_INT(ang[0], 0);
    CHECK_INT(ang[2], 0);
    flung = *speed;
    flung_ang = ang[1];
    say("fling;");
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    say("speed %d %g %g %g;", player, x, y, z);
}

void dust_create_glow(struct dust_params *params)
{
    puffs[puffed++ % 8] = *params;
}

void panlight_create(struct dust_params *params)
{
    flames[flamed++ % 8] = *params;
}

void present_untimed(int begin)
{
    CHECK(begin == TRUE || begin == FALSE);
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    CHECK(x == x && y == y && z == z);
    CHECK(radius == 15.0F || radius == 30.0F);
    return !unseen;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK(list == &aclift_texlist || list == &aclift_lamp_texlist);
    return 0;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    (void)green;
    (void)blue;
    if (red > 0.0F) {
        last_alpha = alpha;
    }
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

static void note(NJS_POINT3 *at, NJS_POINT3 *ahead)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 0.0F, 0.0F};

    njCalcPoint(NULL, &origin, at);
    if (ahead != NULL) {
        njCalcPoint(NULL, &one, ahead);
    }
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &aircraft_lamp_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    note(&sprite_at[sprites++ % 2], NULL);
}

void draw_tree(NJS_OBJECT *object)
{
    struct draw *draw = &draws[drawn++ % DRAWS];

    draw->what = object;
    note(&draw->at, &draw->ahead);
    if (object == &aclift_lamp_object || object == &aclift_lamp_empty_object) {
        lamp_seen = object->model->mats[3].attr_texId;
    }
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void)
{
    int i;

    children_begin();
    memset(&hero, 0, sizeof hero);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&hitter, 0, sizeof hitter);
    memset(hitter_shapes, 0, sizeof hitter_shapes);
    memset(targets, 0, sizeof targets);
    njInitMatrix(stack, 16, 0);
    fight_log[0] = 0;
    leaves = unseen = quiet = FALSE;
    edit_mode = 0;
    frame_step = 0;
    turn_off = 0x7fff;
    drawn = puffed = flamed = sprites = explosions = 0;
    lamp_seen = 99;
    player_work[0] = &hero;
    hero.pos.x = 5000.0F;
    hero_state.shadow.below = -GROUND_FAR;
    hitter.shapes = hitter_shapes;
    hitter.count = 4;
    roll_all(0.0F);
    for (i = 0; i < 9; i++) {
        lamp_paint[i].attr_texId = 100 + (Uint32)i;
    }
    lamp_model.mats = lamp_paint;
    aclift_lamp_object.model = &lamp_model;
}

/* child 0 is a lift, with one step taken */
static void begin_lift(void)
{
    begin();
    task_create(TASK_WORK, 1, aclift_step);
    ROOT->motion = NULL;
    BODY->pos.x = 100.0F;
    BODY->pos.y = 200.0F;
    BODY->pos.z = 300.0F;
    ROOT->step(ROOT);
}

/* child 0 is an aircraft, 1 and 2 its missiles, and each has started */
static void begin_aircraft(int mode)
{
    begin();
    task_create(TASK_WORK, 1, aircraft_start);
    BODY->scl.x = BODY->scl.y = BODY->scl.z = 1.0F;
    ROOT->step(ROOT);
    CHECK_INT(made, 3);
    STEP_CHILD(1);
    STEP_CHILD(2);
    BODY->mode = (Sint8)mode;
    fight_log[0] = 0;
}

/* missile 1 in flight along +x at the origin, its spot child 3 */
static void begin_flight(void)
{
    begin_aircraft(AIRCRAFT_LEAVE);
    BODY->flags |= AIRCRAFT_FIRE;
    CHILD(1)->mode = MISSILE_LAUNCH;
    hero.pos.x = 1000.0F;
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, MISSILE_FLY);
    CHECK_INT(made, 4);
    CHILD(1)->pos.x = CHILD(1)->pos.y = CHILD(1)->pos.z = 0.0F;
    CHILD(1)->submode = 0;
    fight_log[0] = 0;
    registered = 0;
    drawn = 0;
}

static void hit(int i, int kind, int shape, int flags, Bool damaged)
{
    hitter.kind = (Uint16)kind;
    hitter_shapes[shape].flags = flags;
    CHILD(i)->collision->flags = COLLISION_HIT;
    CHILD(i)->collision->hit = &hitter;
    CHILD(i)->collision->hit_shape = (Sint16)shape;
    if (damaged) {
        CHILD(i)->flags |= COLLISION_DAMAGED;
    }
}

/* ---- the lift ----------------------------------------------------------- */

TEST(the_lift_waits_closed_until_player_0_is_near)
{
    begin_lift();
    CHECK_PTR(ROOT->step, aclift_run);
    CHECK_FLOAT(BODY->scl.y, -40.0F);
    CHECK_INT(children[0].collision.count, 3);
    hero.pos = BODY->pos;
    hero.pos.y += 1001.0F;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    CHECK_INT(made, 1);
    CHECK_INT(lamp_seen, LIFT_LAMP_EMPTY);
    CHECK_INT(lamp_paint[3].attr_texId, 103); /* the shared one is spared */
    hero.pos.y -= 2.0F;
    no_tasks = TRUE;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    no_tasks = FALSE;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_OPEN);
    CHECK_INT(BODY->flags & ACLIFT_LOADED, ACLIFT_LOADED);
    CHECK_INT(lamp_seen, LIFT_LAMP_LOADED);
    CHECK_FLOAT(CHILD(1)->pos.x, 100.0F);
    CHECK_FLOAT(CHILD(1)->pos.y, 179.0F);
    ROOT->destructor(ROOT);
}

TEST(a_lift_whose_aircraft_is_still_out_makes_no_other)
{
    begin_lift();
    hero.pos = BODY->pos;
    ROOT->step(ROOT);
    BODY->mode = ACLIFT_WAIT;
    BODY->flags &= ~ACLIFT_LOADED;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    ROOT->child = NULL;
    BODY->flags |= ACLIFT_LOADED;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    BODY->flags &= ~ACLIFT_LOADED;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, ACLIFT_OPEN);
}

TEST(the_lifts_scale_picks_the_aircrafts_way)
{
    static const struct {
        Float z;
        int way, heading;
    } cases[] = {{0.1F, AIRCRAFT_RIGHT, 0x1000 - 0x4000},
                 {0.0F, AIRCRAFT_LEFT, 0x1000 - 0x4000},
                 {-9.9F, AIRCRAFT_LEFT, 0x1000 - 0x4000},
                 {-10.0F, AIRCRAFT_AHEAD, 0x1000 + 0x4000}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_lift();
        hero.pos = BODY->pos;
        BODY->scl.z = cases[i].z;
        BODY->ang.y = 0x1000;
        aclift_wait(ROOT);
        CHECK_INT(CHILD(1)->submode, cases[i].way);
        CHECK_INT(CHILD(1)->ang.y, cases[i].heading);
    }
}

TEST(the_doors_and_the_platform_take_their_time)
{
    int steps;

    begin_lift();
    quiet = TRUE;
    BODY->mode = ACLIFT_OPEN;
    for (steps = 0; BODY->mode == ACLIFT_OPEN; steps++) {
        ROOT->step(ROOT);
        CHECK(steps < 200);
    }
    CHECK_NEAR(steps, 101, 1.0F);
    CHECK_FLOAT(BODY->scl.x, 45.0F);
    CHECK_INT(BODY->mode, ACLIFT_RAISE);
    CHECK_INT(BODY->timer, 1);
    CHECK_FLOAT(children[0].shapes[1].center.z, -61.25F);
    CHECK_FLOAT(children[0].shapes[2].center.z, 61.25F);
    CHECK_FLOAT(children[0].shapes[0].center.y, -45.0F);
    for (steps = 0; BODY->mode == ACLIFT_RAISE; steps++) {
        ROOT->step(ROOT);
        CHECK(steps < 200);
    }
    CHECK_NEAR(steps, 101, 1.0F);
    CHECK_FLOAT(BODY->scl.y, 0.0F);
    CHECK_FLOAT(children[0].shapes[0].center.y, -5.0F);
    BODY->mode = ACLIFT_LOWER;
    for (steps = 0; BODY->mode == ACLIFT_LOWER; steps++) {
        ROOT->step(ROOT);
        CHECK(steps < 200);
    }
    CHECK_NEAR(steps, 101, 1.0F);
    CHECK_FLOAT(BODY->scl.y, -40.0F);
    CHECK_INT(BODY->mode, ACLIFT_CLOSE);
    for (steps = 0; BODY->mode == ACLIFT_CLOSE; steps++) {
        ROOT->step(ROOT);
        CHECK(steps < 200);
    }
    CHECK_NEAR(steps, 101, 1.0F);
    CHECK_FLOAT(BODY->scl.x, 0.0F);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    CHECK_INT(BODY->timer, 1);
}

TEST(the_platform_carries_the_aircraft_up_and_a_landing_one_down)
{
    static const struct {
        Bool up;
        int mode;
        Bool loaded;
        Float moved;
    } cases[] = {{TRUE, AIRCRAFT_WAIT, TRUE, 0.4F},
                 {TRUE, AIRCRAFT_LANDING, TRUE, 0.0F},
                 {TRUE, AIRCRAFT_WAIT, FALSE, 0.0F},
                 {FALSE, AIRCRAFT_WAIT, TRUE, 0.0F},
                 {FALSE, AIRCRAFT_LANDING, TRUE, -0.4F},
                 {FALSE, AIRCRAFT_LANDING, FALSE, 0.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_lift();
        BODY->scl.y = -20.0F;
        BODY->flags = cases[i].loaded ? ACLIFT_LOADED : 0;
        if (cases[i].up) {
            aclift_raise(ROOT); /* without an aircraft too */
        } else {
            aclift_lower(ROOT);
        }
        task_create_child(TASK_WORK, aircraft_start, ROOT);
        CHILD(1)->mode = (Sint8)cases[i].mode;
        if (cases[i].up) {
            aclift_raise(ROOT);
        } else {
            aclift_lower(ROOT);
        }
        CHECK_NEAR(BODY->scl.y, cases[i].up ? -19.2F : -20.8F, 1e-4F);
        CHECK_NEAR(CHILD(1)->pos.y, cases[i].moved, 1e-6F);
    }
}

TEST(the_launch_shakes_and_lets_the_aircraft_go)
{
    Float last;
    int i;

    begin_lift();
    task_create_child(TASK_WORK, aircraft_start, ROOT);
    BODY->mode = ACLIFT_LAUNCH;
    BODY->timer = 0;
    BODY->flags = ACLIFT_LOADED;
    LIFT(BODY)->phase = 0x4000;
    quiet = TRUE;
    for (i = 0; i <= 61; i++) {
        CHECK_INT(BODY->mode, ACLIFT_LAUNCH);
        aclift_launch(ROOT);
        if (i == 0) {
            CHECK_NEAR(LIFT(BODY)->shake, 0.4F, 1e-5F);
            CHECK_INT(LIFT(BODY)->phase, 0xb500);
        }
        /* its last step sets the timer to 0, and so shakes once more */
        CHECK_INT(LIFT(BODY)->shake != 0.0F, i < 16 || i == 61);
        CHECK_NEAR(CHILD(1)->pos.y, 219.0F + LIFT(BODY)->shake, 1e-3F);
        CHECK_INT((CHILD(1)->flags & AIRCRAFT_GO) != 0, i > 5);
        CHECK_INT((BODY->flags & ACLIFT_LOADED) != 0, i <= 5);
        BODY->timer++;
    }
    CHECK_INT(BODY->mode, ACLIFT_LOWER);
    /* the platform keeps that last offset all the way down */
    last = LIFT(BODY)->shake;
    aclift_lower(ROOT);
    CHECK_FLOAT(LIFT(BODY)->shake, last);
    /* one that is gone is let go too */
    begin_lift();
    BODY->timer = 6;
    BODY->flags = ACLIFT_LOADED;
    aclift_launch(ROOT);
    CHECK_INT(BODY->flags, 0);
}

TEST(the_lift_draws_its_doors_its_platform_and_its_lamp)
{
    begin_lift();
    BODY->scl.x = 10.0F;
    BODY->scl.y = -30.0F;
    LIFT(BODY)->shake = 0.25F;
    BODY->ang.y = 0x8000;
    edit_mode = 1;
    registered = 0;
    ROOT->step(ROOT);
    CHECK_INT(registered, 0);
    CHECK_INT(drawn, 4);
    CHECK_PTR(draws[0].what, &aclift_door_object);
    CHECK_NEAR(draws[0].at.z, 310.0F, 1e-2F);
    CHECK_NEAR(draws[0].ahead.x, 99.0F, 1e-2F);
    CHECK_PTR(draws[1].what, &aclift_door_object);
    CHECK_NEAR(draws[1].at.z, 290.0F, 1e-2F);
    CHECK_NEAR(draws[1].ahead.x, 101.0F, 1e-2F);
    CHECK_PTR(draws[2].what, &aclift_platform_object);
    CHECK_NEAR(draws[2].at.y, 170.25F, 1e-3F);
    CHECK_PTR(draws[3].what, &aclift_lamp_empty_object);
    CHECK_NEAR(draws[3].at.x, 126.0F, 1e-2F);
    CHECK_NEAR(draws[3].ahead.z, 301.0F, 1e-2F);
}

TEST(only_a_lift_of_its_own_leaves)
{
    struct task parent;

    begin_lift();
    leaves = TRUE;
    registered = 0;
    ROOT->step(ROOT);
    CHECK_INT(registered, 0);
    ROOT->parent = &parent;
    ROOT->step(ROOT);
    CHECK_INT(registered, 1);
}

/* ---- the aircraft ------------------------------------------------------- */

TEST(an_aircraft_starts_with_two_missiles)
{
    begin_aircraft(AIRCRAFT_WAIT);
    CHECK_INT(BODY->flags, AIRCRAFT_SOLID);
    CHECK_INT(RECORD->flags, ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW);
    CHECK_INT(RECORD->turn_speed, 0xe0);
    CHECK_INT(children[0].collision.count, 4);
    CHECK_PTR(ROOT->step, aircraft_step);
    CHECK_INT(CHILD(1)->submode, MISSILE_RIGHT);
    CHECK_INT(CHILD(2)->submode, MISSILE_LEFT);
    CHECK_PTR(MISSILE(CHILD(1))->aircraft, BODY);
    CHECK_PTR(children[1].task.step, missile_step);
    CHECK_INT(children[1].collision.count, 2);
    CHECK_INT(R(1)->flags, ENEMY_SHADOW);
    ROOT->destructor(ROOT);
    CHECK_LOG("end;");
    begin();
    task_create(TASK_WORK, 1, aircraft_start);
    no_tasks = TRUE;
    ROOT->step(ROOT);
    CHECK_PTR(ROOT->step, aircraft_step);
}

TEST(it_waits_until_it_is_let_go)
{
    begin_aircraft(AIRCRAFT_WAIT);
    registered = 0;
    ROOT->step(ROOT);
    CHECK_LOG("keep;children;");
    CHECK_INT(BODY->mode, AIRCRAFT_WAIT);
    CHECK_INT(registered, 1);
    CHECK_INT(VARS(BODY)->pulse, 1);
    BODY->flags |= AIRCRAFT_GO;
    BODY->flags &= ~AIRCRAFT_SOLID;
    ROOT->step(ROOT);
    CHECK_INT(BODY->mode, AIRCRAFT_IGNITE);
    CHECK_INT(BODY->flags, 0);
    CHECK_INT(RECORD->last_mode, AIRCRAFT_WAIT);
    CHECK_INT(registered, 1);
}

TEST(it_ignites_and_dips)
{
    int i;

    begin_aircraft(AIRCRAFT_IGNITE);
    BODY->timer = 0;
    BOB_PHASE(RECORD) = 0x4000;
    FLAME(RECORD) = 1.0F;
    aircraft_ignite(BODY, RECORD);
    CHECK_INT(PITCH(RECORD), 0x10000 - 36);
    CHECK_NEAR(BOB(RECORD), 0.2F, 1e-5F);
    CHECK_INT(BOB_PHASE(RECORD), 0x4000 + 0x6500);
    CHECK_NEAR(FLAME(RECORD), 1.02F, 1e-5F);
    FLAME(RECORD) = 2.0F;
    aircraft_ignite(BODY, RECORD);
    CHECK_FLOAT(FLAME(RECORD), 2.0F); /* no brighter */
    FLAME(RECORD) = 0.0F;
    BODY->timer = 0;
    quiet = TRUE;
    for (i = 0; i <= 30; i++) {
        aircraft_step(ROOT);
        CHECK_INT(BODY->mode, AIRCRAFT_IGNITE);
    }
    aircraft_step(ROOT);
    CHECK_INT(BODY->mode, AIRCRAFT_TAKE_OFF);
    CHECK_FLOAT(FLAME(RECORD), 2.0F);
    CHECK_FLOAT(BOB_SIZE(RECORD), 0.3F);
}

TEST(it_takes_off_its_own_way)
{
    static const struct {
        int way, steps, mode;
    } cases[] = {{AIRCRAFT_LEFT, 31, AIRCRAFT_TURN_LEFT},
                 {AIRCRAFT_RIGHT, 31, AIRCRAFT_TURN_RIGHT},
                 {AIRCRAFT_AHEAD, 11, AIRCRAFT_RISE}};
    int i, k;

    for (k = 0; k < 3; k++) {
        begin_aircraft(AIRCRAFT_TAKE_OFF);
        BODY->submode = (Sint8)cases[k].way;
        BODY->timer = 0;
        PITCH(RECORD) = 0x100;
        BOB_SIZE(RECORD) = 0.3F;
        quiet = TRUE;
        for (i = 0; i < cases[k].steps; i++) {
            aircraft_step(ROOT);
            CHECK_INT(BODY->mode, AIRCRAFT_TAKE_OFF);
            CHECK_INT(puffed, 3 * (i + 1));
            CHECK_INT(PITCH(RECORD), i < 16 ? 0x100 - 16 * (i + 1) : 0);
        }
        aircraft_step(ROOT);
        CHECK_INT(BODY->mode, cases[k].mode);
        CHECK_INT(BODY->timer, 1);
        CHECK_NEAR(BOB_SIZE(RECORD),
                   0.3F - 0.003F * (Float)(cases[k].steps + 1), 1e-4F);
    }
    BOB_SIZE(RECORD) = 0.0F;
    BOB(RECORD) = 9.0F;
    aircraft_take_off(BODY, RECORD);
    CHECK_FLOAT(BOB(RECORD), 0.0F);
}

TEST(its_dust_leaves_in_thirds_of_a_turn)
{
    begin_aircraft(AIRCRAFT_TAKE_OFF);
    BODY->pos.y = 50.0F;
    roll_all(0.25F); /* a quarter turn */
    aircraft_blow_dust(BODY, RECORD);
    CHECK_INT(puffed, 3);
    CHECK_NEAR(puffs[0].pos.x, 0.0F, 1e-2F);
    CHECK_NEAR(puffs[0].pos.y, 31.0F, 1e-3F);
    CHECK_NEAR(puffs[0].pos.z, -5.0F, 1e-2F);
    CHECK_NEAR(puffs[0].speed.y, 0.1F, 1e-4F);
    CHECK_NEAR(puffs[0].speed.z, -2.0F, 1e-2F);
    CHECK_NEAR(puffs[1].pos.x, -4.330F, 1e-2F);
    CHECK_NEAR(puffs[1].pos.z, 2.5F, 1e-2F);
    CHECK_NEAR(puffs[2].pos.x, 4.330F, 1e-2F);
}

TEST(it_moves_along_its_pitch_and_yaw)
{
    begin_aircraft(AIRCRAFT_RISE);
    SPEED(RECORD) = 10.0F;
    BODY->ang.y = 0x4000;
    aircraft_move(BODY, RECORD);
    CHECK_NEAR(BODY->pos.x, 0.0F, 1e-3F);
    CHECK_NEAR(BODY->pos.z, -10.0F, 1e-3F);
    CHECK_NEAR(SPEED(RECORD), 9.0F, 1e-5F);
    PITCH(RECORD) = 0x4000;
    aircraft_move(BODY, RECORD);
    CHECK_NEAR(BODY->pos.y, 9.0F, 1e-3F);
    CHECK_NEAR(BODY->pos.z, -10.0F, 1e-3F);
}

TEST(its_speed_settles_at_four_and_a_half)
{
    static const int modes[] = {AIRCRAFT_TAKE_OFF,   AIRCRAFT_TURN_LEFT,
                                AIRCRAFT_TURN_RIGHT, AIRCRAFT_RISE,
                                AIRCRAFT_LEAVE,      AIRCRAFT_AIM};
    int i, k;

    for (k = 0; k < 6; k++) {
        begin_aircraft(modes[k]);
        quiet = TRUE;
        BODY->submode = AIRCRAFT_AHEAD;
        for (i = 0; i < 200; i++) {
            BODY->timer = 0;
            BODY->pos.y = 500.0F;
            BODY->mode = (Sint8)modes[k];
            aircraft_step(ROOT);
            if (i == 0) {
                CHECK_NEAR(SPEED(RECORD), 0.45F, 1e-5F);
            }
        }
        CHECK_NEAR(SPEED(RECORD), 4.5F, 1e-2F);
    }
}

TEST(it_turns_in_three_stages)
{
    static const struct {
        int timer;
        int roll[2], pitch[2], yaw;
    } cases[] = {
        /* pitch starts at 0x100, and climbs toward 0x800 or levels */
        {50, {0, 0}, {0x120, 0x120}, 0},
        {51, {-32, 16}, {0x110, 0x110}, 0x88},
        {150, {-32, 16}, {0x110, 0x110}, 0x88},
        {151, {-32, 32}, {0xe0, 0xf0}, 0xe3},
        {250, {-32, 32}, {0xe0, 0xf0}, 0xe3},
        {251, {-32, 32}, {0xe0, 0xf0}, 0xe3},
    };
    int i, right;

    for (right = 0; right < 2; right++) {
        for (i = 0; i < 6; i++) {
            begin_aircraft(right ? AIRCRAFT_TURN_RIGHT : AIRCRAFT_TURN_LEFT);
            BODY->timer = (Sint16)cases[i].timer;
            PITCH(RECORD) = 0x100;
            registered = 0;
            aircraft_step(ROOT);
            CHECK_INT((Sint16)ROLL(RECORD), cases[i].roll[right]);
            CHECK_INT(PITCH(RECORD), cases[i].pitch[right]);
            CHECK_INT(BODY->ang.y, right ? -cases[i].yaw : cases[i].yaw);
            CHECK_INT(BODY->mode == AIRCRAFT_AIM, cases[i].timer > 250);
            CHECK_INT(registered, 0); /* nothing hits it as it turns */
        }
    }
}

TEST(it_aims_and_fires_or_gives_up)
{
    static const struct {
        int off;
        Float y;
        Bool fires;
        int mode;
    } cases[] = {{0x1554, 200.0F, TRUE, AIRCRAFT_LEAVE},
                 {0x1555, 200.0F, FALSE, AIRCRAFT_AIM},
                 {0x1555, 159.0F, FALSE, AIRCRAFT_LEAVE},
                 {0x1555, 161.0F, FALSE, AIRCRAFT_AIM},
                 {0, 159.0F, TRUE, AIRCRAFT_LEAVE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_aircraft(AIRCRAFT_AIM);
        hero.pos.x = 33.0F;
        RECORD->home.y = 10.0F;
        BODY->pos.y = cases[i].y;
        turn_off = cases[i].off;
        aircraft_aim(BODY, RECORD);
        CHECK_FLOAT(RECORD->target.x, 33.0F);
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT((BODY->flags & AIRCRAFT_FIRE) != 0, cases[i].fires);
        CHECK_INT(PITCH(RECORD), 0x10000 - 16);
    }
}

TEST(leaving_it_turns_to_zero_and_rolls_faster)
{
    int i;

    begin_aircraft(AIRCRAFT_LEAVE);
    BODY->ang.y = 200;
    BODY->pos.y = 234.0F;
    aircraft_leave(BODY, RECORD);
    CHECK_INT(BODY->ang.y, 104);
    CHECK_INT(ROLL(RECORD), 0);
    CHECK_INT(PITCH(RECORD), 32);
    aircraft_leave(BODY, RECORD);
    aircraft_leave(BODY, RECORD);
    CHECK_INT(BODY->ang.y, 0);
    aircraft_leave(BODY, RECORD);
    CHECK_INT(ROLL(RECORD), 16);
    aircraft_leave(BODY, RECORD);
    CHECK_INT(ROLL(RECORD), 48);
    for (i = 0; i < 40; i++) {
        aircraft_leave(BODY, RECORD);
    }
    CHECK_INT(ROLL_SPEED(RECORD), 0x180);
    PITCH(RECORD) = 0x100;
    BODY->pos.y = 235.0F;
    aircraft_leave(BODY, RECORD);
    CHECK_INT(PITCH(RECORD), 0xe0); /* high enough, it levels */
}

TEST(a_rising_aircraft_only_climbs)
{
    begin_aircraft(AIRCRAFT_RISE);
    PITCH(RECORD) = 0x7f0;
    aircraft_step(ROOT);
    CHECK_INT(PITCH(RECORD), 0x800);
    CHECK_INT(BODY->mode, AIRCRAFT_RISE);
}

TEST(the_unused_set_off_goes_the_three_ways)
{
    static const int modes[3] = {AIRCRAFT_TURN_LEFT, AIRCRAFT_TURN_RIGHT,
                                 AIRCRAFT_RISE};
    int way;

    for (way = 0; way < 3; way++) {
        begin_aircraft(AIRCRAFT_SET_OFF);
        BODY->submode = (Sint8)way;
        aircraft_step(ROOT);
        CHECK_INT(BODY->mode, modes[way]);
        CHECK_INT(PITCH(RECORD), 0xb0);
        CHECK_NEAR(SPEED(RECORD), 0.09F, 1e-5F);
    }
}

TEST(a_hit_beats_it_by_its_kind)
{
    static const struct {
        int kind, flags;
        Bool damaged;
        int mode;
        Bool solid;
        Float rise;
        const char *log;
    } cases[] = {
        {COLLISION_PLAYER, 0, TRUE, AIRCRAFT_HIT, FALSE, 0.0F,
         "speed 0 0 2 0;"},
        {COLLISION_PLAYER, SHAPE_THROWS_ENEMIES, TRUE, AIRCRAFT_HIT, TRUE, 0.7F,
         ""},
        {COLLISION_ATTACK, 0, TRUE, AIRCRAFT_HIT, TRUE, 0.0F, ""},
        {COLLISION_PLAYER, 0, FALSE, AIRCRAFT_WAIT, TRUE, 0.0F, "fling;"},
        {COLLISION_ATTACK, 0, FALSE, AIRCRAFT_WAIT, TRUE, 0.0F, ""}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_aircraft(AIRCRAFT_WAIT);
        VARS(BODY)->unk_00[1] = 7;
        hit(0, cases[i].kind, 2, cases[i].flags, cases[i].damaged);
        aircraft_take_hit(BODY, RECORD);
        CHECK_LOG(cases[i].log);
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT((BODY->flags & AIRCRAFT_SOLID) != 0, cases[i].solid);
        CHECK_FLOAT(RECORD->motion.speed.y, cases[i].rise);
        CHECK(!(BODY->flags & COLLISION_DAMAGED));
        CHECK_INT(BODY->vars.b[2], cases[i].damaged);
        CHECK_FLOAT(BODY->scl.z, cases[i].damaged ? 0.35F : 1.0F);
    }
    begin_aircraft(AIRCRAFT_WAIT);
    BODY->flags |= COLLISION_DAMAGED; /* without a hit there's no harm */
    aircraft_take_hit(BODY, RECORD);
    CHECK_INT(BODY->mode, AIRCRAFT_WAIT);
}

TEST(a_touch_pushes_player_0_away)
{
    begin_aircraft(AIRCRAFT_WAIT);
    hero.pos.x = 10.0F;
    hero.pos.y = 77.0F;
    hero.pos.z = 0.0F;
    aircraft_push_away(BODY, RECORD);
    CHECK_FLOAT(flung.x, 3.5F);
    CHECK_FLOAT(flung.y, 1.8F);
    CHECK_FLOAT(flung.z, 0.0F);
    CHECK_NEAR(flung_ang, 0x4000, 1.0F);
    CHECK_FLOAT(hero.pos.y, 78.0F);
}

TEST(a_beaten_aircraft_breaks_up)
{
    begin_aircraft(AIRCRAFT_HIT);
    BODY->pos.x = 1.0F;
    BODY->pos.y = 2.0F;
    BODY->pos.z = 3.0F;
    ROOT->step(ROOT);
    CHECK_LOG("break;debris;animal 1 17 3;end;");
    CHECK_INT(explosions, 1);
    CHECK_FLOAT(exploded.y, 7.0F);
    CHECK_FLOAT(exploded_scale, 1.4F);
    CHECK_INT(killed, 1);
}

TEST(the_editor_and_a_leave_stop_it)
{
    begin_aircraft(AIRCRAFT_WAIT);
    drawn = 0;
    edit_mode = 1;
    BODY->pos.x = 5.0F;
    ROOT->step(ROOT);
    CHECK_INT(drawn, 1);
    CHECK_PTR(draws[0].what, &aircraft_parts_object);
    CHECK_FLOAT(draws[0].at.x, 5.0F);
    CHECK_NEAR(draws[0].ahead.x, 4.0F, 1e-4F);
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->timer, 0);
    edit_mode = 0;
    leaves = TRUE;
    ROOT->step(ROOT);
    STEP_CHILD(1);
    CHECK_INT(drawn, 1);
    CHECK_INT(VARS(BODY)->pulse, 0);
    CHECK_LOG("");
}

TEST(it_draws_its_missiles_until_it_fires)
{
    begin_aircraft(AIRCRAFT_WAIT);
    drawn = 0;
    BODY->pos.y = 50.0F;
    BOB(RECORD) = 1.0F;
    BODY->scl.x = 2.0F;
    aircraft_draw(BODY, RECORD);
    CHECK_INT(drawn, 3);
    CHECK_PTR(draws[0].what, &missile_object);
    CHECK_NEAR(draws[0].at.x, -8.791F, 1e-2F);
    CHECK_NEAR(draws[0].at.y, 51.0F - 14.181F, 1e-2F);
    CHECK_NEAR(draws[0].at.z, 50.953F, 1e-2F);
    CHECK_NEAR(draws[1].at.z, -50.953F, 1e-2F);
    CHECK_PTR(draws[2].what, &aircraft_object);
    CHECK_NEAR(draws[2].at.y, 51.0F, 1e-4F);
    CHECK_NEAR(draws[2].ahead.x, -2.0F, 1e-4F);
    CHECK_FLOAT(BODY->scl.x, 7.0F); /* sprung, for the next */
    CHECK_INT(sprites, 2);
    CHECK_INT(flamed, 0);
    BODY->flags |= AIRCRAFT_FIRE;
    aircraft_draw(BODY, RECORD);
    CHECK_INT(drawn, 4);
    unseen = TRUE;
    aircraft_draw(BODY, RECORD);
    CHECK_INT(drawn, 4);
    unseen = FALSE;
    frame_step = 2;
    aircraft_draw(BODY, RECORD);
    CHECK_INT(drawn, 4);
}

TEST(its_lamps_pulse_every_128_steps)
{
    static const struct {
        int pulse;
        Float alpha;
    } cases[] = {{0, 0.5F}, {32, 1.0F}, {96, 0.0F}, {160, 1.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_aircraft(AIRCRAFT_WAIT);
        VARS(BODY)->pulse = (Uint8)cases[i].pulse;
        aircraft_draw_lamps(BODY);
        CHECK_NEAR(last_alpha, cases[i].alpha, 1e-4F);
        CHECK_NEAR(sprite_at[0].z, 34.3233F, 1e-3F);
        CHECK_NEAR(sprite_at[1].z, -34.3233F, 1e-3F);
        CHECK_NEAR(sprite_at[0].y, -23.0855F, 1e-3F);
    }
}

TEST(its_jets_burn_behind_it)
{
    begin_aircraft(AIRCRAFT_WAIT);
    BODY->pos.x = 100.0F;
    BODY->ang.y = 0x4000;
    BOB(RECORD) = 50.0F; /* the flames don't bob */
    FLAME(RECORD) = 0.6F;
    aircraft_draw(BODY, RECORD);
    CHECK_INT(flamed, 2);
    CHECK_FLOAT(flames[0].color.a, 0.6F);
    CHECK_NEAR(flames[0].speed.z, 1.0F, 1e-3F);
    CHECK_NEAR(flames[0].pos.x, 114.0F, 1e-2F);
    CHECK_NEAR(flames[0].pos.y, -4.0F, 1e-3F);
    CHECK_NEAR(flames[0].pos.z, 10.5F, 1e-2F);
    CHECK_NEAR(flames[1].pos.x, 86.0F, 1e-2F);
}

/* ---- the missiles ------------------------------------------------------- */

TEST(a_missile_waits_for_the_aim_then_the_fire)
{
    begin_aircraft(AIRCRAFT_TURN_LEFT);
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, MISSILE_WAIT);
    BODY->mode = AIRCRAFT_AIM;
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, MISSILE_LAUNCH);
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, MISSILE_LAUNCH);
    BODY->flags |= AIRCRAFT_FIRE;
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, MISSILE_FLY);
    children[1].task.destructor(&children[1].task);
    CHECK_LOG("end;");
}

TEST(a_missile_leaves_from_its_wing_at_the_aircrafts_pose)
{
    int left;

    for (left = 0; left < 2; left++) {
        begin_aircraft(AIRCRAFT_LEAVE);
        BODY->flags |= AIRCRAFT_FIRE;
        BODY->pos.x = 100.0F;
        BODY->pos.y = 60.0F;
        BODY->ang.y = 0x4000;
        ROLL(RECORD) = 0;
        RECORD->motion.speed.x = 4.0F;
        hero.pos.x = 7.0F;
        hero.pos.y = 30.0F;
        hero_state.shadow.below = left ? 12.0F : -GROUND_FAR;
        CHILD(1 + left)->mode = MISSILE_LAUNCH;
        STEP_CHILD(1 + left);
        CHECK_INT(CHILD(1 + left)->ang.y, 0x4000);
        CHECK_NEAR(CHILD(1 + left)->pos.x, left ? 74.523F : 125.477F, 1e-2F);
        CHECK_NEAR(CHILD(1 + left)->pos.y, 45.819F, 1e-2F);
        CHECK_NEAR(CHILD(1 + left)->pos.z, 4.396F, 1e-2F);
        CHECK_FLOAT(R(1 + left)->motion.speed.x, 4.0F);
        CHECK_PTR(children[3].task.step, missile_spot_step);
        CHECK_INT(CHILD(3)->tick, SPOT_FOLLOW | SPOT_TURN);
        CHECK_FLOAT(CHILD(3)->pos.x, 7.0F);
        CHECK_FLOAT(CHILD(3)->pos.y, left ? 12.0F : 30.0F);
    }
    begin_aircraft(AIRCRAFT_LEAVE);
    BODY->flags |= AIRCRAFT_FIRE;
    PITCH(RECORD) = 0x10;
    ROLL(RECORD) = 0x20;
    CHILD(1)->mode = MISSILE_LAUNCH;
    no_tasks = TRUE;
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->ang.z, 0x10);
    CHECK_INT(CHILD(1)->ang.x, 0x20);
    CHECK_PTR(children[1].task.child, NULL);
}

TEST(a_missile_flies_at_its_spot)
{
    begin_flight();
    CHILD(3)->pos.x = 1000.0F;
    CHILD(3)->pos.y = 0.0F;
    children[1].task.step(&children[1].task);
    CHECK_LOG("turn;children;");
    CHECK_NEAR(R(1)->motion.speed.x, 0.3F, 1e-4F);
    CHECK_NEAR(CHILD(1)->pos.x, 0.3F, 1e-4F);
    CHECK_INT(CHILD(1)->ang.x, 0x200);
    CHECK_INT(R(1)->turn_speed, 0x400);
    CHECK_FLOAT(R(1)->target.x, 1000.0F);
    CHECK_FLOAT(R(1)->motion.accel.x, 0.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(CHILD(1)->submode, 1);
    children[1].task.step(&children[1].task);
    CHECK_LOG("turn;collide;children;"); /* every other step */
    CHECK_NEAR(R(1)->motion.speed.x, 0.591F, 1e-4F);
    CHECK_INT(CHILD(1)->tick & 1, 1);
    hero.pos.x = 99.0F;
    children[1].task.step(&children[1].task);
    CHECK_INT(CHILD(1)->tick & 1, 0);
}

TEST(its_thrust_goes_along_its_angles)
{
    begin_flight();
    CHILD(1)->ang.y = 0x4000;
    CHILD(1)->ang.z = 0x2000; /* nose down */
    CHILD(3)->pos.y = -1000.0F;
    CHILD(3)->pos.x = CHILD(3)->pos.z = 0.0F;
    missile_fly(&children[1].task);
    CHECK_NEAR(R(1)->motion.speed.x, 0.0F, 1e-4F);
    CHECK_NEAR(R(1)->motion.speed.y, -0.2121F, 1e-3F);
    CHECK_NEAR(R(1)->motion.speed.z, -0.2121F, 1e-3F);
    CHECK_INT(CHILD(1)->ang.z, 0x2200); /* on toward straight down */
}

TEST(it_pitches_to_its_target)
{
    static const struct {
        Float x, y;
        int pitch;
    } cases[] = {{100.0F, 0.0F, 0},
                 {100.0F, -100.0F, 0x2000},
                 {100.0F, 100.0F, -0x2000},
                 {0.0F, -100.0F, 0x4000}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_flight();
        R(1)->target.x = cases[i].x;
        R(1)->target.y = cases[i].y;
        R(1)->target.z = 0.0F;
        CHECK_NEAR(missile_pitch_to_target(CHILD(1), R(1)), cases[i].pitch,
                   1.0F);
    }
}

TEST(it_bursts_on_what_it_meets)
{
    static const struct {
        int flags, kind; /* of its record, and of what hit it, or -1 */
        Float x;
        Bool bursts;
    } cases[] = {{0, -1, 1000.0F, FALSE},
                 {ENEMY_ON_GROUND, -1, 1000.0F, TRUE},
                 {ENEMY_ON_WALL, -1, 1000.0F, TRUE},
                 {ENEMY_UNDER_CEILING, -1, 1000.0F, TRUE},
                 {0, COLLISION_PLAYER, 1000.0F, TRUE},
                 {0, COLLISION_OBJECT, 1000.0F, FALSE},
                 {0, -1, 5.2F, TRUE}, /* 4.9 off once it has moved */
                 {0, -1, 5.4F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_flight();
        CHILD(3)->pos.x = cases[i].x;
        CHILD(3)->pos.y = 0.0F;
        R(1)->flags |= (Uint16)cases[i].flags;
        if (cases[i].kind >= 0) {
            hit(1, cases[i].kind, 0, 0, FALSE);
        }
        missile_fly(&children[1].task);
        CHECK_INT(CHILD(1)->mode,
                  cases[i].bursts ? MISSILE_BLAST : MISSILE_FLY);
        CHECK_INT(explosions, cases[i].bursts);
        CHECK_INT((children[1].shapes[0].flags & SHAPE_OFF) != 0,
                  cases[i].bursts);
        CHECK_INT((children[1].shapes[1].flags & SHAPE_OFF) != 0,
                  !cases[i].bursts);
    }
    CHECK_FLOAT(BLAST_START, 5.0F);
}

TEST(its_blast_grows_holds_and_goes)
{
    int i;

    begin_flight();
    CHILD(1)->pos.y = 4.0F;
    R(1)->flags |= ENEMY_ON_GROUND;
    CHILD(3)->pos.y = 4.0F;
    STEP_CHILD(1);
    CHECK_NEAR(exploded.y, 7.0F, 1e-3F);
    CHECK_FLOAT(exploded_scale, 4.0F);
    CHECK_FLOAT(children[1].shapes[1].radius, 5.0F);
    registered = 0;
    for (i = 1; i <= 45; i++) {
        STEP_CHILD(1);
        CHECK_FLOAT(children[1].shapes[1].radius, 5.0F + (Float)i);
        CHECK_INT(registered, i);
    }
    for (i = 0; CHILD(1)->mode == MISSILE_BLAST; i++) {
        CHECK(i < 30);
        STEP_CHILD(1);
    }
    CHECK_NEAR(i, 21, 1.0F);
    CHECK_FLOAT(children[1].shapes[1].radius, 50.0F);
    CHECK_INT(killed, 0);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
}

TEST(it_trails_smoke_and_flame_from_its_second_step)
{
    begin_flight();
    CHILD(1)->timer = 1;
    CHILD(1)->pos.x = 100.0F;
    R(1)->motion.speed.x = 3.0F;
    missile_draw(CHILD(1), R(1));
    CHECK_INT(drawn, 1);
    CHECK_PTR(draws[0].what, &missile_object);
    CHECK_FLOAT(draws[0].at.x, 100.0F);
    CHECK_NEAR(draws[0].ahead.x, 99.0F, 1e-3F);
    CHECK_INT(puffed, 0);
    CHILD(1)->timer = 2;
    missile_draw(CHILD(1), R(1));
    CHECK_INT(puffed, 1);
    CHECK_INT(flamed, 1);
    CHECK_NEAR(puffs[0].pos.x, 88.0F, 1e-3F);
    CHECK_NEAR(puffs[0].speed.x, -6.0F, 1e-3F);
    CHECK_NEAR(flames[0].speed.x, -1.2F, 1e-3F);
    CHECK_NEAR(flames[0].pos.x, 88.0F, 1e-3F);
    unseen = TRUE;
    missile_draw(CHILD(1), R(1));
    CHECK_INT(drawn, 2);
    CHECK_INT(puffed, 1);
}

TEST(a_whole_flight_from_the_lift_to_the_blast)
{
    int steps, seen = 0, last = -1;

    begin_lift();
    quiet = TRUE;
    BODY->scl.z = 1.0F;
    hero.pos = BODY->pos;
    turn_off = 0;
    for (steps = 0; steps < 900; steps++) {
        ROOT->step(ROOT);
        if (made > 1 && CHILD(1)->mode != last) {
            last = CHILD(1)->mode;
            seen = seen * 10 + last;
        }
    }
    /* it waits, ignites, takes off, turns right, aims and leaves */
    CHECK_INT(seen, 12578);
    CHECK_INT(BODY->mode, ACLIFT_WAIT);
    CHECK_INT(made, 6); /* with two missiles and their spots */
    CHECK(CHILD(1)->flags & AIRCRAFT_FIRE);
}
