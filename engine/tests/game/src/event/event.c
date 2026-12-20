/* event records and actors, src/event/event.c: the record's allocation and
 * its queues of motions and paths, a motion's frames, its end, its repeat
 * and its blend from the last one, a path's points and their angles, its
 * origin, its end and its repeat, the ground and the slope, the mouth's
 * texts, scripts and keys, and the actor's step with its shadow, matrix and
 * collision */
#include "check.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "event/event.c"

#include "../../fakes/xmtrx.h"

/* ---- the heap: blocks are never reused, so a read after a free sees what
 * the game's heap leaves there ------------------------------------------- */

static char arena[1 << 16];
static int arena_used;
static void *freed[64];
static int frees;

void *heap_calloc(int count, int size)
{
    void *block = &arena[arena_used];

    arena_used += ((count * size) + 15) & ~15;
    CHECK(arena_used <= (int)sizeof arena);
    memset(block, 0, count * size);
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    freed[frees++ & 63] = block;
}

static Bool was_freed(void *block)
{
    int i;

    for (i = 0; i < frees && i < 64; i++) {
        if (freed[i] == block) {
            return TRUE;
        }
    }
    return FALSE;
}

/* ---- Ninja's math the fakes leave out ---------------------------------- */

Float njFraction(Float n)
{
    return n - floorf(n);
}

/* the inverse of a turn and a move */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX in;
    int r;
    int c;

    memcpy(in, *m, sizeof in);
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            (*m)[(4 * c) + r] = in[(4 * r) + c];
        }
    }
    for (r = 0; r < 3; r++) {
        (*m)[12 + r] = -((in[12] * (*m)[r]) + (in[13] * (*m)[4 + r]) +
                         (in[14] * (*m)[8 + r]));
    }
    return TRUE;
}

/* ---- the draws ---------------------------------------------------------- */

static NJS_TEXLIST *texture;
static int textures;
static int palettes[8];
static int palette_count;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture = texlist;
    textures++;
    return 1;
}

void draw_set_palette(int palette)
{
    palettes[palette_count++ & 7] = palette;
}

static NJS_ACTION drawn;
static Float drawn_frame;
static int draws;
static NJS_MOTION *linked[2];
static Float linked_frame[2];
static NJS_OBJECT *linked_object;
static Float linked_ratio;
static int link_draws;
static NJS_MATRIX drawn_matrix;

void draw_action(NJS_ACTION *action, Float frame)
{
    drawn = *action;
    drawn_frame = frame;
    draws++;
    memcpy(drawn_matrix, host_xmtrx, sizeof drawn_matrix);
}

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    linked[0] = link->motionlink->motion[0];
    linked[1] = link->motionlink->motion[1];
    linked_frame[0] = link->motionlink->frame[0];
    linked_frame[1] = link->motionlink->frame[1];
    linked_object = link->object;
    linked_ratio = ratio;
    link_draws++;
}

static int welds;
static int weld_player;
static NJS_OBJECT *weld_object;
static NJS_MOTION *weld_motion;
static Float weld_frame;

void player_weld(int player, NJS_OBJECT *object, NJS_MOTION *motion,
                 Float frame)
{
    welds++;
    weld_player = player;
    weld_object = object;
    weld_motion = motion;
    weld_frame = frame;
}

/* ---- the ground ---------------------------------------------------------- */

static Float floor_y = -50.0F;
static struct angles floor_slope = {0x111, 0x222, 0x333};
static NJS_POINT3 asked;
static int grounds;

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    asked.x = x;
    asked.y = y;
    asked.z = z;
    grounds++;
    *slope = floor_slope;
    return floor_y;
}

static int shadows;
static struct angles shadow_ang;
static NJS_POINT3 shadow_pos;
static Float shadow_scale;

void shadow_draw_at(struct angles *ang, NJS_POINT3 *pos, Float scale)
{
    shadows++;
    shadow_ang = *ang;
    shadow_pos = *pos;
    shadow_scale = scale;
}

/* ---- tasks and collision -------------------------------------------------- */

static struct task tasks[2];
static struct task_work works[2];
static int creates;
static int create_level;
static int create_flags;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *))
{
    struct task *task = &tasks[creates & 1];

    memset(task, 0, sizeof *task);
    memset(&works[creates & 1], 0, sizeof works[0]);
    task->work = &works[creates & 1];
    task->step = step;
    creates++;
    create_flags = flags;
    create_level = level;
    return task;
}

static struct collision_work record;
static struct collision_shape record_shape;
static const struct collision_shape *init_shapes;
static int init_kind;
static int init_unused;
static int init_count;
static int registers;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    init_shapes = shapes;
    init_kind = kind;
    init_unused = unused;
    init_count = count;
    record_shape = *shapes;
    record.shapes = &record_shape;
    record.count = count;
    record.owner = task;
    task->work->collision = &record;
}

void collision_register(struct task_work *work)
{
    CHECK_PTR(work->collision, &record);
    registers++;
}

/* ---- rand ------------------------------------------------------------------ */

static int next_rand;

int rand(void)
{
    return next_rand;
}

