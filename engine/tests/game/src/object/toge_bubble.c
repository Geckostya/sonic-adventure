/* src/object/toge_bubble.c: the spikes, the big bubbles and the streams */
#include <stdarg.h>
#include <stdlib.h>

/* rand gives the numbers the test lines up, over and over */
static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#include "collision/collision.h"
#include "object/common.h"
#include "system/task.h"

/* each init asks that its view of the work keep its fields where task_work
 * does. a 64-bit host's pointers move them, but nothing here reads one
 * view's fields by the other's, so the views may differ */
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) TRUE

#define rand test_rand
#include "object/toge_bubble.c"
#undef rand

#include "fakes/xmtrx.h"

#define HALF ((RAND_MAX + 1) / 2)
#define TASKS 24
#define SMALL_DRAWS 64

static NJS_MATRIX stack[8];
static struct task task, tasks[TASKS];
static union {
    struct task_work work;
    struct bubble_work bubble;
    struct big_bubble_work big;
    struct bubble_stream_work stream;
} work, big;
static struct task big_task;
static struct collision_work record, hit;
static struct collision_shape shapes[2];
static struct task_work toucher;
static struct task toucher_task;
static NJS_MODEL plate_model, spike_model;
static NJS_OBJECT spike_object;
static Bool leaving, editing;
static Float leave_range;
static int registers, created, blocks, heap_left, children, untimed;
static int modes_set, mode_player, mode_set, kind_given;
static struct task *destroyed;
static int destroys;
static NJS_POINT3 player_at[2];

Bool placement_try_leave(struct task *asked)
{
    return leaving;
}

Bool placement_try_leave_by(struct task *asked, Float range)
{
    leave_range = range;
    return leaving;
}

Bool placement_editing(struct task *asked)
{
    return editing;
}

void collision_init(struct task *owner, const struct collision_shape *given,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(unused, 1);
    kind_given = count;
    memcpy(shapes, given, count * sizeof *given);
    record.shapes = shapes;
    if (owner == &big_task) {
        big.big.collision = &record;
    } else {
        owner->work->collision = &record;
    }
}

void collision_register(struct task_work *entered)
{
    registers++;
}

void *heap_alloc(int size)
{
    void *block;

    if (heap_left-- <= 0) {
        return NULL;
    }
    block = malloc((size_t)size);
    memset(block, 0xff, (size_t)size);
    blocks++;
    return block;
}

void *heap_calloc(int count, int size)
{
    void *block = heap_alloc(count * size);

    if (block != NULL) {
        memset(block, 0, (size_t)count * (size_t)size);
    }
    return block;
}

void heap_free(void *block)
{
    if (block != NULL) {
        blocks--;
        free(block);
    }
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *made;

    CHECK_INT(flags, 0);
    CHECK_INT(level, 6);
    if (created >= TASKS) {
        return NULL;
    }
    made = &tasks[created++];
    memset(made, 0, sizeof *made);
    made->step = step;
    return made;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_PTR(step, big_bubble_init);
    CHECK_PTR(parent, &task);
    children++;
    return NULL;
}

void task_destroy(struct task *dead)
{
    destroyed = dead;
    destroys++;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    *pos = player_at[player];
    return TRUE;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    modes_set++;
    mode_player = player;
    mode_set = mode;
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = from->x - to->x, y = from->y - to->y, z = from->z - to->z;

    return (x * x) + (y * y) + (z * z);
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

/* the set editor's notes, in order, and its marker */
static struct {
    Int at;
    char text[40];
} notes[16];
static int note_count;
static NJS_POINT3 marked;
static int marks;

static void note(Int at, const char *format, va_list args)
{
    notes[note_count & 15].at = at;
    vsnprintf(notes[note_count & 15].text, 40, format, args);
    note_count++;
}

void njPrint(Int at, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    note(at, format, args);
    va_end(args);
}

void njPrintC(Int at, const char *text)
{
    njPrint(at, "%s", text);
}

static void check_note(int i, int column, int row, const char *text)
{
    CHECK_INT(notes[i].at, NJM_LOCATION(column, row));
    CHECK_STR(notes[i].text, text);
}

void marker_draw(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    marked = *pos;
    marks++;
}

void draw_attr_clear(Uint32 set, Uint32 flags)
{
    CHECK_INT(set, 0);
    CHECK_INT(flags, NJD_FLAG_IGNORE_SPECULAR);
}

void draw_attr_set(Uint32 set, Uint32 flags)
{
    CHECK_INT(set, 0);
    CHECK_INT(flags, NJD_FLAG_USE_ALPHA);
}

/* what was drawn */
static struct draw {
    const void *what;
    NJS_POINT3 at;
    Float sx, sy;
    NJS_ARGB color;
} drawn[SMALL_DRAWS];
static int draws;
static NJS_ARGB color_now;
static int source_now, destination_now;

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    color_now = *color;
}

static Float length(const NJS_VECTOR *vector)
{
    return njSqrt((vector->x * vector->x) + (vector->y * vector->y) +
                  (vector->z * vector->z));
}

static struct draw *draw_note(const void *what)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR one = {1.0F, 0.0F, 0.0F}, up = {0.0F, 1.0F, 0.0F}, turned;
    struct draw *draw;

    CHECK(draws < SMALL_DRAWS);
    draw = &drawn[draws++];
    draw->what = what;
    draw->color = color_now;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &one, &turned);
    draw->sx = length(&turned);
    njCalcVector(NULL, &up, &turned);
    draw->sy = length(&turned);
    return draw;
}

void draw_model(NJS_MODEL *model)
{
    draw_note(model);
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    struct draw *draw = draw_note(sprite);

    CHECK_INT(n, 0);
    CHECK_INT(attr, NJD_SPRITE_COLOR | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(untimed, frame_step == 0 && draw->color.r == 1.0F &&
                               task.step == bubble_stream_step
                           ? 0
                           : 1);
    draw->at = sprite->p;
    draw->sx = sprite->sx;
    draw->sy = sprite->sy;
}

void njDrawObject(NJS_OBJECT *object)
{
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    draw_note(object);
}

/* the surfaces round the point: each object's, by its place in the list */
#define SURFACES 4
static struct {
    NJS_OBJECT object;
    NJS_MODEL model;
    Bool above, below;
    Float top, bottom;
} surfaces[SURFACES];
static NJS_POINT3 asked_at;

void world_list_near(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 20.0F);
    asked_at.x = x;
    asked_at.y = y;
    asked_at.z = z;
}

