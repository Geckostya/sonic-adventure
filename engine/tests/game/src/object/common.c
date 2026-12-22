/* src/object/common.c: the menus' choices, the npc's and battles' calls, the
 * carried things, and the starts and steps of the models */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "check.h"

#include "object/common.c"

#include "fakes/xmtrx.h"

static struct task task;
static struct task_work work;
static struct task_motion motion;
static struct collision_work collision;
static NJS_MATRIX stack[8];

static Bool leaves, editing, stage_textures;
static int loads, releases, registers;
static NJS_TEXLIST *texlist_set;
static int draws;
static const void *drawn;
static Float drawn_frame;
static NJS_POINT3 at, tip;
static int blocks, fail_at;

Bool placement_try_leave(struct task *left)
{
    CHECK_PTR(left, &task);
    return leaves;
}

Bool placement_editing(struct task *edited)
{
    CHECK_PTR(edited, &task);
    return editing;
}

Bool texture_has_primary_stage_texlist(void)
{
    return stage_textures;
}

Bool texture_set_stage(void)
{
    texlist_set = NULL;
    return stage_textures;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_set = list;
    return 1;
}

Sint32 njLoadTexture(NJS_TEXLIST *list)
{
    CHECK(list != NULL);
    loads++;
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *list)
{
    CHECK(list != NULL);
    releases++;
    return 1;
}

static void draw_at(const void *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 1.0F, 1.0F};

    njCalcPoint(NULL, &zero, &at);
    njCalcPoint(NULL, &one, &tip);
    drawn = object;
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    draw_at(object);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    draw_at(action);
    drawn_frame = frame;
}

void collision_register(struct task_work *entered)
{
    CHECK_PTR(entered, &work);
    registers++;
}

void *heap_calloc(int count, int size)
{
    CHECK_INT(count, 1);
    if (fail_at != 0 && --fail_at == 0) {
        return NULL;
    }
    blocks++;
    return calloc((size_t)count, (size_t)size);
}

