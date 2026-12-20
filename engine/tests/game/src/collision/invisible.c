/* the invisible stage objects, src/collision/invisible.c: each kind's shape,
 * its set up, its run and a bad mode, the range test and what the kinds do
 * with it, the size from the task's scale, the drawings in the set editor
 * with their matrices, the wall's and the ottotto box's blinking title and
 * labels, the bound's circle, and the dry box that holds the players and
 * the camera out of the water. the shapes are drawn with Ninja's matrices
 * faked, and each draw's matrix is checked against the same calls made on a
 * matrix of the test's own */
#include "check.h"

#include <math.h>
#include <string.h>

#include "collision/invisible.c"

#include "../../fakes/xmtrx.h"

/* ---- the range tests -------------------------------------------------------- */

static Bool leaving;
static int leave_tests;
static Float leave_range;

Bool placement_try_leave(struct task *task)
{
    leave_tests++;
    leave_range = -1.0F;
    return leaving;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    leave_tests++;
    leave_range = range;
    return leaving;
}

static Bool editing;

Bool placement_editing(struct task *task)
{
    return editing;
}

/* ---- collision -------------------------------------------------------------- */

static struct collision_work record;
static struct collision_shape record_shape;
static const struct collision_shape *init_shapes;
static int init_kind;
static int inits;
static int registers;
static int radius_sets;
static Float radius_at_set;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(unused, 1);
    CHECK_INT(count, 1);
    inits++;
    init_shapes = shapes;
    init_kind = kind;
    record_shape = *shapes;
    record.shapes = &record_shape;
    record.count = count;
    task->work->collision = &record;
}

void collision_register(struct task_work *work)
{
    CHECK_PTR(work->collision, &record);
    registers++;
}

void collision_set_radius(struct collision_work *collision)
{
    CHECK_PTR(collision, &record);
    radius_sets++;
    radius_at_set = collision->shapes->radius;
}

/* ---- drawing ------------------------------------------------------------------ */

static NJS_OBJECT *objects_drawn[8];
static NJS_MATRIX matrices[8];
static int object_draws;
static int materials;

void njEasyDrawObject(NJS_OBJECT *obj)
{
    objects_drawn[object_draws & 7] = obj;
    memcpy(matrices[object_draws & 7], host_xmtrx, sizeof matrices[0]);
    object_draws++;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_FLOAT(red, 0.0F);
    CHECK_FLOAT(green, 0.0F);
    CHECK_FLOAT(blue, 0.0F);
    materials++;
}

static char printed[16][32];
static Int printed_at[16];
static int prints;

void njPrintC(Int loc, const char *s)
{
    printed_at[prints & 15] = loc;
    strncpy(printed[prints & 15], s, 31);
    prints++;
}

static NJS_POINT3 line_from[40];
static NJS_POINT3 line_to[40];
static int lines;
static NJS_MATRIX line_matrix;

void draw_line_v(NJS_POINT3 *from, NJS_POINT3 *to)
{
    CHECK(lines < 40);
    memcpy(line_matrix, host_xmtrx, sizeof line_matrix);
    line_from[lines] = *from;
    line_to[lines] = *to;
    lines++;
}

Bool matrix_push_unit(void)
{
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    return TRUE;
}

/* the inverse of a turn and a move */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *at = host_matrix(m);
    NJS_MATRIX in;
    int r;
    int c;

    memcpy(in, *at, sizeof in);
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            (*at)[(4 * c) + r] = in[(4 * r) + c];
        }
    }
    for (r = 0; r < 3; r++) {
        (*at)[12 + r] = -((in[12] * (*at)[r]) + (in[13] * (*at)[4 + r]) +
                          (in[14] * (*at)[8 + r]));
    }
    return TRUE;
}

/* ---- players and the camera ------------------------------------------------- */

static struct player players[2];

struct player *player_get(Uint8 player)
{
    CHECK(player < 2);
    return &players[player];
}

/* ---- a task ------------------------------------------------------------------ */

static NJS_MATRIX room[8];
static struct task task;
static struct task_work work;

static void setup(void)
{
    njInitMatrix(room, 8, 0);
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    work.pos.x = 100.0F;
    work.pos.y = 200.0F;
    work.pos.z = 300.0F;
    work.scl.x = 5.0F;
    work.scl.y = 15.0F;
    work.scl.z = 25.0F;
    edit_mode = 0;
    marker_cube_object->model = NULL;
}