Bool polygon_find_heights(struct height_query *query, NJS_OBJECT *object,
                          Uint32 flags)
{
    int i;

    for (i = 0; i < SURFACES; i++) {
        if (object == &surfaces[i].object) {
            CHECK_INT(flags, i + 1);
            query->above.found = surfaces[i].above;
            query->above.level = surfaces[i].top;
            query->below.found = surfaces[i].below;
            query->below.level = surfaces[i].bottom;
            return surfaces[i].above || surfaces[i].below;
        }
    }
    return FALSE;
}

static void surface_add(Bool above, Float top, Bool below, Float bottom)
{
    int i = world_count++;

    surfaces[i].above = above;
    surfaces[i].top = top;
    surfaces[i].below = below;
    surfaces[i].bottom = bottom;
    surfaces[i].object.model = &surfaces[i].model;
    surfaces[i].object.scl[0] = 1.0F;
    surfaces[i].object.scl[1] = 1.0F;
    surfaces[i].object.scl[2] = 1.0F;
    world_objects[i].object = &surfaces[i].object;
    world_objects[i].owner = NULL;
    world_objects[i].flags = i + 1;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void setup(void)
{
    memset(&task, 0, sizeof task);
    memset(&big_task, 0, sizeof big_task);
    memset(&work, 0, sizeof work);
    memset(&big, 0, sizeof big);
    memset(&record, 0, sizeof record);
    memset(&hit, 0, sizeof hit);
    memset(&toucher, 0, sizeof toucher);
    memset(surfaces, 0, sizeof surfaces);
    memset(world_objects, 0, sizeof surfaces);
    task.work = &work.work;
    big_task.work = &big.work;
    big_task.parent = &task;
    toucher_task.work = &toucher;
    hit.owner = &toucher_task;
    toge_object.model = &plate_model;
    toge_object.child = &spike_object;
    spike_object.model = &spike_model;
    leaving = editing = FALSE;
    registers = created = blocks = children = untimed = modes_set = 0;
    note_count = marks = 0;
    destroys = draws = random_count = random_next = 0;
    destroyed = NULL;
    heap_left = 1000;
    world_count = 0;
    frame_step = 0;
    frame_later_draws = FALSE;
    player_at[0].x = player_at[1].x = 9999.0F;
    source_now = destination_now = -1;
    njInitMatrix(stack, 8, 0);
}

static void toge_setup(Float x, Float z, Angle tilt)
{
    setup();
    work.work.pos.x = 100.0F;
    work.work.pos.y = 20.0F;
    work.work.pos.z = 10.0F;
    work.work.scl.x = x;
    work.work.scl.z = z;
    work.work.ang.x = tilt;
    work.work.ang.z = 0x1234;
}

TEST(the_spikes_shapes)
{
    static const struct {
        Angle tilt, kept;
        Bool flat;
    } tilts[] = {{0, 0, TRUE},
                 {0x3fff, 0, TRUE},
                 {0x4000, 0x4000, FALSE},
                 {0x7fff, 0x4000, FALSE},
                 {0x8000, 0x8000, TRUE},
                 {0xffff, 0xc000, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        toge_setup(2.0F, 3.0F, tilts[i].tilt);
        work.work.mode = 9;
        work.work.tick = 9;
        toge_init(&task);
        CHECK_PTR(task.step, toge_step);
        CHECK_PTR(task.draw, toge_draw);
        CHECK_INT(work.work.mode, TOGE_DOWN);
        CHECK_INT(work.work.tick, 0);
        CHECK_INT(work.work.ang.x, tilts[i].kept);
        CHECK_INT(work.work.ang.z, 0);
        CHECK_INT(kind_given, 2);
        CHECK_FLOAT(shapes[0].radius, 15.0F);
        CHECK_FLOAT(shapes[1].radius, 14.0F);
        if (tilts[i].flat) {
            CHECK_FLOAT(shapes[0].size_y, 3.5F);
            CHECK_FLOAT(shapes[0].size_z, 22.5F);
            CHECK_FLOAT(shapes[1].size_y, 2.0F);
            CHECK_FLOAT(shapes[1].size_z, 21.5F);
        } else {
            CHECK_FLOAT(shapes[0].size_y, 22.5F);
            CHECK_FLOAT(shapes[0].size_z, 3.5F);
            CHECK_FLOAT(shapes[1].size_y, 21.5F);
            CHECK_FLOAT(shapes[1].size_z, 2.0F);
        }
        CHECK(shapes[1].levels & SHAPE_HURTS_PLAYERS);
        task.destructor(&task);
    }
}

TEST(a_grid_has_a_spike_at_least)
{
    toge_setup(0.9F, -5.0F, 0);
    toge_init(&task);
    CHECK_INT(VARS(&work.work)->count[0], 1);
    CHECK_INT(VARS(&work.work)->count[1], 1);
    toge_setup(1.0F, 2.9F, 0);
    toge_init(&task);
    CHECK_INT(VARS(&work.work)->count[0], 1);
    CHECK_INT(VARS(&work.work)->count[1], 2);
}

/* down 60 steps, up over 10, up 60 and down over 10, round and round. they
 * hurt from the last of the rise to the first of the sink */
TEST(the_spikes_rise_and_sink)
{
    int i;

    toge_setup(1.0F, 1.0F, 0);
    toge_init(&task);
    for (i = 1; i <= 3 * 140; i++) {
        int at = i % 140;
        Float lift = at < 60    ? 0.0F
                     : at < 70  ? (Float)(at - 60) * 0.6F
                     : at < 130 ? 6.0F
                                : 6.0F - ((Float)(at - 130) * 0.6F);

        toge_step(&task);
        CHECK_NEAR(VARS(&work.work)->lift, lift, 0.001F);
        CHECK_INT((shapes[1].flags & SHAPE_OFF) == 0, at >= 70 && at < 130);
        CHECK_INT(work.work.mode, at < 60    ? TOGE_DOWN
                                  : at < 70  ? TOGE_RISE
                                  : at < 130 ? TOGE_UP
                                             : TOGE_SINK);
        CHECK_INT(registers, i);
        CHECK_INT(draws, 2);
        draws = 0;
    }
    leaving = TRUE;
    toge_step(&task);
    CHECK_INT(registers, 420);
    CHECK_INT(draws, 0);
}

TEST(the_grid_draws)
{
    int i;

    toge_setup(2.0F, 3.0F, 0);
    toge_init(&task);
    VARS(&work.work)->lift = 4.0F;
    toge_draw(&task);
    CHECK_INT(draws, 12);
    for (i = 0; i < 6; i++) {
        Float x = 100.0F - 7.5F + ((Float)(i / 3) * 15.0F);
        Float z = 10.0F - 15.0F + ((Float)(i % 3) * 15.0F);

        CHECK_PTR(drawn[i * 2].what, &plate_model);
        check_point(&drawn[i * 2].at, x, 20.0F, z);
        CHECK_PTR(drawn[(i * 2) + 1].what, &spike_model);
        check_point(&drawn[(i * 2) + 1].at, x, 24.0F, z);
    }
    CHECK_INT(_stack_size_, 1);
    /* on a wall, turned */
    toge_setup(1.0F, 1.0F, 0x4000);
    work.work.ang.y = 0x4000;
    toge_init(&task);
    VARS(&work.work)->lift = 4.0F;
    draws = 0;
    toge_draw(&task);
    check_point(&drawn[1].at, 104.0F, 20.0F, 10.0F);
}

TEST(the_editor_counts_the_spikes_again)
{
    toge_setup(1.0F, 1.0F, 0x1234);
    editing = TRUE;
    toge_init(&task);
    CHECK_PTR(work.work.collision, NULL);
    CHECK_INT(work.work.ang.x, 0x1234);
    work.work.scl.x = 2.0F;
    toge_step(&task);
    CHECK_INT(draws, 4);
    CHECK_INT(registers, 0);
    CHECK_INT(note_count, 2);
    check_note(0, 10, 31, "SCL X -> X NUMBER");
    check_note(1, 10, 33, "SCL Z -> Z NUMBER");
    CHECK_INT(work.work.tick, 0);
}

/* bubble_find_heights */

static int find(Float *top, Float *bottom)
{
    return bubble_find_heights(top, bottom, 1.0F, 50.0F, 3.0F);
}

TEST(the_heights_round_a_point)
{
    Float top, bottom;

    setup();
    CHECK_INT(find(&top, &bottom), 0);
    check_point(&asked_at, 1.0F, 50.0F, 3.0F);
    CHECK_FLOAT(top, GROUND_FAR);
    CHECK_FLOAT(bottom, -GROUND_FAR);
    surface_add(TRUE, 90.0F, TRUE, 10.0F);
    CHECK_INT(find(&top, &bottom), FOUND_SURFACE | FOUND_GROUND);
    CHECK_FLOAT(top, 90.0F);
    CHECK_FLOAT(bottom, 10.0F);
    surface_add(TRUE, 80.0F, TRUE, 20.0F); /* nearer both ways */
    surface_add(TRUE, 95.0F, TRUE, 5.0F);
    find(&top, &bottom);
    CHECK_FLOAT(top, 80.0F);
    CHECK_FLOAT(bottom, 20.0F);
    CHECK_INT(find(NULL, NULL), FOUND_SURFACE | FOUND_GROUND);
    /* at the point is neither above nor below */
    setup();
    surface_add(TRUE, 50.0F, TRUE, 50.0F);
    CHECK_INT(find(&top, &bottom), 0);
    /* nor does one as far as can be count */
    setup();
    surface_add(TRUE, GROUND_FAR, TRUE, -GROUND_FAR);
    CHECK_INT(find(&top, &bottom), 0);
    /* one side alone */
    setup();
    surface_add(TRUE, 60.0F, FALSE, 40.0F);
    CHECK_INT(find(&top, &bottom), FOUND_SURFACE);
    CHECK_FLOAT(bottom, -GROUND_FAR);
    setup();
    surface_add(FALSE, 60.0F, TRUE, 40.0F);
    CHECK_INT(find(&top, &bottom), FOUND_GROUND);
    CHECK_FLOAT(top, GROUND_FAR);
}

/* the game's own bug: the entry past the list counts too. the repair reads
 * only the list's */
TEST(the_heights_take_the_entry_past_the_list)
{
    Float top;

    setup();
    surface_add(TRUE, 90.0F, FALSE, 0.0F);
    surface_add(TRUE, 80.0F, FALSE, 0.0F);
    surface_add(TRUE, 70.0F, FALSE, 0.0F);
    world_count = 1;
    find(&top, NULL);
    CHECK_FLOAT(top, 90.0F);
    world_count = 0; /* but an empty list is empty */
    CHECK_INT(find(&top, NULL), 0);
}

TEST(a_tasks_surface_counts_in_reach_and_moves)
{
    static struct task owner;
    static struct task_force force;
    Float top, bottom;
    int axis;

    setup();
    owner.force = (void *)&force;
    force.speed.y = 2.0F;
    surface_add(TRUE, 90.0F, TRUE, 10.0F);
    world_objects[0].owner = &owner;
    surfaces[0].object.pos[0] = 1.0F + 3.0F;
    surfaces[0].object.pos[1] = 5000.0F; /* unread */
    surfaces[0].object.pos[2] = 3.0F - 4.0F;
    surfaces[0].model.r = 5.0F; /* at its very edge is out */
    CHECK_INT(find(&top, &bottom), 0);
    surfaces[0].model.r = 5.1F;
    CHECK_INT(find(&top, &bottom), FOUND_SURFACE | FOUND_GROUND);
    CHECK_FLOAT(top, 92.0F);
    CHECK_FLOAT(bottom, 12.0F);
    surfaces[0].model.r = 2.6F;
    CHECK_INT(find(&top, &bottom), 0);
    for (axis = 0; axis < 3; axis++) {
        surfaces[0].object.scl[axis] = 2.0F;
        CHECK_INT(find(&top, &bottom), FOUND_SURFACE | FOUND_GROUND);
        surfaces[0].object.scl[axis] = 1.0F;
    }
}

/* O BUBBLE and its big bubbles */

TEST(a_bubbles_place_needs_a_surface)
{
    setup();
    work.bubble.pos.y = 5.0F;
    work.bubble.search_offset = 30.0F;
    bubble_init(&task);
    CHECK_PTR(task.step, NULL);
    CHECK_FLOAT(asked_at.y, 35.0F);
    surface_add(FALSE, 0.0F, TRUE, 1.0F); /* ground alone won't do */
    bubble_init(&task);
    CHECK_PTR(task.step, NULL);
    surface_add(TRUE, 60.0F, FALSE, 0.0F);
    bubble_init(&task);
    CHECK_PTR(task.step, bubble_step);
    CHECK_FLOAT(work.bubble.surface, 60.0F);
    task.destructor(&task);
}

TEST(big_bubbles_go_each_601_steps)
{
    int i;

    setup();
    surface_add(TRUE, 60.0F, FALSE, 0.0F);
    bubble_init(&task);
    for (i = 0; i < 1803; i++) {
        bubble_step(&task);
        CHECK_INT(children, 1 + (i / 601));
    }
    CHECK_INT(stub_calls("task_step_children"), 1803);
    leaving = TRUE;
    bubble_step(&task);
    CHECK_INT(children, 3);
    CHECK_INT(stub_calls("task_step_children"), 1803);
}

TEST(the_editor_finds_the_surface_again)
{
    setup();
    surface_add(TRUE, 60.0F, FALSE, 0.0F);
    bubble_init(&task);
    surfaces[0].top = 70.0F;
    bubble_step(&task);
    CHECK_FLOAT(work.bubble.surface, 60.0F);
    CHECK_INT(marks, 0);
    editing = TRUE;
    work.bubble.search_offset = 7.0F;
    bubble_step(&task);
    CHECK_FLOAT(work.bubble.surface, 70.0F);
    CHECK_FLOAT(asked_at.y, 7.0F);
    CHECK_INT(marks, 1);
    CHECK_FLOAT(marked.y, 7.0F);
    CHECK_INT(note_count, 2);
    check_note(0, 17, 20, "<-COLLI SEARCH OFFSET");
    check_note(1, 4, 23, "COLLISION HEIGHT 70.000000");
}

static void big_setup(int pick)
{
    setup();
    work.bubble.pos.x = 100.0F;
    work.bubble.pos.y = 20.0F;
    work.bubble.pos.z = 10.0F;
    work.bubble.surface = 60.0F;
    big.big.pos = work.bubble.pos;
    random_count = 1;
    randoms[0] = pick;
    big_bubble_init(&big_task);
    randoms[0] = HALF; /* no sway */
}

TEST(a_big_bubbles_start)
{
    big_setup(0);
    CHECK_PTR(big_task.step, big_bubble_grow);
    CHECK_PTR(big_task.draw, big_bubble_draw);
    CHECK_FLOAT(big.big.size, 0.0F);
    CHECK_FLOAT(big.big.radius, 2.0F);
    CHECK_NEAR(big.big.rise, 0.1F, 0.0001F);
    CHECK_NEAR(big.big.growth, 0.05F, 0.0001F);
    CHECK_INT(big.big.life, 1200);
    CHECK_INT(kind_given, 1);
    big_setup(HALF);
    CHECK_FLOAT(big.big.radius, 3.0F);
    CHECK_NEAR(big.big.rise, 0.095F, 0.0001F);
}

TEST(a_big_bubble_grows_as_it_rises)
{
    int i;

    big_setup(0);
    for (i = 1; i <= 100 && big_task.step == big_bubble_grow; i++) {
        big_task.step(&big_task);
        CHECK_NEAR(big.big.size, (Float)i * 0.05F, 0.001F);
        CHECK_NEAR(shapes[0].radius, big.big.size, 0.001F);
        CHECK_NEAR(record.radius, big.big.size + 8.0F, 0.001F);
        CHECK_INT(registers, i);
        CHECK_INT(draws, i > SMALL_DRAWS ? draws : i);
        if (draws == SMALL_DRAWS) {
            draws = 0;
            break;
        }
    }
    while (big_task.step == big_bubble_grow && i++ < 200) {
        draws = 0;
        big_task.step(&big_task);
    }
    CHECK_PTR(big_task.step, big_bubble_rise);
    CHECK_NEAR(big.big.pos.y, 30.05F, 0.1F);
    CHECK_NEAR(big.big.size, 5.0F, 0.06F);
}

/* just as high above O BUBBLE as it grows, it grows on, and just at the
 * surface it ends */
TEST(a_big_bubble_at_its_bounds)
{
    volatile Float reach;
    Float y;

    big_setup(0);
    big_bubble_grow(&big_task);
    y = big.big.pos.y;
    big_setup(0);
    work.bubble.pos.y = y - 10.0F;
    CHECK(work.bubble.pos.y + 10.0F == y);
    big_bubble_grow(&big_task);
    CHECK(big.big.pos.y == y);
    CHECK_PTR(big_task.step, big_bubble_grow);
    big_setup(0);
    big.big.size = 5.0F;
    reach = y + (5.0F * 0.6F);
    work.bubble.surface = reach;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 1);
    CHECK_INT(created, 1);
    heap_free(tasks[0].extra);
}

TEST(a_big_bubble_circles_and_stretches)
{
    big_setup(0);
    big.big.size = 5.0F;
    big.big.turn = 0x4000;
    big.big.phase = 0x4000 - NJM_DEG_ANG(5);
    big_bubble_rise(&big_task);
    check_point(&big.big.pos, 100.0F, 20.1F, 12.0F);
    CHECK_FLOAT(big.big.stretch, 1.0F);
    CHECK_INT(big.big.life, 1199);
    CHECK_INT(draws, 1);
    check_point(&drawn[0].at, 100.0F, 20.1F, 12.0F);
    CHECK_NEAR(drawn[0].sx, 5.0F / 32.0F, 0.001F);
    CHECK_NEAR(drawn[0].sy, 5.0F / 32.0F, 0.001F);
    CHECK_FLOAT(drawn[0].color.a, 1.0F);
    CHECK_FLOAT(color_now.a, 0.0F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    big.big.phase = 0xc000 - NJM_DEG_ANG(5);
    big_bubble_rise(&big_task);
    CHECK_NEAR(big.big.stretch, 0.85F, 0.001F);
    CHECK_NEAR(drawn[1].sy, 5.0F * 0.85F / 32.0F, 0.001F);
    /* the turn sways by a degree at most */
    randoms[0] = 0;
    big.big.turn = 0;
    big_bubble_rise(&big_task);
    CHECK_INT(big.big.turn, -NJM_DEG_ANG(1));
    randoms[0] = RAND_MAX;
    big.big.turn = 0;
    big_bubble_rise(&big_task);
    CHECK_NEAR((Float)big.big.turn, (Float)NJM_DEG_ANG(1), 1.0F);
}

TEST(a_big_bubble_bursts_on_a_player)
{
    int i;

    big_setup(0);
    big.big.size = 5.0F;
    record.flags = COLLISION_HIT;
    record.hit = &hit;
    hit.kind = COLLISION_ENEMY;
    PLAYER_VARS(&toucher)->player = 1;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 0);
    hit.kind = COLLISION_PLAYER;
    record.flags = 0;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 0);
    registers = 0;
    record.flags = COLLISION_HIT;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, &big_task);
    CHECK_INT(registers, 0);
    CHECK_INT(modes_set, 1);
    CHECK_INT(mode_player, 1);
    CHECK_INT(mode_set, PLAYER_MODE_BREATHE);
    CHECK_INT(created, 1);
    CHECK_PTR(tasks[0].step, bubble_burst_step);
    CHECK_FLOAT(BURST(&tasks[0])->surface, 60.0F);
    for (i = 0; i < BURST_DROPS; i++) {
        CHECK(((struct bubble_drop *)tasks[0].extra)[i].live);
    }
    heap_free(tasks[0].extra);
    heap_free(tasks[0].motion);
}

