/* src/object/iron_ball.c: the iron balls on a joint, and the lone one that
 * rises and drops */
#include <stdlib.h>

/* rand gives what the test sets */
static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/iron_ball.c"
#undef rand

#include "fakes/xmtrx.h"

#define TASKS 200

static NJS_MATRIX stack[8];
static struct task root;
static struct task_work root_work, camera;
static struct task_block {
    struct task task;
    struct task_work work;
    struct collision_work record;
} blocks[TASKS];
/* the root task's collision record: root isn't one of the blocks */
static struct collision_work root_record;
static int made, destroyed;
static int room; /* how many more tasks there's memory for */
static NJS_OBJECT world_object;
static NJS_MODEL joint_model;
static Bool editing, leaving;
static int registers, added, removed, freed, kills, reflects;
static Uint16 stage_act;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task_block *block;

    if (room-- <= 0) {
        return NULL;
    }
    block = &blocks[made++];
    CHECK(made <= TASKS);
    CHECK_INT(flags, TASK_WORK);
    memset(block, 0, sizeof *block);
    block->task.work = &block->work;
    block->task.step = step;
    block->task.parent = parent;
    block->task.next = parent->child;
    block->work.pos = parent->work->pos;
    block->work.ang = parent->work->ang;
    parent->child = &block->task;
    return &block->task;
}

void task_step_children(struct task *task)
{
    struct task *child, *next;

    for (child = task->child; child != NULL; child = next) {
        next = child->next;
        child->step(child);
    }
}

void task_destroy_children(struct task *task)
{
    task->child = NULL;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, task->parent->child->next);
    task->parent->child->next = NULL;
    destroyed++;
}

static int count_children(const struct task *task)
{
    int count = 0;

    for (task = task->child; task != NULL; task = task->next) {
        count++;
    }
    return count;
}

Bool placement_editing(struct task *task)
{
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    return leaving;
}

void placement_kill(struct task *task)
{
    kills++;
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(unused, 1);
    CHECK_INT(count, 1);
    task->work->collision =
        task == &root ? &root_record : &((struct task_block *)task)->record;
    task->work->collision->shapes = (struct collision_shape *)shapes;
}

void collision_register(struct task_work *work)
{
    registers++;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_object, 0xff, sizeof world_object);
    return &world_object;
}

void world_add(Sint32 flags, struct task *owner, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_MEDIUM | WORLD_SOLID);
    CHECK_PTR(owner, &root);
    CHECK_PTR(object, &world_object);
    added++;
}

void world_remove(struct task *owner, NJS_OBJECT *object)
{
    CHECK_PTR(owner, &root);
    removed++;
}

void world_object_free(NJS_OBJECT *object)
{
    freed++;
}

static int is_near;
static Float near_range;

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    near_range = radius;
    return is_near;
}

static struct draw {
    const void *what;
    NJS_POINT3 at;
    NJS_VECTOR x, y, z;
    Float alpha;
} drawn[64];
static int draws;
static Float material;

static void draw_note(const void *what)
{
    struct draw *draw = &drawn[draws++ & 63];
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};

    draw->what = what;
    draw->alpha = material;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &x, &draw->x);
    njCalcVector(NULL, &y, &draw->y);
    njCalcVector(NULL, &z, &draw->z);
}

void draw_attr_clear(Uint32 set, Uint32 flags)
{
    CHECK_INT(set, 0);
    CHECK_INT(flags, NJD_FLAG_IGNORE_SPECULAR);
}

/* the set editor's notes, in order */
static struct {
    Int at;
    const char *text;
} notes[16];
static int note_count;

void njPrintC(Int at, const char *text)
{
    notes[note_count & 15].at = at;
    notes[note_count++ & 15].text = text;
}

static void check_note(int i, int column, int row, const char *text)
{
    CHECK_INT(notes[i].at, NJM_LOCATION(column, row));
    CHECK_STR(notes[i].text, text);
}

void draw_tree(NJS_OBJECT *object)
{
    draw_note(object);
}

void draw_model(NJS_MODEL *model)
{
    draw_note(model);
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
}