static void same_matrix(NJS_MATRIX *got, NJS_MATRIX *want)
{
    int k;

    for (k = 0; k < 16; k++) {
        CHECK(fabsf((*got)[k] - (*want)[k]) < 0.001F);
    }
}

/* the place each drawing starts from */
static void placed(NJS_MATRIX *m)
{
    njUnitMatrix(m);
    njTranslateV(m, &work.pos);
    if (work.ang.y != 0) {
        njRotateY(m, work.ang.y);
    }
}

/* ---- the run ------------------------------------------------------------------- */

typedef void step_fn(struct task *task);

static const struct {
    step_fn *step;
    struct collision_shape *shape;
    int kind;
    int id;
    Bool leaves;
} kinds[] = {
    {invisible_sphere_step, &invisible_sphere_shape, COLLISION_OBJECT, 0,
     FALSE},
    {invisible_cylinder_step, &invisible_cylinder_shape, COLLISION_OBJECT, 0,
     FALSE},
    {invisible_box_step, &invisible_box_shape, COLLISION_OBJECT, 0, FALSE},
    {invisible_wall_step, &invisible_wall_shape, COLLISION_WALL, 0, FALSE},
    {invisible_bound_step, &invisible_bound_shape, COLLISION_WALL, 0, FALSE},
    {ottotto_step, &ottotto_shape, COLLISION_OBJECT, OTTOTTO_ID, TRUE},
    {invisible_jump_step, &ottotto_shape, COLLISION_OBJECT, JUMP_BOX_ID,
     TRUE},
};
#define KINDS 7

TEST(each_kind_sets_up_its_shape_sized_to_its_scale)
{
    int i;

    for (i = 0; i < KINDS; i++) {
        setup();
        inits = registers = radius_sets = 0;
        work.id = 77;
        kinds[i].step(&task);
        CHECK_INT(inits, 1);
        CHECK_PTR(init_shapes, kinds[i].shape);
        CHECK_INT(init_kind, kinds[i].kind);
        CHECK_INT(work.mode, INVISIBLE_RUN);
        CHECK_FLOAT(record_shape.radius, 15.0F);
        CHECK_FLOAT(record_shape.size_y, 25.0F);
        CHECK_FLOAT(record_shape.size_z, 35.0F);
        CHECK_INT(radius_sets, 1);
        CHECK_FLOAT(radius_at_set, 15.0F);
        CHECK_INT(registers, 0);
        CHECK_INT(work.id, kinds[i].id ? kinds[i].id : 77);
        /* the shape itself is left as it was */
        CHECK_FLOAT(kinds[i].shape->radius,
                    kinds[i].shape == &invisible_bound_shape     ? 60.0F
                    : kinds[i].shape == &invisible_sphere_shape ||
                            kinds[i].shape == &invisible_cylinder_shape
                        ? 10.0F
                        : 40.0F);
    }
}

TEST(each_kind_registers_as_it_runs)
{
    int i;

    for (i = 0; i < KINDS; i++) {
        setup();
        kinds[i].step(&task);
        inits = registers = 0;
        kinds[i].step(&task);
        kinds[i].step(&task);
        CHECK_INT(inits, 0);
        CHECK_INT(registers, 2);
        CHECK_INT(work.mode, INVISIBLE_RUN);
    }
}

TEST(a_bad_mode_starts_over)
{
    static const Sint8 modes[] = {2, 3, -1, 127};
    int i;
    int k;

    for (i = 0; i < KINDS; i++) {
        for (k = 0; k < 4; k++) {
            setup();
            inits = registers = 0;
            work.mode = modes[k];
            kinds[i].step(&task);
            CHECK_INT(work.mode, INVISIBLE_START);
            CHECK_INT(inits, 0);
            CHECK_INT(registers, 0);
        }
    }
}

TEST(the_range_test_runs_each_step)
{
    int i;

    for (i = 0; i < KINDS; i++) {
        setup();
        leave_tests = 0;
        kinds[i].step(&task);
        kinds[i].step(&task);
        CHECK_INT(leave_tests, 2);
        if (kinds[i].step == invisible_bound_step) {
            CHECK_FLOAT(leave_range, 3000.0F * 3000.0F);
        } else {
            CHECK_FLOAT(leave_range, -1.0F);
        }
    }
}

