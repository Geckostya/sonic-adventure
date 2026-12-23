/* modules/stg10/target.c: the pop-up's box and board, the cart's ride, and the
 * hits that break a board into pieces */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "collision/collision.h"
#include "src/object/same_place.h"

/* where pointers are wider, the module's own structs keep the record
 * elsewhere than task_work does */
static void keep_record(struct task *task, const struct collision_shape *shapes,
                        Uint8 kind, int unused, Uint8 count);
#define collision_init keep_record
#include "stg10/target.c"
#undef collision_init

#define OWN_HEAP_CALLOC
#define CHILD_FLAGS TASK_WORK
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define TOP 0
#define BOARD 1 /* a pop-up's */
#define CART 1
#define CART_BOARD 2
#define PIECES 11
#define DRAWS 32

#define POP_UP ((struct target_work *)CHILD(TOP))
#define PATH ((struct moving_target_work *)CHILD(TOP))
#define RIDE ((struct target_work *)CHILD(CART))
#define BOARD_OF(i) ((struct target_board_work *)CHILD(i))

static NJS_MATRIX stack[16];
static struct task_work hero;
static NJS_OBJECT face_nodes[3][PIECES], box_nodes[6], cart_nodes[6];
static NJS_MODEL face_models[PIECES], box_models[6], cart_models[6];
static struct target_piece heap[PIECES];
static struct lockon_target locked;
static struct lockon_extra lock_extra;
static struct task lock_task;
static struct collision_work toucher;
static Bool editing, leaving, used, no_heap, plain_box;
static int freed, destroyed, poms, released, bonuses, cleared, lines, glares;
static int stops, sounds, last_sound, used_count, stepped;
static struct task *used_task;
static NJS_POINT3 pom_at, glare_at, line_to;
static NJS_VECTOR glare_way;
static int draws;
static struct drawn {
    NJS_MODEL *model;
    NJS_POINT3 at, side, up, ahead;
} drawn[DRAWS];

static void keep_record(struct task *task, const struct collision_shape *shapes,
                        Uint8 kind, int unused, Uint8 count)
{
    struct child *child = (struct child *)task;

    collision_init(task, shapes, kind, unused, count);
    if (shapes == target_board_shapes) {
        ((struct target_board_work *)task->work)->collision = &child->collision;
    } else if (!plain_box) {
        ((struct target_work *)task->work)->collision = &child->collision;
    }
}

void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    CHECK_PTR(m, NULL);
    *p = placed(0.0F, 0.0F, 0.0F);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 3, step);

    task->parent = parent;
    return task;
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

/* the tests step each child apart */
void task_step_children(struct task *task)
{
    CHECK(task != NULL);
    stepped++;
}

void *heap_calloc(int count, int size)
{
    CHECK(count <= PIECES);
    CHECK_INT(size, sizeof heap[0]);
    memset(heap, 0, sizeof heap);
    return no_heap ? NULL : heap;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, heap);
    freed++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(task->work, work);
    task->motion = &locked.motion;
    return &locked;
}

void lockon_release(struct task *target)
{
    CHECK(target != NULL);
    released++;
}

void e102_bonus_hit(Sint8 unused)
{
    CHECK_INT(unused, 7);
    bonuses++;
}

void final_pom_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.8F);
    pom_at = *pos;
    poms++;
}

int placement_used(struct task *task)
{
    CHECK_PTR(task, &children[TOP].task);
    return used;
}

void placement_set_used(struct task *task)
{
    used_task = task;
    used_count++;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaving;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    *pos = hero.pos;
    return TRUE;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    last_sound = se;
    sounds++;
    return 0;
}

void sound_stop(int se)
{
    CHECK_INT(se, SE_RUMBLE);
    stops++;
}

void stage_clear(void)
{
    cleared++;
}

void draw_line(Float x1, Float y1, Float z1, Float x2, Float y2, Float z2)
{
    CHECK_FLOAT(x1, PATH->pos.x);
    CHECK_FLOAT(y1, PATH->pos.y);
    CHECK_FLOAT(z1, PATH->pos.z);
    line_to.x = x2;
    line_to.y = y2;
    line_to.z = z2;
    lines++;
}