static NJS_POINT3 shadow_at;
static Float shadow_scale;
static int shadows;

void shadow_draw_at(struct angles *ang, NJS_POINT3 *pos, Float scale)
{
    shadow_at = *pos;
    shadow_scale = scale;
    shadows++;
}

static Float ground, ground_from;
static int probes;

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    ground_from = y;
    slope->x = slope->z = 0;
    probes++;
    return ground;
}

static int sounds, last_sound;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(volume, 0);
    if (se == SE_THUD) {
        CHECK_INT(id, 0);
        CHECK_INT(priority, 0);
    }
    last_sound = se;
    sounds++;
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(updates, 2);
    CHECK_INT(priority, 1);
    return sound_play_at(se, id, priority, volume, x, y, z);
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

struct task *twinkle_reflect(struct task *task)
{
    reflects++;
    return NULL;
}

static struct {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
} dusts[32];
static int dust_count;

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK(dust_count < 32);
    CHECK_FLOAT(scale, 1.0F);
    dusts[dust_count].pos = *pos;
    dusts[dust_count++].speed = *speed;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void setup(void)
{
    memset(&root, 0, sizeof root);
    memset(&root_work, 0, sizeof root_work);
    memset(&camera, 0, sizeof camera);
    root.work = &root_work;
    root_work.pos.x = 100.0F;
    root_work.pos.y = 50.0F;
    root_work.pos.z = 10.0F;
    camera_work = &camera;
    iron_ball_joint_object.model = &joint_model;
    joint_model.r = 5.0F;
    made = destroyed = registers = added = removed = freed = kills = 0;
    room = TASKS;
    note_count = 0;
    reflects = draws = shadows = probes = sounds = dust_count = 0;
    editing = leaving = FALSE;
    material = 0.0F;
    ground = 0.0F;
    stage_act = 0;
    ring_stagger = 0;
    is_near = 0;
    njInitMatrix(stack, 8, 0);
}

/* a joint with its length, ride, digits and turn, and its arms started */
static void setup_joint(Float length, Float ride, Float digits, Angle turn)
{
    setup();
    root_work.scl.x = length;
    root_work.scl.y = ride;
    root_work.scl.z = digits;
    root_work.ang.y = turn;
    iron_ball_init(&root);
    task_step_children(&root);
}

TEST(a_joints_start)
{
    int i;

    setup_joint(0.0F, 0.0F, 0.0F, 0x100);
    CHECK_INT(added, 1);
    CHECK_PTR(world_object.model, &joint_model);
    CHECK_INT(world_object.evalflags, NJD_EVAL_BREAK);
    CHECK_FLOAT(world_object.pos[0], 100.0F);
    CHECK_FLOAT(world_object.pos[1], 50.0F);
    CHECK_FLOAT(world_object.pos[2], 10.0F);
    CHECK_INT(world_object.ang[0], 0);
    CHECK_INT(world_object.ang[1], 0x100);
    CHECK_INT(world_object.ang[2], 0);
    for (i = 0; i < 3; i++) {
        CHECK_FLOAT(world_object.scl[i], 1.0F);
    }
    CHECK_PTR(world_object.child, iron_ball_joint_object.child);
    CHECK_PTR(world_object.sibling, iron_ball_joint_object.sibling);
    CHECK_INT(count_children(&root), 2);
    CHECK_INT(root.child->work->ang.y, 0x8100); /* the arms opposed */
    CHECK_INT(root.child->next->work->ang.y, 0x100);
    CHECK_INT(count_children(root.child), 7);
    CHECK_PTR(root.child->work->collision->shapes, &iron_ball_shape);
    root.destructor(&root);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_PTR(root.child, NULL);
}

