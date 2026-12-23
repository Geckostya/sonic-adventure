/* modules/b_egm2/ornament.c: the ornament: its scrolling textures, its
 * blinking light, and its row of lamps */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm2/ornament.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

#define TASK (&children[0].task)
#define WORK CHILD(0)

static NJS_MATRIX stack[16];
static NJS_MODEL lamp_models[LAMPS + 1], tree_models[4];
static NJS_OBJECT lamps[LAMPS], tree_nodes[3];
static NJS_MATERIAL paints[4][2];
static Bool leaving;
static int trees, lamps_drawn, stepped, destroyed;
static Uint32 attr_or, attr_and; /* what draws set and clear now */
static Bool lamp_glows[LAMPS + 1], tree_glows;
static NJS_POINT3 lamp_at[LAMPS + 1], tree_at;

/* ---- the fakes ---------------------------------------------------------- */

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 0, step);

    CHECK_PTR(parent, TASK);
    CHECK_PTR(step, lamps_start);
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
    destroyed++;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    CHECK_FLOAT(range, 1000000.0F);
    return leaving;
}

Uint16 stage_get_stage_act(void)
{
    return 0x1701;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &ornament_texlist);
    return 0;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    attr_and |= and_attr;
    attr_or |= or_attr;
}

void draw_attr_clear(Uint32 and_attr, Uint32 or_attr)
{
    attr_and &= ~and_attr;
    attr_or &= ~or_attr;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    if (trees++ == 0) {
        CHECK_PTR(object, &ornament_object);
        tree_glows = attr_or == NJD_FLAG_IGNORE_LIGHT;
        CHECK_INT(attr_and == NJD_FLAG_IGNORE_LIGHT, !tree_glows);
        njCalcPoint(NULL, &origin, &tree_at);
    } else {
        CHECK_PTR(object, ornament_parts[trees - 2]);
    }
}

void draw_model(NJS_MODEL *model)
{
    NJS_POINT3 one = {1.0F, 0.0F, 0.0F};

    CHECK(lamps_drawn <= LAMPS);
    CHECK_PTR(model, &lamp_models[lamps_drawn]);
    lamp_glows[lamps_drawn] = attr_or == NJD_FLAG_IGNORE_LIGHT;
    njCalcPoint(NULL, &one, &lamp_at[lamps_drawn++]);
}

/* ---- the setting -------------------------------------------------------- */

/* the ornament is child 0, and its lamps child 1 */
static void begin(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    leaving = FALSE;
    trees = lamps_drawn = stepped = destroyed = 0;
    attr_or = attr_and = 0;
    memset(&scroll_0, 0, sizeof scroll_0);
    memset(&scroll_1, 0, sizeof scroll_1);
    memset(&scroll_2, 0, sizeof scroll_2);
    memset(lamps_lit, 0, sizeof lamps_lit);
    memset(paints, 0, sizeof paints);
    tree_models[0].mats = paints[0];
    tree_models[0].nbMat = 2;
    ornament_object.model = &tree_models[0];
    ornament_object.pos[0] = 1.0F;
    ornament_object.pos[1] = 2.0F;
    ornament_object.pos[2] = 3.0F;
    ornament_object.child = ornament_object.sibling = NULL;
    lamps_object.model = &lamp_models[0];
    lamps_object.pos[0] = 100.0F;
    lamps_object.child = &lamps[0];
    lamps_object.sibling = NULL;
    for (i = 0; i < LAMPS; i++) {
        lamps[i].model = &lamp_models[i + 1];
        lamps[i].pos[0] = 10.0F * (Float)i;
        lamps[i].sibling = i < LAMPS - 1 ? &lamps[i + 1] : NULL;
    }
    lamps[4].ang[1] = 0x8000;
    CHECK_PTR(task_create(TASK_WORK, 0, ornament_step), TASK);
    WORK->pos.x = 11.0F;
    WORK->pos.y = 22.0F;
    WORK->pos.z = 33.0F;
    STEP_CHILD(0);
    CHILD(1)->pos = WORK->pos;
    STEP_CHILD(1);
}

static void step(int child, int count)
{
    while (count-- > 0) {
        trees = lamps_drawn = 0;
        attr_or = attr_and = 0;
        STEP_CHILD(child);
    }
}

/* ---- its materials ------------------------------------------------------ */

