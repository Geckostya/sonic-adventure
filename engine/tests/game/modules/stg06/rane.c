/* modules/stg06/rane.c: the deck's sections, their lifts and panels, and how
 * one breaks away */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg06/rane.c"

typedef Sint32 Wide; /* the Sint32 of the game's headers here */
#undef Sint32

#define CHILD_SHAPES 8
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define LIFT CHILD(1)
#define PANEL_WORK CHILD(1)
#define PANEL_TASK (&children[1].task)

NJS_VECTOR world_gravity = {0.0F, -1.0F, 0.0F};

static NJS_MATRIX stack[16];
static struct task_work hero;
static NJS_OBJECT world_section, kid, sibling;
static NJS_MODEL world_model;
static struct task_spec *panels;
static Bool leaves, editing, near;
static Float asked_range;
static int adds, removes, frees, orphaned, dropped, stepped, lit;
static int trees, dusts, blasts, sounds, last_sound;
static NJS_OBJECT *drawn;
static NJS_POINT3 drawn_at, drawn_x, drawn_y, drawn_z, blast_at, sound_at;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    CHECK_FLOAT(range, 9060100.0F); /* 3010 squared */
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK(task == TASK || task == PANEL_TASK);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, TASK);
    dropped++;
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &IT->pos);
    asked_range = range;
    return near;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(step == aclift_step);
    if (task != NULL) {
        parent->child = task;
        task->parent = parent;
        task->work->pos = parent->work->pos;
        task->work->ang = parent->work->ang;
    }
    return task;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    CHECK_PTR(parent, TASK);
    panels = spec;
    return NULL;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK(task == TASK || task == PANEL_TASK);
    orphaned++;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_section, 0x55, sizeof world_section);
    return &world_section;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_section);
    frees++;
    CHECK_INT(frees, removes); /* out of the world first */
}

void world_add(Wide flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT((int)flags, (int)(WORLD_LARGE | WORLD_MOVES));
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &world_section);
    adds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &world_section);
    removes++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 64);
    last_sound = se;
    sound_at.x = x;
    sound_at.y = y;
    sound_at.z = z;
    sounds++;
    return 0;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(scale, 15.0F);
    blast_at.x = x;
    blast_at.y = y;
    blast_at.z = z;
    blasts++;
}

void dust_create_glow(struct dust_params *params)
{
    CHECK_PTR(params, &rane_dust);
    dusts++;
}

void draw_highlight_near(struct task_work *work, Sint16 characters)
{
    CHECK(work == IT || work == PANEL_WORK);
    CHECK_INT(characters, ALL_CHARACTERS);
    CHECK_INT(lit, FALSE);
    lit = TRUE;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha + red + green + blue, 0.0F);
    CHECK_INT(lit, TRUE);
    lit = FALSE;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

static int lit_trees;

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_x = placed(1.0F, 0.0F, 0.0F);
    drawn_y = placed(0.0F, 1.0F, 0.0F);
    drawn_z = placed(0.0F, 0.0F, 1.0F);
    trees++;
    lit_trees += lit;
}

static void (*const steps[RANE_KINDS])(struct task *task) = {
    rane_a_step, rane_b_step, rane_c_step, rane_d_step,
    rane_e_step, rane_f_step, ana_a_step,  ana_b_step};

/* a section of a kind at 1000, 200, 300, not yet stepped. player 0 stands
 * 300 from it. it breaks away with a scale y below 0 */
static void place(int kind, Float breaks)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    player_work[0] = &hero;
    world_model.r = 40.0F;
    leaves = editing = near = lit = FALSE;
    edit_mode = 0;
    panels = NULL;
    adds = removes = frees = orphaned = dropped = stepped = 0;
    trees = lit_trees = dusts = blasts = sounds = last_sound = 0;
    rane_world_objects[kind]->model = &world_model;
    rane_world_objects[kind]->evalflags =
        NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    rane_world_objects[kind]->child = &kid;
    rane_world_objects[kind]->sibling = &sibling;
    task_create(TASK_WORK, 2, steps[kind]);
    IT->pos.x = 1000.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->ang.x = IT->ang.y = IT->ang.z = 5;
    IT->scl.y = breaks;
    IT->scl.z = 7.0F;
    hero.pos = IT->pos;
    hero.pos.z += 300.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* its steps until it leaves a mode */