/* the arms' length and turn held to their limits, and the digits of scl.z */
TEST(a_joints_settings)
{
    static const Float lengths[][2] = {{50.0F, 50.0F},
                                       {51.0F, 50.0F},
                                       {-5.0F, -5.0F},
                                       {-6.0F, -5.0F},
                                       {12.5F, 12.5F}};
    static const Angle turns[][2] = {
        {0x1000, 0x1000}, {0x1001, 0x1000}, {0x7fff, 0x1000}, {0x8000, 0xf000},
        {0xefff, 0xf000}, {0xf000, 0xf000}, {-0x100, 0xff00}, {0, 0},
        {0x7000000, 0},   {0x10000 + 5, 5}};
    static const struct {
        Float scale;
        int submode;
    } digits[] = {
        {0.0F, 0},
        {1.0F, IRON_BALL_ONE},
        {9.0F, IRON_BALL_ONE},
        {10.0F, IRON_BALL_NO_SHADOW},
        {89.0F, IRON_BALL_NO_SHADOW | IRON_BALL_ONE},
        {90.0F, IRON_BALL_HEAVY_SHADOW},
        {99.0F, IRON_BALL_HEAVY_SHADOW | IRON_BALL_ONE},
        {100.0F, IRON_BALL_NO_CHAIN},
        {999.0F, IRON_BALL_NO_CHAIN | IRON_BALL_HEAVY_SHADOW | IRON_BALL_ONE},
        {5000.0F, 0},
        {-2111.0F, IRON_BALL_NO_CHAIN | IRON_BALL_NO_SHADOW | IRON_BALL_ONE},
        {0.9F, 0}};
    int i;

    setup();
    for (i = 0; i < 5; i++) {
        root_work.scl.x = lengths[i][0];
        iron_ball_setup(&root_work);
        CHECK_FLOAT(root_work.scl.x, lengths[i][1]);
        CHECK_FLOAT(VARS(&root_work)->base.y, 50.0F);
    }
    for (i = 0; i < 10; i++) {
        root_work.ang.y = turns[i][0];
        iron_ball_setup(&root_work);
        CHECK_INT(root_work.ang.y, turns[i][1]);
    }
    for (i = 0; i < 12; i++) {
        root_work.scl.z = digits[i].scale;
        root_work.submode = 0xff;
        iron_ball_setup(&root_work);
        CHECK_INT(root_work.submode, digits[i].submode);
    }
}

TEST(a_joint_of_one_arm)
{
    setup_joint(-5.0F, 0.0F, 1.0F, 0);
    CHECK_INT(count_children(&root), 1);
    CHECK_INT(count_children(root.child), 2);
    /* a part of a link rounds up */
    setup_joint(-4.5F, 0.0F, 1.0F, 0);
    CHECK_INT(count_children(root.child), 3);
}

TEST(no_room_for_the_arms)
{
    setup();
    room = 0;
    iron_ball_init(&root);
    CHECK_PTR(root.child, NULL);
    CHECK_PTR(root.step, iron_ball_step);
    setup();
    room = 1;
    root_work.ang.y = 0x100;
    iron_ball_init(&root);
    CHECK_INT(count_children(&root), 1);
    CHECK_INT(root.child->work->ang.y, 0x100);
    /* and the set editor, with none to add to */
    setup();
    editing = TRUE;
    room = 0;
    iron_ball_init(&root);
    root.step(&root);
    CHECK_PTR(root.child, NULL);
    CHECK_INT(room, -2);
}

TEST(a_joint_rides)
{
    setup_joint(0.0F, 20.0F, 1111.0F, 0);
    is_near = 1;
    root_work.flags = 0x10;
    root.step(&root);
    CHECK_FLOAT(root_work.pos.y, 60.0F); /* the middle at first */
    CHECK_INT(root_work.timer, 0x300);
    CHECK_FLOAT(world_object.pos[1], 60.0F);
    CHECK_INT(root_work.flags, 0x10 | WORLD_TESTED);
    CHECK_FLOAT(near_range, 25.0F);
    TASK_TIMER(&root_work) = 0x4000;
    root_work.ang.x = 3;
    root_work.ang.y = 5;
    root_work.ang.z = 4;
    root_work.pos.x = 101.0F;
    root_work.pos.z = 12.0F;
    is_near = 0;
    root.step(&root);
    CHECK_NEAR(root_work.pos.y, 70.0F, 0.001F);
    CHECK_INT(root_work.flags, 0x10);
    CHECK_FLOAT(world_object.pos[0], 101.0F);
    CHECK_NEAR(world_object.pos[1], 70.0F, 0.001F);
    CHECK_FLOAT(world_object.pos[2], 12.0F);
    CHECK_INT(world_object.ang[0], 3);
    CHECK_INT(world_object.ang[1], 5);
    CHECK_INT(world_object.ang[2], 4);
    TASK_TIMER(&root_work) = 0xc000;
    root.step(&root);
    CHECK_NEAR(root_work.pos.y, 50.0F, 0.001F);
    leaving = TRUE;
    draws = 0;
    root.step(&root);
    CHECK_INT(draws, 0);
}