TEST(a_big_bubble_ends_at_the_surface)
{
    struct bubble_ripple *ripple;

    big_setup(0);
    big.big.size = 5.0F;
    big.big.pos.y = 56.8F; /* 0.1 on, still under 57 */
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 0);
    big.big.pos.y = 56.95F;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 1);
    CHECK_FLOAT(big.big.pos.y, 60.0F);
    CHECK_INT(created, 1);
    ripple = tasks[0].extra;
    check_point(&ripple->pos, 102.0F, 60.0F, 10.0F);
    CHECK_NEAR(ripple->growth, 0.05F, 0.0001F);
    CHECK_FLOAT(ripple->alpha, 0.5F);
    CHECK_NEAR(ripple->scale, 1.0F, 0.0001F);
    heap_free(ripple);
}

TEST(a_big_bubble_runs_out_of_life)
{
    big_setup(0);
    big.big.life = 1;
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 0);
    big_bubble_rise(&big_task);
    CHECK_INT(destroys, 1);
    CHECK_INT(created, 0);
    CHECK_INT(registers, 1);
}

/* a split frame's second step draws only where its draws reach a picture */
TEST(a_bubble_draws_on_the_steps_a_picture_shows)
{
    big_setup(0);
    frame_step = 1;
    big_bubble_draw(&big_task);
    CHECK_INT(draws, 0);
    frame_later_draws = TRUE;
    big_bubble_draw(&big_task);
    CHECK_INT(draws, 1);
    frame_step = 2;
    big_bubble_draw(&big_task);
    CHECK_INT(draws, 1);
    CHECK_INT(untimed, 0);
}