void *heap_alloc(int size)
{
    if (fail_at != 0 && --fail_at == 0) {
        return NULL;
    }
    blocks++;
    return malloc((size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

static void setup(void)
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    memset(&motion, 0, sizeof motion);
    memset(&collision, 0, sizeof collision);
    task.work = &work;
    task.motion = &motion;
    work.collision = &collision;
    leaves = editing = stage_textures = FALSE;
    loads = releases = registers = draws = 0;
    frame_step = 0;
    frame_redrawing = FALSE;
    njInitMatrix(stack, 8, 0);
}

static char printed[64];

void njPrint(Int loc, const char *format, ...)
{
    va_list args;

    CHECK_INT(loc, 0x1234);
    va_start(args, format);
    vsnprintf(printed, sizeof printed, format, args);
    va_end(args);
}

static void press(Uint32 buttons)
{
    static PDS_PERIPHERAL pad;

    pad.press = buttons;
    per_info[1] = &pad;
    npc_choose(0x1234);
}

static struct task player;
static struct battle created, begun;
static int npcs;

struct task *npc_create(struct task *leader)
{
    CHECK_PTR(leader, &player);
    npcs++;
    return NULL;
}

struct task *rival_create(struct battle *battle)
{
    created = *battle;
    return &task;
}

struct task *rival_begin(struct battle *battle)
{
    begun = *battle;
    return &player;
}

TEST(the_npc_choice_wraps_both_ways)
{
    static const char *const names[] = {
        "NPC [1.5P]",
        "NPC [BOSS SONIC vs KNUCKLES]",
        "NPC [BOSS SONIC vs E102]",
        "NPC [BOSS KNUCKLES vs SONIC]",
        "NPC [BOSS KNUCKLES vs MILES]",
        "NPC [BOSS E102 vs SONIC]",
        "NPC [BOSS E102 vs MILES]",
    };
    static const int kinds[] = {
        -1,
        BATTLE_SONIC_KNUCKLES,
        BATTLE_SONIC_E102,
        BATTLE_KNUCKLES_SONIC,
        BATTLE_KNUCKLES_TAILS,
        BATTLE_E102_SONIC,
        BATTLE_E102_TAILS,
    };
    int i;

    press(0);
    for (i = 0; i < 7; i++) {
        CHECK_STR(printed, names[i]);
        memset(&created, 0xff, sizeof created);
        memset(&begun, 0xff, sizeof begun);
        npc_start(0, &player);
        if (i > 0) {
            CHECK_INT(created.kind, kinds[i]);
            CHECK_PTR(created.player, &player);
            CHECK_PTR(created.rival, NULL);
            CHECK_INT(created.unk_0c, 0);
            CHECK_PTR(created.finish, NULL);
            CHECK_INT(begun.kind, kinds[i]);
        }
        CHECK_INT(npcs, 1);
        press(PDD_DGT_KR);
    }
    CHECK_STR(printed, names[0]);
    press(PDD_DGT_KL);
    CHECK_STR(printed, names[6]);
    press(PDD_DGT_KL);
    CHECK_STR(printed, names[5]);
    press(PDD_DGT_KL | PDD_DGT_KR); /* right wins */
    CHECK_STR(printed, names[6]);
    press(PDD_DGT_KR);
    press(PDD_DGT_KR);
    press(PDD_DGT_KL);
    CHECK_STR(printed, names[0]);
}

Bool npc_remove_tails(void)
{
    return 7;
}

struct task *npc_create_tails(void)
{
    return &player;
}

static struct battle *removed;

void rival_remove(struct battle *battle)
{
    removed = battle;
}

Sint16 title_card_begin(int frames)
{
    return (Sint16)(frames + 1);
}

Sint16 title_card_step(void)
{
    return 9;
}

TEST(calls_that_pass_on)
{
    struct battle battle = {0};

    CHECK_INT(npc_leave(), 7);
    CHECK_PTR(npc_return(), &player);
    npc_disable();
    CHECK_INT(npc_disabled, TRUE);
    npc_enable();
    CHECK_INT(npc_disabled, FALSE);
    battle.kind = 3;
    CHECK_PTR(battle_begin(&battle), &player);
    CHECK_INT(begun.kind, 3);
    battle.kind = 4;
    CHECK_PTR(battle_create_rival(&battle), &task);
    CHECK_INT(created.kind, 4);
    battle_remove_rival(&battle);
    CHECK_PTR(removed, &battle);
    battle_set_outcome(BATTLE_LOST);
    CHECK_INT(battle_outcome(), BATTLE_LOST);
    CHECK_INT(title_card_load(180), 181);
    CHECK_INT(title_card_draw(0), 9);
}

void fill_bytes(void *to, int value, int count)
{
    memset(to, value, (size_t)count);
}

TEST(what_the_menus_chose)
{
    menu_state.story = 6;
    menu_state.mode = MENU_MODE_OPTIONS;
    menu_state.save = 2;
    npc_task = &task;
    CHECK_INT(menu_get_story(0), 6);
    CHECK_INT(menu_get_mode(), MENU_MODE_OPTIONS);
    CHECK_PTR(menu_get_save(), &menu_saves[2]);
    boot_finish();
    CHECK_INT(menu_get_story(0), 0);
    CHECK_INT(menu_get_mode(), 0);
    CHECK_PTR(menu_get_save(), &menu_saves[0]);
    CHECK_PTR(npc_task, NULL);
}

TEST(the_kinds_of_carried_thing)
{
    static const struct {
        int kind;
        Float reach, gravity;
        Sint32 flags;
    } kinds[] = {
        {CARRY_KIND_SMALL, 5.0F, 0.02F, CARRY_HOLDABLE | PLAYER_CAN_CARRY},
        {CARRY_KIND_MEDIUM, 20.0F, 0.1F,
         CARRY_HOLDABLE | PLAYER_CAN_CARRY | PLAYER_CAN_PUSH},
        {CARRY_KIND_LARGE, 30.0F, 0.2F,
         CARRY_HOLDABLE | PLAYER_CAN_CARRY | PLAYER_CAN_PUSH},
        {CARRY_KIND_SHAKE, 5.0F, 1.0F, CARRY_HOLDABLE | PLAYER_CAN_SHAKE},
    };
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        work.flags = CARRY_WALLS;
        CHECK_INT(carry_set_kind(&work, &motion, kinds[i].kind), TRUE);
        CHECK_FLOAT(CARRY_REACH(&motion), kinds[i].reach);
        CHECK_FLOAT(motion.gravity, kinds[i].gravity);
        CHECK_INT(work.flags, kinds[i].flags | CARRY_WALLS);
        CHECK_INT(work.id, kinds[i].kind);
    }
    setup();
    CHECK_INT(carry_set_kind(&work, NULL, CARRY_KIND_SMALL), FALSE);
    CHECK_INT(carry_set_kind(&work, &motion, 3), FALSE);
    CHECK_INT(carry_set_kind(&work, &motion, 8), FALSE);
    CHECK_INT(work.flags, 0);
    CHECK_INT(work.id, 0);
}

static int hit;
static int sweeps;
static NJS_POINT3 swept_from;
static NJS_VECTOR swept_by;
static Float swept_radius;

/* the ball goes half its way and stops on a surface turned by 0x4000 */
int world_sweep_ball(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                     int flags, Float radius)
{
    CHECK_INT(flags, WORLD_WATER);
    swept_from = *pos;
    swept_by = *speed;
    swept_radius = radius;
    sweeps++;
    if (hit) {
        speed->x *= 0.5F;
        speed->y *= 0.5F;
        speed->z *= 0.5F;
        ang->z = 0x4000;
    }
    return hit;
}

struct carry {
    void (*step)(struct task *task);
    Float center, radius, drag;
};

static const struct carry carries[] = {
    {carry_step_small, 2.48F, 2.5F, 0.996F},
    {carry_step_large, 4.9F, 5.0F, 0.98F},
};

static void setup_carry(void)
{
    setup();
    hit = sweeps = 0;
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    work.flags = COLLISION_TOUCHED;
    motion.gravity = 0.5F;
    motion.speed.x = 4.0F;
    motion.speed.y = -1.0F;
    motion.speed.z = -2.0F;
    motion.accel.x = 1.0F;
    motion.accel.y = 3.0F;
    motion.accel.z = 2.0F;
}

TEST(a_carried_thing_falls)
{
    int i;

    for (i = 0; i < 2; i++) {
        const struct carry *carry = &carries[i];
        /* the small one's push along y is its own fall instead */
        Float push = i == 0 ? -0.5F : 3.0F;

        setup_carry();
        work.ang.x = 5;
        work.ang.z = 6;
        work.ang.y = 7;
        carry->step(&task);
        CHECK_NEAR(motion.speed.x, 4.0F * carry->drag, 0.0001F);
        CHECK_NEAR(motion.speed.z, -2.0F * carry->drag, 0.0001F);
        CHECK_FLOAT(motion.speed.y, -1.5F);
        CHECK_NEAR(work.pos.x, 10.0F + (4.0F * carry->drag), 0.0001F);
        CHECK_NEAR(work.pos.y, 18.5F, 0.0001F);
        CHECK_NEAR(work.pos.z, 30.0F - (2.0F * carry->drag), 0.0001F);
        CHECK_INT(work.ang.x, 0);
        CHECK_INT(work.ang.y, 7);
        CHECK_INT(work.ang.z, 0);
        CHECK_NEAR(swept_from.x, 10.0F, 0.02F);
        CHECK_NEAR(swept_from.y, 20.0F + carry->center, 0.001F);
        CHECK_NEAR(swept_from.z, 30.0F, 0.02F);
        CHECK_NEAR(swept_by.x, (4.0F * carry->drag) + 1.0F, 0.0001F);
        CHECK_NEAR(swept_by.y, -1.5F + push, 0.0001F);
        CHECK_NEAR(swept_by.z, (-2.0F * carry->drag) + 2.0F, 0.0001F);
        CHECK_FLOAT(swept_radius, carry->radius);
        CHECK_INT(work.flags, 0);
        CHECK_INT(registers, 1);
        CHECK_FLOAT(motion.accel.x, 0.0F);
        CHECK_FLOAT(motion.accel.y, 0.0F);
        CHECK_FLOAT(motion.accel.z, 0.0F);
    }
}

TEST(a_carried_things_fall_has_a_limit)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup_carry();
        motion.speed.y = -5.4F;
        carries[i].step(&task);
        CHECK_NEAR(motion.speed.y, -5.9F, 0.0001F);
        carries[i].step(&task);
        CHECK_FLOAT(motion.speed.y, -6.0F);
        motion.speed.y = 9.0F;
        carries[i].step(&task);
        CHECK_FLOAT(motion.speed.y, 6.0F);
        motion.speed.y = 6.4F;
        carries[i].step(&task);
        CHECK_NEAR(motion.speed.y, 5.9F, 0.0001F);
    }
}