/* the ball and links along an arm a quarter turn round */
TEST(an_arm_hangs_from_its_joint)
{
    struct task *arm, *link;
    int i;

    setup_joint(0.0F, 0.0F, 1.0F, 0x200);
    arm = root.child;
    arm->work->ang.y = 0x4000;
    task_step_children(arm); /* the links' first steps start them */
    draws = registers = sounds = 0;
    root.step(&root);
    check_point(&arm->work->pos, 140.0F, 50.0F, 10.0F);
    CHECK_INT(arm->work->ang.y, 0x4200);
    CHECK_INT(registers, 8);
    CHECK_INT(sounds, 1);
    CHECK_INT(last_sound, 700);
    /* the links out from the joint: made last, first in the list */
    for (link = arm->child, i = 6; link != NULL; link = link->next, i--) {
        check_point(&link->work->pos, 106.0F + ((Float)i * 4.0F), 50.0F, 10.0F);
        CHECK_PTR(link->work->collision->shapes, &iron_ball_link_shape);
        CHECK_FLOAT(link->work->scl.y, (Float)(i & 1));
    }
    CHECK_INT(draws, 9);
    CHECK_PTR(drawn[0].what, &joint_model);
    check_point(&drawn[0].at, 100.0F, 50.0F, 10.0F);
    CHECK_PTR(drawn[1].what, &iron_ball_object);
    check_point(&drawn[1].at, 140.0F, 50.0F, 10.0F);
    check_point(&drawn[1].z, 0.7071F, 0.0F, -0.7071F); /* an eighth more */
    CHECK_PTR(drawn[2].what, iron_ball_link_object.model);
    check_point(&drawn[2].at, 130.0F, 50.0F, 10.0F);
    check_point(&drawn[2].z, 1.0F, 0.0F, 0.0F);
    check_point(&drawn[2].y, 0.0F, 1.0F, 0.0F);
    check_point(&drawn[3].y, 0.0F, 0.0F, 1.0F); /* every other one turned */
    CHECK_INT(_stack_size_, 1);
}

TEST(an_arm_tilts_with_its_joint)
{
    struct task *arm;

    setup_joint(-5.0F, 0.0F, 1.0F, 0);
    task_step_children(root.child);
    root_work.ang.x = 0x4000; /* z points down */
    draws = 0;
    root.step(&root);
    arm = root.child;
    check_point(&arm->work->pos, 100.0F, 30.0F, 10.0F);
    check_point(&arm->child->work->pos, 100.0F, 40.0F, 10.0F);
    check_point(&drawn[0].z, 0.0F, -1.0F, 0.0F);
    check_point(&drawn[2].z, 0.0F, -1.0F, 0.0F);
    root_work.ang.z = 0x4000; /* and then to x */
    draws = 0;
    root.step(&root);
    check_point(&arm->work->pos, 120.0F, 50.0F, 10.0F);
    check_point(&arm->child->work->pos, 110.0F, 50.0F, 10.0F);
    check_point(&drawn[0].z, 1.0F, 0.0F, 0.0F);
    check_point(&drawn[2].z, 1.0F, 0.0F, 0.0F);
}

TEST(a_chain_off_draws_no_links)
{
    setup_joint(0.0F, 0.0F, 101.0F, 0);
    task_step_children(root.child);
    draws = registers = 0;
    root.step(&root);
    CHECK_INT(draws, 2);
    CHECK_INT(registers, 1);
    root.child->child->draw(root.child->child);
    CHECK_INT(draws, 2);
}

