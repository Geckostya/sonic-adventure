/* path steps, src/path/steps.c: drawing a path near the camera, putting a
 * player on a path, hanging a player from it or holding a ledge there, and
 * handing the camera to a stretch of a path and back. the boxes, the
 * reaches and their exact edges, the waits after a player leaves, each
 * player apart, and the camera stretches each release ships */
#include "check.h"

#include <math.h>
#include <string.h>

#include "path/steps.c"
#include "fakes/xmtrx.h"

/* ---- collaborators ----------------------------------------------------- */

static Uint16 current_stage_act;
static int character;
static int killed;
static Bool comp_level;
static Bool event_level;
static int restores;
static int overrides;
static void (*override_step)(struct camera_view *view);
static Uint8 override_adjust;
static int override_kind;

struct {
    int number;
    Uint8 player;
    struct path *path;
    int point;
    struct angles *ang;
} joins[8];
static int join_count;

static struct task_work camera_storage;
struct task_work *camera_work = &camera_storage;
static struct task_work players[2];
struct task_work *player_work[8];

Uint16 stage_get_stage_act(void)
{
    return current_stage_act;
}

int get_character(void)
{
    return character;
}

void task_kill(struct task *task)
{
    (void)task;
    killed++;
}

Float polygon_point_distance2(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = from->x - to->x;
    Float y = from->y - to->y;
    Float z = from->z - to->z;

    return (x * x) + (y * y) + (z * z);
}

static void joined(int kind, Uint8 player, struct path *path, int point,
                   struct angles *ang)
{
    if (join_count < 8) {
        joins[join_count].number = kind;
        joins[join_count].player = player;
        joins[join_count].path = path;
        joins[join_count].point = point;
        joins[join_count].ang = ang;
    }
    join_count++;
}

void player_join_path(Uint8 player, struct path *path)
{
    joined(0, player, path, -1, NULL);
}

void player_hang_path(Uint8 player, struct path *path, int point)
{
    joined(1, player, path, point, NULL);
}

void player_ledge_path(Uint8 player, struct path *path, int point,
                       struct angles *ang)
{
    joined(2, player, path, point, ang);
}

Bool camera_at_comp_level(void)
{
    return comp_level;
}

Bool camera_at_event_level(void)
{
    return event_level;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 kind)
{
    overrides++;
    override_step = step;
    override_adjust = adjust;
    override_kind = kind;
    /* the camera now runs at the event level */
    event_level = TRUE;
}

void camera_restore(void)
{
    restores++;
    event_level = FALSE;
}

/* each line njDrawLine3D draws: path_draw_points as it stood */
static NJS_POINT3 drawn[16][4];
static int draws;

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 2);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    (void)p;
    if (draws < 16) {
        memcpy(drawn[draws], path_draw_points, sizeof path_draw_points);
    }
    draws++;
}

/* ---- set up ------------------------------------------------------------- */

#define ACT 0x0402

static struct task task;
static struct task_work work;

static void start(void (*step)(struct task *task), struct path *path)
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.step = step;
    task.work = &work;
    PATH_VARS(&work)->path = path;
    PATH_VARS(&work)->stage_act = ACT;
    current_stage_act = ACT;
    memset(players, 0, sizeof players);
    /* both players far from every path until a case places them */
    players[0].pos.x = players[1].pos.x = 1e6F;
    player_work[0] = &players[0];
    player_work[1] = &players[1];
}

static void place(int number, Float x, Float y, Float z)
{
    players[number].pos.x = x;
    players[number].pos.y = y;
    players[number].pos.z = z;
}

static void run(int steps)
{
    while (steps-- > 0) {
        task.step(&task);
    }
}

/* a path of three points round (0,0,0) to (100,20,-50) */
static struct path_point three_points[] = {
    {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {100.0F, 20.0F, 0.0F}},
    {0, 0, 10.0F, {50.0F, -10.0F, -50.0F}},
};
static struct path three = {PATH_STOP, 3, 30.0F, three_points, NULL};

