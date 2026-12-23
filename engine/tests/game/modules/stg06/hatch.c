/* modules/stg06/hatch.c: when the deck's hatches open and shut, and how the
 * pieces they release slide, turn and burst */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg06/hatch.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct collision_work touch;
static struct task toucher;
static NJS_POINT3 homes[16];
static NJS_MOTION motion;
static NJS_OBJECT world;
static Bool leaves, editing, viewed, lands, near;
static int who, draws, eased, dust, blasts, added, removed, freed, orphaned;
static Float frame_drawn, view_radius;
static NJS_OBJECT *shown[8];
static NJS_POINT3 at[8], side, thrown, puffed, puff_speed;
static Angle settled;

Bool placement_try_leave_by(struct task *task, Float range)
{
    Bool piece = task->step == hatch_step || task->step == hatch_lid_step ||
                 task->step == hatches_step;

    CHECK_FLOAT(range, piece ? HATCH_RANGE : PIECE_RANGE);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

int get_character(void)
{
    return who;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK_INT(flags, TASK_WORK | TASK_EXTRA);
    CHECK_PTR(step, hatch_piece_step);
    task->parent = parent;
    task->extra = &homes[made - 1];
    task->work->pos = parent->work->pos;
    return task;
}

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
        work->ang.y = parent->work->ang.y + spec->ang.y;
        work->vars.l[0] = spec->var;
        if (made > first + 1) {
            children[made - 2].task.next = task;
        }
    }
    parent->child = &children[first].task;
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
    CHECK_PTR(task, &children[0].task);
    orphaned++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    view_radius = radius;
    return viewed;
}

static void note(NJS_OBJECT *object)
{
    shown[draws % 8] = object;
    at[draws % 8] = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_FLOAT(view_radius, PIECE_VIEW);
    note(object);
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    eased++;
    note(object);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &hatch_piece_4_action);
    frame_drawn = frame;
    note(NULL);
}

/* the floor lands a piece half a unit off, and faces it */
Bool sky_deck_floor_move(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK(radius > 0.0F);
    if (lands) {
        pos->y = -100.0F + radius;
        speed->y = 0.0F;
        ang->y = settled;
    }
    return lands;
}

void dust_create_glow(struct dust_params *params)
{
    puffed = params->pos;
    puff_speed = params->speed;
    dust++;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(scale, 1.4F);
    blasts++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(radius, 520.0F);
    return near;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 1);
    thrown.x = x;
    thrown.y = y;
    thrown.z = z;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world, 0, sizeof world);
    return &world;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK((int)flags == WORLD_LARGE);
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &world);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &world);
    removed++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world);
    freed++;
}

static void gravity(Float x, Float y, Float z)
{
    world_gravity.x = x;
    world_gravity.y = y;
    world_gravity.z = z;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&touch, 0, sizeof touch);
    player_work[0] = &hero;
    toucher.work = &hero;
    touch.owner = &toucher;
    PLAYER_VARS(&hero)->player = 1;
    motion.nbFrame = 5;
    hatch_piece_4_action.motion = &motion;
    leaves = editing = lands = near = FALSE;
    viewed = TRUE;
    who = CHARACTER_SONIC;
    edit_mode = 0;
    draws = eased = dust = blasts = added = removed = freed = orphaned = 0;
    settled = 0;
    gravity(0.0F, -1.0F, 0.0F);
    world_gravity_ang_x = world_gravity_ang_z = 0;
    task_create(TASK_WORK, 2, step);
    children[0].task.extra = &homes[0];
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- a hatch ------------------------------------------------------------- */

static void begin_hatch(Angle heading)
{
    begin(hatch_step);
    CHILD(0)->ang.y = heading;
    CHILD(0)->ang.x = 5;
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = -200.0F;
    CHILD(0)->pos.z = 50.0F;
    step(1);
}