TEST(a_carried_thing_lands_on_what_it_hits)
{
    int i, walls;

    for (i = 0; i < 2; i++) {
        for (walls = 0; walls < 2; walls++) {
            const struct carry *carry = &carries[i];
            Float push = i == 0 ? -0.5F : 3.0F;

            setup_carry();
            /* without CARRY_WALLS any hit is ground */
            work.flags |= walls ? CARRY_WALLS : 0;
            hit = walls ? HIT_GROUND | HIT_WALL : HIT_WALL;
            carry->step(&task);
            CHECK_INT(work.flags, CARRY_GROUND | (walls ? CARRY_WALLS : 0));
            CHECK_INT(work.ang.z, 0x4000);
            /* the ball's stop, less a radius along the surface's own up,
             * which 0x4000 about z turns to -x */
            CHECK_NEAR(work.pos.x,
                       10.0F + (((4.0F * carry->drag) + 1.0F) * 0.5F) +
                           carry->radius,
                       0.001F);
            CHECK_NEAR(work.pos.y,
                       20.0F + carry->center + ((-1.5F + push) * 0.5F), 0.001F);
            CHECK_NEAR(work.pos.z,
                       30.0F + (((-2.0F * carry->drag) + 2.0F) * 0.5F), 0.001F);
        }
    }
}

TEST(a_wall_stops_a_carried_thing_with_walls)
{
    int i;

    for (i = 0; i < 2; i++) {
        const struct carry *carry = &carries[i];
        Float push = i == 0 ? -0.5F : 3.0F;
        Float slow = i == 0 ? 0.1F : 1.0F;

        setup_carry();
        work.flags |= CARRY_WALLS;
        work.ang.x = 0x4000; /* up is z */
        hit = HIT_WALL;
        carry->step(&task);
        CHECK_INT(work.flags, CARRY_WALLS);
        CHECK_INT(work.ang.x, 0);
        CHECK_INT(work.ang.z, 0);
        CHECK_NEAR(work.pos.x, 10.0F + (((4.0F * carry->drag) + 1.0F) * 0.5F),
                   0.001F);
        CHECK_NEAR(work.pos.y, 20.0F + ((-1.5F + push) * 0.5F), 0.001F);
        CHECK_NEAR(work.pos.z,
                   30.0F + (((-2.0F * carry->drag) + 2.0F) * 0.5F) +
                       carry->center - carry->radius,
                   0.001F);
        CHECK_NEAR(motion.speed.x, 4.0F * carry->drag * slow, 0.001F);
        CHECK_NEAR(motion.speed.z, -2.0F * carry->drag * slow, 0.001F);
    }
}