#define CHECK_BOX(low_x, low_y, low_z, high_x, high_y, high_z)                 \
    do {                                                                       \
        CHECK_FLOAT(LOW(&work).x, (low_x));                                    \
        CHECK_FLOAT(LOW(&work).y, (low_y));                                    \
        CHECK_FLOAT(LOW(&work).z, (low_z));                                    \
        CHECK_FLOAT(HIGH(&work).x, (high_x));                                  \
        CHECK_FLOAT(HIGH(&work).y, (high_y));                                  \
        CHECK_FLOAT(HIGH(&work).z, (high_z));                                  \
    } while (0)

/* ---- path_draw_step ----------------------------------------------------- */

static struct path_point line_points[6] = {
    {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    {0x4000, 0, 10.0F, {10.0F, 0.0F, 0.0F}},
    {0, 0x4000, 10.0F, {20.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {30.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {40.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {50.0F, 0.0F, 0.0F}},
};
static struct path line = {PATH_STOP, 6, 50.0F, line_points, NULL};

TEST(draw_dies_once_the_act_changes)
{
    start(path_draw_step, &line);
    current_stage_act = ACT + 1;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(work.timer, 0);
}

TEST(draw_waits_out_of_range_and_draws_at_its_edge)
{
    start(path_draw_step, &line);
    camera_work->pos.x = 0.0F;
    camera_work->pos.y = 800.01F;
    run(5);
    CHECK_INT(draws, 0);
    CHECK_INT(work.timer, 0);
    camera_work->pos.y = 800.0F;
    run(1);
    CHECK_INT(work.timer, 1);
    CHECK(draws > 0);
}

TEST(draw_colors_fade_over_256_steps)
{
    static const struct {
        int timer;
        Uint8 rgb0[3];
        Uint8 rgb1[3];
    } fades[] = {
        {1, {254, 254, 255}, {255, 0, 0}},
        {128, {127, 127, 255}, {255, 127, 127}},
        {255, {0, 0, 255}, {255, 254, 254}},
        /* the timer's low byte: 256 starts the fade again */
        {256, {255, 255, 255}, {255, 0, 0}},
        {257, {254, 254, 255}, {255, 0, 0}},
    };
    int i;
    int k;

    for (i = 0; i < (int)(sizeof fades / sizeof fades[0]); i++) {
        start(path_draw_step, &line);
        camera_work->pos = line_points[0].pos;
        TASK_TIMER(&work) = (Uint16)(fades[i].timer - 1);
        run(1);
        for (k = 0; k < 2; k++) {
            CHECK_INT(path_draw_colors[k].argb.r, fades[i].rgb0[0]);
            CHECK_INT(path_draw_colors[k].argb.g, fades[i].rgb0[1]);
            CHECK_INT(path_draw_colors[k].argb.b, fades[i].rgb0[2]);
        }
        for (k = 2; k < 4; k++) {
            CHECK_INT(path_draw_colors[k].argb.r, fades[i].rgb1[0]);
            CHECK_INT(path_draw_colors[k].argb.g, fades[i].rgb1[1]);
            CHECK_INT(path_draw_colors[k].argb.b, fades[i].rgb1[2]);
        }
    }
}

TEST(draw_two_of_every_four_points_moving_on_each_step)
{
    /* point i draws when (timer - i) & 2: at timer 1, points 2 and 3 of
     * 0 to 4; the last point, 5, never starts a line */
    start(path_draw_step, &line);
    camera_work->pos = line_points[0].pos;
    run(1);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(drawn[0][0].x, 20.0F);
    CHECK_FLOAT(drawn[1][0].x, 30.0F);
    draws = 0;
    run(1);
    /* timer 2: points 0, 3 and 4 */
    CHECK_INT(draws, 3);
    CHECK_FLOAT(drawn[0][0].x, 0.0F);
    CHECK_FLOAT(drawn[1][0].x, 30.0F);
    CHECK_FLOAT(drawn[2][0].x, 40.0F);
}

TEST(draw_lines_run_to_the_next_point_and_out_the_way_up)
{
    start(path_draw_step, &line);
    camera_work->pos = line_points[0].pos;
    /* timer 3 draws points 0, 1 and 4. point 1's up is z */
    TASK_TIMER(&work) = 2;
    run(1);
    CHECK_INT(draws, 3);
    CHECK_FLOAT(drawn[2][0].x, 40.0F);
    CHECK_FLOAT(drawn[2][1].x, 50.0F);
    /* point 1: to point 2, and up along z, 2 long at notch 0 */
    CHECK_FLOAT(drawn[1][0].x, 10.0F);
    CHECK_FLOAT(drawn[1][1].x, 20.0F);
    CHECK_NEAR(drawn[1][2].x, 10.0, 1e-6);
    CHECK_NEAR(drawn[1][2].y, 0.0, 1e-6);
    CHECK_NEAR(drawn[1][2].z, 2.0, 1e-6);
    CHECK_FLOAT(drawn[1][3].x, 10.0F);
    /* point 0 is level: up is y */
    CHECK_NEAR(drawn[0][2].y, 2.0, 1e-6);
}

TEST(draw_up_line_grows_a_notch_every_four_steps)
{
    static const struct {
        Uint16 timer;
        double length;
    } notches[] = {
        {2, 2.0},       {6, 2.0 + 0.3},   {7, 2.0 + 0.3},
        {63, 2.0 + 4.5}, {64, 2.0},       {66, 2.0},
    };
    int i;

    for (i = 0; i < (int)(sizeof notches / sizeof notches[0]); i++) {
        start(path_draw_step, &line);
        draws = 0;
        camera_work->pos = line_points[0].pos;
        TASK_TIMER(&work) = (Uint16)(notches[i].timer - 1);
        run(1);
        CHECK(draws > 0);
        CHECK_NEAR(sqrt(pow(drawn[0][2].x - drawn[0][3].x, 2) +
                        pow(drawn[0][2].y - drawn[0][3].y, 2) +
                        pow(drawn[0][2].z - drawn[0][3].z, 2)),
                   notches[i].length, 1e-5);
    }
}

TEST(draw_a_path_of_one_point_or_none_draws_nothing)
{
    struct path one = {PATH_STOP, 1, 0.0F, line_points, NULL};
    struct path none = {PATH_STOP, 0, 0.0F, line_points, NULL};
    int i;

    start(path_draw_step, &one);
    camera_work->pos = line_points[0].pos;
    for (i = 0; i < 8; i++) {
        run(1);
    }
    CHECK_INT(draws, 0);
    CHECK_INT(work.timer, 8);
    start(path_draw_step, &none);
    run(4);
    CHECK_INT(draws, 0);
}

TEST(draw_keeps_the_matrix_stack_balanced)
{
    static NJS_MATRIX stack[8];

    njInitMatrix(stack, 8, 0);
    start(path_draw_step, &line);
    camera_work->pos = line_points[0].pos;
    run(9);
    CHECK(draws > 0);
    CHECK_INT(_stack_size_, 1);
}

/* ---- path_join_step, path_hang_step, path_ledge_step: set up ------------ */

TEST(join_set_up_boxes_every_point_grown_by_its_reach)
{
    start(path_join_step, &three);
    run(1);
    CHECK_INT(work.mode, PATH_RUN);
    CHECK_INT(HELD(&work), 0);
    CHECK_INT(PATH_VARS(&work)->wait[0], JOIN_WAIT);
    CHECK_INT(PATH_VARS(&work)->wait[1], JOIN_WAIT);
    CHECK_BOX(-40, -50, -90, 140, 60, 40);
    CHECK_INT(join_count, 0);
}

TEST(hang_and_ledge_set_up_with_their_reaches)
{
    start(path_hang_step, &three);
    run(1);
    CHECK_INT(PATH_VARS(&work)->wait[0], HANG_WAIT);
    CHECK_BOX(-10, -20, -60, 110, 30, 10);
    start(path_ledge_step, &three);
    run(1);
    CHECK_INT(PATH_VARS(&work)->wait[1], LEDGE_WAIT);
    CHECK_BOX(-5, -15, -55, 105, 25, 5);
}

TEST(ledge_set_up_for_big)
{
    character = CHARACTER_BIG;
    start(path_ledge_step, &three);
    run(1);
#ifdef SA_US
    /* US: across, twice the reach; up and down, the same */
    CHECK_BOX(-10, -15, -60, 110, 25, 10);
#else
    CHECK_BOX(-5, -15, -55, 105, 25, 5);
#endif
}

TEST(set_up_box_of_one_point)
{
    struct path one = {PATH_STOP, 1, 0.0F, &three_points[1], NULL};

    start(path_hang_step, &one);
    run(1);
    CHECK_BOX(90, 10, -10, 110, 30, 10);
}

/* ---- taking a player ---------------------------------------------------- */

TEST(join_takes_a_player_near_a_point)
{
    start(path_join_step, &three);
    run(1);
    place(0, 100.0F, 20.0F, 39.9F);
    run(1);
    CHECK_INT(join_count, 1);
    CHECK_INT(joins[0].number, 0);
    CHECK_INT(joins[0].player, 0);
    CHECK_PTR(joins[0].path, &three);
    CHECK_INT(HELD(&work), 1);
    /* held: no second join while the player runs the path */
    players[0].flags = PLAYER_ON_PATH;
    run(5);
    CHECK_INT(join_count, 1);
}

TEST(join_reach_is_strict)
{
    start(path_join_step, &three);
    run(1);
    place(0, 0.0F, 40.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 0);
    place(0, 0.0F, 39.999F, 0.0F);
    run(1);
    CHECK_INT(join_count, 1);
}

TEST(join_never_takes_at_the_last_point)
{
    /* the last point, (50,-10,-50), starts no segment */
    start(path_join_step, &three);
    run(1);
    place(0, 50.0F, -10.0F, -50.0F);
    run(3);
    CHECK_INT(join_count, 0);
}

TEST(hang_takes_at_any_point_and_names_it)
{
    start(path_hang_step, &three);
    run(1);
    place(1, 50.0F, -10.0F, -45.0F);
    run(1);
    CHECK_INT(join_count, 1);
    CHECK_INT(joins[0].number, 1);
    CHECK_INT(joins[0].player, 1);
    CHECK_INT(joins[0].point, 2);
    CHECK_INT(HELD(&work), 2);
}

TEST(hang_names_the_first_point_in_reach)
{
    struct path_point close[] = {
        {0, 0, 1.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 1.0F, {4.0F, 0.0F, 0.0F}},
        {0, 0, 1.0F, {8.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 3, 2.0F, close, NULL};

    start(path_hang_step, &path);
    run(1);
    /* within 10 of all three, nearest the last */
    place(0, 8.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(joins[0].point, 0);
}

TEST(ledge_hands_over_the_works_angles)
{
    start(path_ledge_step, &three);
    work.ang.y = 0x1234;
    run(1);
    place(0, 100.0F, 20.0F, 4.0F);
    run(1);
    CHECK_INT(join_count, 1);
    CHECK_INT(joins[0].number, 2);
    CHECK_INT(joins[0].point, 1);
    CHECK_PTR(joins[0].ang, &work.ang);
}

TEST(ledge_reach_for_big)
{
    character = CHARACTER_BIG;
    start(path_ledge_step, &three);
    run(1);
    place(0, 100.0F, 20.0F, 7.0F);
    run(1);
#ifdef SA_US
    CHECK_INT(join_count, 1);
#else
    CHECK_INT(join_count, 0);
#endif
    /* above the point: the box isn't grown up, so Big is out of it */
    start(path_ledge_step, &three);
    run(1);
    join_count = 0;
    place(0, 100.0F, 27.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 0);
}

TEST(ledge_reach_for_others_in_the_us)
{
    character = 0;
    start(path_ledge_step, &three);
    run(1);
    place(0, 100.0F, 20.0F, 5.0F);
    run(1);
    CHECK_INT(join_count, 0);
}

TEST(box_edges_hold_a_player_and_one_past_is_out)
{
    /* a player in reach of a point but out of the box can't happen with
     * the box grown by the reach, so the box is tried with a reach the
     * corner can't meet: at the box's corner the player is inside, past
     * it out */
    struct path_point one_point[] = {{0, 0, 1.0F, {0.0F, 0.0F, 0.0F}}};
    struct path one = {PATH_STOP, 1, 0.0F, one_point, NULL};
    static const Float edges[][3] = {
        {10.0F, 0.0F, 0.0F},  {-10.0F, 0.0F, 0.0F}, {0.0F, 10.0F, 0.0F},
        {0.0F, -10.0F, 0.0F}, {0.0F, 0.0F, 10.0F},  {0.0F, 0.0F, -10.0F},
    };
    int i;

    for (i = 0; i < 6; i++) {
        start(path_hang_step, &one);
        run(1);
        /* past the face by a little: out of the box */
        place(0, edges[i][0] * 1.0001F, edges[i][1] * 1.0001F,
              edges[i][2] * 1.0001F);
        join_count = 0;
        run(1);
        CHECK_INT(join_count, 0);
        /* on the face: in the box, but 10 away is out of reach */
        place(0, edges[i][0], edges[i][1], edges[i][2]);
        run(1);
        CHECK_INT(join_count, 0);
        /* just inside */
        place(0, edges[i][0] * 0.999F, edges[i][1] * 0.999F,
              edges[i][2] * 0.999F);
        run(1);
        CHECK_INT(join_count, 1);
    }
}

TEST(each_box_face_is_tested)
{
    /* a path along x: a player within reach of a point on each axis but
     * out of the box on another can't exist, so each face is tried on a
     * player far out on one axis only */
    int axis;
    int side;

    for (axis = 0; axis < 3; axis++) {
        for (side = -1; side <= 1; side += 2) {
            Float pos[3] = {100.0F, 20.0F, 0.0F};

            start(path_join_step, &three);
            run(1);
            pos[axis] += (Float)side * 1000.0F;
            place(0, pos[0], pos[1], pos[2]);
            join_count = 0;
            run(1);
            CHECK_INT(join_count, 0);
        }
    }
}

TEST(missing_players_are_skipped)
{
    start(path_join_step, &three);
    run(1);
    player_work[0] = NULL;
    place(1, 0.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 1);
    CHECK_INT(joins[0].player, 1);
    CHECK_INT(HELD(&work), 2);
}

TEST(both_players_held_apart)
{
    start(path_join_step, &three);
    run(1);
    place(0, 0.0F, 0.0F, 0.0F);
    place(1, 100.0F, 20.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 2);
    CHECK_INT(HELD(&work), 3);
    players[0].flags = PLAYER_ON_PATH;
    players[1].flags = PLAYER_ON_PATH;
    /* player 1 lets go: only its bit clears */
    players[1].flags = 0;
    run(1);
    CHECK_INT(HELD(&work), 1);
    CHECK_INT(PATH_VARS(&work)->wait[1], 0);
    CHECK_INT(PATH_VARS(&work)->wait[0], JOIN_WAIT);
}

/* the steps after a player lets go before the path takes it again */
static int steps_to_retake(void (*step)(struct task *task))
{
    int steps = 0;

    start(step, &three);
    run(1);
    place(0, 0.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 1);
    run(1); /* held, the flag clear: lets go */
    CHECK_INT(HELD(&work), 0);
    while (join_count == 1 && steps < 1000) {
        run(1);
        steps++;
    }
    return steps;
}

TEST(join_waits_60_steps_after_letting_go)
{
    CHECK_INT(steps_to_retake(path_join_step), JOIN_WAIT);
}

TEST(hang_waits_30_steps_after_letting_go)
{
    CHECK_INT(steps_to_retake(path_hang_step), HANG_WAIT);
}

TEST(ledge_waits_60_steps_after_letting_go)
{
    CHECK_INT(steps_to_retake(path_ledge_step), LEDGE_WAIT);
}

TEST(a_wait_counts_while_the_player_is_away)
{
    start(path_hang_step, &three);
    run(1);
    place(0, 0.0F, 0.0F, 0.0F);
    run(2);
    CHECK_INT(HELD(&work), 0);
    place(0, 5000.0F, 0.0F, 0.0F);
    run(HANG_WAIT + 10);
    /* the wait stays at its full count while out of reach */
    CHECK_INT(PATH_VARS(&work)->wait[0], HANG_WAIT);
    place(0, 0.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(join_count, 2);
}

TEST(run_steps_die_once_the_act_changes)
{
    void (*steps[])(struct task *task) = {path_join_step, path_hang_step,
                                          path_ledge_step};
    int i;

    for (i = 0; i < 3; i++) {
        killed = 0;
        start(steps[i], &three);
        current_stage_act = ACT + 0x100;
        /* the set up step doesn't look */
        run(1);
        CHECK_INT(killed, 0);
        place(0, 0.0F, 0.0F, 0.0F);
        run(1);
        CHECK_INT(killed, 1);
        CHECK_INT(join_count, 0);
    }
}

/* ---- path_camera_n ------------------------------------------------------ */

/* a path of 12 points along x, 10 apart */
static struct path_point row_points[12];
static struct path row = {PATH_STOP, 12, 110.0F, row_points, NULL};

static void set_row(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        row_points[i].length = 10.0F;
        row_points[i].pos.x = 10.0F * (Float)i;
        row_points[i].pos.y = 0.0F;
        row_points[i].pos.z = 0.0F;
    }
}

static void (*const cameras[])(struct task *task) = {
    path_camera_0, path_camera_1, path_camera_2, path_camera_3,
    path_camera_4, path_camera_5, path_camera_6, path_camera_7,
    path_camera_8, path_camera_9,
#ifndef SA_US
    path_camera_10, path_camera_11, path_camera_12, path_camera_13,
#endif
};

TEST(each_camera_names_its_stretch_and_boxes_it)
{
#ifdef SA_US
    static const int stretches[][2] = {{6, 8}, {1, 5}, {1, 1}, {1, 1},
                                       {1, 1}, {1, 1}, {1, 1}, {1, 1},
                                       {1, 1}, {1, 1}};
#else
    static const int stretches[][2] = {
        {0, 4}, {6, 8}, {6, 1}, {5, 0}, {0, 3}, {1, 5}, {1, 1},
        {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1},
    };
#endif
    int n;

    CHECK_INT(sizeof cameras / sizeof cameras[0], PATH_CAMERAS);
    set_row();
    for (n = 0; n < PATH_CAMERAS; n++) {
        int first = stretches[n][0];
        int last = 12 - stretches[n][1] - 1;

        start(cameras[n], &row);
        CHECK_INT(path_camera_list[n]->first, first);
        CHECK_INT(path_camera_list[n]->skip, stretches[n][1]);
        run(1);
        CHECK_INT(work.submode, n);
        CHECK(task.step == path_camera_step);
        CHECK_INT(HELD(&work), 0);
        CHECK_INT(PATH_VARS(&work)->wait[0], CAMERA_WAIT);
        CHECK_INT(PATH_VARS(&work)->wait[1], CAMERA_WAIT);
        CHECK_BOX(10.0F * (Float)first - 50.0F, -50, -50,
                  10.0F * (Float)(last < first ? first : last) + 50.0F, 50,
                  50);
    }
}

TEST(camera_list_points_at_the_table_in_order)
{
    int n;

    for (n = 0; n < PATH_CAMERAS; n++) {
        CHECK_PTR(path_camera_list[n], &path_cameras[n]);
        CHECK_PTR(path_cameras[n].path, NULL);
    }
}

/* a camera stretch over row's points 1 to 10 */
static void start_camera(void)
{
    set_row();
    /* path_camera_6's stretch is 1 to count - 1 in both releases */
    start(path_camera_6, &row);
    run(1);
    comp_level = FALSE;
    event_level = FALSE;
    camera_work->submode = 0;
}

TEST(camera_taken_within_reach_of_a_stretch_point)
{
    start_camera();
    place(0, 50.0F, 49.9F, 0.0F);
    run(1);
    CHECK_INT(overrides, 1);
    CHECK(override_step == camera_step_path);
    CHECK_INT(override_adjust, 0);
    CHECK_INT(override_kind, CAMERA_BY_STEP);
    CHECK_PTR(path_cameras[6].path, &row);
    CHECK_PTR(CAMERA_VARS(camera_work)->path, &path_cameras[6]);
    CHECK_INT(HELD(&work), 1);
    CHECK_INT(PATH_VARS(&work)->wait[0], 0);
}

TEST(camera_reach_is_inclusive_and_measured_from_the_nearest_point)
{
    start_camera();
    place(0, 50.0F, 50.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 1);
    start_camera();
    overrides = 0;
    place(0, 55.0F, 50.001F, 0.0F);
    run(1);
    CHECK_INT(overrides, 0);
}

TEST(camera_ignores_points_out_of_the_stretch)
{
    /* point 0 and point 11 are out of path_camera_6's stretch */
    start_camera();
    place(0, -45.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 0);
    /* 41 from point 11, 51 from point 10 */
    place(0, 151.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 0);
    place(0, 150.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 1);
}

TEST(camera_box_test_is_grown_twice)
{
    /* the stretch's points span x 10 to 100. the box from init reaches
     * 50 past, and the test 50 more: a player 99 below is in the box but
     * out of reach */
    start_camera();
    place(0, 50.0F, -99.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 0);
    CHECK_INT(PATH_VARS(&work)->wait[0], CAMERA_WAIT);
}

TEST(camera_not_taken_at_the_comp_or_event_level)
{
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    comp_level = TRUE;
    run(3);
    CHECK_INT(overrides, 0);
    /* the wait counts on past CAMERA_WAIT meanwhile */
    CHECK_INT(PATH_VARS(&work)->wait[0], CAMERA_WAIT + 3);
    comp_level = FALSE;
    event_level = TRUE;
    run(1);
    CHECK_INT(overrides, 0);
    event_level = FALSE;
    run(1);
    CHECK_INT(overrides, 1);
}

TEST(camera_kept_until_a_done_bit_and_the_player_leaves)
{
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 1);
    /* no done bit: kept, the count of clear steps stops at 3 */
    run(10);
    CHECK_INT(restores, 0);
    CHECK_INT(PATH_VARS(&work)->wait[0], CAMERA_CLEAR_STEPS);
    /* a done bit, the player still near: kept */
    camera_work->submode = CAMERA_PATH_WALLED;
    run(1);
    CHECK_INT(restores, 0);
    /* out of the box grown by 90: handed back */
    place(0, 50.0F, 140.01F, 0.0F);
    run(1);
    CHECK_INT(restores, 1);
    CHECK_INT(HELD(&work), 0);
    CHECK_INT(PATH_VARS(&work)->wait[0], 0);
}

TEST(camera_handed_back_when_any_stretch_point_is_far)
{
    start_camera();
    place(0, 10.0F, 0.0F, 0.0F);
    run(1);
    run(3);
    camera_work->submode = CAMERA_PATH_AT_END;
    /* in the box, but point 10 is 90 away: kept, at exactly 90 */
    run(1);
    CHECK_INT(restores, 0);
    place(0, 9.99F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(restores, 1);
}

TEST(camera_far_bit_alone_lets_go_before_three_clear_steps)
{
    /* taken this step, a done bit at once: only CAMERA_PATH_FAR counts
     * before the stretch has seen 3 clear steps */
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    place(0, 50.0F, 500.0F, 0.0F);
    camera_work->submode = CAMERA_PATH_WALLED | CAMERA_PATH_AT_END;
    run(5);
    CHECK_INT(restores, 0);
    camera_work->submode = CAMERA_PATH_FAR;
    run(1);
    CHECK_INT(restores, 1);
}

TEST(camera_two_clear_steps_are_not_enough)
{
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    run(2);
    CHECK_INT(PATH_VARS(&work)->wait[0], 2);
    place(0, 50.0F, 500.0F, 0.0F);
    camera_work->submode = CAMERA_PATH_WALLED;
    run(1);
    CHECK_INT(restores, 0);
    camera_work->submode = 0;
    run(1);
    camera_work->submode = CAMERA_PATH_WALLED;
    run(1);
    CHECK_INT(restores, 1);
}

TEST(camera_lost_to_the_comp_level_lets_go_and_ends_the_step)
{
    Uint16 wait;

    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    place(1, 50.0F, 0.0F, 0.0F);
    run(1);
    /* player 0 took it, and the camera is at the event level: player 1
     * waits, its count running on */
    CHECK_INT(HELD(&work), 1);
    wait = PATH_VARS(&work)->wait[1];
    CHECK_INT(wait, CAMERA_WAIT + 1);
    comp_level = TRUE;
    run(1);
    CHECK_INT(HELD(&work), 0);
    CHECK_INT(restores, 0);
    /* player 1 wasn't looked at: its count didn't move */
    CHECK_INT(PATH_VARS(&work)->wait[1], wait);
    run(1);
    CHECK_INT(PATH_VARS(&work)->wait[1], wait + 1);
}

TEST(camera_off_the_event_level_lets_go_without_restore)
{
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    event_level = FALSE;
    run(1);
    CHECK_INT(HELD(&work), 0);
    CHECK_INT(restores, 0);
    /* and may take it again at once: its wait is 0, so it waits again */
    run(CAMERA_WAIT - 1);
    CHECK_INT(overrides, 1);
    run(1);
    CHECK_INT(overrides, 2);
}

TEST(camera_retaken_after_the_wait)
{
    start_camera();
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    run(3);
    camera_work->submode = CAMERA_PATH_FAR;
    place(0, 50.0F, 500.0F, 0.0F);
    run(1);
    CHECK_INT(restores, 1);
    place(0, 50.0F, 0.0F, 0.0F);
    run(CAMERA_WAIT - 1);
    CHECK_INT(overrides, 1);
    run(1);
    CHECK_INT(overrides, 2);
}

TEST(camera_with_an_empty_stretch_takes_the_camera_in_its_box)
{
    /* path_camera_1 in the US or 3 in the reference stretches past a
     * short path's end: no point to measure, so distance stays 0 */
    struct path_point few[] = {
        {0, 0, 1.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 1.0F, {1000.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 2, 1.0F, few, NULL};

    /* path_camera_5 (reference) and 1 (US) stretch from point 1 and stop 5
     * short: nothing of a 2 point path */
#ifdef SA_US
    start(path_camera_1, &path);
#else
    start(path_camera_5, &path);
#endif
    run(1);
    comp_level = FALSE;
    event_level = FALSE;
    /* the box is point 1's: within 100 of x 1000 */
    place(0, 1099.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(overrides, 1);
}

TEST(camera_step_dies_once_the_act_changes)
{
    start_camera();
    current_stage_act = ACT + 1;
    place(0, 50.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(overrides, 0);
}
