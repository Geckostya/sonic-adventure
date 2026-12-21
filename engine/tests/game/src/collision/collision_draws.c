/* src/collision/collision.c's debug markers: each kind of shape drawn as
 * its marker, moved, turned and scaled as the shape is, in the color of its
 * attack; a shape drawn once a step; a bound's circle of lines; and a
 * record's reach. each draw is traced as the marker and where the matrix
 * then puts the origin and the three axes, and checked against the same
 * built here from plain quarter and eighth turns */
#include "collision/collision.c"

#include "collision_fakes.h"

extern Sint32 _stack_size_;

/* ---- the draws ------------------------------------------------------------------- */

static Float rounded(Float v)
{
    v = roundf(v * 1000.0F) / 1000.0F;
    return v == 0.0F ? 0.0F : v;
}

static void add_frame(const char *name, const NJS_POINT3 *origin,
                      const NJS_VECTOR *axes)
{
    add("%s@%g,%g,%g x:%g,%g,%g y:%g,%g,%g z:%g,%g,%g", name,
        rounded(origin->x), rounded(origin->y), rounded(origin->z),
        rounded(axes[0].x), rounded(axes[0].y), rounded(axes[0].z),
        rounded(axes[1].x), rounded(axes[1].y), rounded(axes[1].z),
        rounded(axes[2].x), rounded(axes[2].y), rounded(axes[2].z));
}