void glare_draw(NJS_POINT3 *pos, NJS_VECTOR *dir, Float size, NJS_ARGB *color)
{
    CHECK_FLOAT(size, 1.0F);
    CHECK_PTR(color, &target_glare_color);
    glare_at = *pos;
    glare_way = *dir;
    glares++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(draws < DRAWS);
    drawn[draws].model = model;
    drawn[draws].at = placed(0.0F, 0.0F, 0.0F);
    drawn[draws].side = placed(1.0F, 0.0F, 0.0F);
    drawn[draws].up = placed(0.0F, 1.0F, 0.0F);
    drawn[draws].ahead = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

/* what was drawn of model, or a failure */
static struct drawn *of(NJS_MODEL *model)
{
    int i;

    for (i = 0; i < draws; i++) {
        if (drawn[i].model == model) {
            return &drawn[i];
        }
    }
    CHECK(!"drawn");
    return &drawn[0];
}

/* a root, its child, and the child's siblings, each a unit further along x */
static void make_face(NJS_OBJECT *root, int face, int count)
{
    int i;

    memset(root, 0, sizeof *root);
    memset(face_nodes[face], 0, sizeof face_nodes[face]);
    root->model = &face_models[0];
    root->child = &face_nodes[face][1];
    root->pos[1] = 10.0F;
    for (i = 1; i < count; i++) {
        face_nodes[face][i].model = &face_models[i];
        face_nodes[face][i].pos[0] = (Float)i;
        face_nodes[face][i].ang[1] = i;
        if (i + 1 < count) {
            face_nodes[face][i].sibling = &face_nodes[face][i + 1];
        }
    }
}

/* the root, two siblings under it, and a third with two generations below */
static void make_tree(NJS_OBJECT *root, NJS_OBJECT *nodes, NJS_MODEL *models)
{
    int i;

    memset(root, 0, sizeof *root);
    memset(nodes, 0, 6 * sizeof *nodes);
    for (i = 1; i < 6; i++) {
        nodes[i].model = &models[i];
    }
    root->model = &models[0];
    root->child = &nodes[1];
    nodes[1].sibling = &nodes[2];
    nodes[1].pos[0] = 1.0F;
    nodes[2].sibling = &nodes[3];
    nodes[2].pos[0] = 2.0F;
    nodes[3].child = &nodes[4];
    nodes[4].child = &nodes[5];
}

static void begin_with(void (*step)(struct task *task))
{
    struct task *task;

    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&locked, 0, sizeof locked);
    memset(&lock_task, 0, sizeof lock_task);
    memset(&lock_extra, 0, sizeof lock_extra);
    make_face(&target_sonic_object, FACE_SONIC, 9);
    make_face(&target_knuckles_object, FACE_KNUCKLES, 9);
    make_face(&target_tails_object, FACE_TAILS, 11);
    make_tree(&target_box_object, box_nodes, box_models);
    make_tree(&target_cart_object, cart_nodes, cart_models);
    editing = leaving = FALSE;
    freed = destroyed = poms = released = bonuses = cleared = lines = 0;
    glares = stops = sounds = last_sound = used_count = stepped = draws = 0;
    used_task = NULL;
    frame_step = 0;
    frame_later_draws = 0;
    hero.pos.x = 1000.0F;
    task = task_create(TASK_WORK, 3, step);
    if (step == pop_up_target_step) {
        POP_UP->pos.x = 100.0F;
        POP_UP->range = 50.0F;
        POP_UP->choice = 1.0F;
    } else if (step == moving_target_step) {
        PATH->pos.x = 100.0F;
        PATH->length = 10.0F;
    } else {
        task->work->pos.x = 100.0F;
    }
}

static void run(int i, int count)
{
    while (count-- > 0) {
        draws = glares = 0;
        STEP_CHILD(i);
    }
}

static void begin_pop_up(void)
{
    begin_with(pop_up_target_step);
    run(TOP, 1);
    if (made > 1) {
        run(BOARD, 1);
    }
}

/* the pop-up open and risen */
static void begin_up(void)
{
    begin_pop_up();
    hero.pos.x = 100.0F;
    run(TOP, 1 + OPEN_STEPS + RISE_STEPS);
    run(BOARD, 1);
}

static void hit(int board, int kind)
{
    toucher.kind = kind;
    BOARD_OF(board)->flags |= COLLISION_DAMAGED;
    BOARD_OF(board)->collision->hit = &toucher;
    run(board, 1);
}

/* ---- the box alone ------------------------------------------------------- */