/* the drops of a burst */

static struct bubble_drop *burst_setup(Float surface)
{
    NJS_POINT3 pos = {100.0F, 20.0F, 10.0F};

    setup();
    random_count = 3;
    randoms[0] = HALF; /* the size 0.85 */
    randoms[1] = 0; /* no turn */
    randoms[2] = HALF; /* straight up */
    bubble_burst_create(&pos, 5.0F, surface);
    return tasks[0].extra;
}

TEST(a_burst_throws_its_drops)
{
    struct bubble_drop *drops = burst_setup(60.0F);
    int i;

    for (i = 0; i < BURST_DROPS; i++) {
        CHECK_NEAR(drops[i].size, 0.85F, 0.001F);
        check_point(&drops[i].pos, 100.0F, 20.85F, 10.0F);
        check_point(&drops[i].speed, 0.0F, 0.1F, 0.0F);
        CHECK_INT(drops[i].live, TRUE);
    }
    tasks[0].destructor(&tasks[0]);
    bubble_burst_step(&tasks[0]);
    CHECK_INT(destroys, 0);
    check_point(&drops[3].pos, 100.0F, 21.1F, 10.0F);
    CHECK_INT(draws, 4);
    check_point(&drawn[3].at, 100.0F, 21.1F, 10.0F);
    CHECK_NEAR(drawn[0].sx, 0.85F / 32.0F, 0.0001F);
    CHECK_NEAR(drawn[0].sy, 0.85F / 32.0F, 0.0001F);
    CHECK_FLOAT(drawn[0].color.a, 1.0F);
    CHECK_NEAR(drawn[0].color.r, 29.0F / 30.0F, 0.001F);
    CHECK_NEAR(drawn[0].color.g, 29.0F / 30.0F, 0.001F);
    CHECK_NEAR(drawn[0].color.b, 29.0F / 30.0F, 0.001F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    heap_free(drops);
    heap_free(tasks[0].motion);
}

TEST(a_ways_directions)
{
    NJS_VECTOR way;
    int i;

    setup();
    random_count = 2;
    randoms[0] = 0x2000; /* a quarter turn about y */
    randoms[1] = 0;
    bubble_burst_random_way(&way);
    check_point(&way, 1.0F, 0.0F, 0.0F);
    randoms[0] = 0;
    bubble_burst_random_way(&way);
    check_point(&way, 0.0F, 0.0F, 1.0F);
    randoms[1] = HALF;
    bubble_burst_random_way(&way);
    check_point(&way, 0.0F, 1.0F, 0.0F);
    for (i = 0; i <= RAND_MAX; i += 331) {
        randoms[0] = i;
        randoms[1] = RAND_MAX - i;
        bubble_burst_random_way(&way);
        CHECK(way.y >= -0.001F);
        CHECK_NEAR(length(&way), 1.0F, 0.001F);
    }
}

TEST(a_burst_fades_out)
{
    struct bubble_drop *drops = burst_setup(60.0F);
    int i;

    for (i = 1; i <= 28; i++) {
        draws = 0;
        bubble_burst_step(&tasks[0]);
        CHECK_INT(destroys, 0);
        CHECK_INT(draws, 4);
    }
    while (destroys == 0 && i < 40) {
        draws = 0;
        bubble_burst_step(&tasks[0]);
        i++;
    }
    CHECK(i == 31 || i == 32); /* by how 1/30 rounds */
    CHECK_INT(draws, 0);
    heap_free(drops);
    heap_free(tasks[0].motion);
}

/* at an alpha of just 0 it's over */
TEST(a_burst_ends_at_no_alpha)
{
    struct bubble_drop *drops = burst_setup(60.0F);

    BURST(&tasks[0])->alpha = 1.0F / FADE_STEPS;
    bubble_burst_step(&tasks[0]);
    CHECK_FLOAT(BURST(&tasks[0])->alpha, 0.0F);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 0);
    heap_free(drops);
    heap_free(tasks[0].motion);
}

