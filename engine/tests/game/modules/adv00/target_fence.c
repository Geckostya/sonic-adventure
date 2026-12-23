/* modules/adv00/target_fence.c: whom the fence stands for, its targets and
 * their flight, and how it shakes, tips over and fades */
#include "check.h"

#include "adv00/target_fence.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define TILT (children[0].motion.aim.z)
#define FLYER 4 /* the child the first shot target makes */

static NJS_MATRIX stack[16];
static NJS_OBJECT places[3];
static Bool leaves, editing;
static int character, dropped, stepped, orphaned, hits;
static int bombs, dusts, enemies, ended, trees, saves, materials;
static Float alpha, tree_alpha;
static NJS_OBJECT *last_tree;
static NJS_POINT3 drawn_at, drawn_up, drawn_ahead, dust_at;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, TASK);
    dropped++;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK_PTR(parent, TASK);
    CHECK(step == fence_target_init);
    if (task) {
        task->parent = parent;
    }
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

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(task->work, work);
    enemies++;
    return NULL;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *record)
{
    CHECK_PTR(task->work, work);
    CHECK_PTR(record, task->motion);
    ended++;
}

/* a bit of hits for each child E-102 shoots */
Bool enemy_take_hit(struct task_work *work, struct lockon_target *record)
{
    int i;

    for (i = 1; i <= 3; i++) {
        if (work == CHILD(i)) {
            CHECK_PTR(record, children[i].task.motion);
            return (hits >> i) & 1;
        }
    }
    CHECK(!"a target");
    return FALSE;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.4F);
    CHECK_PTR(pos, &CHILD(1 + bombs)->pos);
    bombs++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 0.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    dust_at = *pos;
    dusts++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_attr_save(void)
{
    CHECK_INT(saves, 0);
    saves++;
}

void draw_attr_restore(void)
{
    CHECK_INT(saves, 1);
    CHECK_FLOAT(alpha, 0.0F); /* the material is back first */
    saves--;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT((int)and_attr, 0);
    CHECK_INT((int)or_attr, (int)NJD_FLAG_USE_ALPHA);
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 0.0F);
    alpha = a;
    materials++;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    tree_alpha = saves ? alpha : 9.0F;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_up = placed(0.0F, 1.0F, 0.0F);
    drawn_ahead = placed(0.0F, 0.0F, 1.0F);
    trees++;
}

/* a fence at 100, 200, 300, not yet stepped */
static void place(void (*step)(struct task *task), int who, Angle heading)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(places, 0, sizeof places);
    leaves = editing = FALSE;
    character = who;
    event_flags[FLAG_E102_SS_HOTEL_POOL] = 0;
    dropped = stepped = orphaned = hits = 0;
    bombs = dusts = enemies = ended = trees = saves = materials = 0;
    alpha = 0.0F;
    target_fence_object.child = &places[0];
    for (i = 0; i < 3; i++) {
        places[i].pos[0] = 5.0F;
        places[i].pos[1] = 30.0F;
        places[i].pos[2] = 20.0F * (Float)(i - 1);
        places[i].sibling = i < 2 ? &places[i + 1] : NULL;
    }
    task_create(TASK_WORK, 2, step);
    TASK->motion = &children[0].motion;
    TILT = 77;
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->ang.x = IT->ang.z = 5;
    IT->ang.y = heading;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the fence for E-102, with its three targets made */