/* ---- setup ----------------------------------------------------------------- */

static NJS_MATRIX room[4];
static struct task_work work;
static struct event_work *event;
static NJS_OBJECT objects[3];
static NJS_MOTION motions[3];
static NJS_TEXLIST texlists[2];

static void setup(void)
{
    njInitMatrix(room, 4, 0);
    memset(&work, 0, sizeof work);
    event_alloc(&work);
    event = work.event;
    motions[0].nbFrame = 10;
    motions[1].nbFrame = 20;
    motions[2].nbFrame = 4;
}

/* ---- the record ------------------------------------------------------------- */

TEST(alloc_gives_a_zeroed_record_on_the_ground)
{
    setup();
    CHECK(event != NULL);
    CHECK_INT(event->flags, EVENT_GROUND | EVENT_SLOPE);
    CHECK_PTR(event->motions, NULL);
    CHECK_PTR(event->paths, NULL);
    CHECK_FLOAT(event->shadow, 0.0F);
    CHECK_INT(event->mouth.steps, 0);
}

TEST(alloc_keeps_a_record_it_has)
{
    setup();
    event->flags = 0;
    event_alloc(&work);
    CHECK_PTR(work.event, event);
    CHECK_INT(event->flags, 0);
}

TEST(free_lets_go_of_the_queues_and_the_record)
{
    struct event_path path = {2, NULL};
    struct event_motion *first;
    struct event_motion *second;
    struct event_path_entry *entry;

    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    first = event->motions;
    second = first->next;
    event->previous = (struct event_motion *)heap_calloc(1, 32);
    event_paths_add(&work, &path, 1.0F, 0);
    entry = event->paths;
    event_free(&work);
    CHECK_PTR(work.event, NULL);
    CHECK(was_freed(first));
    CHECK(was_freed(second));
    CHECK(was_freed(entry));
    CHECK(was_freed(event));
    CHECK_INT(frees, 5);
    /* a second free does nothing */
    event_free(&work);
    CHECK_INT(frees, 5);
}

/* ---- the motions ------------------------------------------------------------- */

TEST(motions_queue_in_order)
{
    NJS_ACTION action;

    setup();
    action.object = &objects[1];
    action.motion = &motions[1];
    event_motions_add(&work, objects, motions, texlists, 0.5F, EVENT_REPEAT,
                      3);
    event_motions_add_action(&work, &action, &texlists[1], 2.0F, 0, 7);
    event_motions_add(&work, &objects[2], &motions[2], NULL, 1.0F, 0, 0);
    CHECK_PTR(event->motions->action.object, objects);
    CHECK_PTR(event->motions->action.motion, motions);
    CHECK_PTR(event->motions->texlist, texlists);
    CHECK_FLOAT(event->motions->speed, 0.5F);
    CHECK_INT(event->motions->flags, EVENT_REPEAT);
    CHECK_INT(event->motions->blend, 3);
    CHECK_PTR(event->motions->next->action.object, &objects[1]);
    CHECK_PTR(event->motions->next->action.motion, &motions[1]);
    CHECK_PTR(event->motions->next->texlist, &texlists[1]);
    CHECK_FLOAT(event->motions->next->speed, 2.0F);
    CHECK_INT(event->motions->next->blend, 7);
    CHECK_INT(event->motions->next->flags, 0);
    CHECK_PTR(event->motions->next->next->action.object, &objects[2]);
    CHECK_PTR(event->motions->next->next->next, NULL);
}

TEST(clear_frees_the_motions_and_the_previous)
{
    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event->previous = (struct event_motion *)heap_calloc(1, 32);
    event->motion_frame = 5.0F;
    event_motions_clear(&work);
    CHECK_PTR(event->motions, NULL);
    CHECK_PTR(event->previous, NULL);
    CHECK_FLOAT(event->motion_frame, 0.0F);
    CHECK_INT(frees, 3);
    event_motions_clear(&work);
    CHECK_INT(frees, 3);
}

TEST(drawing_without_a_record_or_a_motion_does_nothing)
{
    setup();
    event_motions_draw(&work);
    work.event = NULL;
    event_motions_draw(&work);
    CHECK_INT(draws, 0);
    CHECK_INT(palette_count, 0);
}

TEST(a_motion_draws_at_its_frame_in_the_players_palette)
{
    setup();
    event_motions_add(&work, objects, motions, texlists, 1.5F, 0, 0);
    event->motion_frame = 2.0F;
    event_motions_draw(&work);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn.object, objects);
    CHECK_PTR(drawn.motion, motions);
    CHECK_FLOAT(drawn_frame, 2.0F);
    CHECK_PTR(texture, texlists);
    CHECK_INT(palette_count, 2);
    CHECK_INT(palettes[0], DRAW_PLAYER_PALETTE);
    CHECK_INT(palettes[1], 0);
    CHECK_FLOAT(event->motion_frame, 3.5F);
    CHECK_INT(welds, 0);
}

TEST(a_motion_without_textures_keeps_those_set)
{
    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_draw(&work);
    CHECK_INT(textures, 0);
}