TEST(a_hatch_starts_shut_in_the_world)
{
    begin_hatch(0xc000);
    CHECK_INT(CHILD(0)->mode, HATCH_SHUT);
    CHECK_INT(CHILD(0)->ang.x, 0);
    CHECK_INT(added, 1);
    CHECK_FLOAT(world.scl[1], 1.0F);
    CHECK_FLOAT(world.pos[0], 100.0F);
    CHECK_FLOAT(world.pos[1], -200.0F);
    CHECK_FLOAT(world.pos[2], 50.0F);
    CHECK_INT((int)world.ang[0], 5);
    CHECK_INT((int)world.ang[1], 0xc000);
    CHECK_INT(made, 3);
    step(1);
    CHECK_INT(eased, 1);
    CHECK_PTR(shown[0], &hatch_object);
    CHECK_AT(at[0], 100.0F, -200.0F, 50.0F);
    CHECK_AT(CHILD(1)->pos, 100.0F, -175.0F, 48.0F);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
    near = TRUE;
    step(1);
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    near = FALSE;
    step(1);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
    CHECK_INT(registered, 4); /* the lids' */
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_INT(orphaned, 1);
    editing = TRUE;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 1);
    CHECK_INT(orphaned, 2);
}

TEST(a_hatch_opens_by_the_tilt_along_it)
{
    static const struct {
        Angle heading;
        Float x, z;
        int opens;
    } tilts[] = {{0, 0.0F, 1.0F, 1},       {0, 0.0F, -1.0F, 0},
                 {0, 0.1F, 1.0F, 0},       {0, -1.0F, 0.0F, 0},
                 {0xc000, -1.0F, 0.0F, 1}, {0xc000, 1.0F, 0.0F, 0},
                 {0xc000, -1.0F, 0.1F, 0}, {0xc000, 0.0F, 1.0F, 0},
                 {0x4000, 0.0F, 1.0F, 0},  {0x4000, -1.0F, 0.0F, 0}};
    int i;

    for (i = 0; i < 10; i++) {
        begin_hatch(tilts[i].heading);
        gravity(tilts[i].x, -1.0F, tilts[i].z);
        step(60);
        CHECK_INT(CHILD(0)->mode, HATCH_SHUT);
        step(1);
        CHECK_INT(CHILD(0)->mode, tilts[i].opens ? HATCH_OPEN : HATCH_SHUT);
        CHECK_INT(made, 3 + tilts[i].opens);
        if (!tilts[i].opens) {
            gravity(tilts[i].heading ? -1.0F : 0.0F, -1.0F,
                    tilts[i].heading ? 0.0F : 1.0F);
            step(1); /* the wait isn't made again */
            CHECK_INT(CHILD(0)->mode,
                      tilts[i].heading == 0x4000 ? HATCH_SHUT : HATCH_OPEN);
        }
    }
}

TEST(a_hatch_opens_near_the_player)
{
    begin_hatch(0);
    gravity(0.0F, -1.0F, 1.0F);
    hero.pos = CHILD(0)->pos;
    hero.pos.x += 1000.0F;
    step(100);
    CHECK_INT(CHILD(0)->mode, HATCH_SHUT);
    hero.pos.x -= 1.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, HATCH_OPEN);
    CHECK_INT(CHILD(0)->submode, 8);
}

TEST(a_hatch_draws_its_piece_by_lot)
{
    static const Float shares[] = {0.0F, 0.13F, 0.5F, 0.9999F};
    static const int drawn[] = {0, 1, 4, 7};
    int i;

    for (i = 0; i < 4; i++) {
        begin_hatch(0xc000);
        roll_all(shares[i]);
        gravity(-1.0F, -1.0F, 0.0F);
        step(61);
        CHECK_INT(CHILD(0)->submode, drawn[i]);
        CHECK_INT(CHILD(3)->submode, drawn[i]);
        CHECK_PTR(VARS(CHILD(3))->model.object,
                  i == 2 ? (void *)&hatch_piece_4_action
                         : (void *)hatch_pieces[drawn[i]].object);
    }
}

TEST(a_hatch_shuts_once_its_piece_is_out)
{
    int count = 0;

    begin_hatch(0);
    gravity(0.0F, -1.0F, 1.0F);
    step(61);
    CHECK_AT(CHILD(3)->pos, 100.0F, -175.0F, -135.0F);
    /* the piece slides 7 a step, 185 from its start in 27 */
    while (CHILD(0)->mode == HATCH_OPEN) {
        step(1);
        CHECK(++count < 200);
    }
    CHECK_INT(count, 28);
    /* out all of 25, and a step back as the hatch turns to shutting */
    CHECK_FLOAT(CHILD(1)->pos.y, -175.0F + 24.0F);
    CHECK_FLOAT(CHILD(2)->pos.y, -175.0F - 24.0F);
    roll_all(0.5F);
    step(30);
    CHECK_INT(CHILD(0)->mode, HATCH_SHUTTING);
    CHECK_FLOAT(CHILD(1)->pos.y, -175.0F);
    CHECK_FLOAT(CHILD(2)->pos.y, -175.0F);
    step(1);
    CHECK_INT(CHILD(0)->mode, HATCH_SHUT);
    CHECK_INT(CHILD(0)->timer, 30);
    step(30);
    CHECK_INT(CHILD(0)->mode, HATCH_SHUT);
    step(1);
    CHECK_INT(CHILD(0)->mode, HATCH_OPEN);
    CHECK_INT(made, 5);
}