TEST(a_shut_box_is_drawn_and_solid)
{
    plain_box = TRUE;
    begin_with(target_box_step);
    CHILD(TOP)->ang.y = 0x4000;
    run(TOP, 2);
    CHECK_INT(registered, 1);
    CHECK_INT(draws, 3);
    CHECK_AT(of(&box_models[0])->at, 100.0F, 0.0F, 0.0F);
    CHECK_AT(of(&box_models[1])->at, 100.0F, 0.0F, -1.0F);
    CHECK_AT(of(&box_models[2])->at, 100.0F, 0.0F, -2.0F);
    frame_step = 1;
    run(TOP, 1);
    CHECK_INT(registered, 1);
    CHECK_INT(draws, 0);
    frame_step = 0;
    leaving = TRUE;
    run(TOP, 1);
    CHECK_INT(draws, 0);
}

/* ---- the pop-up ---------------------------------------------------------- */

TEST(a_pop_up_opens_within_its_range)
{
    begin_pop_up();
    hero.pos.x = 150.0F;
    run(TOP, 2);
    CHECK_INT(POP_UP->mode, TARGET_WAIT);
    CHECK_FLOAT(POP_UP->scl_z.doors, 1.0F);
    CHECK_INT(registered, 2);
    hero.pos.x = 149.0F;
    run(TOP, 1);
    CHECK_INT(POP_UP->mode, TARGET_OPEN);
    run(TOP, 6);
    CHECK_INT(POP_UP->mode, TARGET_OPEN);
    CHECK_INT(sounds, 0);
    run(TOP, 1);
    CHECK_NEAR(POP_UP->scl_z.doors, 0.1F, 1e-5F);
    CHECK_INT(last_sound, SE_DOORS_OPENED);
    CHECK_INT(POP_UP->mode, TARGET_RISE);
    run(TOP, 11);
    CHECK_FLOAT(POP_UP->rise, 27.5F);
    CHECK_INT(glares, 0);
    run(TOP, 1);
    CHECK_FLOAT(POP_UP->rise, 30.0F);
    CHECK_INT(POP_UP->mode, TARGET_UP);
    CHECK_INT(glares, 1);
    run(TOP, 65);
    CHECK_FLOAT(POP_UP->rise, 30.0F);
    CHECK_INT(POP_UP->glare, 0x400);
}

TEST(no_range_means_100)
{
    begin_with(pop_up_target_step);
    POP_UP->range = 0.09F;
    run(TOP, 1);
    CHECK_FLOAT(POP_UP->range, 100.0F);
    begin_with(pop_up_target_step);
    POP_UP->range = 0.1F;
    run(TOP, 1);
    CHECK_FLOAT(POP_UP->range, 0.1F);
}

TEST(its_scale_picks_the_face)
{
    static const struct {
        Float choice, share;
        int face, pieces;
    } cases[] = {
        {1.0F, 0.9F, FACE_SONIC, 9},     {2.5F, 0.0F, FACE_KNUCKLES, 9},
        {3.98F, 0.0F, FACE_TAILS, 11},   {0.0F, 0.0F, FACE_SONIC, 9},
        {0.9F, 0.34F, FACE_KNUCKLES, 9}, {4.0F, 0.99F, FACE_TAILS, 11},
    };
    int i;

    for (i = 0; i < 6; i++) {
        begin_with(pop_up_target_step);
        POP_UP->choice = cases[i].choice;
        roll_all(cases[i].share);
        run(TOP, 1);
        run(BOARD, 1);
        CHECK_INT(POP_UP->face, cases[i].face);
        CHECK_INT(BOARD_OF(BOARD)->count, cases[i].pieces);
        CHECK_PTR(heap[cases[i].pieces - 1].model,
                  &face_models[cases[i].pieces - 1]);
    }
}

TEST(a_used_pop_up_stands_open_and_bare)
{
    used = TRUE;
    begin_pop_up();
    CHECK_INT(made, 1);
    CHECK_FLOAT(POP_UP->rise, 30.0F);
    CHECK_FLOAT(POP_UP->scl_z.doors, 0.1F);
    hero.pos.x = 100.0F;
    run(TOP, 30);
    CHECK_INT(POP_UP->mode, TARGET_DONE);
    CHECK_INT(draws, 6);
    CHECK_INT(glares, 0);
    CHECK_INT(registered, 30);
}