TEST(a_motion_ends_on_its_last_frame)
{
    struct event_motion *first;

    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, &objects[1], &motions[1], NULL, 1.0F, 0, 0);
    first = event->motions;
    /* 10 frames: 0 to 9, and the draw at 8 reaches 9 */
    event->motion_frame = 7.5F;
    event_motions_draw(&work);
    CHECK_PTR(event->motions, first);
    CHECK_FLOAT(event->motion_frame, 8.5F);
    event->motion_frame = 8.0F;
    event_motions_draw(&work);
    CHECK_PTR(event->motions, first->next);
    CHECK_PTR(event->previous, first);
    CHECK_FLOAT(event->motion_frame, 0.0F);
    CHECK_INT(frees, 0);
}

TEST(the_last_motion_ends_and_leaves_the_queue_empty)
{
    setup();
    event_motions_add(&work, objects, &motions[2], NULL, 5.0F, 0, 0);
    event_motions_draw(&work);
    CHECK_PTR(event->motions, NULL);
    CHECK(event->previous != NULL);
    event_motions_draw(&work);
    CHECK_INT(draws, 1);
}

TEST(a_repeating_motion_wraps_its_frame)
{
    setup();
    event_motions_add(&work, objects, motions, NULL, 1.5F, EVENT_REPEAT, 0);
    /* it runs past frames - 1, to frames */
    event->motion_frame = 7.0F;
    event_motions_draw(&work);
    CHECK_FLOAT(event->motion_frame, 8.5F);
    CHECK_PTR(event->previous, NULL);
    event_motions_draw(&work);
    CHECK_FLOAT(event->motion_frame, 0.0F);
    CHECK(event->motions != NULL);
    event->motion_frame = 9.0F;
    event_motions_draw(&work);
    CHECK_FLOAT(event->motion_frame, 0.5F);
    event->motion_frame = 8.4F;
    event_motions_draw(&work);
    CHECK_FLOAT(event->motion_frame, 9.9F);
}

TEST(a_repeating_motion_ends_when_another_is_queued)
{
    struct event_motion *first;

    setup();
    event_motions_add(&work, objects, motions, NULL, 1.5F, EVENT_REPEAT, 0);
    event_motions_add(&work, objects, &motions[1], NULL, 1.0F, 0, 0);
    first = event->motions;
    event->motion_frame = 7.0F;
    event_motions_draw(&work);
    CHECK_PTR(event->motions, first);
    event_motions_draw(&work);
    CHECK_PTR(event->motions, first->next);
    CHECK_PTR(event->previous, first);
    CHECK_FLOAT(event->motion_frame, 0.0F);
}

TEST(a_player_actor_welds_its_motion)
{
    struct task_work other;
    int slot;

    for (slot = 0; slot < PLAYER_COUNT; slot += 7) {
        setup();
        welds = 0;
        player_work[0] = &other;
        player_work[slot] = &work;
        event_motions_add(&work, &objects[1], &motions[1], NULL, 1.0F, 0, 0);
        event->motion_frame = 4.0F;
        event_motions_draw(&work);
        CHECK_INT(welds, 1);
        CHECK_INT(weld_player, slot);
        CHECK_PTR(weld_object, &objects[1]);
        CHECK_PTR(weld_motion, &motions[1]);
        CHECK_FLOAT(weld_frame, 4.0F);
        player_work[slot] = NULL;
    }
}

TEST(a_motion_blends_in_from_the_last)
{
    struct event_motion *previous;

    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, &objects[1], &motions[1], texlists, 1.0F, 0, 3);
    event->motion_frame = 8.0F;
    event_motions_draw(&work);
    previous = event->previous;
    CHECK(previous != NULL);
    /* three draws of the link, at ratios 1/4, 2/4 and 3/4 */
    event_motions_draw(&work);
    CHECK_INT(link_draws, 1);
    CHECK_INT(draws, 1);
    CHECK_PTR(linked_object, &objects[1]);
    CHECK_PTR(linked[0], motions);
    CHECK_PTR(linked[1], &motions[1]);
    CHECK_FLOAT(linked_frame[0], 9.0F);
    CHECK_FLOAT(linked_frame[1], 0.0F);
    CHECK_FLOAT(linked_ratio, 0.25F);
    CHECK_PTR(texture, texlists);
    CHECK_INT(palettes[2], DRAW_PLAYER_PALETTE);
    CHECK_INT(palettes[3], 0);
    CHECK_FLOAT(event->motion_frame, 1.0F);
    event_motions_draw(&work);
    CHECK_FLOAT(linked_ratio, 0.5F);
    CHECK_PTR(event->previous, previous);
    event_motions_draw(&work);
    CHECK_FLOAT(linked_ratio, 0.75F);
    CHECK_PTR(event->previous, NULL);
    CHECK(was_freed(previous));
    CHECK_FLOAT(event->motion_frame, 0.0F);
    /* then the motion itself, from frame 0 */
    event_motions_draw(&work);
    CHECK_INT(link_draws, 3);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(drawn_frame, 0.0F);
}

