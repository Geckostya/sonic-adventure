/* modules/b_egm3/egg_viper_event.c: the tasks EV0024 makes, the messages the
 * boss and Eggman leave each other, their motions, and the boss's flight */
#include "check.h"

#include <ninja.h>

#include "b_egm3/egg_viper_event.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define VIPER CHILD(15)
#define EGGMAN CHILD(16)
#define VIPER_RECORD RECORD(&children[15].task)
#define EGGMAN_RECORD RECORD(&children[16].task)

NJS_POINT3 *egg_viper_segment_pos[EGG_VIPER_SEGMENTS];
struct angles *egg_viper_segment_ang[EGG_VIPER_SEGMENTS];
struct task *egg_viper_task;
struct task *egg_viper_needles[EGG_VIPER_NEEDLES];
struct task *egg_viper_segments[EGG_VIPER_SEGMENTS];
NJS_OBJECT *egg_viper_objects[8], *egg_viper_eggman_objects[8];
NJS_MOTION *egg_viper_motions[8], *egg_viper_eggman_motions[8];
NJS_MATRIX egg_viper_matrices[51];
Angle egg_viper_start_ang;

static NJS_MATRIX stack[16];
static NJS_OBJECT body, eggman;
static NJS_MOTION opening, rising, shape;
static int enemies, splines, trees, motions, shapes, kept, nodes;
static NJS_OBJECT *drawn;
static NJS_MOTION *drawn_motion;
static Float drawn_frame, last_along;
static NJS_POINT3 drawn_at, drawn_ahead, nodes_at, nodes_ahead, step_by;
static Angle asked_x, asked_y;

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(task->work, work);
    enemies++;
    return NULL;
}

void draw_attr_save(void)
{
    kept++;
}

void draw_attr_restore(void)
{
    kept--;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &egm3mdl_texlist);
    return 1;
}

static void note(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_INT(kept, 1);
    drawn = object;
    drawn_motion = motion;
    drawn_frame = frame;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_ahead = placed(0.0F, 0.0F, 1.0F);
}

void draw_tree(NJS_OBJECT *object)
{
    note(object, NULL, 0.0F);
    trees++;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    note(object, motion, frame);
    motions++;
}

void draw_shape_motion(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION *morph, Float frame)
{
    CHECK_PTR(morph, &shape);
    note(object, motion, frame);
    shapes++;
}

void egg_viper_tree_matrices(NJS_OBJECT *object, NJS_MATRIX *matrices)
{
    CHECK_PTR(object, &body);
    CHECK_PTR(matrices, egg_viper_matrices);
    nodes_at = placed(0.0F, 0.0F, 0.0F);
    nodes_ahead = placed(0.0F, 0.0F, 1.0F);
    nodes++;
}

void egg_viper_spline_init(struct egg_viper_spline *spline)
{
    CHECK_PTR(spline, &event_path);
    CHECK_INT(spline->count, 5);
    splines++;
}

/* the boss moves by step_by each time */
void egg_viper_spline_point(struct egg_viper_spline *spline, Float along,
                            NJS_POINT3 *pos)
{
    CHECK_PTR(spline, &event_path);
    last_along = along;
    pos->x += step_by.x;
    pos->y += step_by.y;
    pos->z += step_by.z;
}

/* the first asked each step is about x. it turns by step, no more */
Angle egg_viper_angle_approach(Angle from, Angle to, Angle step)
{
    CHECK_INT(step, 0x2d8);
    asked_x = asked_y;
    asked_y = to;
    return from + step;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&opening, 0, sizeof opening);
    memset(&rising, 0, sizeof rising);
    opening.nbFrame = 11; /* 20 steps to open, and 10 to shut */
    rising.nbFrame = 41;
    egg_viper_objects[0] = &body;
    egg_viper_eggman_objects[0] = &eggman;
    egg_viper_motions[EGG_VIPER_FRONT_OPEN] = &opening;
    egg_viper_eggman_motions[0] = &rising;
    memset(egg_viper_matrices, 0, sizeof egg_viper_matrices);
    enemies = splines = trees = motions = shapes = kept = nodes = 0;
    drawn = NULL;
    drawn_motion = NULL;
    memset(&step_by, 0, sizeof step_by);
    event_eggman_task = &children[99].task; /* the last event's */
    event_viper_flags = -1;
    event_viper_last_mode = 4;
    egg_viper_event_create(10.0F, 20.0F, 30.0F, 0x4000);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(15);
    }
}