/* nothing in its way, one with walls moves by its speed alone */
TEST(a_carried_thing_with_walls_falls)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup_carry();
        work.flags |= CARRY_WALLS;
        carries[i].step(&task);
        CHECK_NEAR(work.pos.x, 10.0F + (4.0F * carries[i].drag), 0.0001F);
        CHECK_NEAR(work.pos.y, 18.5F, 0.0001F);
        CHECK_NEAR(work.pos.z, 30.0F - (2.0F * carries[i].drag), 0.0001F);
        CHECK_NEAR(motion.speed.x, 4.0F * carries[i].drag, 0.0001F);
        CHECK_INT(work.flags, CARRY_WALLS);
    }
}

TEST(a_carried_thing_slows_to_a_stop_on_the_ground)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup_carry();
        work.flags = CARRY_GROUND;
        motion.speed.x = 20.0F;
        motion.speed.z = -20.0F;
        carries[i].step(&task);
        CHECK_NEAR(motion.speed.x, 2.0F, 0.0001F);
        CHECK_NEAR(motion.speed.z, -2.0F, 0.0001F);
        CHECK_FLOAT(motion.speed.y, 0.0F);
        CHECK_NEAR(swept_by.y, i == 0 ? 0.0F : 3.0F, 0.0001F);
        CHECK_INT(work.flags & CARRY_GROUND, 0); /* nothing was hit */
        work.flags |= CARRY_GROUND;
        motion.speed.x = -9.0F;
        motion.speed.z = 9.0F;
        carries[i].step(&task);
        CHECK_FLOAT(motion.speed.x, 0.0F);
        CHECK_FLOAT(motion.speed.z, 0.0F);
        work.flags |= CARRY_GROUND;
        motion.speed.x = 10.0F; /* just 1 is a stop too */
        motion.speed.z = -10.0F;
        carries[i].step(&task);
        CHECK_FLOAT(motion.speed.x, 0.0F);
        CHECK_FLOAT(motion.speed.z, 0.0F);
    }
}

TEST(a_large_thing_on_the_ground_moves_on_the_frames_first_step)
{
    setup_carry();
    work.flags |= CARRY_GROUND;
    frame_step = 1;
    carry_step_large(&task);
    CHECK_INT(sweeps, 0);
    CHECK_INT(work.flags, CARRY_GROUND);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(work.pos.x, 10.0F);
    work.flags = 0;
    carry_step_large(&task); /* in the air it always moves */
    CHECK_INT(sweeps, 1);
    work.flags = CARRY_GROUND;
    frame_step = 0;
    carry_step_large(&task);
    CHECK_INT(sweeps, 2);
    work.flags = CARRY_GROUND;
    frame_step = 1;
    carry_step_small(&task);
    CHECK_INT(sweeps, 3);
}

TEST(a_held_thing_and_one_in_the_editor_stay)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup_carry();
        work.flags |= CARRY_HELD | CARRY_GROUND;
        carries[i].step(&task);
        CHECK_INT(sweeps, 0);
        CHECK_INT(registers, 0);
        CHECK_INT(work.flags & CARRY_GROUND, 0);
        CHECK_FLOAT(work.pos.y, 20.0F);
        CHECK_FLOAT(motion.speed.y, -1.0F);
        /* a held small thing keeps its touches, a large one loses them */
        CHECK_INT(work.flags & COLLISION_TOUCHED,
                  i == 0 ? COLLISION_TOUCHED : 0);
        CHECK_FLOAT(motion.accel.x, i == 0 ? 1.0F : 0.0F);
        setup_carry();
        editing = TRUE;
        carries[i].step(&task);
        CHECK_INT(sweeps, 0);
        CHECK_INT(registers, 0);
        CHECK_FLOAT(work.pos.y, 20.0F);
        CHECK_INT(work.flags & COLLISION_TOUCHED,
                  i == 0 ? COLLISION_TOUCHED : 0);
    }
}

TEST(a_still_thing_and_touches)
{
    setup_carry();
    carry_step_still(&task);
    CHECK_INT(registers, 1);
    CHECK_INT(work.flags, 0);
    CHECK_FLOAT(motion.accel.y, 0.0F);
    CHECK_FLOAT(work.pos.y, 20.0F);
    work.flags = COLLISION_TOUCHED | 0x40;
    motion.accel.z = 1.0F;
    frame_redrawing = TRUE;
    object_clear_touch(&work, &motion);
    CHECK_INT(work.flags, COLLISION_TOUCHED | 0x40);
    CHECK_FLOAT(motion.accel.z, 1.0F);
    frame_redrawing = FALSE;
    object_clear_touch(&work, NULL);
    CHECK_INT(work.flags, 0x40);
    CHECK_FLOAT(motion.accel.z, 1.0F);
}