TEST(a_blend_from_a_repeating_motion_starts_at_its_frame_0)
{
    setup();
    event_motions_add(&work, objects, motions, NULL, 1.5F, EVENT_REPEAT, 0);
    event_motions_add(&work, &objects[1], &motions[1], NULL, 1.0F, 0, 1);
    event->motion_frame = 9.0F;
    event_motions_draw(&work);
    event_motions_draw(&work);
    CHECK_FLOAT(linked_frame[0], 0.0F);
    CHECK_FLOAT(linked_ratio, 0.5F);
    CHECK_PTR(event->previous, NULL);
}

TEST(a_motion_without_a_blend_keeps_the_previous)
{
    struct event_motion *previous;

    setup();
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, &objects[1], &motions[1], NULL, 1.0F, 0, 0);
    event->motion_frame = 8.0F;
    event_motions_draw(&work);
    previous = event->previous;
    event_motions_draw(&work);
    CHECK_INT(link_draws, 0);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn.motion, &motions[1]);
    CHECK_PTR(event->previous, previous);
    CHECK_INT(frees, 0);
}

TEST(a_player_welds_the_blends_two_ends)
{
    setup();
    player_work[3] = &work;
    event_motions_add(&work, objects, motions, NULL, 1.0F, 0, 0);
    event_motions_add(&work, &objects[1], &motions[1], NULL, 1.0F, 0, 4);
    event->motion_frame = 8.0F;
    event_motions_draw(&work);
    welds = 0;
    /* draws 0 and 1 weld the last motion's end, 2 and 3 the next's start */
    event_motions_draw(&work);
    CHECK_PTR(weld_motion, motions);
    CHECK_FLOAT(weld_frame, 9.0F);
    CHECK_INT(weld_player, 3);
    CHECK_PTR(weld_object, &objects[1]);
    event_motions_draw(&work);
    CHECK_PTR(weld_motion, motions);
    event_motions_draw(&work);
    CHECK_PTR(weld_motion, &motions[1]);
    CHECK_FLOAT(weld_frame, 0.0F);
    CHECK_INT(welds, 3);
    player_work[3] = NULL;
}

/* ---- the paths ---------------------------------------------------------------- */

static struct event_path_point points[3];
static struct event_path path = {3, points};

static void lay_path(void)
{
    memset(points, 0, sizeof points);
    points[0].pos.x = 0.0F;
    points[1].pos.x = 10.0F;
    points[1].pos.y = 20.0F;
    points[2].pos.x = 10.0F;
    points[2].pos.z = -40.0F;
    path.count = 3;
}

TEST(the_first_path_counts_from_here_or_from_0)
{
    setup();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    event->origin.x = 9.0F;
    event->origin.y = 9.0F;
    event->origin.z = 9.0F;
    event_paths_add(&work, &path, 1.0F, 0);
    CHECK_FLOAT(event->origin.x, 0.0F);
    CHECK_FLOAT(event->origin.y, 0.0F);
    CHECK_FLOAT(event->origin.z, 0.0F);
    event_paths_clear(&work);
    event_paths_add(&work, &path, 1.0F, EVENT_FROM_HERE);
    CHECK_FLOAT(event->origin.x, 1.0F);
    CHECK_FLOAT(event->origin.y, 2.0F);
    CHECK_FLOAT(event->origin.z, 3.0F);
    /* a path queued behind leaves the origin */
    work.pos.x = 7.0F;
    event_paths_add(&work, &path, 2.0F, 0);
    CHECK_FLOAT(event->origin.x, 1.0F);
    event_paths_add(&work, &path, 3.0F, EVENT_FROM_HERE | EVENT_REPEAT);
    CHECK_FLOAT(event->origin.x, 1.0F);
    CHECK_FLOAT(event->paths->speed, 1.0F);
    CHECK_INT(event->paths->flags, EVENT_FROM_HERE);
    CHECK_FLOAT(event->paths->next->speed, 2.0F);
    CHECK_FLOAT(event->paths->next->next->speed, 3.0F);
    CHECK_INT(event->paths->next->next->flags,
              EVENT_FROM_HERE | EVENT_REPEAT);
    CHECK_PTR(event->paths->next->next->path, &path);
    CHECK_PTR(event->paths->next->next->next, NULL);
}

TEST(clear_frees_the_paths)
{
    setup();
    event_paths_add(&work, &path, 1.0F, 0);
    event_paths_add(&work, &path, 1.0F, 0);
    event->path_frame = 2.5F;
    event_paths_clear(&work);
    CHECK_PTR(event->paths, NULL);
    CHECK_FLOAT(event->path_frame, 0.0F);
    CHECK_INT(frees, 2);
}

TEST(stepping_without_a_record_or_a_path_does_nothing)
{
    setup();
    work.pos.x = 5.0F;
    event_paths_step(&work);
    work.event = NULL;
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 5.0F);
    CHECK_INT(grounds, 0);
}