static int steps_in(int mode)
{
    int count = 0;

    while (IT->mode == mode) {
        CHECK(count++ < 1000);
        run(1);
    }
    return count;
}

/* a section of kind B, which carries nothing, in mode */
static void begin(int mode)
{
    place(RANE_B, -1.0F);
    run(1);
    IT->mode = (Sint8)mode;
}

/* ---- each kind's start --------------------------------------------------- */

TEST(each_kind_starts_with_its_parts)
{
    static struct task_spec *const specs[RANE_KINDS] = {
        rane_panels_a, NULL,          rane_panels_b, rane_panels_b,
        rane_panels_c, rane_panels_c, rane_panels_a, NULL};
    static const struct {
        Bool lifts;
        Float x, y;
    } lifts[RANE_KINDS] = {{FALSE, 0.0F, 0.0F},     {FALSE, 0.0F, 0.0F},
                           {FALSE, 0.0F, 0.0F},     {TRUE, 1000.0F, 299.0F},
                           {FALSE, 0.0F, 0.0F},     {TRUE, 910.0F, 269.0F},
                           {TRUE, 1030.0F, 299.0F}, {TRUE, 1000.0F, 279.0F}};
    int i;

    for (i = 0; i < RANE_KINDS; i++) {
        place(i, 0.0F);
        run(1);
        CHECK_INT(IT->mode, RANE_WAIT);
        CHECK_INT(IT->submode, i);
        CHECK_INT(IT->ang.x | IT->ang.y | IT->ang.z, 0);
        CHECK_PTR(panels, specs[i]);
        CHECK_INT(adds, 1);
        CHECK_PTR(world_section.model, &world_model);
        CHECK_PTR(world_section.child, &kid);
        CHECK_PTR(world_section.sibling, &sibling);
        CHECK_INT((int)world_section.evalflags, NJD_EVAL_UNIT_SCL);
        CHECK_FLOAT(world_section.scl[0], 1.0F);
        CHECK_FLOAT(world_section.scl[1], 1.0F);
        CHECK_FLOAT(world_section.scl[2], 1.0F);
        CHECK_FLOAT(world_section.pos[0], 1000.0F);
        CHECK_FLOAT(world_section.pos[1], 200.0F);
        CHECK_FLOAT(world_section.pos[2], 300.0F);
        CHECK_INT(world_section.ang[0], 0);
        CHECK_INT(world_section.ang[1], 0);
        CHECK_INT(world_section.ang[2], 0);
        CHECK_INT(made, lifts[i].lifts ? 2 : 1);
        if (lifts[i].lifts) {
            CHECK_FLOAT(LIFT->pos.x, lifts[i].x);
            CHECK_FLOAT(LIFT->pos.y, lifts[i].y);
            CHECK_FLOAT(LIFT->pos.z, 262.0F);
            CHECK_FLOAT(LIFT->scl.z, 7.0F);
            CHECK_INT(LIFT->ang.y, 0x8000);
        }
        CHECK_INT(trees, 0);
        run(1);
        CHECK_PTR(drawn, rane_kinds[i].object);
        TASK->destructor(TASK);
        CHECK_INT(frees, 1);
        CHECK_INT(orphaned, 1);
    }
}

TEST(a_section_does_without_its_lift)
{
    place(RANE_D, 0.0F);
    no_tasks = TRUE;
    run(1);
    CHECK_INT(made, 1);
    CHECK_PTR(panels, rane_panels_b);
}

TEST(the_editor_draws_each_kind_unturned)
{
    int i;

    for (i = 0; i < RANE_KINDS; i++) {
        place(i, -1.0F);
        edit_mode = 1;
        run(1);
        CHECK_PTR(drawn, rane_kinds[i].object);
        CHECK_INT(IT->ang.x | IT->ang.y | IT->ang.z, 0);
        CHECK_INT(adds + made, 1);
        VARS(IT)->object = &kid; /* it keeps one it has */
        run(1);
        CHECK_PTR(drawn, &kid);
        leaves = TRUE;
        run(1);
        CHECK_INT(trees, 2);
        edit_mode = 0;
        run(1);
        CHECK_INT(adds, 0);
        editing = TRUE;
        VARS(IT)->world = &world_section;
        rane_destroy(TASK);
        CHECK_INT(frees, 0);
        CHECK_INT(orphaned, 1);
    }
}