TEST(turning_and_turning_back)
{
    NJS_VECTOR vector = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR want;
    NJS_MATRIX matrix;

    setup();
    work.ang.x = 0x1100;
    work.ang.y = 0x2300;
    work.ang.z = 0x0700;
    njUnitMatrix(&matrix);
    njRotateZ(&matrix, 0x0700);
    njRotateX(&matrix, 0x1100);
    njRotateY(&matrix, 0x2300);
    njCalcVector(&matrix, &vector, &want);
    object_turn(&work, &vector);
    CHECK_NEAR(vector.x, want.x, 0.001F);
    CHECK_NEAR(vector.y, want.y, 0.001F);
    CHECK_NEAR(vector.z, want.z, 0.001F);
    object_turn_back(&work, &vector);
    CHECK_NEAR(vector.x, 1.0F, 0.001F);
    CHECK_NEAR(vector.y, 2.0F, 0.001F);
    CHECK_NEAR(vector.z, 3.0F, 0.001F);
}

static struct task tree_task;
static Bool no_task;
static int resets;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, 0);
    CHECK_INT(level, 3);
    if (no_task) {
        return NULL;
    }
    tree_task.step = step;
    return &tree_task;
}

void placement_reset(void)
{
    resets |= 1;
}

void panel_reset(void)
{
    resets |= 2;
}

void rocket_reset(void)
{
    resets |= 4;
}

void capsule_reset(void)
{
    resets |= 8;
}

void target_reset(void)
{
    resets |= 16;
}

void switch_reset(void)
{
    resets |= 32;
}

void item_reset(void)
{
    resets |= 64;
}

/* the start of a stage */
static void setup_stage(void)
{
    setup();
    stage_textures = TRUE;
    blocks = resets = 0;
    object_init();
    CHECK_INT(resets, 127);
    CHECK_INT(blocks, 1);
}

TEST(a_stages_start)
{
    setup_stage();
    CHECK_PTR(tree_task.draw, tree_task.step);
    tree_task.step(&tree_task);
    CHECK_PTR(drawn, object_tree);
    CHECK_INT(object_tree->evalflags, NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG |
                                          NJD_EVAL_UNIT_SCL | NJD_EVAL_HIDE |
                                          NJD_EVAL_BREAK);
    tree_task.destructor(&tree_task);
    CHECK_INT(blocks, 0);
    CHECK_PTR(object_tree, NULL);
    CHECK_PTR(object_tree_last, NULL);
    resets = 0;
    no_task = TRUE;
    object_init();
    CHECK_INT(resets, 127);
    fail_at = 1;
    resets = 0;
    object_init(); /* no room for the root: nothing is reset */
    CHECK_INT(resets, 0);
    CHECK_PTR(object_tree, NULL);
}

static NJS_MODEL model;
static NJS_OBJECT leaf, model_object;
static NJS_TEXLIST texlist;

static void pose(void)
{
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    work.ang.x = 0x1100;
    work.ang.y = 0x2300;
    work.ang.z = 0x0700;
}

/* the last draw's far corner, for a pose turned about z, x and y, or about
 * z, y and x, and then scaled */
static void check_drawn(const void *object, Bool zyx, Float x, Float y, Float z)
{
    NJS_MATRIX matrix;
    NJS_POINT3 one = {1.0F, 1.0F, 1.0F}, want;

    njUnitMatrix(&matrix);
    njTranslate(&matrix, 10.0F, 20.0F, 30.0F);
    njRotateZ(&matrix, 0x0700);
    if (zyx) {
        njRotateY(&matrix, 0x2300);
        njRotateX(&matrix, 0x1100);
    } else {
        njRotateX(&matrix, 0x1100);
        njRotateY(&matrix, 0x2300);
    }
    njScale(&matrix, x, y, z);
    njCalcPoint(&matrix, &one, &want);
    CHECK_PTR(drawn, object);
    CHECK_NEAR(tip.x, want.x, 0.01F);
    CHECK_NEAR(tip.y, want.y, 0.01F);
    CHECK_NEAR(tip.z, want.z, 0.01F);
    CHECK_INT(_stack_size_, 1);
}

struct start {
    Bool (*start)(struct task *task);
    void (*step)(struct task *task);
    void (*draw)(struct task *task);
    Bool scaled, solid;
};

static const struct start starts[] = {
    {model_start, model_draw, model_draw, FALSE, FALSE},
    {model_start_scaled, model_draw_scaled, model_draw_scaled, TRUE, FALSE},
    {model_start_solid, model_step_solid, model_draw, FALSE, TRUE},
    {model_start_solid_scaled, model_step_solid_scaled, model_draw_scaled, TRUE,
     TRUE},
};

static void setup_start(const struct start *start)
{
    setup();
    pose();
    work.scl.x = 1.0F;
    work.scl.y = 2.0F;
    work.scl.z = -0.5F;
    MODEL(&work)->object = &model_object;
    MODEL(&work)->texlist = &texlist;
}