TEST(a_path_places_its_task_between_points)
{
    setup();
    lay_path();
    event->flags = EVENT_IGNORE_GROUND;
    event_paths_add(&work, &path, 0.25F, 0);
    event->origin.x = 100.0F;
    event->origin.y = 200.0F;
    event->origin.z = 300.0F;
    event->path_frame = 0.5F;
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 105.0F);
    CHECK_FLOAT(work.pos.y, 210.0F);
    CHECK_FLOAT(work.pos.z, 300.0F);
    CHECK_FLOAT(event->path_frame, 0.75F);
    event->path_frame = 1.25F;
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 110.0F);
    CHECK_FLOAT(work.pos.y, 215.0F);
    CHECK_FLOAT(work.pos.z, 290.0F);
    CHECK_INT(grounds, 0);
}

TEST(a_paths_level_points_face_back)
{
    setup();
    lay_path();
    event->flags = 0;
    event_paths_add(&work, &path, 1.0F, 0);
    work.ang.x = 5;
    work.ang.z = 5;
    event_paths_step(&work);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.y, 0x8000);
    CHECK_INT(work.ang.z, 0);
}

TEST(a_paths_turn_about_y_alone)
{
    static const Sint8 turns[] = {64, -64, 32, 1};
    int i;

    for (i = 0; i < 4; i++) {
        Angle ang;

        setup();
        lay_path();
        event->flags = 0;
        points[0].ang_y = turns[i];
        points[1].ang_y = turns[i];
        event_paths_add(&work, &path, 1.0F, 0);
        event->path_frame = 0.5F;
        event_paths_step(&work);
        ang = (Angle)(Sint16)(0x8000 - work.ang.y);
        CHECK(abs(ang - (turns[i] * 256)) <= 2);
        CHECK(abs(work.ang.x) <= 1);
        CHECK(abs(work.ang.z) <= 1);
    }
}

TEST(a_paths_angles_go_the_short_way)
{
    setup();
    lay_path();
    event->flags = 0;
    /* from 120 to -120 is 16 256ths the short way, through 128 */
    points[0].ang_y = 120;
    points[1].ang_y = -120;
    event_paths_add(&work, &path, 1.0F, 0);
    event->path_frame = 0.5F;
    event_paths_step(&work);
    /* half way is 128, half a turn, which leaves the actor facing 0 */
    CHECK(abs((Sint16)work.ang.y) <= 2);
    /* a quarter of the way is 124 */
    event_paths_clear(&work);
    event_paths_add(&work, &path, 1.0F, 0);
    event->path_frame = 0.25F;
    event_paths_step(&work);
    CHECK(abs((Sint16)(0x8000 - work.ang.y) - (124 * 256)) <= 2);
}

TEST(a_tilt_comes_back_in_z_x_y_order)
{
    static const Sint8 tilts[][3] = {{16, 0, 0}, {0, 0, 16}, {16, 32, -8}};
    int i;

    for (i = 0; i < 3; i++) {
        NJS_MATRIX want;
        NJS_MATRIX got;
        int k;

        setup();
        lay_path();
        event->flags = 0;
        points[0].ang_x = tilts[i][0];
        points[0].ang_y = tilts[i][1];
        points[0].ang_z = tilts[i][2];
        event_paths_add(&work, &path, 0.0F, 0);
        event_paths_step(&work);
        /* the same turn in either order */
        njUnitMatrix(&want);
        njRotateXYZ(&want, tilts[i][0] * 256, tilts[i][1] * 256,
                    tilts[i][2] * 256);
        njUnitMatrix(&got);
        njRotateZ(&got, work.ang.z);
        njRotateX(&got, work.ang.x);
        njRotateY(&got, 0x8000 - work.ang.y);
        for (k = 0; k < 12; k++) {
            CHECK(fabsf(want[k] - got[k]) < 0.002F);
        }
    }
}

TEST(a_paths_last_point_runs_back_to_the_first)
{
    setup();
    lay_path();
    event->flags = 0;
    event_paths_add(&work, &path, 0.25F, EVENT_REPEAT);
    event->path_frame = 2.5F;
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 5.0F);
    CHECK_FLOAT(work.pos.z, -20.0F);
    CHECK_FLOAT(event->path_frame, 2.75F);
}

TEST(a_path_ends_on_its_last_point)
{
    struct event_path_entry *first;

    setup();
    lay_path();
    event->flags = 0;
    event_paths_add(&work, &path, 0.5F, 0);
    event_paths_add(&work, &path, 1.0F, EVENT_FROM_HERE);
    first = event->paths;
    event->path_frame = 1.25F;
    event_paths_step(&work);
    CHECK_PTR(event->paths, first);
    CHECK_FLOAT(event->path_frame, 1.75F);
    event->origin.x = 3.0F;
    event->origin.y = 3.0F;
    event->origin.z = 3.0F;
    event_paths_step(&work);
    CHECK_PTR(event->paths, first->next);
    CHECK(was_freed(first));
    CHECK_FLOAT(event->path_frame, 0.0F);
    /* the ended path's own flags set the origin, not the next's */
    CHECK_FLOAT(event->origin.x, 0.0F);
    CHECK_FLOAT(event->origin.y, 0.0F);
    CHECK_FLOAT(event->origin.z, 0.0F);
}