TEST(a_ball_looks_for_the_ground)
{
    struct task *arm;
    int i;

    setup_joint(0.0F, 0.0F, 1.0F, 0);
    arm = root.child;
    ground = -GROUND_FAR;
    for (i = 0; i < 39; i++) {
        root.step(&root);
    }
    CHECK_INT(probes, 0);
    root.step(&root);
    CHECK_INT(probes, 1);
    CHECK_INT(TASK_TIMER(arm->work), 0);
    CHECK_FLOAT(ground_from, 50.0F);
    ground = 7.0F;
    for (i = 0; i < 100; i++) {
        root.step(&root);
    }
    CHECK_INT(probes, 2); /* found at the second look */
    CHECK_FLOAT(arm->work->scl.z, 7.0F);
    CHECK_FLOAT(shadow_at.y, 7.0F);
    CHECK_FLOAT(shadow_at.x, arm->work->pos.x);
    CHECK_FLOAT(shadow_at.z, arm->work->pos.z);
    CHECK_FLOAT(shadow_scale, 1.2F);
    arm->work->submode = BALL_PROBE_NOW;
    root.step(&root);
    root.step(&root);
    CHECK_INT(probes, 4);
    arm->work->submode = BALL_NO_PROBE | BALL_PROBE_NOW;
    root.step(&root);
    CHECK_INT(probes, 4);
    shadows = 0;
    root_work.submode |= IRON_BALL_NO_SHADOW;
    root.step(&root);
    CHECK_INT(shadows, 0);
}

TEST(the_set_editor_follows_a_joints_settings)
{
    struct task *arm;

    setup();
    editing = TRUE;
    root_work.scl.y = 40.0F;
    iron_ball_init(&root);
    CHECK_INT(added, 0);
    CHECK_PTR(VARS(&root_work)->object, &iron_ball_joint_object);
    task_step_children(&root);
    task_step_children(root.child);
    task_step_children(root.child->next);
    CHECK_PTR(root.child->work->collision, NULL);
    draws = registers = sounds = probes = 0;
    root.step(&root);
    CHECK_INT(registers, 0);
    CHECK_INT(sounds, 0);
    CHECK_INT(probes, 2);
    CHECK_FLOAT(root_work.pos.y, 50.0F); /* the joint stays put */
    CHECK_INT(TASK_TIMER(&root_work), 0x100);
    CHECK_INT(draws, 3 + 16);
    CHECK_PTR(drawn[1].what, &marker_cylinder_object);
    check_point(&drawn[1].at, 100.0F, 70.0F, 10.0F);
    check_point(&drawn[1].x, 3.0F, 0.0F, 0.0F);
    check_point(&drawn[1].y, 0.0F, 2.0F, 0.0F);
    check_point(&drawn[1].z, 0.0F, 0.0F, 3.0F);
    check_point(&drawn[2].at, 100.0F, 70.0F, 10.0F);
    check_point(&drawn[2].x, 3.0F, 0.0F, 0.0F);
    check_point(&drawn[2].y, 0.0F, 0.1F, 0.0F);
    CHECK_FLOAT(drawn[2].alpha, 0.1F);
    CHECK_FLOAT(material, 0.0F);
    CHECK_INT(_stack_size_, 1);
    TASK_TIMER(&root_work) = 0x4000;
    draws = 0;
    root.step(&root);
    check_point(&drawn[2].at, 100.0F, 90.0F, 10.0F);
    /* an arm goes and comes with the ones digit */
    arm = root.child;
    root_work.scl.z = 1.0F;
    root.step(&root);
    CHECK_INT(destroyed, 1);
    CHECK_PTR(root.child, arm);
    root.step(&root);
    CHECK_INT(destroyed, 1);
    root_work.scl.z = 0.0F;
    root.step(&root);
    CHECK_INT(count_children(&root), 2);
    CHECK_INT(root.child->work->ang.y - arm->work->ang.y, 0x8000);
}