static void check_start_drawn(const struct start *start)
{
    if (start->scaled) {
        check_drawn(&model_object, FALSE, 2.0F, 3.0F, 0.5F);
    } else {
        check_drawn(&model_object, FALSE, 1.0F, 1.0F, 1.0F);
    }
}

TEST(a_model_with_the_stages_textures)
{
    int i;

    for (i = 0; i < 4; i++) {
        const struct start *start = &starts[i];

        setup_start(start);
        stage_textures = TRUE;
        CHECK_INT(start->start(&task), FALSE);
        CHECK_INT(loads, 0);
        CHECK_PTR(MODEL(&work)->texlist, NULL);
        CHECK_INT(draws, 1);
        check_start_drawn(start);
        CHECK_PTR(task.step, start->step);
        CHECK_PTR(task.draw, start->draw);
        work.flags = COLLISION_TOUCHED;
        task.step(&task);
        CHECK_INT(draws, 2);
        CHECK_INT(registers, start->solid);
        CHECK_INT(work.flags, start->solid ? 0 : COLLISION_TOUCHED);
        task.draw(&task);
        CHECK_INT(draws, 3);
        check_start_drawn(start);
        leaves = TRUE;
        task.step(&task);
        task.draw(&task);
        CHECK_INT(draws, 3);
        CHECK_INT(registers, start->solid);
        leaves = FALSE;
        editing = TRUE; /* a step taken over by the set editor */
        task.step(&task);
        CHECK_INT(registers, start->solid);
        CHECK_INT(draws, 4);
        if (start->solid) {
            void (*destructor)(struct task *task) = task.destructor;

            task.destructor = NULL; /* another one draws it itself */
            task.step(&task);
            CHECK_INT(draws, 4);
            task.destructor = destructor;
        }
        task.destructor(&task);
        CHECK_INT(releases, 0);
    }
}

TEST(a_model_with_its_own_textures)
{
    int i;

    for (i = 0; i < 4; i++) {
        const struct start *start = &starts[i];

        setup_start(start);
        CHECK_INT(start->start(&task), FALSE);
        CHECK_INT(loads, 1);
        CHECK_PTR(texlist_set, &texlist);
        check_start_drawn(start);
        CHECK_PTR(task.step, NULL); /* the kind's own stays */
        CHECK_PTR(task.draw, NULL);
        CHECK_PTR(task.destructor, NULL);
        model_destroy(&task);
        CHECK_INT(releases, 1);
        setup_start(start);
        stage_textures = editing = TRUE;
        CHECK_INT(start->start(&task), FALSE);
        CHECK_PTR(task.step, NULL);
        CHECK_INT(draws, 1);
        leaves = TRUE;
        CHECK_INT(start->start(&task), TRUE);
        CHECK_INT(draws, 1);
    }
}

static NJS_OBJECT pool[4];
static int lent;
static Sint32 added_flags;
static NJS_OBJECT *added;
static int freed, unlinked;
static int is_near;
static Float near_range;

NJS_OBJECT *world_object_alloc(void)
{
    CHECK(lent < 4);
    memset(&pool[lent], 0xff, sizeof pool[0]);
    return &pool[lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    freed++;
}

void world_add(Sint32 flags, struct task *owner, NJS_OBJECT *object)
{
    CHECK_PTR(owner, &task);
    added_flags = flags;
    added = object;
}

void world_remove(struct task *owner, NJS_OBJECT *object)
{
    CHECK_PTR(owner, &task);
    unlinked++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &work.pos);
    near_range = radius;
    return is_near;
}

static void setup_world(void)
{
    setup_stage();
    pose();
    lent = freed = unlinked = 0;
    is_near = 0;
    added = NULL;
    model.r = 5.0F;
    model_object.model = &model;
    model_object.child = &leaf;
    model_object.sibling = NULL;
    model_object.evalflags =
        NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    WORLD_MODEL(&work)->model = &model_object;
    WORLD_MODEL(&work)->texlist = &texlist;
}

static void check_posed(const NJS_OBJECT *object)
{
    CHECK_FLOAT(object->pos[0], work.pos.x);
    CHECK_FLOAT(object->pos[1], work.pos.y);
    CHECK_FLOAT(object->pos[2], work.pos.z);
    CHECK_INT(object->ang[0], work.ang.x);
    CHECK_INT(object->ang[1], work.ang.y);
    CHECK_INT(object->ang[2], work.ang.z);
}

