/* modules/adv00/casino_ornament.c: the ornament's scrolls and its blink, the
 * lamps' shifts and sweeps, and both by day */
#include "check.h"

#include "adv00/casino_ornament.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define ROW CHILD(1)
#define ROW_TASK (&children[1].task)
#define TREES 5
#define UNLIT NJD_FLAG_IGNORE_LIGHT

static NJS_MATRIX stack[16];
static int stage_act, story_time;
static int stepped, orphaned, trees, draws, saves;
static NJS_OBJECT *tree_order[8];
static NJS_MODEL *model_order[16];
static NJS_POINT3 drawn_at[16], drawn_side[16];
static Uint32 set_and, set_or, clear_and, clear_or, control;
static Bool glows[16];

/* each tree: a root, its child, and the child's sibling, each with two
 * materials */
static NJS_OBJECT *const roots[TREES] = {&casino_ornament_object, &dat_0caa7778,
                                         &dat_0caab730, &dat_0caadbac,
                                         &casino_lamps_object};
static NJS_OBJECT kids[TREES][LAMPS];
static NJS_MODEL models[TREES][1 + LAMPS];
static NJS_MATERIAL mats[TREES][1 + LAMPS][2];

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

int story_get_time(void)
{
    return story_time;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(step == casino_lamps_init);
    task->parent = parent;
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &ss_casino_texlist);
    return 1;
}

void draw_control_save(void)
{
    CHECK_INT(saves, 0);
    saves |= 1;
}

void draw_attr_save(void)
{
    saves |= 2;
}

void draw_attr_restore(void)
{
    CHECK(saves & 2);
    saves &= ~2;
}

void draw_control_restore(void)
{
    CHECK_INT(saves, 1);
    saves = 0;
}

/* the ornament and the lamps draw with one bit forced, on or off */
static void check_attrs(void)
{
    CHECK_INT(saves, 3);
    CHECK_INT((int)control, NJD_CONTROL_3D_CONSTANT_ATTR);
    if (set_or == UNLIT) {
        CHECK_INT((int)set_and, 0);
        CHECK_INT((int)clear_and, UNLIT);
        CHECK_INT((int)clear_or, 0);
    } else {
        CHECK_INT((int)set_or, 0);
        CHECK_INT((int)set_and, UNLIT);
        CHECK_INT((int)clear_and, 0);
        CHECK_INT((int)clear_or, UNLIT);
    }
}

void draw_tree(NJS_OBJECT *object)
{
    if (saves) {
        check_attrs();
        glows[0] = set_or == UNLIT;
    }
    tree_order[trees++ % 8] = object;
}

void draw_model(NJS_MODEL *model)
{
    CHECK_INT(saves, 3);
    if (draws % (1 + LAMPS)) {
        check_attrs();
        glows[draws % (1 + LAMPS)] = set_or == UNLIT;
    }
    model_order[draws % (1 + LAMPS)] = model;
    drawn_at[draws % (1 + LAMPS)] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % (1 + LAMPS)] = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_control_set(Uint32 flags)
{
    control = flags;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    set_and = and_attr;
    set_or = or_attr;
}

void draw_attr_clear(Uint32 and_attr, Uint32 or_attr)
{
    clear_and = and_attr;
    clear_or = or_attr;
}

/* the ornament at a time of day, with every material holding attr, not yet
 * stepped */