TEST(the_panels_stand_off_their_sections)
{
    static struct task_spec *const tables[3] = {rane_panels_a, rane_panels_b,
                                                rane_panels_c};
    static const int counts[3] = {2, 4, 2};
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; tables[i][j].step; j++) {
            CHECK(tables[i][j].step == rane_panel_step);
            CHECK_FLOAT(tables[i][j].pos.z, j % 2 ? -115.0F : 115.0F);
            CHECK_FLOAT(tables[i][j].pos.y, i == 2 ? 50.0F : 80.0F);
            CHECK(tables[i][j].var == (Wide)&rane_panel_object);
        }
        CHECK_INT(j, counts[i]);
    }
}

/* ---- a section that breaks away ------------------------------------------ */

TEST(a_section_waits_for_player_0)
{
    begin(RANE_WAIT);
    run(1);
    CHECK_INT(IT->mode, RANE_WAIT);
    CHECK_INT(trees, 1);
    CHECK_INT(stepped, 1);
    hero.pos.z -= 0.1F;
    run(1);
    CHECK_INT(IT->mode, RANE_RUMBLE);
    CHECK_INT(last_sound, 160);
    CHECK_FLOAT(sound_at.x, 1000.0F);
    CHECK_FLOAT(sound_at.y, 200.0F);
    CHECK_FLOAT(sound_at.z, 300.0F);
    place(RANE_B, 0.0F); /* one that stays */
    run(1);
    hero.pos = IT->pos;
    run(5);
    CHECK_INT(IT->mode, RANE_WAIT);
    CHECK_INT(sounds, 0);
    CHECK_INT(lit_trees, 0);
}

TEST(a_section_is_tested_with_a_player_near)
{
    begin(RANE_WAIT);
    IT->flags = 1;
    near = TRUE;
    IT->pos.y = 190.0F;
    IT->ang.z = 9;
    run(1);
    CHECK_FLOAT(asked_range, 90.0F);
    CHECK_INT(IT->flags, 1 | WORLD_TESTED);
    CHECK_FLOAT(world_section.pos[1], 190.0F);
    CHECK_INT(world_section.ang[2], 9);
    near = FALSE;
    run(1);
    CHECK_INT(IT->flags, 1);
}

TEST(a_section_rumbles_drops_and_holds)
{
    begin(RANE_RUMBLE);
    CHECK_INT(steps_in(RANE_RUMBLE), 31);
    CHECK_INT(IT->mode, RANE_DROP);
    CHECK_INT(last_sound, 176);
    CHECK_FLOAT(IT->pos.y, 200.0F);
    CHECK_INT(steps_in(RANE_DROP), 11);
    CHECK_INT(IT->mode, RANE_HOLD);
    CHECK_FLOAT(IT->pos.y, 180.0F);
    CHECK_FLOAT(world_section.pos[1], 180.0F);
    CHECK_INT(steps_in(RANE_HOLD), 61);
    CHECK_INT(IT->mode, RANE_SINK);
    CHECK_FLOAT(IT->pos.y, 180.0F);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(trees, 103);
    CHECK_INT(lit_trees, 103);
    CHECK_INT(stepped, 103);
    CHECK_INT(sounds, 1);
}