TEST(out_of_range_the_first_kinds_still_register_and_the_rest_stop)
{
    int i;

    for (i = 0; i < KINDS; i++) {
        setup();
        kinds[i].step(&task);
        leaving = TRUE;
        registers = 0;
        kinds[i].step(&task);
        CHECK_INT(registers, kinds[i].leaves ? 0 : 1);
        leaving = FALSE;
    }
}

TEST(out_of_range_the_ottotto_box_neither_sets_up_nor_draws)
{
    setup();
    leaving = TRUE;
    ottotto_step(&task);
    invisible_jump_step(&task);
    invisible_dry_step(&task);
    CHECK_INT(inits, 0);
    CHECK_INT(work.mode, INVISIBLE_START);
    edit_mode = 1;
    ottotto_step(&task);
    invisible_jump_step(&task);
    invisible_dry_step(&task);
    CHECK_INT(object_draws, 0);
    CHECK_INT(materials, 0);
}

TEST(a_negative_scale_shrinks_the_shape)
{
    setup();
    work.scl.x = -10.0F;
    work.scl.y = -20.0F;
    work.scl.z = 0.0F;
    invisible_sphere_step(&task);
    CHECK_FLOAT(record_shape.radius, 0.0F);
    CHECK_FLOAT(record_shape.size_y, -10.0F);
    CHECK_FLOAT(record_shape.size_z, 10.0F);
}

TEST(the_shapes)
{
    CHECK_INT(invisible_sphere_shape.flags, SHAPE_SPHERE);
    CHECK_INT(invisible_cylinder_shape.flags, SHAPE_CYLINDER);
    CHECK_INT(invisible_box_shape.flags, SHAPE_RECTANGLE | SHAPE_NO_PUSH);
    CHECK_INT(invisible_wall_shape.flags, SHAPE_WALL);
    CHECK_INT(ottotto_shape.flags, SHAPE_RECTANGLE);
    CHECK_INT(invisible_bound_shape.flags, SHAPE_BOUND);
    CHECK_INT(invisible_sphere_shape.push, PUSH_ALL | PUSH_FIRM(PUSH_ALL));
    CHECK_INT(invisible_wall_shape.push, PUSH_ALL | PUSH_FIRM(PUSH_ALL));
    CHECK_INT(invisible_bound_shape.push, PUSH_ALL | PUSH_FIRM(PUSH_ALL));
    CHECK_INT(ottotto_shape.push, PUSH_FIRM(PUSH_ALL));
    CHECK_INT(invisible_camera_shape->flags, SHAPE_SPHERE);
    CHECK_FLOAT(invisible_camera_shape->radius, 10.0F);
    CHECK_INT(dat_8c1aba18, 0);
}

/* ---- the drawings ------------------------------------------------------------- */

TEST(in_the_editor_the_kinds_draw_and_take_no_shape)
{
    int i;

    for (i = 0; i < KINDS; i++) {
        setup();
        edit_mode = 1;
        inits = registers = leave_tests = 0;
        kinds[i].step(&task);
        CHECK_INT(inits, 0);
        CHECK_INT(registers, 0);
        CHECK_INT(work.mode, INVISIBLE_START);
        CHECK_INT(leave_tests, kinds[i].leaves ? 1 : 0);
        CHECK_INT(_stack_size_, 1);
    }
}

TEST(a_sphere_draws_its_radius)
{
    NJS_MATRIX want;

    setup();
    edit_mode = 1;
    work.ang.y = 0x2000;
    work.ang.x = 0x1000;
    invisible_sphere_step(&task);
    CHECK_INT(object_draws, 1);
    CHECK_INT(materials, 1);
    CHECK_PTR(objects_drawn[0], &marker_object);
    placed(&want);
    njScale(&want, 1.5F, 1.5F, 1.5F);
    same_matrix(&matrices[0], &want);
}

TEST(a_cylinder_draws_its_radius_and_height)
{
    NJS_MATRIX want;

    setup();
    edit_mode = 1;
    invisible_cylinder_step(&task);
    CHECK_PTR(objects_drawn[0], &marker_cylinder_object);
    placed(&want);
    njScale(&want, 1.5F, 2.5F, 1.5F);
    same_matrix(&matrices[0], &want);
}