static void run_eggman(int count)
{
    while (count-- > 0) {
        STEP_CHILD(16);
    }
}

/* the boss open, and Eggman up */
static void rise(void)
{
    begin();
    run(1);
    egg_viper_event_open();
    run(1);
    run_eggman(1);
    run(19);
    run_eggman(41);
    CHECK_INT(EGGMAN->mode, EGGMAN_UP);
}

/* ---- the tasks ----------------------------------------------------------- */

TEST(the_event_makes_16_tasks)
{
    int i;

    begin();
    CHECK_INT(made, 16);
    CHECK_INT(records, 16);
    CHECK_INT(enemies, 15); /* all but the boss itself */
    for (i = 0; i < 2; i++) {
        CHECK_PTR(egg_viper_needles[i], &children[i].task);
        CHECK(children[i].task.step == egg_viper_needle_step);
        CHECK_INT(CHILD(i)->tick, i);
    }
    for (i = 0; i < 13; i++) {
        struct child *child = &children[14 - i]; /* the tail is first */

        CHECK_PTR(egg_viper_segments[i], &child->task);
        CHECK(child->task.step == egg_viper_segment_step);
        CHECK_PTR(egg_viper_segment_pos[i], &child->body.work.pos);
        CHECK_PTR(egg_viper_segment_ang[i], &child->body.work.ang);
        CHECK_INT(child->body.work.tick, i | (i == 12      ? 0x20
                                              : i % 3 == 2 ? 0x10
                                                           : 0));
    }
    CHECK_PTR(egg_viper_task, &children[15].task);
    for (i = 0; i < 16; i++) {
        CHECK_PTR(children[i].task.extra, &children[i].record);
    }
    CHECK_INT(event_viper_flags, 0);
    CHECK_PTR(event_eggman_task, NULL);
}

TEST(the_end_kills_them_all)
{
    begin();
    egg_viper_event_kill();
    CHECK_INT(killed, 16);
    begin();
    run(1);
    egg_viper_event_open();
    run(1);
    egg_viper_event_kill();
    CHECK_INT(killed, 17);
    CHECK_PTR(event_eggman_task, NULL);
    CHECK(children[16].task.step == task_destroy);
}

/* ---- the boss at rest ---------------------------------------------------- */

TEST(the_boss_starts_at_its_place)
{
    begin();
    VIPER->submode = 3;
    run(1);
    CHECK_INT(VIPER->mode, VIPER_WAIT);
    CHECK_INT(VIPER->submode, 0);
    CHECK_INT(VIPER->ang.y, 0x4000);
    CHECK(children[15].task.draw == event_viper_draw);
    CHECK_INT(trees, 1);
    CHECK_INT(nodes, 1);
    CHECK_PTR(drawn, &body);
    CHECK_AT(drawn_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(drawn_ahead, 11.0F, 20.0F, 30.0F);
    CHECK_AT(nodes_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(nodes_ahead, 11.0F, 20.0F, 30.0F);
    CHECK_INT(kept, 0);
    run(5);
    CHECK_AT(VIPER->pos, 10.0F, 20.0F, 30.0F);
    CHECK_INT(made, 16);
}

TEST(the_boss_turns_about_y_then_x)
{
    begin();
    run(1);
    VIPER->ang.x = 0x4000; /* its front goes down, wherever y turned it */
    VIPER->ang.z = 0x4000; /* and z leaves the front alone */
    run(1);
    CHECK_AT(drawn_ahead, 10.0F, 19.0F, 30.0F);
    CHECK_AT(nodes_ahead, 10.0F, 19.0F, 30.0F);
}

TEST(a_shape_draws_the_boss_morphed)
{
    begin();
    run(1);
    VIPER_RECORD->motion = &opening;
    VIPER_RECORD->shape = &shape;
    VIPER_RECORD->frame = 3.0F;
    run(1);
    CHECK_INT(shapes, 1);
    CHECK_PTR(drawn_motion, &opening);
    CHECK_FLOAT(drawn_frame, 3.0F);
}

/* ---- opening and shutting ------------------------------------------------ */

TEST(the_boss_opens_in_20_steps)
{
    begin();
    run(1);
    egg_viper_event_open();
    run(1);
    CHECK_INT(made, 17);
    CHECK_PTR(event_eggman_task, &children[16].task);
    CHECK(children[16].task.step == event_eggman_step);
    CHECK_PTR(children[16].task.extra, &children[16].record);
    CHECK_FLOAT(drawn_frame, 0.5F);
    CHECK_PTR(drawn_motion, &opening);
    run(18);
    CHECK_FLOAT(VIPER_RECORD->frame, 9.5F);
    CHECK_INT(event_viper_flags, 0);
    CHECK_INT(VIPER->mode, VIPER_OPEN);
    run(1);
    CHECK_FLOAT(VIPER_RECORD->frame, 10.0F);
    CHECK_INT(event_viper_flags, EVENT_OPEN);
    CHECK_INT(VIPER->mode, VIPER_WAIT);
    run(3);
    CHECK_FLOAT(drawn_frame, 10.0F); /* it stays open */
    CHECK_INT(made, 17);
}

TEST(eggman_rises_once_the_boss_is_open)
{
    begin();
    run(1);
    egg_viper_event_open();
    run(1);
    run_eggman(5);
    CHECK_INT(EGGMAN->mode, EGGMAN_WAIT);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 0.0F);
    run(19);
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_RISE);
    CHECK_INT(event_viper_flags, 0);
    run_eggman(39);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 39.0F);
    CHECK_INT(EGGMAN->mode, EGGMAN_RISE);
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_UP);
    run_eggman(9);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 40.0F);
}