TEST(the_chosen_hatch_opens_empty)
{
    int count = 0;

    begin(hatch_step);
    CHILD(0)->tick = HATCH_SELECTED;
    step(1);
    gravity(0.0F, -1.0F, 1.0F);
    step(61);
    CHECK_INT(CHILD(0)->mode, HATCH_OPEN);
    CHECK_INT(made, 3);
    CHECK_PTR(shown[(draws - 3) % 8], &hatch_selected_object);
    while (CHILD(0)->mode == HATCH_OPEN) {
        step(1);
        CHECK(++count < 200);
    }
    CHECK_INT(count, 61);
}

TEST(the_editor_shows_a_hatch)
{
    begin(hatch_step);
    edit_mode = 1;
    CHILD(0)->pos.x = 7.0F;
    step(1);
    CHECK_INT(draws, 3);
    CHECK_PTR(shown[0], &hatch_object);
    CHECK_PTR(shown[1], &hatch_lid_0_object);
    CHECK_PTR(shown[2], &hatch_lid_1_object);
    CHECK_AT(at[2], 7.0F, 25.0F, 0.0F);
    viewed = FALSE;
    step(1);
    CHECK_INT(draws, 5);
    children[0].task.parent = &toucher;
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 5);
}

/* ---- the group ----------------------------------------------------------- */

TEST(the_group_makes_nine_hatches)
{
    int i;

    begin(hatches_step);
    CHILD(0)->pos.x = 50.0F;
    CHILD(0)->ang.y = 0x4000;
    step(1);
    CHECK_INT(made, 10);
    CHECK_INT(CHILD(0)->ang.y, 0);
    CHECK_AT(CHILD(1)->pos, -781.9F, -200.0F, -295.0F);
    CHECK_AT(CHILD(9)->pos, 601.0F, -100.0F, 208.8F);
    CHECK_INT(CHILD(9)->ang.y, 0xc000);
    for (i = 1; i < 10; i++) {
        CHECK_INT(CHILD(i)->tick, 0);
    }
    children[0].task.destructor(&children[0].task);
    CHECK_INT(orphaned, 1);
    CHILD(0)->mode = HATCHES_STOP;
    step(1);
    CHECK_INT(made, 10);
}

TEST(knuckles_has_one_chosen)
{
    static const struct {
        Float share;
        int hatch;
    } lots[] = {{0.0F, 1}, {0.17F, 2}, {0.9999F, 6}};
    int i, j;

    for (i = 0; i < 3; i++) {
        begin(hatches_step);
        who = CHARACTER_KNUCKLES;
        roll_all(lots[i].share);
        step(1);
        for (j = 1; j < 10; j++) {
            CHECK_INT(CHILD(j)->tick, j == lots[i].hatch);
        }
    }
}

TEST(the_editor_shows_three_hatches)
{
    int i;

    begin(hatches_step);
    edit_mode = 1;
    CHILD(0)->ang.y = 0x4000;
    step(1);
    CHECK_INT(draws, 9);
    CHECK_PTR(shown[0], &hatch_lid_1_object); /* the ninth wraps round */
    CHECK_AT(at[0], 0.0F, 25.0F, 90.0F);
    CHECK_PTR(shown[3], &hatch_object);
    CHECK_AT(at[3], 0.0F, 0.0F, -90.0F);
    for (i = 1; i < 3; i++) {
        CHECK_AT(at[i], 0.0F, 25.0F, 0.0F);
    }
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 9);
}

/* ---- a piece ------------------------------------------------------------- */

static struct task hatch;
static struct task_work hatch_work;

static void begin_piece(void (*step)(struct task *task))
{
    begin(step);
    memset(&hatch, 0, sizeof hatch);
    memset(&hatch_work, 0, sizeof hatch_work);
    hatch.work = &hatch_work;
}

static void (*const steps[])(struct task *task) = {
    hatch_piece_0_step, hatch_piece_1_step, hatch_piece_2_step,
    hatch_piece_3_step, hatch_piece_4_step, hatch_piece_5_step};