TEST(an_ended_path_from_here_counts_the_next_from_where_it_ended)
{
    setup();
    lay_path();
    event->flags = 0;
    event_paths_add(&work, &path, 1.0F, EVENT_FROM_HERE);
    event_paths_add(&work, &path, 1.0F, 0);
    event->path_frame = 1.5F;
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK_FLOAT(work.pos.z, -20.0F);
    CHECK_FLOAT(event->origin.x, 10.0F);
    CHECK_FLOAT(event->origin.y, 10.0F);
    CHECK_FLOAT(event->origin.z, -20.0F);
    event_paths_step(&work);
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK_FLOAT(work.pos.y, 10.0F);
}

TEST(a_repeating_path_wraps_or_ends_for_the_next)
{
    struct event_path_entry *first;

    setup();
    lay_path();
    event->flags = 0;
    event_paths_add(&work, &path, 0.5F, EVENT_REPEAT);
    event->path_frame = 1.75F;
    event_paths_step(&work);
    CHECK_FLOAT(event->path_frame, 2.25F);
    event_paths_step(&work);
    CHECK_FLOAT(event->path_frame, 2.75F);
    event_paths_step(&work);
    CHECK_FLOAT(event->path_frame, 0.25F);
    event_paths_add(&work, &path, 1.0F, 0);
    first = event->paths;
    event->path_frame = 2.5F;
    event_paths_step(&work);
    CHECK_PTR(event->paths, first->next);
    CHECK_FLOAT(event->path_frame, 0.0F);
}

TEST(a_path_stands_on_the_ground_and_leans_with_it)
{
    static const int flags[] = {EVENT_GROUND, EVENT_SLOPE,
                                EVENT_GROUND | EVENT_SLOPE};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        lay_path();
        grounds = 0;
        event->flags = (Uint8)flags[i];
        event_paths_add(&work, &path, 1.0F, 0);
        event->path_frame = 0.5F;
        event_paths_step(&work);
        CHECK_INT(grounds, 1);
        CHECK_FLOAT(asked.x, 5.0F);
        CHECK_FLOAT(asked.y, 10.0F);
        CHECK_FLOAT(asked.z, 0.0F);
        CHECK_FLOAT(work.pos.y, flags[i] & EVENT_GROUND ? -50.0F : 10.0F);
        CHECK_INT(work.ang.x, flags[i] & EVENT_SLOPE ? 0x111 : 0);
        CHECK_INT(work.ang.z, flags[i] & EVENT_SLOPE ? 0x333 : 0);
        CHECK_INT(work.ang.y, 0x8000);
    }
}

TEST(a_player_on_a_path_aims_where_it_faces)
{
    static struct task_motion motion;

    setup();
    lay_path();
    event->flags = 0;
    work.id = PLAYER_ID;
    PLAYER_VARS(&work)->player = 5;
    player_motion[5] = &motion;
    points[0].ang_y = 64;
    event_paths_add(&work, &path, 0.0F, 0);
    event_paths_step(&work);
    CHECK_INT(motion.aim.y, work.ang.y);
    CHECK(motion.aim.y != 0);
    /* another kind of task aims nothing */
    motion.aim.y = 0;
    work.id = PLAYER_ID + 1;
    event_paths_step(&work);
    CHECK_INT(motion.aim.y, 0);
}

/* ---- the mouth -------------------------------------------------------------- */

static struct event_mouth_key script_a[] = {{2, 5}, {3, 6}, {0, 0}};
static struct event_mouth_key script_b[] = {{1, 7}, {0, 0}};
static struct event_mouth_key talk0[] = {{4, 1}, {0, 0}};
static struct event_mouth_key talk1[] = {{4, 2}, {0, 0}};
static struct event_mouth_key empty[] = {{0, 0}};

static void scripts(void)
{
    memset(event_mouth_scripts, 0, sizeof event_mouth_scripts);
    event_mouth_scripts[0] = talk0;
    event_mouth_scripts[1] = talk1;
    event_mouth_scripts[3] = script_a;
    event_mouth_scripts[27] = script_b;
    event_mouth_scripts[4] = empty;
}

TEST(start_moves_a_still_mouth_at_once)
{
    setup();
    event->mouth.timer = 7;
    event->mouth.shape = 4;
    event->mouth.next_shape = 5;
    event_mouth_start(&work, "D");
    CHECK_STR(event->mouth.text, "D");
    CHECK_INT(event->mouth.steps, 1);
    CHECK_INT(event->mouth.timer, 0);
    CHECK_INT(event->mouth.shape, 0);
    CHECK_INT(event->mouth.next_shape, 0);
}

TEST(start_on_a_moving_mouth_swaps_its_text_only)
{
    setup();
    event->mouth.steps = 3;
    event->mouth.timer = 2;
    event->mouth.shape = 4;
    event->mouth.next_shape = 5;
    event_mouth_start(&work, "AB");
    CHECK_STR(event->mouth.text, "AB");
    CHECK_INT(event->mouth.steps, 3);
    CHECK_INT(event->mouth.timer, 2);
    CHECK_INT(event->mouth.shape, 4);
    CHECK_INT(event->mouth.next_shape, 5);
}