TEST(a_solid_model_joins_the_stages_tree)
{
    NJS_OBJECT *copies[3];
    struct world_model_vars vars[3];
    int i;

    setup_world();
    for (i = 0; i < 3; i++) {
        WORLD_MODEL(&work)->model = &model_object;
        WORLD_MODEL(&work)->texlist = &texlist;
        CHECK_INT(model_start_world(&task), FALSE);
        vars[i] = *WORLD_MODEL(&work);
        copies[i] = vars[i].model;
        CHECK_PTR(vars[i].world, &pool[i]);
        CHECK_PTR(vars[i].texlist, NULL);
        CHECK(copies[i] != &model_object);
    }
    CHECK_INT(loads, 0);
    CHECK_PTR(added, &pool[2]);
    CHECK_PTR(pool[0].model, &model);
    CHECK_PTR(pool[0].child, &leaf);
    CHECK_PTR(copies[0]->model, &model);
    check_posed(&pool[0]);
    check_posed(copies[0]);
    CHECK_FLOAT(pool[0].scl[0], 1.0F);
    CHECK_FLOAT(pool[0].scl[1], 1.0F);
    CHECK_FLOAT(pool[0].scl[2], 1.0F);
    CHECK_INT(pool[0].evalflags, NJD_EVAL_UNIT_SCL);
    CHECK_INT(blocks, 4);
    CHECK_PTR(object_tree->child, copies[0]);
    CHECK_PTR(copies[0]->sibling, copies[1]);
    CHECK_PTR(copies[1]->sibling, copies[2]);
    CHECK_INT(object_tree->evalflags & NJD_EVAL_BREAK, 0);
    CHECK_INT(draws, 0);
    task.step(&task); /* the tree draws it */
    CHECK_INT(draws, 0);
    CHECK_PTR(task.draw, NULL);
    /* the middle one, the last, then the first go */
    *WORLD_MODEL(&work) = vars[1];
    task.destructor(&task);
    CHECK_PTR(copies[0]->sibling, copies[2]);
    *WORLD_MODEL(&work) = vars[2];
    task.destructor(&task);
    CHECK_PTR(object_tree_last, copies[0]);
    *WORLD_MODEL(&work) = vars[0];
    task.destructor(&task);
    CHECK_PTR(object_tree_last, object_tree);
    CHECK(object_tree->evalflags & NJD_EVAL_BREAK);
    CHECK_INT(blocks, 1);
    CHECK_INT(freed, 3);
    CHECK_INT(unlinked, 3);
    CHECK_INT(releases, 0);
    /* and the tree takes another */
    WORLD_MODEL(&work)->model = &model_object;
    model_start_world(&task);
    CHECK_PTR(object_tree->child, WORLD_MODEL(&work)->model);
    CHECK_INT(object_tree->evalflags & NJD_EVAL_BREAK, 0);
    /* the tree's end takes its copies along */
    object_tree_destroy(&tree_task);
    CHECK_INT(blocks, 0);
    task.destructor(&task);
    CHECK_INT(blocks, 0);
}

TEST(a_first_child_that_ends_leaves_the_rest)
{
    struct world_model_vars vars;
    NJS_OBJECT *second;

    setup_world();
    model_start_world(&task);
    vars = *WORLD_MODEL(&work);
    WORLD_MODEL(&work)->model = &model_object;
    model_start_world(&task);
    second = WORLD_MODEL(&work)->model;
    *WORLD_MODEL(&work) = vars;
    task.destructor(&task);
    CHECK_PTR(object_tree->child, second);
    CHECK_PTR(object_tree_last, second);
    CHECK_INT(object_tree->evalflags & NJD_EVAL_BREAK, 0);
}

/* a copy takes its model's sibling too, though the tree links its copies by
 * theirs: the last copy draws it, one before the last loses it, and it
 * stays as the root's child once the copies are gone, for the tree's end
 * to free. no model on the disc is known to have one */
TEST(a_solid_model_with_a_sibling_leaves_it_in_the_tree)
{
    static NJS_OBJECT other;

    setup_world();
    model_object.sibling = &other;
    model_start_world(&task);
    CHECK_PTR(object_tree->child->sibling, &other);
    task.destructor(&task);
    CHECK_PTR(object_tree->child, &other);
    CHECK_INT(object_tree->evalflags & NJD_EVAL_BREAK, 0);
}

TEST(a_solid_models_size)
{
    static const struct {
        Float radius;
        Sint32 size;
    } sizes[] = {
        {3.0F, WORLD_SMALL},  {3.1F, WORLD_MEDIUM}, {10.0F, WORLD_MEDIUM},
        {10.1F, WORLD_LARGE}, {20.0F, WORLD_LARGE}, {20.1F, WORLD_HUGE},
    };
    int i;

    for (i = 0; i < 6; i++) {
        setup_world();
        model.r = sizes[i].radius;
        model_start_world(&task);
        CHECK_INT(added_flags, sizes[i].size | WORLD_SOLID);
    }
}