/* the piece at the origin after its first step, of a hatch at the origin */
static void begin_row(int row)
{
    begin_piece(hatch_piece_step);
    children[0].task.parent = &hatch;
    hatch_work.submode = (Sint8)row;
    step(1);
    CHECK_INT(CHILD(0)->submode, row);
    CHILD(0)->pos.x = CHILD(0)->pos.z = 0.0F;
    CHILD(0)->pos.y = 100.0F;
}

TEST(a_piece_starts_beside_its_hatch)
{
    int row;

    for (row = 0; row < 9; row++) {
        begin_piece(hatch_piece_step);
        children[0].task.parent = &hatch;
        hatch_work.submode = (Sint8)row;
        CHILD(0)->pos.x = 10.0F;
        step(1);
        CHECK_AT(CHILD(0)->pos, row == 8 ? 10.0F : 195.0F, 25.0F,
                 row == 8 ? -185.0F : 0.0F);
        CHECK_AT(homes[0], CHILD(0)->pos.x, 25.0F, CHILD(0)->pos.z);
        CHECK_INT(CHILD(0)->ang.z, row == 8 ? 0x4000 : 0);
        CHECK(children[0].task.draw ==
              (row == 4 ? piece_draw_action : part_draw));
        CHECK_FLOAT(children[0].shapes[0].radius, hatch_shapes[row].radius);
        children[0].task.destructor(&children[0].task);
        CHECK_INT(killed, 1);
        CHECK_PTR(VARS(CHILD(0))->model.object, NULL);
    }
}

TEST(a_piece_falls_to_its_radius_above_the_hatch)
{
    begin_row(3);
    gravity(0.5F, -2.0F, -0.25F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 3.5F, 98.0F, -1.75F);
    CHECK_INT(hatch_work.tick, 0); /* too far from where it started */
    step(100);
    CHECK_FLOAT(CHILD(0)->pos.y, 9.39F);
    homes[0] = CHILD(0)->pos;
    homes[0].x += 184.0F;
    gravity(0.0F, -1.0F, 0.0F);
    step(1);
    CHECK_INT(hatch_work.tick, HATCH_PIECE_NEAR);
}

TEST(a_piece_slides_twice_on_a_floor)
{
    begin_row(1);
    lands = TRUE;
    settled = 0x1234;
    gravity(1.0F, -1.0F, 0.0F);
    roll_all(0.66F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 7.0F, -85.0F, 0.0F);
    CHECK_INT(CHILD(0)->ang.y, 0x1234);
    CHECK_FLOAT(CHILD(0)->scl.y, 0.8F);
    CHECK_INT(dust, 0);
    roll_all(0.67F);
    step(1);
    CHECK_INT(dust, 1);
    CHECK_AT(puffed, 7.0F, -100.0F, 0.0F);
    CHECK_AT(puff_speed, 7.0F, 0.0F, 0.0F);
    begin_row(3);
    lands = TRUE;
    settled = 0x1234;
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 0);
}

TEST(a_piece_turns_by_its_kind)
{
    static const struct {
        int x, y, z;
    } turned[] = {{0x100, 0, -0x80 & 0xffff},
                  {0, 0xc000, -0x80 & 0xffff},
                  {0, 0, -0x80 & 0xffff},
                  {0x100, 0, -0x80 & 0xffff},
                  {0, 0xc000, 0},
                  {0x100, 0xc000, -0x80 & 0xffff},
                  {0x100, 0xc000, -0x80 & 0xffff},
                  {0x100, 0xc000, -0x80 & 0xffff},
                  {0, -0x100, 0x4000}};
    int row;

    for (row = 0; row < 9; row++) {
        begin_row(row);
        world_gravity_ang_x = 0x800;
        world_gravity_ang_z = -0x400;
        step(1);
        CHECK_INT(CHILD(0)->ang.x, turned[row].x);
        CHECK_INT(CHILD(0)->ang.y, turned[row].y);
        CHECK_INT(CHILD(0)->ang.z, turned[row].z);
        CHECK_INT(draws, 1);
        CHECK_INT(registered, 1);
    }
    begin_row(0);
    roll_all(0.5F);
    step(1);
    CHECK_INT(CHILD(0)->ang.x, 0x4000 / 180);
    CHECK_INT(CHILD(0)->ang.z, 0x4000 / 180);
}