TEST(the_box_draws_its_doors_and_board)
{
    begin_up();
    POP_UP->ang.z = 0x4000;
    run(TOP, 1);
    CHECK_INT(draws, 6 + 9);
    CHECK_NEAR(of(&box_models[1])->ahead.z, 0.1F, 1e-3F);
    CHECK_NEAR(of(&box_models[2])->ahead.z, 0.1F, 1e-3F);
    CHECK_NEAR(of(&box_models[3])->ahead.z, 1.0F, 1e-3F);
    /* the riser goes with the tilt, and the board on it stands upright */
    CHECK_AT(of(&box_models[3])->at, 70.0F, 0.0F, 0.0F);
    CHECK_AT(of(&box_models[4])->up, 69.0F, 0.0F, 0.0F);
    CHECK_AT(of(&box_models[5])->up, 70.0F, 1.0F, 0.0F);
    CHECK_AT(of(&face_models[0])->at, 70.0F, 10.0F, 0.0F);
    CHECK_AT(glare_at, 63.5F, 0.0F, -6.5F);
    POP_UP->glare = 0x3c00;
    run(TOP, 1);
    CHECK_AT(glare_way, 1.0F, 0.0F, 0.0F);
}

TEST(the_box_draws_on_the_first_step)
{
    begin_pop_up();
    frame_step = 1;
    run(TOP, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(registered, 1);
    frame_later_draws = 1;
    run(TOP, 1);
    CHECK(draws > 0);
    frame_step = 2;
    run(TOP, 1);
    CHECK_INT(draws, 0);
    leaving = TRUE;
    run(TOP, 1);
    CHECK_INT(registered, 3);
}

/* ---- the board ----------------------------------------------------------- */

TEST(the_board_takes_its_faces_pieces)
{
    begin_pop_up();
    CHECK_INT(BOARD_OF(BOARD)->hits, 1);
    CHECK_FLOAT(BOARD_OF(BOARD)->collision->shapes->radius, 5.0F);
    CHECK_AT(heap[4].pos.point, 4.0F, 10.0F, 0.0F);
    CHECK_AT(heap[4].speed.point, 1.2F, 3.0F, -1.0F);
    CHECK_INT(heap[4].ang.y, 4);
    CHECK_INT(heap[4].state, PIECE_ON);
}

TEST(the_board_can_be_hit_once_it_rises)
{
    begin_pop_up();
    run(BOARD, 3);
    CHECK_INT(registered, 0);
    POP_UP->mode = TARGET_RISE;
    POP_UP->rise = 15.0F;
    POP_UP->ang.y = 0x4000;
    run(BOARD, 1);
    CHECK_INT(registered, 1);
    CHECK_AT(BOARD_OF(BOARD)->pos, 103.0F, 5.0F, 0.0F);
    hit(BOARD, COLLISION_ENEMY);
    CHECK_INT(poms, 0);
    CHECK_INT(registered, 2);
}

TEST(one_hit_breaks_a_pop_ups_board)
{
    int i;

    begin_up();
    hit(BOARD, COLLISION_PLAYER);
    CHECK_INT(last_sound, SE_HIT);
    CHECK_AT(pom_at, 95.5F, 10.0F, 8.0F);
    CHECK_INT(POP_UP->mode, TARGET_DONE);
    CHECK_PTR(used_task, &children[TOP].task);
    CHECK_INT(released, 1);
    CHECK_INT(bonuses, 0);
    CHECK_INT(BOARD_OF(BOARD)->flags & COLLISION_DAMAGED, 0);
    for (i = 0; i < 9; i++) {
        CHECK_INT(heap[i].state, PIECE_FALLING);
        CHECK_INT(heap[i].timer, 120);
    }
    run(BOARD, 10);
    CHECK_AT(heap[4].pos.point, 16.0F, 40.0F - (GRAVITY * 45.0F), -10.0F);
    CHECK_INT(heap[4].ang.x, 0x38e * 10);
    run(BOARD, 109);
    CHECK_INT(destroyed, 0);
    run(BOARD, 1);
    CHECK_INT(destroyed, 1);
    run(TOP, 1);
    CHECK_INT(draws, 6); /* no piece is left to draw */
    children[BOARD].task.destructor(&children[BOARD].task);
    CHECK_INT(freed, 1);
    CHECK_PTR(POP_UP->board, NULL);
}

TEST(a_locked_board_counts_for_the_volley)
{
    begin_up();
    lock_extra.unk_02 = 7;
    lock_task.extra = &lock_extra;
    locked.lockon = &lock_task;
    hit(BOARD, COLLISION_ATTACK);
    CHECK_INT(bonuses, 1);
    CHECK_INT(used_count, 1);
}

TEST(a_falling_piece_doesnt_tilt)
{
    begin_up();
    BOARD_OF(BOARD)->ang.z = 0x4000;
    heap[8].state = PIECE_FALLING;
    heap[7].state = PIECE_GONE;
    run(TOP, 1);
    CHECK_INT(draws, 6 + 8);
    CHECK_AT(of(&face_models[4])->at, 90.0F, 30.0F + 4.0F, 0.0F);
    CHECK_AT(of(&face_models[8])->at, 108.0F, 40.0F, 0.0F);
}

TEST(without_memory_there_is_no_board_to_draw)
{
    no_heap = TRUE;
    begin_pop_up();
    run(TOP, 1);
    CHECK_INT(draws, 6);
    BOARD_OF(BOARD)->draw_all(&children[BOARD].task);
    CHECK_INT(draws, 6);
    children[BOARD].task.destructor(&children[BOARD].task);
    CHECK_INT(freed, 0);
}

TEST(draw_all_draws_even_the_gone)
{
    begin_up();
    heap[3].state = PIECE_GONE;
    draws = 0;
    BOARD_OF(BOARD)->draw_all(&children[BOARD].task);
    CHECK_INT(draws, 9);
}

/* ---- the cart ------------------------------------------------------------ */

static void begin_moving(void)
{
    begin_with(moving_target_step);
    run(TOP, 1);
    if (made > CART_BOARD) {
        run(CART_BOARD, 1);
    }
}

TEST(the_cart_rides_out_and_back)
{
    begin_moving();
    CHECK_INT(made, 3);
    CHECK_INT(RIDE->face, FACE_SONIC);
    PATH->ang.y = 0x4000;
    run(TOP, 10);
    CHECK_NEAR(PATH->along, 0.5F, 1e-4F);
    CHECK_AT(RIDE->pos, 105.0F, 0.0F, 0.0F);
    CHECK_NEAR((Float)RIDE->scl_z.wheel, 5.0F * WHEEL_TURN, 2.0F);
    CHECK_INT(stepped, 10);
    PATH->along = 0.99F;
    run(TOP, 1);
    CHECK_FLOAT(PATH->along, 1.0F);
    CHECK_INT(PATH->mode, MOVING_AT_END);
    CHECK_INT(stops, 1);
    /* it waits for the swing to come round */
    PATH->phase = 0xfc00;
    run(TOP, 2);
    CHECK_INT(PATH->mode, MOVING_AT_END);
    CHECK_INT(PATH->phase, 0x400);
    run(TOP, 1);
    CHECK_INT(PATH->mode, MOVING_BACK);
    CHECK_INT(last_sound, SE_RUMBLE);
    CHECK_NEAR(PATH->swing, 0.99F, 1e-5F);
    run(TOP, 10);
    CHECK_NEAR(PATH->along, 0.5F, 1e-4F);
    PATH->along = 0.01F;
    run(TOP, 1);
    CHECK_FLOAT(PATH->along, 0.0F);
    CHECK_INT(PATH->mode, MOVING_AT_START);
    PATH->phase = 0x7c00;
    run(TOP, 2);
    CHECK_INT(PATH->mode, MOVING_AT_START);
    run(TOP, 1);
    CHECK_INT(PATH->mode, MOVING_OUT);
    CHECK_INT(stops, 2);
    CHECK_INT(sounds, 2);
}

TEST(the_swing_dies_away)
{
    begin_moving();
    PATH->swing = 1.0F;
    PATH->phase = 0x3c00;
    run(TOP, 1);
    CHECK_INT(PATH->ang.z, 8192);
    CHECK_NEAR(PATH->swing, 0.99F, 1e-5F);
    PATH->phase = 0xbc00;
    PATH->swing = 0.5F;
    run(TOP, 1);
    CHECK_INT(PATH->ang.z, 0x10000 - 4096);
    PATH->phase = 0xfc00;
    run(TOP, 1);
    CHECK_INT(PATH->phase, 0);
}

#if __SIZEOF_POINTER__ == 4
/* the board's place is written through task_work, which lies otherwise where
 * pointers are wider */
TEST(the_board_goes_with_the_cart)
{
    begin_moving();
    PATH->swing = 1.0F;
    PATH->phase = 0x3c00;
    run(TOP, 1);
    CHECK_AT(BOARD_OF(CART_BOARD)->pos, 100.0F, 0.0F, 0.5F);
    CHECK_INT(BOARD_OF(CART_BOARD)->ang.z, 8192);
    editing = TRUE;
    PATH->ang.y = 0x4000;
    run(TOP, 1);
    CHECK_INT(lines, 1);
    CHECK_AT(line_to, 110.0F, 0.0F, 0.0F);
    CHECK_INT(RIDE->ang.y, 0x4000);
}
#endif

TEST(the_cart_draws_its_wheel_and_a_large_board)
{
    begin_moving();
    RIDE->scl_z.wheel = 0x4000;
    BOARD_OF(CART_BOARD)->ang.z = 0;
    run(CART, 1);
    CHECK_INT(draws, 6 + 9);
    CHECK_INT(RIDE->glare, 0x400);
    CHECK_NEAR(of(&cart_models[2])->ahead.y, -1.0F, 1e-3F);
    CHECK_NEAR(of(&cart_models[1])->ahead.y, 0.0F, 1e-3F);
    /* turned a quarter about y, and twice the size */
    CHECK_AT(of(&face_models[4])->at, RIDE->pos.x, 20.0F, RIDE->pos.z + 8.0F);
    CHECK_INT(glares, 1);
    CHECK_AT(glare_at, RIDE->pos.x + 9.0998F, 15.5015F, -0.018F);
}

TEST(three_hits_break_a_carts_board)
{
    int i;

    begin_moving();
    CHECK_INT(BOARD_OF(CART_BOARD)->hits, 3);
    CHECK_FLOAT(BOARD_OF(CART_BOARD)->collision->shapes->radius, 10.0F);
    CHECK_FLOAT(BOARD_OF(CART_BOARD)->collision->shapes->size_y, 12.0F);
    CHECK_INT(BOARD_OF(CART_BOARD)->ang.y, -0x4000);
    hit(CART_BOARD, COLLISION_PLAYER);
    for (i = 0; i < 9; i++) {
        CHECK_INT(heap[i].state, i == 3 || i == 7 ? PIECE_FALLING : PIECE_ON);
    }
    CHECK_INT(heap[3].timer, 119);
    CHECK_INT(RIDE->mode, TARGET_RIDING);
    CHECK_INT(used_count, 0);
    hit(CART_BOARD, COLLISION_ATTACK);
    for (i = 0; i < 9; i++) {
        CHECK_INT(heap[i].state, i == 3 || i == 7 || i == 5 || i == 8
                                     ? PIECE_FALLING
                                     : PIECE_ON);
    }
    hit(CART_BOARD, COLLISION_PLAYER);
    CHECK_INT(heap[0].state, PIECE_FALLING);
    CHECK_INT(heap[3].timer, 118); /* already falling */
    CHECK_INT(RIDE->mode, TARGET_DONE);
    CHECK_PTR(used_task, &children[TOP].task);
    CHECK_INT(poms, 3);
    CHECK_INT(released, 3);
}

TEST(breaking_it_clears_the_stage)
{
    begin_moving();
    RIDE->mode = TARGET_DONE;
    run(TOP, 1);
    CHECK_INT(PATH->mode, MOVING_DONE);
    run(TOP, 1);
    CHECK_INT(stops, 1);
    run(TOP, 29);
    CHECK_INT(cleared, 0);
    run(TOP, 1);
    CHECK_INT(cleared, 1);
    run(TOP, 60);
    CHECK_INT(cleared, 1);
    run(CART, 1);
    CHECK_INT(glares, 0);
}

TEST(a_used_carts_run_is_over_at_once)
{
    used = TRUE;
    begin_moving();
    CHECK_INT(made, 2);
    CHECK_INT(RIDE->mode, TARGET_DONE);
    run(TOP, 1);
    CHECK_INT(PATH->mode, MOVING_DONE);
    run(CART, 1);
    CHECK_INT(draws, 6);
}

TEST(a_path_outlives_its_cart)
{
    begin_moving();
    children[CART].task.destructor(&children[CART].task);
    CHECK_PTR(PATH->cart, NULL);
    run(TOP, 3);
    CHECK_INT(PATH->mode, MOVING_OUT);
    CHECK_NEAR(PATH->along, 0.15F, 1e-4F);
    children[TOP].task.destructor(&children[TOP].task);
    CHECK_INT(stops, 1);
    leaving = TRUE;
    run(TOP, 1);
    CHECK_NEAR(PATH->along, 0.15F, 1e-4F);
}

TEST(a_layout_that_differs_starts_nothing)
{
    same_place = 0;
    begin_with(moving_target_step);
    run(TOP, 1);
    CHECK_INT(made, 1);
    begin_with(pop_up_target_step);
    run(TOP, 1);
    CHECK_INT(made, 1);
}