static void plant(void)
{
    int i;

    memset(tree_nodes, 0, sizeof tree_nodes);
    memset(paints, 0, sizeof paints);
    for (i = 0; i < 3; i++) {
        tree_nodes[i].model = &tree_models[i];
        tree_models[i].mats = paints[i];
        tree_models[i].nbMat = 2;
        paints[i][0].attrflags = 0x0f;
        paints[i][1].attrflags = 0xf0;
    }
    tree_nodes[0].child = &tree_nodes[1];
    tree_nodes[1].sibling = &tree_nodes[2];
    tree_models[2].nbMat = 1;
}

TEST(every_material_of_a_tree_changes)
{
    int i;

    plant();
    tree_attr_or(&tree_nodes[0], 0x100);
    for (i = 0; i < 3; i++) {
        CHECK_INT((int)paints[i][0].attrflags, 0x10f);
        CHECK_INT((int)paints[i][1].attrflags, i < 2 ? 0x1f0 : 0xf0);
    }
    tree_attr_and(&tree_nodes[0], 0x103);
    for (i = 0; i < 3; i++) {
        CHECK_INT((int)paints[i][0].attrflags, 0x103);
        CHECK_INT((int)paints[i][1].attrflags, i < 2 ? 0x100 : 0xf0);
    }
}

/* ---- its scrolls -------------------------------------------------------- */

TEST(a_scroll_moves_its_uvs_one_way)
{
    static const struct {
        int flags, u, v;
    } cases[] = {{SCROLL_U | SCROLL_FORWARD, 100, 0},
                 {SCROLL_U, -100, 0},
                 {SCROLL_V | SCROLL_FORWARD, 0, 100},
                 {SCROLL_V, 0, -100},
                 {SCROLL_U | SCROLL_V, -100, 0}, /* u comes first */
                 {SCROLL_FORWARD, 0, 0}};
    int i, j;

    for (i = 0; i < 6; i++) {
        NJS_COLOR uvs[5] = {0};
        struct uv_group groups[2] = {{&uvs[0], 1}, {&uvs[2], 2}};
        struct ornament_scroll scroll = {0};

        scroll.groups = groups;
        scroll.count = 2;
        scroll.speed = 100;
        scroll.flags = (Sint16)cases[i].flags;
        ornament_scroll_step(&scroll);
        for (j = 0; j < 5; j++) {
            Bool in = j == 0 || j == 2 || j == 3;

            CHECK_INT(uvs[j].tex.u, in ? cases[i].u : 0);
            CHECK_INT(uvs[j].tex.v, in ? cases[i].v : 0);
        }
        ornament_scroll_step(&scroll);
        CHECK_INT(scroll.phase, 200);
        ornament_scroll_step(&scroll); /* a whole texture back */
        CHECK_INT(scroll.phase, 44);
        CHECK_INT(uvs[3].tex.u, cases[i].u * 44 / 100);
        CHECK_INT(uvs[3].tex.v, cases[i].v * 44 / 100);
    }
}

TEST(a_scroll_waits_its_delay)
{
    struct ornament_scroll scroll = {0};
    int i;

    scroll.delay = 2;
    scroll.speed = 1;
    for (i = 1; i <= 12; i++) {
        ornament_scroll_step(&scroll);
        CHECK_INT(scroll.phase, i / 3);
        CHECK_INT(scroll.timer, i % 3);
    }
    scroll.phase = 254;
    scroll.delay = 0;
    ornament_scroll_step(&scroll);
    CHECK_INT(scroll.phase, 255);
    ornament_scroll_step(&scroll);
    CHECK_INT(scroll.phase, 0);
}

/* ---- the ornament ------------------------------------------------------- */

TEST(it_starts_scrolling_with_its_lamps)
{
    begin();
    CHECK_INT(made, 2);
    CHECK_INT(WORK->mode, ORNAMENT_SCROLL);
    CHECK_INT(WORK->submode, ORNAMENT_GLOW);
    paints[0][0].attrflags = paints[0][1].attrflags = 0xffffffff;
    TASK->step = ornament_step;
    STEP_CHILD(0);
    CHECK_INT((int)paints[0][0].attrflags, (int)~NJD_FLAG_IGNORE_LIGHT);
    CHECK_INT((int)paints[0][1].attrflags, (int)~NJD_FLAG_IGNORE_LIGHT);
    TASK->destructor(TASK);
    CHECK_INT(destroyed, 1);
}