static void begin(void)
{
    int i;

    place(target_fence_init, CHARACTER_E102, 0);
    run(1);
    CHECK(TASK->step == target_fence_step);
    CHECK_INT(made, 4);
    for (i = 1; i <= 3; i++) {
        children[i].task.motion = &children[i].motion;
        STEP_CHILD(i);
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

/* ---- whom it stands for -------------------------------------------------- */

TEST(the_fence_is_gone_for_some)
{
    static const struct {
        int who, flag;
        Bool gone;
        int shapes;
    } cases[] = {
        {CHARACTER_SONIC, 0, TRUE, 0},  {CHARACTER_BIG, 0, TRUE, 0},
        {CHARACTER_TAILS, 1, FALSE, 3}, {CHARACTER_KNUCKLES, 1, FALSE, 3},
        {CHARACTER_AMY, 1, FALSE, 3},   {CHARACTER_E102, 0, FALSE, 1},
        {CHARACTER_E102, 1, TRUE, 0},
    };
    int i;

    for (i = 0; i < 7; i++) {
        place(target_fence_init, cases[i].who, 0);
        event_flags[FLAG_E102_SS_HOTEL_POOL] = (Uint8)cases[i].flag;
        run(1);
        CHECK_INT(dropped, cases[i].gone);
        if (cases[i].gone) {
            CHECK_PTR(IT->collision, NULL);
            CHECK_INT(IT->ang.x, 5);
        } else {
            CHECK_INT(children[0].collision.count, cases[i].shapes);
            CHECK_INT(IT->ang.x | IT->ang.z, 0);
            CHECK_INT(TILT, 0);
            CHECK_INT(made, cases[i].shapes == 1 ? 4 : 1);
        }
        place(target_fence_init, cases[i].who, 0); /* the editor keeps it */
        event_flags[FLAG_E102_SS_HOTEL_POOL] = (Uint8)cases[i].flag;
        editing = TRUE;
        run(2);
        CHECK_INT(dropped, 0);
        CHECK_INT(made, 1);
        CHECK_PTR(IT->collision, NULL);
        CHECK_INT(registered + stepped, 0);
        CHECK_INT(trees, 1);
        if (cases[i].who == CHARACTER_E102) {
            TASK->destructor(TASK);
            CHECK_INT(orphaned, 0);
        }
    }
}

TEST(a_plain_fence_only_stands)
{
    int i;

    for (i = 0; i < 2; i++) {
        place(target_fence_plain_init, CHARACTER_SONIC, 0x4000);
        editing = i;
        run(1);
        CHECK_INT(IT->ang.x | IT->ang.z, 0);
        CHECK_INT(trees, 0);
        run(2);
        CHECK_INT(trees, 2);
        CHECK_INT(registered, i ? 0 : 2);
        CHECK_PTR(last_tree, &target_fence_object);
        CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
        CHECK_AT(drawn_ahead, 101.0F, 200.0F, 300.0F);
        TASK->draw(TASK);
        CHECK_INT(trees, 3);
        if (!i) {
            CHECK_INT(children[0].collision.count, 3);
        }
    }
}

/* ---- its targets --------------------------------------------------------- */

TEST(the_targets_stand_where_the_fence_marks)
{
    int i;

    place(target_fence_init, CHARACTER_E102, 0);
    run(1);
    for (i = 0; i < 3; i++) {
        CHECK_AT(CHILD(1 + i)->pos, 105.0F, 230.0F,
                 300.0F + (20.0F * (Float)(i - 1)));
    }
    CHECK_INT(TARGETS_LEFT(IT), 3);
    place(target_fence_init, CHARACTER_E102, 0x4000);
    run(1);
    for (i = 0; i < 3; i++) {
        CHECK_AT(CHILD(1 + i)->pos, 100.0F + (20.0F * (Float)(i - 1)), 230.0F,
                 295.0F);
    }
    TASK->destructor(TASK);
    CHECK_INT(orphaned, 1);
}

TEST(a_fence_makes_do_without_tasks)
{
    place(target_fence_init, CHARACTER_E102, 0);
    no_tasks = TRUE;
    run(1);
    CHECK_INT(made, 1);
    CHECK_INT(TARGETS_LEFT(IT), 3);
    begin();
    no_tasks = TRUE;
    hits = 1 << 1;
    STEP_CHILD(1);
    CHECK_INT(TARGETS_LEFT(IT), 2);
    CHECK_INT(bombs, 1);
}

TEST(a_target_waits_to_be_shot)
{
    begin();
    CHECK_INT(enemies, 3);
    CHECK_INT(children[1].collision.count, 1);
    CHECK_INT(children[1].collision.kind, COLLISION_ITEM);
    CHILD(1)->ang.y = 0x4000;
    CHILD(1)->flags = -1;
    STEP_CHILD(1);
    CHECK_INT(registered, 1);
    CHECK_PTR(last_tree, &fence_target_object);
    CHECK_AT(drawn_at, 105.0F, 230.0F, 280.0F);
    CHECK_AT(drawn_ahead, 106.0F, 230.0F, 280.0F);
    CHECK_INT(IT->tick, 0);
    hits = 1 << 1;
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->flags, ~COLLISION_DAMAGED);
    CHECK_INT(registered, 1);
    CHECK_INT(bombs, 1);
    CHECK_INT(trees, 2);
    CHECK_INT(TARGETS_LEFT(IT), 2);
    CHECK_INT(IT->tick, FENCE_HIT);
    CHECK_INT(made, 5);
    CHECK_FLOAT(CHILD(FLYER)->pos.x, CHILD(1)->pos.x);
    CHECK_FLOAT(CHILD(FLYER)->pos.y, 230.0F);
    CHECK_FLOAT(CHILD(FLYER)->pos.z, CHILD(1)->pos.z);
    CHECK_INT(CHILD(FLYER)->ang.y, 0x4000);
    CHECK_INT(killed, 0);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
    CHECK_INT(TARGETS_LEFT(IT), 2);
    children[1].task.destructor(&children[1].task);
    CHECK_INT(ended, 1);
}

TEST(a_shot_target_flies_up_and_fades)
{
    Float rise = 2.6F, y = 230.0F;
    int i;

    begin();
    hits = 1 << 1;
    STEP_CHILD(1);
    STEP_CHILD(FLYER);
    CHECK_INT(CHILD(FLYER)->ang.x, 0);
    CHECK_INT(CHILD(FLYER)->ang.z, 2000);
    for (i = 1; i <= 13; i++) {
        STEP_CHILD(FLYER);
        rise -= 0.1F;
        y += rise;
        CHECK_NEAR(CHILD(FLYER)->pos.y, y, 1e-3F);
        CHECK_INT(CHILD(FLYER)->ang.x, 5000 * i);
        CHECK_INT(CHILD(FLYER)->ang.y, 2000 * i);
        CHECK_INT(dusts, (i + 2) / 3);
        CHECK_FLOAT(tree_alpha, 1.0F);
    }
    CHECK_NEAR(dust_at.y, y, 1e-3F);
    STEP_CHILD(FLYER);
    CHECK_NEAR(tree_alpha, 0.95F, 1e-5F);
    i = 1;
    while (CHILD(FLYER)->mode == FLY_RISING) {
        CHECK(i++ < 100);
        STEP_CHILD(FLYER);
    }
    CHECK_INT(i, 40);
    CHECK_FLOAT(FLY(CHILD(FLYER))->fade, -1.0F);
    CHECK(children[FLYER].task.draw == NULL);
    trees = 0;
    CHECK_INT(killed, 0);
    STEP_CHILD(FLYER);
    CHECK_INT(killed, 1);
    CHECK_INT(trees, 0);
}

TEST(a_flying_target_turns_about_x_then_y)
{
    begin();
    hits = 1 << 1;
    STEP_CHILD(1);
    STEP_CHILD(FLYER);
    CHILD(FLYER)->ang.x = 0x4000;
    CHILD(FLYER)->ang.y = 0x4000;
    children[FLYER].task.draw(&children[FLYER].task);
    CHECK_AT(drawn_at, 105.0F, 230.0F, 280.0F);
    CHECK_AT(drawn_up, 105.0F, 230.0F, 281.0F);
    CHECK_AT(drawn_ahead, 106.0F, 230.0F, 280.0F);
    CHECK_INT(materials, 2);
}

/* ---- its fall ------------------------------------------------------------ */

TEST(a_standing_fence_is_solid)
{
    begin();
    run(3);
    CHECK_INT(registered, 3);
    CHECK_INT(stepped, 3);
    CHECK_INT(trees, 3);
    CHECK_FLOAT(tree_alpha, 9.0F);
    leaves = TRUE;
    run(1);
    CHECK_INT(registered + stepped + trees, 9);
}

TEST(a_shot_shakes_the_fence)
{
    static const int rocks[3] = {500, 0, -500};
    int i;

    begin();
    TARGETS_LEFT(IT) = 1;
    IT->tick = FENCE_HIT;
    for (i = 1; i <= 35; i++) {
        run(1);
        CHECK_INT(IT->mode, FENCE_SHAKING);
        CHECK_INT(IT->tick, 0);
        CHECK_INT(TILT, rocks[i % 3]);
    }
    run(1);
    CHECK_INT(IT->mode, FENCE_STANDING);
    CHECK_INT(TILT, 0);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(registered, 36);
    IT->tick = FENCE_HIT;
    run(20);
    IT->tick = FENCE_HIT; /* another starts it over */
    CHECK_INT(steps_in(FENCE_SHAKING), 36);
}

TEST(the_last_shot_tips_the_fence_over)
{
    int i;

    begin();
    hits = 0xe;
    for (i = 1; i <= 3; i++) {
        STEP_CHILD(i);
    }
    CHECK_INT(TARGETS_LEFT(IT), 0);
    run(1);
    CHECK_INT(steps_in(FENCE_SHAKING), 35);
    CHECK_INT(IT->mode, FENCE_TIPPING);
    CHECK_INT(TILT, 35);
    registered = 0;
    run(10);
    CHECK_INT(children[0].motion.aim.y, 300);
    CHECK_INT(TILT, 36);
    CHECK_INT(steps_in(FENCE_TIPPING), 60);
    CHECK_INT(IT->mode, FENCE_FADING);
    CHECK_INT(TILT, 0x4000);
    CHECK_AT(drawn_up, 99.0F, 200.0F, 300.0F);
    CHECK_FLOAT(tree_alpha, 0.0F);
    run(1);
    CHECK_NEAR(tree_alpha, -0.05F, 1e-6F);
    CHECK_INT(steps_in(FENCE_FADING), 19);
    CHECK_INT(IT->mode, FENCE_GONE);
    CHECK_FLOAT(VARS(IT)->fade, -1.0F);
    CHECK(TASK->draw == NULL);
    trees = stepped = 0;
    run(5);
    CHECK_INT(trees, 0);
    CHECK_INT(stepped, 5); /* its targets' tasks go on */
    CHECK_INT(registered, 0);
}