TEST(the_boss_shuts_once_eggman_is_down)
{
    rise();
    egg_viper_event_shut();
    run(5);
    CHECK_INT(event_viper_flags, EVENT_SINK);
    CHECK_FLOAT(VIPER_RECORD->frame, 10.0F);
    run_eggman(1);
    CHECK_INT(event_viper_flags, 0);
    CHECK_INT(EGGMAN->mode, EGGMAN_SINK);
    run_eggman(39);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 1.0F);
    CHECK_INT(event_viper_flags, 0);
    run_eggman(1);
    CHECK_INT(event_viper_flags, EVENT_DOWN);
    CHECK_INT(EGGMAN->mode, EGGMAN_DOWN);
    run(1);
    CHECK_INT(event_viper_flags, 0);
    CHECK_FLOAT(VIPER_RECORD->frame, 10.0F);
    run(9);
    CHECK_FLOAT(VIPER_RECORD->frame, 1.0F);
    run_eggman(3);
    CHECK_INT(killed, 0);
    run(1);
    CHECK_FLOAT(VIPER_RECORD->frame, 0.0F);
    CHECK_INT(event_viper_flags, EVENT_SHUT);
    CHECK_INT(VIPER->mode, VIPER_WAIT);
    motions = 0;
    run_eggman(1);
    CHECK_INT(killed, 1);
    CHECK_INT(event_viper_flags, 0);
    CHECK_PTR(event_eggman_task, NULL);
    CHECK_INT(motions, 0); /* he isn't drawn again */
}

/* ---- Eggman's talk ------------------------------------------------------- */

TEST(eggman_talks_between_frames_35_and_40)
{
    static const Float frames[] = {39, 38, 37, 36, 35, 36, 37, 38,
                                   39, 40, 39, 38, 37, 36, 35, 36};
    int i;

    rise();
    egg_viper_event_talk();
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_TALK);
    CHECK_INT(event_viper_flags, 0);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 40.0F);
    for (i = 0; i < 16; i++) {
        run_eggman(1);
        CHECK_FLOAT(EGGMAN_RECORD->frame, frames[i]);
    }
    egg_viper_event_hush();
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_UP);
    CHECK_INT(event_viper_flags, 0);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 37.0F);
    run_eggman(4);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 37.0F);
    egg_viper_event_talk(); /* he goes on from there */
    run_eggman(2);
    CHECK_FLOAT(EGGMAN_RECORD->frame, 38.0F);
}

TEST(sinking_comes_before_talk_and_hush)
{
    rise();
    egg_viper_event_talk();
    event_viper_flags |= EVENT_SINK;
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_SINK);
    CHECK_INT(event_viper_flags, 0);
    rise();
    egg_viper_event_talk();
    run_eggman(1);
    egg_viper_event_hush();
    event_viper_flags |= EVENT_SINK;
    run_eggman(1);
    CHECK_INT(EGGMAN->mode, EGGMAN_SINK);
    CHECK_INT(event_viper_flags, 0);
}