/* a drop just at the surface isn't past it */
TEST(a_drop_at_the_surface)
{
    struct bubble_drop *drops = burst_setup(60.0F);
    Float y;

    bubble_burst_step(&tasks[0]);
    y = drops[0].pos.y;
    heap_free(drops);
    heap_free(tasks[0].motion);
    drops = burst_setup(y);
    bubble_burst_step(&tasks[0]);
    CHECK(drops[0].pos.y == y);
    CHECK_INT(drops[0].live, TRUE);
    CHECK_INT(draws, 4);
    heap_free(drops);
    heap_free(tasks[0].motion);
}

TEST(a_drop_ends_past_the_surface)
{
    struct bubble_drop *drops = burst_setup(21.4F);

    drops[1].pos.y = 0.0F;
    bubble_burst_step(&tasks[0]);
    CHECK_INT(draws, 4);
    draws = 0;
    bubble_burst_step(&tasks[0]); /* 21.35 */
    CHECK_INT(draws, 4);
    draws = 0;
    bubble_burst_step(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_INT(drops[0].live, FALSE);
    CHECK_INT(drops[1].live, TRUE);
    drops[1].live = FALSE;
    CHECK_INT(destroys, 0);
    bubble_burst_step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 1);
    heap_free(drops);
    heap_free(tasks[0].motion);
}