TEST(boxes_draw_their_three_sizes)
{
    step_fn *steps[] = {invisible_box_step, invisible_jump_step};
    int i;

    for (i = 0; i < 2; i++) {
        NJS_MATRIX want;

        setup();
        edit_mode = 1;
        object_draws = 0;
        work.ang.y = -0x4000;
        steps[i](&task);
        CHECK_INT(object_draws, 1);
        CHECK_PTR(objects_drawn[0], marker_cube_object);
        placed(&want);
        njScale(&want, 3.0F, 5.0F, 7.0F);
        same_matrix(&matrices[0], &want);
    }
}

static void arrow(NJS_MATRIX *want, Angle tip)
{
    placed(want);
    njTranslate(want, 0.0F, 0.0F, 20.0F);
    njRotateX(want, tip);
    njTranslate(want, 0.0F, 0.0F, -3.0F);
    njScale(want, 0.1F, 0.1F, 0.7F);
}

TEST(a_wall_draws_an_arrow_out_of_its_face)
{
    NJS_MATRIX want;
    int i;

    setup();
    edit_mode = 1;
    work.ang.y = 0x1234;
    invisible_wall_step(&task);
    CHECK_INT(object_draws, 4);
    for (i = 0; i < 4; i++) {
        CHECK_PTR(objects_drawn[i], marker_cube_object);
    }
    placed(&want);
    njTranslate(&want, 0.0F, 0.0F, 10.0F);
    njScale(&want, 0.1F, 0.1F, 2.0F);
    same_matrix(&matrices[0], &want);
    arrow(&want, NJM_DEG_ANG(45));
    same_matrix(&matrices[1], &want);
    arrow(&want, NJM_DEG_ANG(-45));
    same_matrix(&matrices[2], &want);
    placed(&want);
    njScale(&want, 3.0F, 5.0F, 0.1F);
    same_matrix(&matrices[3], &want);
    CHECK_INT(prints, 0);
    CHECK_INT(_stack_size_, 1);
}

TEST(an_ottotto_box_draws_a_box_arrowheads_and_a_face)
{
    NJS_MATRIX want;

    setup();
    edit_mode = 1;
    ottotto_step(&task);
    CHECK_INT(object_draws, 4);
    CHECK_INT(materials, 1);
    placed(&want);
    njScale(&want, 3.0F, 5.0F, 7.0F);
    same_matrix(&matrices[0], &want);
    arrow(&want, NJM_DEG_ANG(45));
    same_matrix(&matrices[1], &want);
    arrow(&want, NJM_DEG_ANG(-45));
    same_matrix(&matrices[2], &want);
    placed(&want);
    njScale(&want, 3.0F, 5.0F, 0.1F);
    same_matrix(&matrices[3], &want);
    CHECK_INT(prints, 0);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(work.id, 0);
}

static void check_labels(int from, const char *depth)
{
    static const char *labels[] = {"->             ", "-> ROT Y       ",
                                   "->             ", "-> YOKO        ",
                                   "-> TATE        "};
    int i;

    for (i = 0; i < 5; i++) {
        CHECK_STR(printed[from + i], labels[i]);
        CHECK_INT(printed_at[from + i], EDITOR_LABEL(EDITOR_ROW_ANG_X + i));
    }
    CHECK_STR(printed[from + 5], depth);
    CHECK_INT(printed_at[from + 5], EDITOR_LABEL(EDITOR_ROW_SCL_Z));
}

TEST(a_held_wall_blinks_its_title_and_labels_the_rows)
{
    static const struct {
        Uint8 tick;
        const char *title;
        Uint8 after;
    } ticks[] = {{0, "<      >", 1},   {25, "<      >", 26},
                 {26, "< WALL >", 27}, {50, "< WALL >", 51},
                 {51, "< WALL >", 0},  {255, "< WALL >", 0}};
    int i;

    for (i = 0; i < 6; i++) {
        setup();
        edit_mode = 1;
        editing = TRUE;
        prints = 0;
        work.tick = ticks[i].tick;
        invisible_wall_step(&task);
        CHECK_INT(prints, 7);
        CHECK_STR(printed[0], ticks[i].title);
        CHECK_INT(printed_at[0], NJM_LOCATION(8, 8));
        CHECK_INT(work.tick, ticks[i].after);
        check_labels(1, "->             ");
    }
}