TEST(a_section_sinks_faster_deep_down)
{
    begin(RANE_SINK);
    IT->pos.y = -79.5F;
    run(1);
    CHECK_FLOAT(IT->pos.y, -80.0F);
    run(1);
    CHECK_FLOAT(IT->pos.y, -80.5F);
    run(1);
    CHECK_FLOAT(IT->pos.y, -84.5F);
    CHECK_FLOAT(world_section.pos[1], -84.5F);
    CHECK_INT(lit_trees, 3);
    IT->pos.y = -350.0F;
    run(1);
    CHECK_INT(blasts, 0);
    CHECK_FLOAT(IT->pos.y, -354.0F);
    run(1);
    CHECK_INT(blasts, 1);
    CHECK_FLOAT(blast_at.x, 1000.0F);
    CHECK_FLOAT(blast_at.y, -354.0F);
    CHECK_FLOAT(blast_at.z, 300.0F);
    CHECK_INT(last_sound, 177);
    CHECK_INT(dropped, 1);
    CHECK_INT(frees, 1);
    CHECK_INT(orphaned, 1);
    CHECK_FLOAT(IT->pos.y, -354.0F);
    /* the original's destructor frees its world object again; the repair
     * forgot it at the first free */
    TASK->destructor(TASK);
    CHECK_INT(frees, 1);
}

TEST(a_stopped_section_does_nothing)
{
    begin(RANE_STOP);
    run(3);
    CHECK_INT(trees + stepped, 0);
}

/* ---- a panel ------------------------------------------------------------- */

/* a section of kind B and one panel of it, past its first step */
static void begin_panel(int mode)
{
    begin(mode);
    task_create(TASK_WORK, 2, rane_panel_step);
    PANEL_TASK->parent = TASK;
    PANEL_WORK->pos = IT->pos;
    PANEL_WORK->pos.y += 80.0F;
    STEP_CHILD(1);
    CHECK_INT(PANEL_WORK->mode, RANE_WAIT);
    CHECK_INT(trees + registered, 0);
}

TEST(a_panel_follows_its_sections_mode)
{
    int mode;

    for (mode = RANE_WAIT; mode <= RANE_SINK; mode++) {
        begin_panel(RANE_STOP);
        PANEL_WORK->mode = (Sint8)mode;
        STEP_CHILD(1);
        CHECK_INT(PANEL_WORK->mode, RANE_STOP);
        CHECK_INT(registered, 1);
        CHECK_INT(trees, 1);
        CHECK_PTR(drawn, &rane_panel_object);
        CHECK_INT(lit_trees, mode > RANE_RUMBLE);
        CHECK_INT(dusts, mode == RANE_RUMBLE);
        CHECK_NEAR(PANEL_WORK->pos.y,
                   280.0F - (mode == RANE_RUMBLE ? 0.1F
                             : mode == RANE_DROP ? 2.0F
                             : mode == RANE_SINK ? 0.5F
                                                 : 0.0F),
                   1e-4F);
        STEP_CHILD(1);
        CHECK_INT(trees, 1);
    }
}

TEST(a_rumbling_sections_panel_swings_open)
{
    int i;

    begin_panel(RANE_RUMBLE);
    world_gravity.y = -3.0F;
    STEP_CHILD(1);
    CHECK_INT(PANEL_WORK->ang.y, 0);
    for (i = 1; i <= 60; i++) {
        STEP_CHILD(1);
    }
    CHECK_NEAR((Float)PANEL_WORK->ang.y, 60.0F * 273.0F, 5.0F);
    STEP_CHILD(1);
    STEP_CHILD(1);
    CHECK_INT(PANEL_WORK->ang.y, 0x4000);
    CHECK_NEAR(PANEL_WORK->pos.y, 280.0F - 6.2F, 1e-3F);
    CHECK_FLOAT(rane_dust.speed.y, 3.0F);
    CHECK_NEAR(rane_dust.pos.y, 280.0F - 6.2F, 1e-3F);
    CHECK_INT(dusts, 62);
    world_gravity.y = -1.0F;
}

/* ---- the draw ------------------------------------------------------------ */

TEST(a_section_turns_about_z_then_x_then_y)
{
    begin(RANE_WAIT);
    IT->ang.z = 0x4000;
    IT->ang.x = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_at, 1000.0F, 200.0F, 300.0F);
    /* x to y, y to z, and z to x */
    CHECK_AT(drawn_x, 1000.0F, 201.0F, 300.0F);
    CHECK_AT(drawn_y, 1000.0F, 200.0F, 301.0F);
    CHECK_AT(drawn_z, 1001.0F, 200.0F, 300.0F);
    IT->ang.x = IT->ang.z = 0;
    IT->ang.y = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_z, 1001.0F, 200.0F, 300.0F);
}