TEST(a_piece_bursts_far_from_its_hatch)
{
    static const int rows[] = {0, 1, 4, 8};
    int i;

    for (i = 0; i < 4; i++) {
        Float far = rows[i] == 8 ? 650.0F : 550.0F;

        begin_row(rows[i]);
        gravity(0.0F, 0.0F, 0.0F);
        CHILD(0)->pos.y = 100.0F;
        hatch_work.pos.y = 50.0F;
        CHILD(0)->pos.x = njSqrt((far * far) - 2500.0F) - 0.5F;
        step(1);
        CHECK_INT(blasts, 0);
        CHILD(0)->pos.x += 1.0F;
        step(1);
        CHECK_INT(blasts, 1);
        CHECK_INT(killed, 1);
    }
}

TEST(a_player_it_touches_is_thrown_up)
{
    begin_row(0);
    gravity(0.5F, -2.0F, 0.25F);
    children[0].collision.hit = &touch;
    touch.kind = COLLISION_PLAYER;
    step(1);
    CHECK_AT(thrown, 0.0F, 0.0F, 0.0F);
    children[0].collision.flags |= COLLISION_HIT;
    step(1);
    CHECK_AT(thrown, 0.5F, 2.0F, 0.25F);
    gravity(0.0F, 3.0F, 0.0F);
    step(1);
    CHECK_AT(thrown, 0.0F, 3.0F, 0.0F);
}

TEST(an_attack_turns_its_speed_for_a_step)
{
    begin_row(0);
    gravity(1.0F, -2.0F, 1.0F);
    children[0].collision.hit = &touch;
    children[0].collision.flags |= COLLISION_HIT;
    touch.kind = COLLISION_ATTACK;
    step(1);
    CHECK_AT(CHILD(0)->scl, -7.0F, 2.0F, -12.0F);
    CHECK_AT(CHILD(0)->pos, 7.0F, 98.0F, 7.0F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 14.0F, 96.0F, 14.0F);
}

TEST(a_piece_with_an_action_plays_it_in_view)
{
    int i;

    begin_row(4);
    for (i = 0; i < 12; i++) {
        step(1);
        CHECK_FLOAT(frame_drawn, (Float)(i % 5));
    }
    viewed = FALSE;
    step(1);
    CHECK_INT(draws, 12);
    viewed = editing = TRUE;
    step(2);
    CHECK_FLOAT(frame_drawn, 2.0F);
}

TEST(a_piece_set_alone_takes_its_own_row)
{
    int row;

    for (row = 0; row < 6; row++) {
        begin_piece(steps[row]);
        step(1);
        CHECK_INT(CHILD(0)->submode, row);
        CHECK_FLOAT(CHILD(0)->pos.x, 185.0F);
        leaves = TRUE;
        CHILD(0)->mode = PART_INIT;
        step(1);
        CHECK_INT(CHILD(0)->mode, PART_INIT);
    }
    begin_piece(hatch_piece_8_step);
    step(1);
    CHECK_INT(CHILD(0)->submode, 8);
    CHECK_FLOAT(CHILD(0)->pos.z, -185.0F);
}

TEST(the_editor_shows_a_piece)
{
    int row;

    for (row = 0; row < 5; row++) {
        begin_piece(steps[row]);
        edit_mode = 1;
        CHILD(0)->ang.x = CHILD(0)->ang.z = 0x123;
        step(1);
        CHECK_INT(draws, 1);
        CHECK_PTR(shown[0],
                  hatch_pieces[row].action ? NULL : hatch_pieces[row].object);
        CHECK_INT(CHILD(0)->ang.x, 0);
        CHECK_INT(CHILD(0)->ang.y, row == 1 || row == 4 ? 0xc000 : 0);
        CHECK_INT(CHILD(0)->ang.z, 0);
    }
    begin_piece(hatch_piece_8_step);
    edit_mode = 1;
    step(1);
    CHECK_PTR(shown[0], hatch_pieces[8].object);
    CHECK_AT(side, 0.0F, 1.0F, 0.0F);
}

/* @bug: it sets the object part_draw doesn't read */
TEST(the_editor_has_no_object_for_piece_five)
{
    begin_piece(hatch_piece_5_step);
    edit_mode = 1;
    step(1);
    CHECK_INT(draws, 1);
    CHECK_PTR(shown[0], NULL);
    CHECK_PTR(VARS(CHILD(0))->value.object, &hatch_piece_5_object);
}