static const char *name_of(NJS_OBJECT *object)
{
    if (object == &marker_object) {
        return "sphere";
    }
    if (object == &marker_cylinder_object) {
        return "cylinder";
    }
    if (object == marker_cube_object) {
        return "cube";
    }
    if (object == &marker_dome_object) {
        return "dome";
    }
    if (object == &marker_tube_object) {
        return "tube";
    }
    return "?";
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    static const NJS_POINT3 units[3] = {
        {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 origin;
    NJS_VECTOR axes[3];
    int i;

    njCalcPoint(NULL, &zero, &origin);
    for (i = 0; i < 3; i++) {
        NJS_VECTOR unit = units[i];

        njCalcVector(NULL, &unit, &axes[i]);
    }
    add_frame(name_of(object), &origin, axes);
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    add("mat:%g,%g,%g,%g", alpha, red, green, blue);
}

static int lines;
static NJS_POINT3 line_from[64];
static NJS_POINT3 line_to[64];

void draw_line_v(NJS_POINT3 *from, NJS_POINT3 *to)
{
    if (lines < 64) {
        line_from[lines] = *from;
        line_to[lines] = *to;
    }
    lines++;
}

/* ---- the frames expected --------------------------------------------------------- */

/* a frame: where the origin goes and where each axis does */
struct frame {
    NJS_POINT3 origin;
    NJS_VECTOR axes[3];
};

static void frame_at(struct frame *f, Float x, Float y, Float z)
{
    memset(f, 0, sizeof *f);
    f->origin.x = x;
    f->origin.y = y;
    f->origin.z = z;
    f->axes[0].x = f->axes[1].y = f->axes[2].z = 1.0F;
}

static void apply(const struct frame *f, const NJS_VECTOR *v, NJS_VECTOR *out)
{
    out->x = f->axes[0].x * v->x + f->axes[1].x * v->y + f->axes[2].x * v->z;
    out->y = f->axes[0].y * v->x + f->axes[1].y * v->y + f->axes[2].y * v->z;
    out->z = f->axes[0].z * v->x + f->axes[1].z * v->y + f->axes[2].z * v->z;
}

/* each of these acts on a point ahead of what f already does */
static void move(struct frame *f, Float x, Float y, Float z)
{
    NJS_VECTOR v = {x, y, z};
    NJS_VECTOR out;

    apply(f, &v, &out);
    f->origin.x += out.x;
    f->origin.y += out.y;
    f->origin.z += out.z;
}

static void stretch(struct frame *f, Float x, Float y, Float z)
{
    int i;
    const Float by[3] = {x, y, z};

    for (i = 0; i < 3; i++) {
        f->axes[i].x *= by[i];
        f->axes[i].y *= by[i];
        f->axes[i].z *= by[i];
    }
}

/* a right-handed turn about axis: about x, y toward z; about y, z toward x;
 * about z, x toward y */
static void spin(struct frame *f, int axis, Angle ang)
{
    double a = (ang & 0xffff) * (6.283185307179586 / 65536.0);
    Float s = (Float)sin(a);
    Float c = (Float)cos(a);
    NJS_VECTOR images[3];
    NJS_VECTOR old[3];
    int i;

    memset(images, 0, sizeof images);
    for (i = 0; i < 3; i++) {
        images[i].x = i == 0;
        images[i].y = i == 1;
        images[i].z = i == 2;
    }
    if (axis == 0) {
        images[1].y = c;
        images[1].z = s;
        images[2].y = -s;
        images[2].z = c;
    } else if (axis == 1) {
        images[0].x = c;
        images[0].z = -s;
        images[2].x = s;
        images[2].z = c;
    } else {
        images[0].x = c;
        images[0].y = s;
        images[1].x = -s;
        images[1].y = c;
    }
    memcpy(old, f->axes, sizeof old);
    for (i = 0; i < 3; i++) {
        struct frame was;

        memcpy(was.axes, old, sizeof old);
        apply(&was, &images[i], &f->axes[i]);
    }
}

static void expect_draw(const char *name, const struct frame *f)
{
    add_frame(name, &f->origin, f->axes);
}

/* ---- the shapes ------------------------------------------------------------------- */

static struct collision_shape *shape;
static NJS_POINT3 at;
static char expected[8192];

static void draw_setup(Uint32 flags, Float radius, Float size_y, Float size_z)
{
    collision_setup();
    record(0, COLLISION_OBJECT, 1);
    shape = shape_of(0, 0, flags, radius, size_y, size_z);
    set_point(&at, 1.0F, 2.0F, 3.0F);
    place(0, 4.0F, 5.0F, 6.0F);
    lines = 0;
}

static void draw_now(void)
{
    trace[0] = '\0';
    shape_draw(&works[0], shape, &at);
}

/* the trace so far, kept as the expected one, then cleared */
static void keep(void)
{
    strcpy(expected, trace);
    trace[0] = '\0';
}

#define GREEN "mat:0.03,0,1,0"

TEST(a_sphere_is_a_ball_of_its_radius)
{
    struct frame f;

    draw_setup(SHAPE_SPHERE, 20.0F, 7.0F, 9.0F);
    frame_at(&f, 1.0F, 2.0F, 3.0F);
    stretch(&f, 2.0F, 2.0F, 2.0F);
    add(GREEN);
    expect_draw("sphere", &f);
    keep();
    draw_now();
    CHECK_STR(trace, expected);
}

TEST(a_shapes_color_is_its_attacks)
{
    static const char *const colors[] = {GREEN, "mat:0.03,0.5,0.5,0",
                                         "mat:0.03,0.5,0.25,0",
                                         "mat:0.03,1,0,0"};
    int level;

    for (level = 0; level < 4; level++) {
        draw_setup(SHAPE_SPHERE, 20.0F, 7.0F, 9.0F);
        /* the guard's bits beside it don't count */
        shape->levels = level | SHAPE_GUARD;
        draw_now();
        CHECK(strncmp(trace, colors[level], strlen(colors[level])) == 0);
        CHECK_INT(count_traced("mat:"), 1);
    }
}

TEST(a_cylinder_stands_upright_its_height_tall)
{
    struct frame f;

    draw_setup(SHAPE_CYLINDER, 20.0F, 30.0F, 9.0F);
    works[0].ang.x = 0x4000;
    works[0].ang.y = 0x2000;
    frame_at(&f, 1.0F, 2.0F, 3.0F);
    stretch(&f, 2.0F, 3.0F, 2.0F);
    add(GREEN);
    expect_draw("cylinder", &f);
    keep();
    draw_now();
    CHECK_STR(trace, expected);
}

/* the turns of a turning shape: its task's, unless it's in the world or
 * unturned, then its own, in z-x-y order or y-z-x */
static void expect_turns(struct frame *f, Bool tasks, Bool yzx)
{
    static const int zxy[] = {2, 0, 1};
    static const int y_z_x[] = {1, 2, 0};
    const int *order = yzx ? y_z_x : zxy;
    const Angle work_ang[3] = {works[0].ang.x, works[0].ang.y, works[0].ang.z};
    const Angle own[3] = {shape->ang.x, shape->ang.y, shape->ang.z};
    int i;

    if (tasks) {
        for (i = 0; i < 3; i++) {
            spin(f, order[i], work_ang[order[i]]);
        }
    }
    for (i = 0; i < 3; i++) {
        spin(f, order[i], own[order[i]]);
    }
}

static void turned_setup(Uint32 flags)
{
    draw_setup(flags, 20.0F, 30.0F, 50.0F);
    works[0].ang.x = 0x4000;
    works[0].ang.y = 0x2000;
    works[0].ang.z = 0xc000;
    shape->ang.x = 0x2000;
    shape->ang.y = 0x4000;
    shape->ang.z = 0x6000;
}

TEST(a_cylinder2_turns_with_its_task_then_on_its_own)
{
    static const Uint32 flags[] = {0, SHAPE_IN_WORLD, SHAPE_UNTURNED,
                                   SHAPE_TURN_YZX, SHAPE_TURN_YZX | SHAPE_IN_WORLD,
                                   SHAPE_TURN_YZX | SHAPE_UNTURNED};
    struct frame f;
    int i;

    for (i = 0; i < 6; i++) {
        turned_setup(SHAPE_CYLINDER2 | flags[i]);
        frame_at(&f, 1.0F, 2.0F, 3.0F);
        expect_turns(&f, !(flags[i] & (SHAPE_IN_WORLD | SHAPE_UNTURNED)),
                     (flags[i] & SHAPE_TURN_YZX) != 0);
        stretch(&f, 2.0F, 3.0F, 2.0F);
        add(GREEN);
        add(GREEN);
        expect_draw("cylinder", &f);
        keep();
        draw_now();
        if (strcmp(trace, expected) != 0) {
            fprintf(stderr, "flags %x\n", (unsigned)flags[i]);
        }
        CHECK_STR(trace, expected);
    }
}

TEST(a_capsule_is_a_tube_with_a_dome_at_each_end)
{
    static const Uint32 flags[] = {0, SHAPE_IN_WORLD, SHAPE_UNTURNED,
                                   SHAPE_TURN_YZX, SHAPE_TURN_YZX | SHAPE_IN_WORLD,
                                   SHAPE_TURN_YZX | SHAPE_UNTURNED};
    struct frame turned;
    struct frame f;
    int i;

    for (i = 0; i < 6; i++) {
        turned_setup(SHAPE_CAPSULE | flags[i]);
        frame_at(&turned, 1.0F, 2.0F, 3.0F);
        expect_turns(&turned, !(flags[i] & (SHAPE_IN_WORLD | SHAPE_UNTURNED)),
                     (flags[i] & SHAPE_TURN_YZX) != 0);
        add(GREEN);
        f = turned;
        stretch(&f, 2.0F, 3.0F, 2.0F);
        expect_draw("tube", &f);
        /* the domes sit at the ends, size_y from the middle */
        f = turned;
        move(&f, 0.0F, 30.0F, 0.0F);
        stretch(&f, 2.0F, 2.0F, 2.0F);
        expect_draw("dome", &f);
        f = turned;
        move(&f, 0.0F, -30.0F, 0.0F);
        stretch(&f, 2.0F, 2.0F, 2.0F);
        spin(&f, 0, 0x8000);
        expect_draw("dome", &f);
        keep();
        draw_now();
        if (strcmp(trace, expected) != 0) {
            fprintf(stderr, "flags %x\n", (unsigned)flags[i]);
        }
        CHECK_STR(trace, expected);
    }
}

TEST(a_rectangle_is_a_box_turned_about_y)
{
    static const Uint32 flags[] = {0, SHAPE_IN_WORLD, SHAPE_UNTURNED};
    struct frame f;
    int i;
    int two;

    for (two = 0; two < 2; two++) {
        for (i = 0; i < 3; i++) {
            turned_setup((two ? SHAPE_RECTANGLE2 : SHAPE_RECTANGLE) | flags[i]);
            frame_at(&f, 1.0F, 2.0F, 3.0F);
            spin(&f, 1, (flags[i] ? 0 : works[0].ang.y) + shape->ang.y);
            if (two) {
                /* then tilted about z */
                spin(&f, 2, shape->ang.z);
            }
            stretch(&f, 4.0F, 6.0F, 10.0F);
            add(GREEN);
            expect_draw("cube", &f);
            keep();
            draw_now();
            CHECK_STR(trace, expected);
        }
    }
}

TEST(a_wall_is_a_flat_box_with_an_arrow_out_of_its_face)
{
    static const Uint32 flags[] = {0, SHAPE_IN_WORLD, SHAPE_UNTURNED};
    struct frame turned;
    struct frame f;
    int i;

    for (i = 0; i < 3; i++) {
        turned_setup(SHAPE_WALL | flags[i]);
        frame_at(&turned, 1.0F, 2.0F, 3.0F);
        spin(&turned, 1, (flags[i] ? 0 : works[0].ang.y) + shape->ang.y);
        /* the arrow's shaft */
        f = turned;
        move(&f, 0.0F, 0.0F, 10.0F);
        stretch(&f, 0.1F, 0.1F, 2.0F);
        add(GREEN);
        expect_draw("cube", &f);
        /* its head's two sides */
        f = turned;
        move(&f, 0.0F, 0.0F, 20.0F);
        spin(&f, 0, 0x2000);
        move(&f, 0.0F, 0.0F, -3.0F);
        stretch(&f, 0.1F, 0.1F, 0.7F);
        add(GREEN);
        expect_draw("cube", &f);
        f = turned;
        move(&f, 0.0F, 0.0F, 20.0F);
        spin(&f, 0, 0xe000);
        move(&f, 0.0F, 0.0F, -3.0F);
        stretch(&f, 0.1F, 0.1F, 0.7F);
        add(GREEN);
        expect_draw("cube", &f);
        /* the wall, thin along z */
        f = turned;
        stretch(&f, 4.0F, 6.0F, 0.1F);
        add(GREEN);
        expect_draw("cube", &f);
        keep();
        draw_now();
        CHECK_STR(trace, expected);
    }
}

TEST(a_bound_is_a_circle_of_32_lines_about_its_task)
{
    int i;

    draw_setup(SHAPE_BOUND, 10.0F, 30.0F, 50.0F);
    works[0].ang.y = 0x4000;
    draw_now();
    CHECK_STR(trace, "");
    CHECK_INT(lines, 32);
    for (i = 0; i < 32; i++) {
        double a = i * (6.283185307179586 / 32.0);
        double b = (i + 1) * (6.283185307179586 / 32.0);

        /* about the task, not at pos, and turning z toward x */
        CHECK_POINT(line_from[i], 4.0F + 10.0F * (Float)cos(a), 5.0F,
                    6.0F - 10.0F * (Float)sin(a));
        CHECK_POINT(line_to[i], 4.0F + 10.0F * (Float)cos(b), 5.0F,
                    6.0F - 10.0F * (Float)sin(b));
    }
}

TEST(a_shape_is_drawn_once_a_step)
{
    draw_setup(SHAPE_SPHERE, 20.0F, 7.0F, 9.0F);
    draw_now();
    CHECK(traced("sphere@"));
    CHECK(shape->flags & SHAPE_DRAWN);
    draw_now();
    CHECK_STR(trace, "");
    /* a kind past the last draws nothing, but is marked */
    draw_setup(SHAPE_KIND, 20.0F, 7.0F, 9.0F);
    draw_now();
    CHECK_STR(trace, "");
    CHECK(shape->flags & SHAPE_DRAWN);
    draw_setup(SHAPE_BOUND + 1, 20.0F, 7.0F, 9.0F);
    draw_now();
    CHECK_STR(trace, "");
    CHECK_INT(lines, 0);
}

TEST(each_kind_draws_its_own_marker)
{
    static const struct {
        Uint32 kind;
        const char *first;
    } kinds[] = {{SHAPE_SPHERE, "sphere@"},     {SHAPE_CYLINDER, "cylinder@"},
                 {SHAPE_CYLINDER2, "cylinder@"}, {SHAPE_CAPSULE, "tube@"},
                 {SHAPE_RECTANGLE, "cube@"},     {SHAPE_RECTANGLE2, "cube@"},
                 {SHAPE_WALL, "cube@"}};
    int i;

    for (i = 0; i < 7; i++) {
        draw_setup(kinds[i].kind, 20.0F, 30.0F, 50.0F);
        draw_now();
        CHECK(traced(kinds[i].first));
        CHECK_INT(lines, 0);
    }
    /* a cylinder2 and a rectangle2 differ from their plain kinds once
     * turned */
    turned_setup(SHAPE_CYLINDER);
    draw_now();
    keep();
    turned_setup(SHAPE_CYLINDER2);
    draw_now();
    CHECK(strcmp(trace, expected) != 0);
    turned_setup(SHAPE_RECTANGLE);
    draw_now();
    keep();
    turned_setup(SHAPE_RECTANGLE2);
    draw_now();
    CHECK(strcmp(trace, expected) != 0);
}

TEST(a_records_reach_is_a_half_lit_ball_about_its_task)
{
    struct frame f;

    collision_setup();
    record(0, COLLISION_OBJECT, 1);
    records[0].radius = 30.0F;
    place(0, 4.0F, 5.0F, 6.0F);
    works[0].ang.y = 0x4000;
    frame_at(&f, 4.0F, 5.0F, 6.0F);
    stretch(&f, 3.0F, 3.0F, 3.0F);
    add("mat:-0.5,0.5,0.5,0");
    expect_draw("sphere", &f);
    add("mat:0,0,0,0");
    keep();
    collision_draw_radius(&records[0]);
    CHECK_STR(trace, expected);
}

TEST(the_markers_leave_the_matrix_as_they_found_it)
{
    static const Uint32 kinds[] = {SHAPE_SPHERE,    SHAPE_CYLINDER,
                                   SHAPE_CYLINDER2, SHAPE_CAPSULE,
                                   SHAPE_RECTANGLE, SHAPE_RECTANGLE2,
                                   SHAPE_WALL,      SHAPE_BOUND};
    NJS_MATRIX before;
    NJS_MATRIX after;
    int i;

    for (i = 0; i < 8; i++) {
        turned_setup(kinds[i]);
        njTranslate(NULL, 7.0F, 8.0F, 9.0F);
        njGetMatrix(&before);
        draw_now();
        njGetMatrix(&after);
        CHECK(memcmp(before, after, sizeof before) == 0);
        CHECK_INT(_stack_size_, 1);
    }
    collision_setup();
    record(0, COLLISION_OBJECT, 1);
    njGetMatrix(&before);
    collision_draw_radius(&records[0]);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
    CHECK_INT(_stack_size_, 1);
}

/* a bound wide enough that a turn of one unit would show: the circle starts
 * at its task's angle 0 exactly */
TEST(a_wide_bounds_circle_starts_at_angle_0)
{
    draw_setup(SHAPE_BOUND, 100000.0F, 30.0F, 50.0F);
    draw_now();
    CHECK_INT(lines, 32);
    CHECK_NEAR(line_from[0].x, 4.0F + 100000.0F, 0.1F);
    CHECK_NEAR(line_from[0].z, 6.0F, 0.1F);
    CHECK_NEAR(line_to[31].x, 4.0F + 100000.0F, 0.1F);
    CHECK_NEAR(line_to[31].z, 6.0F, 0.1F);
}