TEST(a_burst_without_room)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    setup();
    created = TASKS;
    bubble_burst_create(&pos, 1.0F, 1.0F);
    CHECK_INT(blocks, 0);
    CHECK_INT(destroys, 0);
    setup();
    heap_left = 0;
    bubble_burst_create(&pos, 1.0F, 1.0F);
    CHECK_INT(destroys, 1);
    setup();
    heap_left = 1; /* the drops, and no burst */
    bubble_burst_create(&pos, 1.0F, 1.0F);
    CHECK_INT(destroys, 1);
    CHECK_INT(blocks, 0);
}

/* the ripples */

TEST(a_ripple_spreads_and_starts_the_next)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct bubble_ripple *ripple, *next;
    int i;

    setup();
    bubble_ripple_create(&pos, 0.05F, 0.5F, 1.0F);
    ripple = tasks[0].extra;
    CHECK_PTR(tasks[0].draw, bubble_ripple_draw);
    CHECK_NEAR(ripple->fade, 0.05F, 0.0001F);
    CHECK_INT(ripple->steps, 0);
    for (i = 1; i <= 14; i++) {
        bubble_ripple_step(&tasks[0]);
    }
    CHECK_INT(created, 1);
    CHECK_NEAR(ripple->scale, 1.7F, 0.001F);
    CHECK_NEAR(ripple->alpha, -0.2F, 0.001F);
    CHECK_INT(draws, 14);
    CHECK_PTR(drawn[13].what, &ripple_object);
    check_point(&drawn[13].at, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(drawn[13].sx, 1.7F, 0.001F);
    CHECK_NEAR(drawn[13].sy, 1.0F, 0.001F);
    CHECK_FLOAT(drawn[13].color.a, 0.0F);
    CHECK_NEAR(drawn[13].color.r, -0.2F, 0.001F);
    CHECK_NEAR(drawn[13].color.g, -0.2F, 0.001F);
    CHECK_NEAR(drawn[13].color.b, -0.2F, 0.001F);
    CHECK_FLOAT(color_now.r, 0.0F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(_stack_size_, 1);
    bubble_ripple_step(&tasks[0]);
    CHECK_INT(created, 2);
    next = tasks[1].extra;
    check_point(&next->pos, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(next->scale, 1.0F, 0.001F);
    CHECK_NEAR(next->alpha, -0.25F, 0.001F);
    CHECK_NEAR(next->growth, 0.05F, 0.001F);
    CHECK_NEAR(next->fade, 0.025F, 0.001F);
    for (i = 16; i <= 27; i++) {
        bubble_ripple_step(&tasks[0]);
        CHECK_INT(destroys, 0);
    }
    draws = 0;
    frame_step = 1;
    bubble_ripple_draw(&tasks[0]);
    CHECK_INT(draws, 0);
    frame_step = 0;
    bubble_ripple_step(&tasks[0]); /* near -0.9 */
    bubble_ripple_step(&tasks[0]);
    CHECK(destroys > 0);
    CHECK_INT(created, 2);
    tasks[0].destructor(&tasks[0]);
    heap_free(ripple);
    heap_free(next);
}

TEST(a_ripple_without_room)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    setup();
    heap_left = 0;
    bubble_ripple_create(&pos, 1.0F, 1.0F, 1.0F);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, &tasks[0]);
}