TEST(a_hush_ahead_of_the_talk_waits_for_it)
{
    rise();
    egg_viper_event_hush();
    run_eggman(3);
    CHECK_INT(event_viper_flags, EVENT_HUSH);
    egg_viper_event_talk();
    run_eggman(2); /* one step of talk */
    CHECK_INT(EGGMAN->mode, EGGMAN_UP);
    CHECK_INT(event_viper_flags, 0);
}

TEST(eggman_stands_at_his_node)
{
    NJS_MATRIX *node = &egg_viper_node_matrices[EGG_VIPER_EGGMAN_NODE -
                                                EGG_VIPER_NODE_MATRICES_FIRST];

    rise();
    (*node)[12] = 1.0F;
    (*node)[13] = 2.0F;
    (*node)[14] = 3.0F;
    VIPER->ang.x = 0x4000;
    VIPER->ang.y = 0x1234;
    VIPER->ang.z = 0x4000;
    run_eggman(1);
    CHECK_PTR(drawn, &eggman);
    CHECK_PTR(drawn_motion, &rising);
    CHECK_FLOAT(drawn_frame, 40.0F);
    CHECK_AT(drawn_at, 1.0F, 2.0F, 3.0F);
    CHECK_AT(drawn_ahead, 1.0F, 1.0F, 3.0F);
    CHECK_INT(EGGMAN->ang.x, 0x4000);
    CHECK_INT(EGGMAN->ang.y, 0x1234);
    CHECK_INT(EGGMAN->ang.z, 0x4000);
    CHECK(children[16].task.draw == event_eggman_draw);
}

/* ---- the flight ---------------------------------------------------------- */

TEST(the_boss_flies_from_where_it_is)
{
    static const Float x[] = {10, 10, 110, 10, -90};
    static const Float y[] = {20, 70, 120, 170, 520};
    static const Float z[] = {30, 130, 30, -70, 30};
    int i;

    begin();
    run(1);
    VIPER_RECORD->motion = &opening;
    VIPER_RECORD->along = 5.0F;
    egg_viper_event_fly();
    run(1);
    CHECK_INT(splines, 1);
    CHECK_PTR(drawn_motion, NULL);
    for (i = 0; i < 5; i++) {
        CHECK_FLOAT(path_x[i], x[i]);
        CHECK_FLOAT(path_y[i], y[i]);
        CHECK_FLOAT(path_z[i], z[i]);
    }
    CHECK_NEAR(last_along, 1.0F / 300.0F, 1e-6F);
    run(298);
    CHECK_INT(VIPER->mode, VIPER_FLY);
    CHECK_INT(splines, 1);
    run(2); /* the sum of 300 steps may round to just under 1 */
    CHECK_INT(VIPER->mode, VIPER_WAIT);
    CHECK_NEAR(last_along, 1.0F, 5e-3F);
    run(1);
    egg_viper_event_fly(); /* after a step's wait it can fly again */
    run(1);
    CHECK_INT(splines, 2);
    CHECK_NEAR(last_along, 1.0F / 300.0F, 1e-6F);
}

TEST(the_boss_turns_the_way_it_flies)
{
    static const struct {
        Float x, y, z;
        Angle about_x, about_y;
    } ways[] = {{0, 0, 2, 0, 0},           {2, 0, 0, 0, 0x4000},
                {-2, 0, 0, 0, -0x4000},    {0, 2, 0, -0x4000, 0},
                {0, -2, 0, 0x4000, 0},     {2, 0, 2, 0, 0x2000},
                {3, 5, 4, -0x2000, 0x1a37}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        run(1);
        step_by.x = ways[i].x;
        step_by.y = ways[i].y;
        step_by.z = ways[i].z;
        egg_viper_event_fly();
        run(1);
        CHECK_NEAR((Float)asked_x, (Float)ways[i].about_x, 1.0F);
        CHECK_NEAR((Float)asked_y, (Float)ways[i].about_y, 1.0F);
        CHECK_INT(VIPER->ang.x, 0x2d8);
        CHECK_INT(VIPER->ang.y, 0x42d8);
        CHECK_NEAR(VIPER_RECORD->moved.x, ways[i].x, 1e-4F);
        CHECK_NEAR(VIPER_RECORD->moved.y, ways[i].y, 1e-4F);
        CHECK_NEAR(VIPER_RECORD->moved.z, ways[i].z, 1e-4F);
    }
}