TEST(it_scrolls_then_blinks_in_turn)
{
    int i;

    begin();
    scroll_0.delay = scroll_1.delay = scroll_2.delay = 10000;
    step(0, 360);
    CHECK_INT(WORK->mode, ORNAMENT_SCROLL);
    step(0, 1);
    CHECK_INT(WORK->mode, ORNAMENT_BLINK);
    CHECK_INT(scroll_0.timer, 361);
    CHECK_INT(scroll_1.timer, 361);
    CHECK_INT(scroll_2.timer, 361);
    for (i = 1; i <= 360; i++) {
        step(0, 1);
        CHECK_INT(tree_glows, i % 60 < 30);
        CHECK_INT(trees, 4);
    }
    CHECK_INT(WORK->mode, ORNAMENT_BLINK);
    step(0, 1);
    CHECK_INT(WORK->mode, ORNAMENT_SCROLL);
    CHECK_INT(tree_glows, TRUE);
    CHECK_INT(scroll_0.timer, 361);
    CHECK_INT(scroll_2.timer, 722); /* this one never stops */
    CHECK_INT(stepped, 722);
    CHECK_FLOAT(tree_at.x, 10.0F);
    CHECK_FLOAT(tree_at.y, 20.0F);
    CHECK_FLOAT(tree_at.z, 30.0F);
}

TEST(out_of_range_it_does_nothing)
{
    begin();
    leaving = TRUE;
    step(0, 1);
    CHECK_INT(trees, 0);
    CHECK_INT(stepped, 0);
    CHECK_INT(MODE_STEPS(WORK), 0);
}

/* ---- its lamps ---------------------------------------------------------- */

static void check_lit(const char *lit)
{
    int i;

    for (i = 0; i < LAMPS; i++) {
        CHECK_INT(lamps_lit[i], lit[i] == '*');
        CHECK_INT(lamp_glows[i + 1], lit[i] == '*');
    }
}

TEST(every_third_lamp_shifts_toward_the_first)
{
    begin();
    step(1, 9);
    check_lit("..........");
    step(1, 1);
    check_lit("..*..*..*.");
    step(1, 10);
    check_lit(".*..*..*..");
    step(1, 10);
    check_lit("*..*..*..*");
    step(1, 10);
    check_lit("..*..*..*.");
    step(1, 760);
    CHECK_INT(CHILD(1)->mode, LAMPS_SHIFT);
    step(1, 1);
    CHECK_INT(CHILD(1)->mode, LAMPS_SWEEP);
    check_lit("..........");
}

TEST(the_lamps_sweep_there_and_back)
{
    static const struct {
        int changes;
        const char *lit;
    } cases[] = {{1, "*........."},  {3, "***......."},  {10, "**********"},
                 {11, ".*********"}, {20, ".........."}, {21, ".........*"},
                 {25, ".....*****"}, {30, "**********"}, {31, "*********."},
                 {39, "*........."}};
    int i, now = 0;

    begin();
    step(1, 801);
    step(1, 5);
    check_lit("..........");
    step(1, 1);
    now = 1;
    for (i = 0; i < 10; i++) {
        step(1, (cases[i].changes - now) * 6);
        now = cases[i].changes;
        check_lit(cases[i].lit);
        CHECK_INT(CHILD(1)->mode, LAMPS_SWEEP);
    }
    step(1, 6);
    check_lit("..........");
    CHECK_INT(CHILD(1)->mode, LAMPS_SHIFT);
    step(1, 10);
    check_lit("..*..*..*.");
}

TEST(the_lamps_hang_from_their_row)
{
    begin();
    CHILD(1)->pos = WORK->pos;
    step(1, 1);
    CHECK_INT(lamps_drawn, LAMPS + 1);
    CHECK_FLOAT(lamp_at[0].x, 111.0F);
    CHECK_FLOAT(lamp_at[0].y, 20.0F);
    CHECK_FLOAT(lamp_at[2].x, 121.0F);
    CHECK_NEAR(lamp_at[5].x, 149.0F, 1e-3F); /* turned about */
    CHECK_FLOAT(lamp_at[10].x, 201.0F);
}