TEST(the_set_editors_notes_on_a_joint)
{
    static const struct {
        Float digits;
        const char *chain, *shadow, *balls;
    } cases[] = {{2000.0F, "ON", "LITE", "TWO"},
                 {2111.0F, "OFF", "OFF", "ONE"},
                 {2090.0F, "ON", "HEAVY", "TWO"}};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        editing = TRUE;
        root_work.scl.z = cases[i].digits;
        iron_ball_init(&root);
        TASK_TIMER(&root_work) = 0;
        root.step(&root);
        CHECK_INT(TASK_TIMER(&root_work), 0x500);
        CHECK_INT(note_count, 10);
        check_note(0, 17, 17, "-> ROTATION Y SPEED");
        check_note(1, 17, 19, "-> ARM LENGTH");
        check_note(2, 17, 20, "-> Y TRANS RANGE");
        check_note(3, 17, 21, "-> 1000 Y TRANS SPEED");
        check_note(4, 21, 22, "100 CHANE");
        check_note(5, 22, 23, "10 SHADOW");
        check_note(6, 23, 24, "1 IRONBALL");
        check_note(7, 34, 22, cases[i].chain);
        check_note(8, 34, 23, cases[i].shadow);
        check_note(9, 34, 24, cases[i].balls);
    }
}

/* a jg at 50, rising range at rise a step */
static void setup_jg(Float range, Float rise)
{
    setup();
    root_work.scl.x = range;
    root_work.scl.y = rise;
    iron_ball_jg_init(&root);
}

static void steps(int count)
{
    while (count-- > 0) {
        root.step(&root);
    }
}

TEST(a_jgs_start)
{
    int i;

    setup_jg(-30.0F, -2.0F);
    CHECK_FLOAT(root_work.scl.x, 30.0F);
    CHECK_FLOAT(root_work.scl.y, 2.0F);
    CHECK_FLOAT(JG(&root_work)->ground, 50.0F);
    CHECK_INT(root_work.submode, -1);
    CHECK_INT(reflects, 0);
    CHECK_INT(ring_stagger, 0);
    stage_act = STAGE_TWINKLE_MIRRORS;
    root_work.ang.z = 1;
    for (i = 0; i < 10; i++) {
        iron_ball_jg_init(&root); /* the looks take turns */
        CHECK_INT(root_work.submode, i % 9);
    }
    CHECK_INT(reflects, 10);
    root_work.collision = NULL;
    editing = TRUE;
    iron_ball_jg_init(&root);
    CHECK_PTR(root_work.collision, NULL);
}

TEST(a_jg_rises_and_drops)
{
    int i;
    Float height = 30.0F, last;

    setup_jg(30.0F, 7.0F);
    steps(1);
    CHECK_FLOAT(root_work.pos.y, 57.0F);
    CHECK_INT(registers, 1);
    steps(4);
    CHECK_FLOAT(root_work.pos.y, 80.0F);
    CHECK_INT(root_work.mode, JG_UP);
    steps(31);
    CHECK_INT(root_work.mode, JG_UP);
    steps(1);
    CHECK_INT(root_work.mode, JG_DROP);
    CHECK_FLOAT(root_work.pos.y, 80.0F);
    for (i = 0; root_work.mode == JG_DROP; i++) {
        last = root_work.pos.y;
        steps(1);
        height -= (Float)i * 0.1F;
        if (height > 0.0F) {
            CHECK_NEAR(root_work.pos.y, 50.0F + height, 0.001F);
            CHECK(root_work.pos.y <= last);
        }
    }
    CHECK_INT(root_work.mode, JG_DOWN);
    CHECK_FLOAT(root_work.pos.y, 50.0F);
    CHECK_INT(sounds, 1);
    CHECK_INT(last_sound, 701);
    CHECK_INT(dust_count, 16);
    steps(31);
    CHECK_INT(root_work.mode, JG_DOWN);
    steps(1);
    CHECK_INT(root_work.mode, JG_RISE);
    CHECK_INT(TASK_TIMER(&root_work), 0);
    steps(1);
    CHECK_FLOAT(root_work.pos.y, 57.0F);
    leaving = TRUE;
    steps(1);
    CHECK_FLOAT(root_work.pos.y, 57.0F);
}