TEST(a_held_ottotto_box_blinks_its_title_and_labels_the_rows)
{
    static const struct {
        Uint8 tick;
        const char *title;
        Uint8 after;
    } ticks[] = {{25, "<      >", 26},
                 {26, "< OTTOTTO >", 27},
                 {51, "< OTTOTTO >", 0}};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        edit_mode = 1;
        editing = TRUE;
        prints = 0;
        work.tick = ticks[i].tick;
        ottotto_step(&task);
        CHECK_INT(prints, 7);
        CHECK_STR(printed[0], ticks[i].title);
        CHECK_INT(work.tick, ticks[i].after);
        check_labels(1, "-> O OKU3      ");
    }
}

TEST(other_held_kinds_print_nothing)
{
    step_fn *steps[] = {invisible_sphere_step, invisible_cylinder_step,
                        invisible_box_step, invisible_bound_step,
                        invisible_jump_step};
    int i;

    for (i = 0; i < 5; i++) {
        setup();
        edit_mode = 1;
        editing = TRUE;
        steps[i](&task);
    }
    CHECK_INT(prints, 0);
    CHECK_INT(work.tick, 0);
}

TEST(a_bound_draws_its_circle_in_32_lines)
{
    NJS_MATRIX place;
    int i;

    setup();
    edit_mode = 1;
    work.ang.y = 0x4000;
    invisible_bound_step(&task);
    CHECK_INT(lines, BOUND_SEGMENTS);
    CHECK_INT(object_draws, 0);
    CHECK_INT(materials, 1);
    CHECK_INT(_stack_size_, 1);
    /* the lines draw in the bound's place, turned with it */
    placed(&place);
    same_matrix(&line_matrix, &place);
    /* the ends, in the bound's own space, are 32 points round a circle of
     * its radius, starting on x */
    CHECK_FLOAT(line_from[0].x, 15.0F);
    CHECK_FLOAT(line_from[0].z, 0.0F);
    for (i = 0; i < BOUND_SEGMENTS; i++) {
        double step = 2.0 * M_PI / BOUND_SEGMENTS;
        double from = atan2(-line_from[i].z, line_from[i].x);
        double to = atan2(-line_to[i].z, line_to[i].x);
        double turn = remainder(to - from, 2.0 * M_PI);

        CHECK(fabsf(hypotf(line_from[i].x, line_from[i].z) - 15.0F) < 0.01F);
        CHECK(fabsf(hypotf(line_to[i].x, line_to[i].z) - 15.0F) < 0.01F);
        CHECK_FLOAT(line_from[i].y, 0.0F);
        CHECK_FLOAT(line_to[i].y, 0.0F);
        CHECK(fabs(fabs(turn) - step) < 0.001);
        if (i > 0) {
            CHECK_FLOAT(line_from[i].x, line_to[i - 1].x);
            CHECK_FLOAT(line_from[i].z, line_to[i - 1].z);
            CHECK(fabs(remainder(from - atan2(-line_from[i - 1].z,
                                              line_from[i - 1].x),
                                 2.0 * M_PI) -
                       turn) < 0.001);
        }
    }
    CHECK(fabsf(line_to[31].x - line_from[0].x) < 0.01F);
    CHECK(fabsf(line_to[31].z - line_from[0].z) < 0.01F);
}

TEST(a_drawing_unturned_skips_the_turn)
{
    NJS_MATRIX want;

    setup();
    edit_mode = 1;
    work.pos.x = work.pos.y = work.pos.z = 0.0F;
    invisible_sphere_step(&task);
    njUnitMatrix(&want);
    njScale(&want, 1.5F, 1.5F, 1.5F);
    same_matrix(&matrices[0], &want);
}

/* ---- the dry box ------------------------------------------------------------ */

static struct task_work player_works[2];
static struct collision_work toucher_records[2];
static struct collision_shape player_shapes[2];
static struct task_work camera;