static void place(int at, Uint32 attr)
{
    int i, j;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(kids, 0, sizeof kids);
    memset(casino_lamps_lit, 0, sizeof casino_lamps_lit);
    stage_act = 0x1a02;
    story_time = at;
    stepped = orphaned = trees = draws = saves = 0;
    for (i = 0; i < TREES; i++) {
        roots[i]->model = &models[i][0];
        roots[i]->child = &kids[i][0];
        roots[i]->sibling = NULL;
        for (j = 0; j < LAMPS; j++) {
            kids[i][j].model = &models[i][1 + j];
            kids[i][j].sibling = j < LAMPS - 1 ? &kids[i][j + 1] : NULL;
        }
        for (j = 0; j <= LAMPS; j++) {
            models[i][j].mats = mats[i][j];
            models[i][j].nbMat = 2;
            mats[i][j][0].attrflags = mats[i][j][1].attrflags = attr;
        }
    }
    task_create(TASK_WORK, 2, casino_ornament_init);
    IT->ang.x = IT->ang.y = IT->ang.z = 5;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the attrflags all of a tree's materials share */
static Uint32 tree_attr(int tree)
{
    Uint32 attr = mats[tree][0][0].attrflags;
    int i;

    for (i = 0; i <= LAMPS; i++) {
        CHECK_INT((int)mats[tree][i][0].attrflags, (int)attr);
        CHECK_INT((int)mats[tree][i][1].attrflags, (int)attr);
    }
    return attr;
}

/* ---- its start ----------------------------------------------------------- */

TEST(by_night_all_but_the_ornament_ignore_the_light)
{
    int i;

    place(TIME_NIGHT, 0x5);
    run(1);
    CHECK_INT(IT->ang.x | IT->ang.y | IT->ang.z, 0);
    for (i = 0; i < TREES; i++) {
        CHECK_INT((int)tree_attr(i), i ? 0x5 | UNLIT : 0x5);
    }
    place(TIME_NIGHT, 0x5 | UNLIT);
    run(1);
    CHECK_INT((int)tree_attr(0), 0x5);
    CHECK_INT(made, 2);
    CHECK_INT(IT->mode, ORNAMENT_SCROLL);
    TASK->destructor(TASK);
    CHECK_INT(orphaned, 1);
}

TEST(by_day_it_stands_still_in_the_light)
{
    static const int times[2] = {TIME_DAY, TIME_EVENING};
    int i, j;

    for (i = 0; i < 2; i++) {
        place(times[i], 0x5 | UNLIT);
        run(1);
        CHECK_INT(made, 1);
        for (j = 0; j < TREES; j++) {
            CHECK_INT((int)tree_attr(j), 0x5);
        }
        run(1);
        CHECK_INT(trees, 5);
        for (j = 0; j < 3; j++) {
            CHECK_PTR(tree_order[j], roots[1 + j]);
        }
        CHECK_PTR(tree_order[3], &casino_ornament_object);
        CHECK_PTR(tree_order[4], &casino_lamps_object);
        TASK->draw(TASK);
        CHECK_INT(trees, 10);
        stage_act++;
        run(1); /* it doesn't mind the act */
        CHECK_INT(killed, 0);
    }
}

/* ---- by night ------------------------------------------------------------ */

static void begin(void)
{
    place(TIME_NIGHT, 0);
    run(1);
}

TEST(it_ends_with_its_act)
{
    begin();
    run(1);
    CHECK_INT(trees, 4);
    CHECK_INT(stepped, 1);
    stage_act++;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(trees, 4);
}

TEST(it_scrolls_and_blinks_361_steps_each)
{
    int i;

    begin();
    for (i = 1; i <= 360; i++) {
        run(1);
        CHECK_INT(IT->mode, ORNAMENT_SCROLL);
        CHECK_INT(glows[0], TRUE);
    }
    run(1);
    CHECK_INT(IT->mode, ORNAMENT_BLINK);
    CHECK_INT(glows[0], TRUE);
    for (i = 1; i <= 360; i++) {
        run(1);
        CHECK_INT(IT->mode, ORNAMENT_BLINK);
        CHECK_INT(glows[0], i % 60 < 30);
    }
    run(1);
    CHECK_INT(IT->mode, ORNAMENT_SCROLL);
    CHECK_INT(glows[0], TRUE);
    run(360);
    CHECK_INT(IT->mode, ORNAMENT_SCROLL);
    run(1);
    CHECK_INT(IT->mode, ORNAMENT_BLINK);
    CHECK_PTR(tree_order[(trees - 4) % 8], &casino_ornament_object);
}

static NJS_COLOR uvs[4][3];
static struct uv_group groups[2] = {{uvs[0], 3}, {uvs[1], 2}};

/* a scroll of the two groups */
static void set_scroll(struct ornament_scroll *scroll, Uint32 flags, int delay,
                       int speed)
{
    memset(uvs, 0, sizeof uvs);
    memset(scroll, 0, sizeof *scroll);
    scroll->groups = groups;
    scroll->count = 2;
    scroll->flags = (Sint16)flags;
    scroll->delay = (Sint16)delay;
    scroll->speed = (Sint16)speed;
}

TEST(only_the_part_scrolls_as_it_blinks)
{
    begin();
    set_scroll(&scroll_0, SCROLL_U | SCROLL_FORWARD, 0, 1);
    run(1);
    CHECK_INT(uvs[0][0].tex.u, 1);
    set_scroll(&scroll_1, SCROLL_U | SCROLL_FORWARD, 0, 1);
    scroll_0.count = 0;
    run(1);
    CHECK_INT(uvs[0][0].tex.u, 1);
    IT->mode = ORNAMENT_BLINK;
    run(1);
    CHECK_INT(uvs[0][0].tex.u, 1);
    set_scroll(&scroll_2, SCROLL_U | SCROLL_FORWARD, 0, 1);
    run(1);
    CHECK_INT(uvs[0][0].tex.u, 1);
    IT->mode = ORNAMENT_SCROLL;
    scroll_1.count = 0;
    run(1);
    CHECK_INT(uvs[0][0].tex.u, 2);
}

TEST(a_scroll_moves_its_groups_one_way)
{
    static const struct {
        Uint32 flags;
        int u, v;
    } cases[] = {{SCROLL_U | SCROLL_FORWARD, 100, 0},
                 {SCROLL_U, -100, 0},
                 {SCROLL_V | SCROLL_FORWARD, 0, 100},
                 {SCROLL_V, 0, -100},
                 {SCROLL_FORWARD, 0, 0},
                 {SCROLL_U | SCROLL_V | SCROLL_FORWARD, 100, 0}};
    struct ornament_scroll scroll;
    int i, j;

    for (i = 0; i < 6; i++) {
        set_scroll(&scroll, cases[i].flags, 1, 100);
        ornament_scroll_step(&scroll);
        CHECK_INT(uvs[0][0].tex.u | uvs[0][0].tex.v, 0);
        CHECK_INT(scroll.timer, 1);
        ornament_scroll_step(&scroll);
        CHECK_INT(scroll.timer, 0);
        for (j = 0; j < 3; j++) {
            CHECK_INT(uvs[0][j].tex.u, cases[i].u);
            CHECK_INT(uvs[0][j].tex.v, cases[i].v);
        }
        CHECK_INT(uvs[1][1].tex.u, cases[i].u);
        CHECK_INT(uvs[1][2].tex.u | uvs[1][2].tex.v, 0);
        ornament_scroll_step(&scroll);
        ornament_scroll_step(&scroll);
        CHECK_INT(uvs[0][0].tex.u, 2 * cases[i].u);
        ornament_scroll_step(&scroll);
        ornament_scroll_step(&scroll); /* past 255, it goes back by 256 */
        CHECK_INT(scroll.phase, 44);
        CHECK_INT(uvs[0][0].tex.u, cases[i].u * 44 / 100);
        CHECK_INT(uvs[0][0].tex.v, cases[i].v * 44 / 100);
    }
    set_scroll(&scroll, SCROLL_U | SCROLL_FORWARD, 0, 51);
    for (i = 0; i < 5; i++) {
        ornament_scroll_step(&scroll);
    }
    CHECK_INT(uvs[0][0].tex.u, 255);
}

/* ---- the lamps ----------------------------------------------------------- */

static void begin_lamps(void)
{
    place(TIME_NIGHT, UNLIT);
    run(1);
    STEP_CHILD(1);
}

static void step_lamps(int count)
{
    while (count-- > 0) {
        STEP_CHILD(1);
    }
}

/* the lit lamps, a bit each, as the last draw showed them */
static int lit(void)
{
    int bits = 0, i;

    for (i = 0; i < LAMPS; i++) {
        bits |= glows[1 + i] << i;
    }
    return bits;
}

TEST(the_lamps_shift_toward_the_first)
{
    static const int rows[3] = {0x124, 0x092, 0x249};
    int i;

    begin_lamps();
    CHECK_INT((int)tree_attr(4), 0);
    step_lamps(9);
    CHECK_INT(lit(), 0);
    for (i = 0; i < 9; i++) {
        step_lamps(1);
        CHECK_INT(lit(), rows[i % 3]);
        step_lamps(9);
        CHECK_INT(lit(), rows[i % 3]);
    }
}

TEST(the_lamps_sweep_there_and_back)
{
    int i;

    begin_lamps();
    step_lamps(800);
    CHECK_INT(ROW->mode, LAMPS_SHIFT);
    CHECK_INT(lit(), 0x092);
    step_lamps(1);
    CHECK_INT(ROW->mode, LAMPS_SWEEP);
    CHECK_INT(lit(), 0);
    step_lamps(5);
    CHECK_INT(lit(), 0);
    step_lamps(1);
    CHECK_INT(lit(), 1);
    for (i = 2; i <= 10; i++) {
        step_lamps(6);
        CHECK_INT(lit(), (1 << i) - 1);
    }
    for (i = 1; i <= 10; i++) {
        step_lamps(6);
        CHECK_INT(lit(), 0x3ff & ~((1 << i) - 1));
    }
    for (i = 1; i <= 10; i++) {
        step_lamps(6);
        CHECK_INT(lit(), 0x3ff & ~(0x3ff >> i));
    }
    for (i = 1; i <= 10; i++) {
        CHECK_INT(ROW->mode, LAMPS_SWEEP);
        step_lamps(6);
        CHECK_INT(lit(), 0x3ff >> i);
    }
    CHECK_INT(ROW->mode, LAMPS_SHIFT);
    CHECK_INT(ROW->timer, 0);
    step_lamps(10);
    CHECK_INT(lit(), 0x124);
}

TEST(the_lamps_draw_on_their_base)
{
    int i;

    begin_lamps();
    casino_lamps_object.pos[0] = 100.0F;
    casino_lamps_object.pos[1] = 50.0F;
    for (i = 0; i < LAMPS; i++) {
        kids[4][i].pos[2] = 10.0F * (Float)i;
        kids[4][i].ang[1] = i == 3 ? 0x4000 : 0;
    }
    ROW_TASK->draw(ROW_TASK);
    CHECK_INT(draws, 11);
    CHECK_INT(saves, 0);
    CHECK_AT(drawn_at[0], 100.0F, 50.0F, 0.0F);
    for (i = 0; i <= LAMPS; i++) {
        CHECK_PTR(model_order[i], &models[4][i]);
    }
    CHECK_AT(drawn_at[4], 100.0F, 50.0F, 30.0F);
    CHECK_AT(drawn_side[4], 100.0F, 50.0F, 29.0F);
    CHECK_AT(drawn_at[10], 100.0F, 50.0F, 90.0F);
    CHECK_AT(drawn_side[10], 101.0F, 50.0F, 90.0F);
    casino_lamps_object.pos[0] = casino_lamps_object.pos[1] = 0.0F;
}