/* a drop that ends just on the ground has landed */
TEST(a_jg_lands_exactly)
{
    volatile Float speed;

    setup_jg(30.0F, 7.0F);
    root_work.mode = JG_DROP;
    TASK_TIMER(&root_work) = 20;
    speed = 20 * JG_FALL;
    LIFT(&root_work) = speed;
    steps(1);
    CHECK_INT(root_work.mode, JG_DOWN);
    CHECK_INT(TASK_TIMER(&root_work), 0);
    CHECK_INT(sounds, 1);
}

TEST(a_jgs_drop_has_a_top_speed)
{
    Float before;

    setup_jg(5000.0F, 5000.0F);
    steps(33);
    CHECK_INT(root_work.mode, JG_DROP);
    steps(39);
    before = root_work.pos.y;
    steps(1);
    CHECK_NEAR(before - root_work.pos.y, 3.9F, 0.001F);
    steps(1);
    before = root_work.pos.y;
    steps(1);
    CHECK_NEAR(before - root_work.pos.y, 4.0F, 0.001F);
}

/* the landing's puffs: sixteen places round it, thrown out and up */
TEST(a_landing_throws_a_ring_of_dust)
{
    int i, seen = 0;

    setup();
    iron_ball_dust_ring(&root_work.pos, 12.0F, 16, 1.0F);
    CHECK_INT(dust_count, 16);
    for (i = 0; i < 16; i++) {
        Float dx = dusts[i].pos.x - 100.0F, dz = dusts[i].pos.z - 10.0F;
        int place = (int)lrintf(atan2f(dx, dz) * 8.0F / 3.14159265F) & 15;

        CHECK_NEAR(sqrtf((dx * dx) + (dz * dz)), 12.0F, 0.001F);
        CHECK_FLOAT(dusts[i].pos.y, 50.0F);
        CHECK_NEAR(dusts[i].speed.x, dx / 6.0F, 0.001F);
        CHECK_NEAR(dusts[i].speed.z, dz / 6.0F, 0.001F);
        CHECK_NEAR(dusts[i].speed.y, 0.25F, 0.001F);
        CHECK_INT(place, (i * (i + 1) / 2) & 15);
        CHECK_NEAR(dx, 12.0F * njSin(place * 0x1000), 0.0005F);
        CHECK_NEAR(dz, 12.0F * njCos(place * 0x1000), 0.0005F);
        seen |= 1 << place;
    }
    CHECK_INT(seen, 0xffff);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_jg_follows_moving_ground)
{
    setup();
    root_work.ang.z = 1;
    iron_ball_jg_init(&root);
    ground = 57.0F;
    steps(1); /* its count starts at 0 */
    CHECK_INT(probes, 1);
    CHECK_FLOAT(ground_from, 60.0F);
    CHECK_FLOAT(root_work.pos.y, 57.0F);
    ground = 50.0F;
    steps(8);
    CHECK_INT(probes, 1);
    steps(1);
    CHECK_INT(probes, 2);
    CHECK_FLOAT(root_work.pos.y, 50.0F);
    /* far from the camera it doesn't look */
    camera.pos.x = -300.0F;
    camera.pos.y = 50.0F;
    camera.pos.z = 10.0F;
    steps(9);
    CHECK_INT(probes, 2);
    camera.pos.x = 100.0F;
    camera.pos.y = 450.1F;
    steps(9);
    CHECK_INT(probes, 2);
    camera.pos.y = 50.0F;
    camera.pos.z = 409.0F;
    steps(9);
    CHECK_INT(probes, 3);
    ground = 42.0F; /* down by 8 throws it off */
    steps(9);
    CHECK_PTR(root.step, iron_ball_jg_fly);
    CHECK_INT(root_work.mode, JG_FLY_START);
    CHECK_FLOAT(JG(&root_work)->ground, 50.0F);
}