static void dry_box(void)
{
    int i;

    setup();
    work.pos.x = work.pos.y = work.pos.z = 0.0F;
    work.scl.x = 100.0F;
    work.scl.y = 50.0F;
    work.scl.z = 20.0F;
    for (i = 0; i < 2; i++) {
        memset(&players[i], 0, sizeof players[i]);
        players[i].shadow.above_flags = 0xffffffff;
        player_works[i].collision = &toucher_records[i];
        toucher_records[i].shapes = &player_shapes[i];
        player_shapes[i].radius = 5.0F;
        player_shapes[i].center.x = 0.0F;
        player_shapes[i].center.y = 0.0F;
        player_shapes[i].center.z = 0.0F;
        player_work[i] = &player_works[i];
    }
    camera_work = NULL;
    camera_in_dry_box = FALSE;
    work.mode = INVISIBLE_RUN;
}

static Bool dried(int i)
{
    return players[i].shadow.above_flags == (0xffffffff & ~WORLD_LIQUID);
}

TEST(the_dry_box_starts_by_running_on_its_next_step)
{
    dry_box();
    work.mode = INVISIBLE_START;
    invisible_dry_step(&task);
    CHECK_INT(work.mode, INVISIBLE_RUN);
    CHECK(!dried(0));
    CHECK(!dried(1));
    work.mode = 5;
    invisible_dry_step(&task);
    CHECK_INT(work.mode, INVISIBLE_START);
    CHECK(!dried(0));
    CHECK_INT(inits, 0);
}

TEST(the_dry_box_dries_the_players_inside)
{
    dry_box();
    player_shapes[1].center.x = 500.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    CHECK_INT(players[1].shadow.above_flags, 0xffffffff);
    CHECK_INT(camera_in_dry_box, FALSE);
}

TEST(the_dry_box_skips_missing_players_and_records)
{
    dry_box();
    player_work[0] = NULL;
    player_works[1].collision = NULL;
    invisible_dry_step(&task);
    CHECK(!dried(0));
    CHECK(!dried(1));
    dry_box();
    player_work[1] = NULL;
    invisible_dry_step(&task);
    CHECK(dried(0));
}

TEST(the_dry_box_tests_the_center_moved_by_the_radius)
{
    static const struct {
        Float x, y, z;
        Bool in;
    } at[] = {
        /* each axis's far side: the center plus the radius must be inside */
        {95.0F, 0.0F, 0.0F, TRUE},
        {95.5F, 0.0F, 0.0F, FALSE},
        {0.0F, 45.0F, 0.0F, TRUE},
        {0.0F, 45.5F, 0.0F, FALSE},
        {0.0F, 0.0F, 15.0F, TRUE},
        {0.0F, 0.0F, 15.5F, FALSE},
        /* on the near side the radius moves the point back in */
        {-105.0F, 0.0F, 0.0F, TRUE},
        {-105.5F, 0.0F, 0.0F, FALSE},
        {0.0F, -55.0F, 0.0F, TRUE},
        {0.0F, 0.0F, -25.0F, TRUE},
        {0.0F, 0.0F, -25.5F, FALSE},
    };
    int i;

    for (i = 0; i < 11; i++) {
        dry_box();
        player_work[1] = NULL;
        player_shapes[0].center.x = at[i].x;
        player_shapes[0].center.y = at[i].y;
        player_shapes[0].center.z = at[i].z;
        invisible_dry_step(&task);
        CHECK_INT(dried(0), at[i].in);
    }
}

TEST(the_dry_box_gives_up_beyond_its_reach)
{
    dry_box();
    player_work[1] = NULL;
    /* the corner is in the box, but farther than the scale's length plus
     * the radius only when the radius is small */
    work.scl.x = 100.0F;
    work.scl.y = 100.0F;
    work.scl.z = 100.0F;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.x = 100.0F;
    player_shapes[0].center.y = 100.0F;
    player_shapes[0].center.z = 100.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    /* a box of scale 0 holds only a radius 0 center on its position */
    dry_box();
    player_work[1] = NULL;
    work.scl.x = work.scl.y = work.scl.z = 0.0F;
    player_shapes[0].radius = 0.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    dry_box();
    player_work[1] = NULL;
    work.scl.x = work.scl.y = work.scl.z = 0.0F;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.x = 0.001F;
    invisible_dry_step(&task);
    CHECK(!dried(0));
}