/* an alpha of just -0.9 isn't its last */
TEST(a_ripple_at_its_last_alpha)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct bubble_ripple *ripple;

    setup();
    bubble_ripple_create(&pos, 0.05F, 0.5F, 1.0F);
    ripple = tasks[0].extra;
    ripple->alpha = 0.0F;
    ripple->fade = 0.9F;
    bubble_ripple_step(&tasks[0]);
    CHECK_INT(destroys, 0);
    CHECK_FLOAT(ripple->alpha, -0.9F);
    heap_free(ripple);
}

/* the streams */

static struct bubble_stream_work *stream_setup(int count)
{
    setup();
    work.stream.pos.x = 100.0F;
    work.stream.pos.y = 20.0F;
    work.stream.pos.z = 10.0F;
    work.stream.range = 8.0F;
    surface_add(TRUE, 60.0F, TRUE, 5.0F);
    bubble_stream_alloc(&work.stream, count);
    task.step = bubble_stream_step;
    return &work.stream;
}

static int list_length(const struct bubble *bubble)
{
    const struct bubble *prev = NULL;
    int length = 0;

    for (; bubble != NULL; prev = bubble, bubble = bubble->next) {
        CHECK_PTR(bubble->prev, prev);
        CHECK(length++ < 100);
    }
    return length;
}

TEST(a_streams_start)
{
    setup();
    work.stream.max = 3.5F;
    bubble_stream_init(&task);
    CHECK_PTR(task.step, bubble_stream_step);
    CHECK_PTR(task.destructor, bubble_stream_destroy);
    CHECK_FLOAT(work.stream.max, 0.0F);
    CHECK_INT(list_length(work.stream.free), 3);
    task.destructor(&task);
    CHECK_INT(blocks, 0);
    work.stream.max = 0.9F;
    bubble_stream_init(&task);
    CHECK_FLOAT(work.stream.max, 0.9F);
    CHECK_INT(blocks, 0);
    work.stream.max = 0.99F;
    bubble_stream_init(&task);
    CHECK_FLOAT(work.stream.max, 0.99F);
}

TEST(a_pool_of_bubbles)
{
    struct bubble_stream_work *stream = stream_setup(5);

    CHECK_INT(stream->count, 0);
    CHECK_PTR(stream->live, NULL);
    CHECK_PTR(stream->free, stream->pool);
    CHECK_INT(list_length(stream->free), 5);
    bubble_stream_destroy(&task);
    CHECK_INT(blocks, 0);
    CHECK_INT(stream->count, -1);
    CHECK_PTR(stream->pool, NULL);
    CHECK_PTR(stream->free, NULL);
    stream = stream_setup(1);
    CHECK_INT(list_length(stream->free), 1);
    bubble_stream_destroy(&task);
    stream = stream_setup(0);
    CHECK_INT(stream->count, -1);
    CHECK_PTR(stream->pool, NULL);
    CHECK_INT(blocks, 0);
    heap_left = 0;
    bubble_stream_alloc(stream, 5);
    CHECK_INT(stream->count, -1);
    CHECK_PTR(stream->free, NULL);
    bubble_stream_start(stream, 0.0F, 0.0F); /* none free */
    CHECK_INT(stream->count, -1);
}

TEST(a_small_bubbles_start)
{
    struct bubble_stream_work *stream = stream_setup(3);
    struct bubble *bubble, *second;

    random_count = 3;
    randoms[0] = 0;
    randoms[1] = HALF + (HALF / 2);
    randoms[2] = HALF;
    bubble_stream_start(stream, 100.0F, 10.0F);
    CHECK_INT(stream->count, 1);
    bubble = stream->live;
    CHECK_PTR(bubble, stream->pool);
    CHECK_FLOAT(asked_at.y, 20.0F);
    CHECK_FLOAT(bubble->top, 60.0F);
    CHECK_FLOAT(bubble->pos.y, 5.0F);
    CHECK_FLOAT(bubble->center_x, 92.0F);
    CHECK_FLOAT(bubble->center_z, 14.0F);
    CHECK_NEAR(bubble->size, 0.4F, 0.001F);
    CHECK_NEAR(bubble->radius, 1.5F, 0.001F);
    CHECK_NEAR(bubble->rise, 0.7F, 0.001F);
    CHECK_INT(bubble->life, 1200);
    bubble_stream_start(stream, 100.0F, 10.0F);
    second = stream->live;
    CHECK_PTR(second, stream->pool + 1);
    CHECK_PTR(second->next, bubble);
    CHECK_INT(list_length(stream->live), 2);
    /* with no ground or no surface, none starts */
    surfaces[0].below = FALSE;
    bubble_stream_start(stream, 100.0F, 10.0F);
    surfaces[0].below = TRUE;
    surfaces[0].above = FALSE;
    bubble_stream_start(stream, 100.0F, 10.0F);
    CHECK_INT(stream->count, 2);
    surfaces[0].above = TRUE;
    bubble_stream_start(stream, 100.0F, 10.0F);
    bubble_stream_start(stream, 100.0F, 10.0F);
    CHECK_INT(stream->count, 3);
    CHECK_PTR(stream->free, NULL);
    bubble_stream_free(stream);
}

TEST(a_bubble_goes_back_to_the_free)
{
    int which;

    for (which = 0; which < 3; which++) {
        struct bubble_stream_work *stream = stream_setup(4);
        struct bubble *bubble, *next;
        int i;

        for (i = 0; i < 3; i++) {
            bubble_stream_start(stream, 0.0F, 0.0F);
        }
        bubble = stream->pool + which;
        next = bubble->next;
        CHECK_PTR(bubble_stream_release(stream, bubble), next);
        CHECK_INT(stream->count, 2);
        CHECK_INT(list_length(stream->live), 2);
        CHECK_INT(list_length(stream->free), 2);
        CHECK_PTR(stream->free, bubble);
        bubble_stream_free(stream);
    }
}