TEST(a_jg_flies_off)
{
    int i;
    Float speed = 2.4F, y = 50.0F;

    setup();
    root_work.ang.z = 1;
    iron_ball_jg_init(&root);
    ground = 70.0F;
    steps(1);
    CHECK_PTR(root.step, iron_ball_jg_fly);
    next_random = 0x2000; /* a quarter turn */
    draws = 0;
    probes = 0;
    ground = 20.0F;
    steps(1);
    CHECK_INT(draws, 1);
    CHECK_NEAR((Float)root_work.ang.x, 16384.0F, 1.0F);
    CHECK_FLOAT(root_work.scl.y, 2.4F);
    root_work.submode = 1;
    for (i = 1; i <= 120; i++) {
        CHECK_INT(root_work.mode, JG_FLY);
        steps(1);
        speed -= 0.12F;
        y += speed;
        if ((i < 2 ? 50.0F : 20.0F) >= y) {
            speed *= -0.8F;
        }
        CHECK_NEAR(root_work.pos.y, y, 0.01F);
        CHECK_NEAR(root_work.pos.x, 100.0F + (2.0F * (Float)i), 0.05F);
        CHECK_INT(root_work.ang.y, 0x444 * i);
    }
    CHECK_INT(probes, 14);
    CHECK_INT(root_work.mode, JG_FLY_END);
    CHECK_INT(draws, 121);
    CHECK_INT(kills, 0);
    steps(1);
    CHECK_INT(kills, 1);
}

/* its way at an eighth of a turn, and a bounce as it just meets the
 * ground */
TEST(a_jg_flies_and_bounces)
{
    int i;
    Float y;

    for (i = 0; i < 2; i++) {
        setup_jg(0.0F, 0.0F);
        root.step = iron_ball_jg_fly;
        root_work.mode = JG_FLY;
        root_work.submode = 5;
        root_work.ang.x = 0x2000;
        TASK_TIMER(&root_work) = 9;
        FLIGHT(&root_work).y = -1.0F;
        JG(&root_work)->ground = i == 0 ? 0.0F : y;
        steps(1);
        check_point(&root_work.pos, 101.4142F, 48.88F, 11.4142F);
        CHECK_NEAR(FLIGHT(&root_work).y, i == 0 ? -1.12F : 0.896F, 0.0001F);
        y = root_work.pos.y;
    }
}

TEST(a_jg_draws_with_its_shadow)
{
    setup_jg(0.0F, 0.0F);
    root_work.pos.y = 80.0F;
    JG(&root_work)->ground = 50.0F;
    root_work.ang.y = 0x4000;
    root.draw(&root);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &iron_ball_object);
    check_point(&drawn[0].at, 100.0F, 80.0F, 10.0F);
    check_point(&drawn[0].z, 1.0F, 0.0F, 0.0F);
    check_point(&shadow_at, 100.0F, 50.3F, 10.0F);
    CHECK_NEAR(shadow_scale, 2.0F / 1.9F, 0.0001F);
    root_work.pos.y = 20.0F; /* under it the same */
    root.draw(&root);
    CHECK_NEAR(shadow_scale, 2.0F / 1.9F, 0.0001F);
    CHECK_INT(_stack_size_, 1);
}

TEST(the_set_editor_shows_a_jgs_rise)
{
    setup();
    editing = TRUE;
    root_work.scl.x = 40.0F;
    root_work.scl.y = 5.0F;
    iron_ball_jg_init(&root);
    root_work.pos.y = 60.0F; /* moved in the editor */
    steps(1);
    CHECK_INT(registers, 0);
    CHECK_FLOAT(JG(&root_work)->ground, 60.0F);
    CHECK_INT(note_count, 5);
    check_note(0, 17, 17, "-> ROTATION Y");
    check_note(1, 17, 18, "=1:Ground Move");
    check_note(2, 17, 19, "-> Y TRANS RANGE");
    check_note(3, 17, 20, "-> Y TRANS SPEED");
    check_note(4, 17, 22, "Be Sure To Land");
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &marker_cylinder_object);
    check_point(&drawn[0].at, 100.0F, 80.0F, 10.0F);
    check_point(&drawn[0].x, 1.0F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 2.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &marker_object);
    check_point(&drawn[1].at, 100.0F, 65.0F, 10.0F);
    CHECK_FLOAT(material, 0.0F);
    CHECK_INT(_stack_size_, 1);
}