TEST(the_reach_is_the_scales_length_plus_the_radius)
{
    static const struct {
        Float y;
        Bool in;
    } at[] = {{40.9F, TRUE}, {41.1F, FALSE}};
    int i;

    /* scale (30, 40, 10) reaches 50.99, less a radius of 10: a center at
     * y 41.1 is past it, though moved by the radius it lies in the box */
    for (i = 0; i < 2; i++) {
        dry_box();
        player_work[1] = NULL;
        work.scl.x = 30.0F;
        work.scl.y = 40.0F;
        work.scl.z = 10.0F;
        player_shapes[0].radius = -10.0F;
        player_shapes[0].center.y = at[i].y;
        invisible_dry_step(&task);
        CHECK_INT(dried(0), at[i].in);
    }
}

TEST(a_negative_scale_counts_as_its_size)
{
    dry_box();
    player_work[1] = NULL;
    work.scl.x = -100.0F;
    work.scl.y = -50.0F;
    work.scl.z = -20.0F;
    player_shapes[0].center.x = 90.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
}

TEST(a_turned_box_turns_the_test)
{
    dry_box();
    player_work[1] = NULL;
    /* a quarter turn about y lays the box's 100 along z */
    work.ang.y = 0x4000;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.z = 90.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    dry_box();
    player_work[1] = NULL;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.z = 90.0F;
    invisible_dry_step(&task);
    CHECK(!dried(0));
    /* and about x lays its 50 along z */
    dry_box();
    player_work[1] = NULL;
    work.ang.x = 0x4000;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.z = 45.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    /* and about z lays its 50 along x */
    dry_box();
    player_work[1] = NULL;
    work.ang.z = 0x4000;
    player_shapes[0].radius = 0.0F;
    player_shapes[0].center.y = 90.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    CHECK_INT(_stack_size_, 1);
}

TEST(a_moved_box_tests_from_its_position)
{
    dry_box();
    player_work[1] = NULL;
    work.pos.x = 1000.0F;
    work.pos.y = -500.0F;
    player_shapes[0].center.x = 1090.0F;
    player_shapes[0].center.y = -500.0F;
    invisible_dry_step(&task);
    CHECK(dried(0));
    dry_box();
    work.pos.x = 1000.0F;
    invisible_dry_step(&task);
    CHECK(!dried(0));
    CHECK(!dried(1));
}

TEST(the_dry_box_holds_the_camera)
{
    dry_box();
    player_work[0] = player_work[1] = NULL;
    camera_work = &camera;
    camera.pos.x = 80.0F;
    camera.pos.y = 10.0F;
    camera.pos.z = -5.0F;
    invisible_dry_step(&task);
    CHECK_INT(camera_in_dry_box, TRUE);
    CHECK_FLOAT(invisible_camera_shape->center.x, 80.0F);
    CHECK_FLOAT(invisible_camera_shape->center.y, 10.0F);
    CHECK_FLOAT(invisible_camera_shape->center.z, -5.0F);
    /* the camera's sphere is 10 across */
    camera_in_dry_box = FALSE;
    camera.pos.x = 90.5F;
    invisible_dry_step(&task);
    CHECK_INT(camera_in_dry_box, FALSE);
    camera.pos.x = 90.0F;
    invisible_dry_step(&task);
    CHECK_INT(camera_in_dry_box, TRUE);
}

TEST(the_dry_box_never_clears_the_cameras_flag)
{
    dry_box();
    camera_work = &camera;
    camera.pos.x = 5000.0F;
    camera_in_dry_box = TRUE;
    invisible_dry_step(&task);
    CHECK_INT(camera_in_dry_box, TRUE);
}

TEST(the_dry_box_draws_a_cube_in_the_editor)
{
    NJS_MATRIX want;

    dry_box();
    edit_mode = 1;
    work.pos.x = 7.0F;
    work.ang.x = 0x1000;
    work.ang.y = 0x2000;
    work.ang.z = 0x3000;
    invisible_dry_step(&task);
    CHECK_INT(object_draws, 1);
    CHECK_PTR(objects_drawn[0], marker_cube_object);
    CHECK(!dried(0));
    /* it turns in z, y and x order */
    njUnitMatrix(&want);
    njTranslateV(&want, &work.pos);
    njRotateZ(&want, 0x3000);
    njRotateY(&want, 0x2000);
    njRotateX(&want, 0x1000);
    njScale(&want, 20.0F, 10.0F, 4.0F);
    same_matrix(&matrices[0], &want);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(materials, 0);
}