TEST(a_bubbles_end)
{
    struct bubble bubble = {{0.0F, 0.0F, 0.0F}, 0.5F, 10.0F, 2};

    setup();
    CHECK_INT(bubble_age_out(&bubble), FALSE);
    CHECK_INT(bubble.life, 1);
    CHECK_INT(bubble_age_out(&bubble), FALSE);
    CHECK_INT(bubble_age_out(&bubble), TRUE);
    bubble.life = 100;
    bubble.pos.y = 10.0F;
    CHECK_INT(bubble_age_out(&bubble), TRUE);
    CHECK_INT(bubble.life, 100);
    bubble.pos.y = 9.9F;
    CHECK_INT(bubble_age_out(&bubble), FALSE);
    bubble.pos.y = 0.0F;
    player_at[1].x = 2.5F; /* size and 2 */
    CHECK_INT(bubble_age_out(&bubble), FALSE);
    player_at[1].x = 2.4F;
    CHECK_INT(bubble_age_out(&bubble), TRUE);
    player_at[1].x = 99.0F;
    player_at[0].x = -2.4F;
    CHECK_INT(bubble_age_out(&bubble), TRUE);
}

TEST(a_stream_starts_bubbles_by_its_frequency)
{
    struct bubble_stream_work *stream = stream_setup(20);

    frame_step = 1;
    random_count = 1;
    randoms[0] = HALF;
    stream->frequency = 2.4F; /* two whole, and 0.4 against 0.5 */
    bubble_stream_step(&task);
    CHECK_INT(stream->count, 2);
    CHECK_FLOAT(leave_range, 418.0F * 418.0F);
    stream->frequency = 2.6F;
    bubble_stream_step(&task);
    CHECK_INT(stream->count, 5);
    stream->frequency = 0.5F; /* not over it */
    bubble_stream_step(&task);
    stream->frequency = 0.0F;
    random_next = 0;
    bubble_stream_step(&task);
    CHECK_INT(random_next, 0); /* it doesn't even try */
    CHECK_INT(stream->count, 5);
    CHECK_INT(draws, 0);
    leaving = TRUE;
    stream->frequency = 3.0F;
    bubble_stream_step(&task);
    CHECK_INT(stream->count, 5);
    bubble_stream_free(stream);
}

TEST(a_streams_bubbles_rise_on_the_first_step)
{
    struct bubble_stream_work *stream = stream_setup(3);
    struct bubble *first, *second;

    random_count = 1;
    randoms[0] = HALF;
    bubble_stream_start(stream, 100.0F, 10.0F);
    bubble_stream_start(stream, 100.0F, 10.0F);
    bubble_stream_start(stream, 100.0F, 10.0F);
    first = stream->pool;
    second = stream->pool + 1;
    second->pos.y = 60.0F; /* it's at the surface: it ends */
    bubble_stream_step(&task);
    CHECK_INT(stream->count, 2);
    CHECK_PTR(stream->free, second);
    check_point(&first->pos, 101.5F, 5.7F, 10.0F);
    CHECK_INT(first->life, 1199);
    CHECK_INT(draws, 2);
    check_point(&drawn[1].at, 101.5F, 5.7F, 10.0F);
    CHECK_NEAR(drawn[1].sx, 0.4F / 32.0F, 0.0001F);
    CHECK_NEAR(drawn[1].sy, 0.4F / 32.0F, 0.0001F);
    CHECK_FLOAT(drawn[0].color.a, 1.0F);
    CHECK_FLOAT(color_now.a, 0.0F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    /* the second step moves none, and draws them half a rise on */
    frame_step = 1;
    draws = 0;
    bubble_stream_step(&task);
    CHECK_INT(draws, 0);
    frame_later_draws = TRUE;
    bubble_stream_start(stream, 100.0F, 10.0F);
    bubble_stream_step(&task);
    CHECK_INT(draws, 2); /* the new one has no place yet */
    check_point(&drawn[1].at, 101.5F, 6.05F, 10.0F);
    CHECK_NEAR(drawn[1].sx, 0.4F / 32.0F, 0.0001F);
    CHECK_FLOAT(first->pos.y, 5.0F + first->rise);
    CHECK_INT(untimed, 0);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    /* the callback draws on the first step alone */
    draws = 0;
    bubble_stream_draw(&task);
    CHECK_INT(draws, 0);
    frame_step = 0;
    leaving = TRUE;
    leave_range = 0.0F;
    bubble_stream_draw(&task);
    CHECK_INT(draws, 0);
    CHECK_FLOAT(leave_range, 418.0F * 418.0F);
    bubble_stream_free(stream);
}

TEST(a_streams_lone_bubble)
{
    struct bubble_stream_work *stream = stream_setup(3);

    random_count = 1;
    randoms[0] = HALF;
    bubble_stream_start(stream, 100.0F, 10.0F);
    bubble_stream_step(&task);
    CHECK_INT(stream->live->life, 1199);
    CHECK_INT(draws, 1);
    bubble_stream_free(stream);
}

TEST(the_editor_makes_the_pool_again)
{
    struct bubble_stream_work *stream = stream_setup(3);

    editing = TRUE;
    stream->max = 0.5F;
    bubble_stream_step(&task);
    CHECK_INT(list_length(stream->free), 3);
    CHECK_INT(note_count, 3);
    check_note(0, 17, 19, "<-RANGE");
    check_note(1, 17, 20, "<-FREQUENCY");
    check_note(2, 17, 21, "<-MAX (DISP 0)");
    stream->max = 0.99F;
    bubble_stream_step(&task);
    CHECK_INT(list_length(stream->free), 3);
    CHECK_FLOAT(stream->max, 0.99F);
    stream->max = 6.0F;
    bubble_stream_step(&task);
    CHECK_INT(list_length(stream->free), 6);
    CHECK_FLOAT(stream->max, 0.0F);
    CHECK_INT(blocks, 1);
    bubble_stream_free(stream);
}