TEST(a_still_mouth_stays_still)
{
    setup();
    event_mouth_step(&work);
    CHECK_INT(event->mouth.steps, 0);
    CHECK_INT(event->mouth.timer, 0);
}

TEST(a_letter_plays_its_scripts_keys)
{
    setup();
    scripts();
    event_mouth_start(&work, "D");
    event_mouth_step(&work);
    CHECK_PTR(event->mouth.script, &script_a[1]);
    CHECK_INT(event->mouth.steps, 2);
    CHECK_INT(event->mouth.next_shape, 5);
    CHECK_INT(event->mouth.shape, 0);
    CHECK_STR(event->mouth.text, "");
    event_mouth_step(&work);
    CHECK_INT(event->mouth.timer, 1);
    CHECK_INT(event->mouth.next_shape, 5);
    event_mouth_step(&work);
    CHECK_INT(event->mouth.timer, 0);
    CHECK_INT(event->mouth.shape, 5);
    CHECK_INT(event->mouth.next_shape, 6);
    CHECK_INT(event->mouth.steps, 3);
    CHECK_PTR(event->mouth.script, &script_a[2]);
}

TEST(small_letters_take_scripts_from_26)
{
    setup();
    scripts();
    event_mouth_start(&work, "b");
    event_mouth_step(&work);
    CHECK_INT(event->mouth.next_shape, 7);
    CHECK_INT(event->mouth.steps, 1);
}

TEST(a_zero_stops_the_mouth)
{
    setup();
    scripts();
    event_mouth_start(&work, "0D");
    event_mouth_step(&work);
    CHECK_INT(event->mouth.steps, 0);
    CHECK_PTR(event->mouth.text, NULL);
    CHECK_PTR(event->mouth.script, NULL);
    event_mouth_step(&work);
    CHECK_INT(event->mouth.steps, 0);
}

TEST(the_end_of_the_text_talks_on_and_lets_it_go)
{
    setup();
    scripts();
    next_rand = 0;
    event_mouth_start(&work, "");
    event_mouth_step(&work);
    CHECK_PTR(event->mouth.text, NULL);
    CHECK_INT(event->mouth.next_shape, 1);
    CHECK_INT(event->mouth.steps, 4);
}

TEST(a_null_text_talks_on)
{
    setup();
    scripts();
    next_rand = 0;
    event->mouth.steps = 1;
    event_mouth_step(&work);
    CHECK_INT(event->mouth.next_shape, 1);
}

TEST(talking_on_picks_script_0_three_times_in_four)
{
    static const struct {
        int rand;
        int shape;
    } picks[] = {{0, 1},
                 {(int)(RAND_MAX * 0.74), 1},
                 {(int)((RAND_MAX + 1.0) * 0.75), 2},
                 {RAND_MAX, 2}};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        scripts();
        next_rand = picks[i].rand;
        event_mouth_start(&work, "A");
        event_mouth_step(&work);
        CHECK_INT(event->mouth.next_shape, picks[i].shape);
    }
}

TEST(a_letter_with_a_null_or_empty_script_talks_on)
{
    static const char *texts[] = {"E", "C", "z", "!"};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        scripts();
        next_rand = RAND_MAX;
        event_mouth_start(&work, texts[i]);
        event_mouth_step(&work);
        CHECK_INT(event->mouth.next_shape, 2);
        CHECK_INT(event->mouth.steps, 4);
    }
}

TEST(a_byte_past_the_table_talks_on_in_the_repair)
{
    static const char texts[][2] = {"\x7f", "\x80", "\xff", "Z"};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        scripts();
        next_rand = 0;
        event_mouth_start(&work, texts[i]);
        event_mouth_step(&work);
        if ((Sint8)texts[i][0] < 0) {
            CHECK_INT(event->mouth.steps, 0);
        } else {
            CHECK_INT(event->mouth.next_shape, 1);
        }
    }
}

TEST(stop_lets_go)
{
    setup();
    scripts();
    event_mouth_start(&work, "DD");
    event_mouth_step(&work);
    event_mouth_stop(&work);
    CHECK_PTR(event->mouth.text, NULL);
    CHECK_PTR(event->mouth.script, NULL);
    CHECK_INT(event->mouth.steps, 0);
}

/* ---- the actor -------------------------------------------------------------- */

TEST(an_actor_is_a_level_5_task_with_a_sphere)
{
    struct task *task = event_actor_create();

    CHECK_INT(create_level, 5);
    CHECK_INT(create_flags, TASK_WORK);
    CHECK(task->step == event_actor_step);
    CHECK(task->work->event != NULL);
    CHECK_INT(task->work->event->flags, EVENT_GROUND | EVENT_SLOPE);
    CHECK_PTR(init_shapes, &actor_shape);
    CHECK_INT(init_kind, COLLISION_OBJECT);
    CHECK_INT(init_unused, 1);
    CHECK_INT(init_count, 1);
    CHECK_INT(actor_shape.flags & SHAPE_KIND, SHAPE_SPHERE);
    CHECK_FLOAT(actor_shape.radius, 0.0F);
    CHECK_INT(actor_shape.push, PUSH_PLAYERS | PUSH_FIRM(PUSH_ALL));
}