TEST(a_solid_model_draws_itself_without_the_tree)
{
    int i;

    for (i = 0; i < 3; i++) {
        setup_world();
        work.flags = 0x40;
        switch (i) {
        case 0:
            stage_textures = FALSE;
            break;
        case 1:
            fail_at = 1; /* no room for a copy */
            break;
        case 2:
            object_tree_destroy(&tree_task);
            break;
        }
        CHECK_INT(model_start_world(&task), FALSE);
        CHECK_INT(loads, i == 0);
        CHECK_INT(draws, 0);
        work.pos.x = 24.0F;
        work.pos.y = 25.0F;
        work.pos.z = 26.0F;
        work.ang.x = 8;
        work.ang.y = 9;
        work.ang.z = 10;
        is_near = 1;
        task.step(&task);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn, &model_object);
        CHECK_PTR(texlist_set, i == 0 ? &texlist : NULL);
        check_posed(&pool[0]);
        CHECK_FLOAT(near_range, 21.0F);
        CHECK_INT(work.flags, WORLD_TESTED | 0x40);
        is_near = 0;
        task.step(&task);
        CHECK_INT(work.flags, 0x40);
        pose();
        task.draw(&task);
        check_drawn(&model_object, TRUE, 1.0F, 1.0F, 1.0F);
        leaves = TRUE;
        task.step(&task);
        CHECK_INT(draws, 3);
        CHECK_INT(model_start_world(&task), TRUE);
        CHECK_INT(lent, 1);
        task.destructor(&task);
        CHECK_INT(releases, i == 0);
        CHECK_INT(freed, 1);
        CHECK_INT(unlinked, 1);
    }
}

TEST(a_solid_model_in_the_set_editor)
{
    setup_world();
    editing = TRUE;
    CHECK_INT(model_start_world(&task), FALSE);
    CHECK_INT(lent, 0);
    CHECK_PTR(added, NULL);
    CHECK_INT(blocks, 1);
    task.step(&task);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(at.x, 10.0F);
    task.destructor(&task);
    CHECK_INT(freed, 0);
}

TEST(an_action_plays_round)
{
    static NJS_MOTION action_motion;
    static NJS_ACTION action = {&model_object, &action_motion};
    int own;

    action_motion.nbFrame = 2;
    for (own = 0; own < 2; own++) {
        setup();
        pose();
        stage_textures = !own;
        ACTION(&work)->action = &action;
        ACTION(&work)->texlist = &texlist;
        CHECK_INT(model_start_action(&task), FALSE);
        CHECK_INT(loads, own);
        CHECK_INT(draws, 0);
        task.step(&task);
        CHECK_FLOAT(drawn_frame, 0.0F);
        CHECK_PTR(texlist_set, own ? &texlist : NULL);
        check_drawn(&action, FALSE, 1.0F, 1.0F, 1.0F);
        task.step(&task);
        CHECK_FLOAT(drawn_frame, 1.0F);
        CHECK_FLOAT(ACTION(&work)->frame, 0.0F);
        task.draw(&task);
        CHECK_INT(draws, 3);
        CHECK_FLOAT(ACTION(&work)->frame, 0.0F);
        leaves = TRUE;
        task.step(&task);
        CHECK_INT(draws, 3);
        CHECK_INT(model_start_action(&task), TRUE);
        task.destructor(&task);
        CHECK_INT(releases, own);
    }
}

TEST(shapes_scale)
{
    static struct collision_shape shapes[3];
    int i;

    setup();
    for (i = 0; i < 3; i++) {
        shapes[i].radius = shapes[i].size_y = shapes[i].size_z = 10.0F;
        shapes[i].center.x = shapes[i].center.y = shapes[i].center.z = 1.0F;
    }
    collision.shapes = shapes;
    collision.count = 2;
    work.scl.x = 1.0F;
    work.scl.y = 2.0F;
    work.scl.z = -0.5F;
    object_scale_shapes(&work);
    for (i = 0; i < 2; i++) {
        CHECK_FLOAT(shapes[i].radius, 20.0F);
        CHECK_FLOAT(shapes[i].size_y, 30.0F);
        CHECK_FLOAT(shapes[i].size_z, 5.0F);
        CHECK_FLOAT(shapes[i].center.x, 2.0F);
        CHECK_FLOAT(shapes[i].center.y, 3.0F);
        CHECK_FLOAT(shapes[i].center.z, 0.5F);
    }
    CHECK_FLOAT(shapes[2].radius, 10.0F);
    work.scl.x = work.scl.y = work.scl.z = -3.0F;
    collision.count = 0;
    object_scale_shapes(&work);
    CHECK_FLOAT(work.scl.x, -3.0F); /* no shape, no limit */
    collision.count = 1;
    object_scale_shapes(&work);
    CHECK_FLOAT(work.scl.x, -1.0F);
    CHECK_FLOAT(work.scl.y, -1.0F);
    CHECK_FLOAT(work.scl.z, -1.0F);
    CHECK_FLOAT(shapes[0].radius, 0.0F);
    CHECK_FLOAT(shapes[0].size_y, 0.0F);
    CHECK_FLOAT(shapes[0].size_z, 0.0F);
}

TEST(a_model_put_in_the_world)
{
    static NJS_OBJECT other;

    setup_world();
    model_object.sibling = &other;
    CHECK_PTR(object_add_world(&model_object, &task, 0x77), &pool[0]);
    CHECK_INT(added_flags, 0x77);
    CHECK_PTR(added, &pool[0]);
    check_posed(&pool[0]);
    CHECK_INT(pool[0].evalflags, NJD_EVAL_UNIT_SCL);
    CHECK_PTR(pool[0].model, &model);
    CHECK_PTR(pool[0].child, &leaf);
    CHECK_PTR(pool[0].sibling, &other);
}