static struct task *actor(void)
{
    struct task *task;

    njInitMatrix(room, 4, 0);
    task = event_actor_create();
    event = task->work->event;
    motions[0].nbFrame = 10;
    return task;
}

TEST(an_actor_without_a_motion_moves_its_mouth_and_path_only)
{
    struct task *task = actor();

    scripts();
    lay_path();
    event_mouth_start(task->work, "D");
    event_paths_add(task->work, &path, 1.0F, 0);
    event->path_frame = 0.5F;
    event->flags = 0;
    task->work->collision->shapes->radius = 5.0F;
    event_actor_step(task);
    CHECK_INT(event->mouth.next_shape, 5);
    CHECK_FLOAT(task->work->pos.x, 5.0F);
    CHECK_INT(draws, 0);
    CHECK_INT(grounds, 0);
    CHECK_INT(registers, 0);
}

TEST(an_actor_draws_turned_and_offset)
{
    struct task *task = actor();
    struct task_work *w = task->work;
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 out;

    event->flags = 0;
    event_motions_add(w, objects, motions, NULL, 1.0F, 0, 0);
    w->pos.x = 10.0F;
    w->pos.y = 20.0F;
    w->pos.z = 30.0F;
    w->ang.y = 0x8000 - 0x4000;
    event->offset.z = 2.0F;
    event_actor_step(task);
    CHECK_INT(draws, 1);
    CHECK_INT(_stack_size_, 1);
    memcpy(host_xmtrx, drawn_matrix, sizeof host_xmtrx);
    njCalcPoint(NULL, &origin, &out);
    CHECK_FLOAT(out.y, 20.0F);
    /* the offset turned a quarter about y */
    CHECK(fabsf(fabsf(out.x - 10.0F) - 2.0F) < 0.01F);
    CHECK(fabsf(out.z - 30.0F) < 0.01F);
    CHECK_FLOAT(w->pos.y, 20.0F);
    CHECK_INT(w->ang.x, 0);
    CHECK_INT(grounds, 1);
    CHECK_INT(shadows, 0);
    CHECK_INT(registers, 0);
}

TEST(an_actor_draws_tilted)
{
    struct task *task = actor();
    struct task_work *w = task->work;
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 out;
    NJS_MATRIX want;
    int k;

    event->flags = 0;
    event_motions_add(w, objects, motions, NULL, 1.0F, 0, 0);
    w->ang.x = 0x1000;
    w->ang.y = 0x2345;
    w->ang.z = 0x0800;
    event->offset.x = 1.0F;
    event->offset.y = 2.0F;
    event->offset.z = 3.0F;
    event_actor_step(task);
    njUnitMatrix(&want);
    njRotateZ(&want, 0x0800);
    njRotateX(&want, 0x1000);
    njRotateY(&want, 0x8000 - 0x2345);
    njTranslate(&want, 1.0F, 2.0F, 3.0F);
    for (k = 0; k < 16; k++) {
        CHECK(fabsf(want[k] - drawn_matrix[k]) < 0.001F);
    }
    memcpy(host_xmtrx, drawn_matrix, sizeof host_xmtrx);
    njCalcPoint(NULL, &origin, &out);
    CHECK(fabsf(out.x - want[12]) < 0.001F);
}

TEST(an_actor_stands_leans_casts_a_shadow_and_touches)
{
    struct task *task = actor();
    struct task_work *w = task->work;

    event_motions_add(w, objects, motions, NULL, 1.0F, 0, 0);
    w->pos.x = 10.0F;
    w->pos.y = 20.0F;
    w->pos.z = 30.0F;
    event->shadow = 1.5F;
    w->collision->shapes->radius = 0.5F;
    event_actor_step(task);
    CHECK_FLOAT(w->pos.y, -50.0F);
    CHECK_INT(w->ang.x, 0x111);
    CHECK_INT(w->ang.z, 0x333);
    CHECK_FLOAT(asked.x, 10.0F);
    CHECK_FLOAT(asked.y, 20.0F);
    CHECK_FLOAT(asked.z, 30.0F);
    CHECK_INT(shadows, 1);
    CHECK_FLOAT(shadow_pos.x, 10.0F);
    CHECK_FLOAT(shadow_pos.y, -50.0F + SHADOW_LIFT);
    CHECK_FLOAT(shadow_pos.z, 30.0F);
    CHECK_INT(shadow_ang.y, 0x222);
    CHECK_FLOAT(shadow_scale, 1.5F);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 1);
}

TEST(an_actor_with_no_shadow_or_radius_skips_them)
{
    static const Float sizes[] = {0.0F, -1.0F};
    int i;

    for (i = 0; i < 2; i++) {
        struct task *task = actor();

        shadows = registers = 0;
        event_motions_add(task->work, objects, motions, NULL, 1.0F, 0, 0);
        event->shadow = sizes[i];
        task->work->collision->shapes->radius = sizes[i];
        event_actor_step(task);
        CHECK_INT(shadows, 0);
        CHECK_INT(registers, 0);
    }
}
