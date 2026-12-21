/* src/collision/polygon.c's tests of an object's own model: the surfaces
 * below and above a point, with every kind of meshset, the windings of a
 * strip, and the object's place, turn and scale; and the plain geometry:
 * a triangle's normal, the squared distances, and a point's nearest place
 * on a segment */
#include "check.h"

#include <math.h>
#include <string.h>

#include "collision/polygon.c"

/* ---- the stand-ins ------------------------------------------------------- */

/* dot(a - from, b - from), as vector.h gives it */
Float vector_dot_from(NJS_POINT3 *from, NJS_POINT3 *a, NJS_POINT3 *b)
{
    return ((a->x - from->x) * (b->x - from->x)) +
           ((a->y - from->y) * (b->y - from->y)) +
           ((a->z - from->z) * (b->z - from->z));
}

NJS_MATRIX *host_matrix(NJS_MATRIX *m);

/* the inverse of a turn and a move, which is all a sweep inverts. the SDK's
 * own is the console's assembly alone */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *a = *host_matrix(m);
    Float r[16];
    int row;
    int column;

    memset(r, 0, sizeof r);
    for (row = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            r[(4 * column) + row] = a[(4 * row) + column];
        }
    }
    for (row = 0; row < 3; row++) {
        r[12 + row] = -((r[row] * a[12]) + (r[4 + row] * a[13]) +
                        (r[8 + row] * a[14]));
    }
    r[15] = 1.0F;
    memcpy(a, r, sizeof r);
    return TRUE;
}

static NJS_MATRIX matrix_stack[16];
static char printed[256];

void njPrintC(Int loc, const char *text)
{
    snprintf(printed, sizeof printed, "%x:%s", (unsigned)loc, text);
}

#define CHECK_POINT(point, px, py, pz)                                         \
    do {                                                                       \
        CHECK_NEAR((point).x, (px), 0.001F);                                   \
        CHECK_NEAR((point).y, (py), 0.001F);                                   \
        CHECK_NEAR((point).z, (pz), 0.001F);                                   \
    } while (0)

/* ---- the models ------------------------------------------------------------ */

#define POINTS 128
#define INDICES 256
#define MESHSETS 4

static NJS_POINT3 points[POINTS];
static Sint16 indices[MESHSETS][INDICES];
static NJS_MESHSET meshsets[MESHSETS];
static NJS_MODEL model;
static NJS_OBJECT object;
static int point_count;
static int index_count[MESHSETS];

static void model_setup(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    memset(points, 0, sizeof points);
    memset(indices, 0, sizeof indices);
    memset(meshsets, 0, sizeof meshsets);
    memset(&model, 0, sizeof model);
    memset(&object, 0, sizeof object);
    memset(index_count, 0, sizeof index_count);
    point_count = 0;
    model.points = points;
    model.meshsets = meshsets;
    object.model = &model;
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    object.scl[0] = object.scl[1] = object.scl[2] = 1.0F;
    printed[0] = '\0';
    debug_hidden = -1;
}

static int point(Float x, Float y, Float z)
{
    points[point_count].x = x;
    points[point_count].y = y;
    points[point_count].z = z;
    model.nbPoint = point_count + 1;
    return point_count++;
}

/* a meshset of kind, its polygons added by polygon() or strip() */
static int meshset(Uint16 kind)
{
    int which = model.nbMeshset++;

    meshsets[which].type_matId = kind;
    meshsets[which].meshes = indices[which];
    return which;
}

static void put(int which, int index)
{
    indices[which][index_count[which]++] = (Sint16)index;
}

/* a triangle or quad of a NJD_MESHSET_3 or _4 */
static void polygon(int which, int count, const int *corners)
{
    int i;

    for (i = 0; i < count; i++) {
        put(which, corners[i]);
    }
    meshsets[which].nbMesh++;
}

/* a strip, or an NJD_MESHSET_N polygon, with its count first */
static void strip(int which, int count, const int *corners, Bool reversed)
{
    int i;

    put(which, count | (reversed ? NJD_TRIMESH_END : 0));
    for (i = 0; i < count; i++) {
        put(which, corners[i]);
    }
    meshsets[which].nbMesh++;
}

/* a flat square at height y from -10 to 10 on x and z, as one triangle
 * strip, its front up */
static void square(int which, Float y)
{
    int corners[4];

    corners[0] = point(-10.0F, y, -10.0F);
    corners[1] = point(-10.0F, y, 10.0F);
    corners[2] = point(10.0F, y, -10.0F);
    corners[3] = point(10.0F, y, 10.0F);
    strip(which, 4, corners, FALSE);
}

/* a triangle of a NJD_MESHSET_3 */
static void triangle(int which, Float ax, Float ay, Float az, Float bx,
                     Float by, Float bz, Float cx, Float cy, Float cz)
{
    int corners[3];

    corners[0] = point(ax, ay, az);
    corners[1] = point(bx, by, bz);
    corners[2] = point(cx, cy, cz);
    polygon(which, 3, corners);
}

static struct height_query query;

static Bool heights_at(Float x, Float y, Float z)
{
    memset(&query, 0, sizeof query);
    query.below.level = -1234.0F;
    query.above.level = 1234.0F;
    query.pos.x = x;
    query.pos.y = y;
    query.pos.z = z;
    return polygon_find_model_heights(&query, &object);
}

/* ---- the heights below and above ------------------------------------------- */

TEST(a_floor_below_and_a_ceiling_above)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    square(which, 10.0F);
    CHECK_INT(heights_at(1.0F, 5.0F, -2.0F), TRUE);
    CHECK_INT(query.below.found, TRUE);
    CHECK_NEAR(query.below.level, 0.0F, 0.0001F);
    CHECK_POINT(query.below.normal, 0.0F, 1.0F, 0.0F);
    CHECK_INT(query.below.ang_x, 0);
    CHECK_INT(query.below.ang_z, 0);
    CHECK_INT(query.above.found, TRUE);
    CHECK_FLOAT(query.above.level, 10.0F);
    CHECK_POINT(query.above.normal, 0.0F, 1.0F, 0.0F);
    /* no flags of its own */
    CHECK_INT(query.below.flags, 0);
}

TEST(nothing_found_keeps_the_levels)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    CHECK_INT(heights_at(11.0F, 5.0F, 0.0F), FALSE);
    CHECK_INT(query.below.found, FALSE);
    CHECK_INT(query.above.found, FALSE);
    CHECK_FLOAT(query.below.level, -1234.0F);
    CHECK_FLOAT(query.above.level, 1234.0F);
    CHECK_INT(heights_at(0.0F, 5.0F, -10.5F), FALSE);
    /* a floor above alone: only above */
    CHECK_INT(heights_at(0.0F, -5.0F, 0.0F), TRUE);
    CHECK_INT(query.below.found, FALSE);
    CHECK_FLOAT(query.below.level, -1234.0F);
    CHECK_FLOAT(query.above.level, 0.0F);
}

TEST(the_nearest_level_on_each_side_wins_in_any_order)
{
    static const Float orders[][4] = {
        {0.0F, 3.0F, 8.0F, 10.0F}, {10.0F, 8.0F, 3.0F, 0.0F},
        {3.0F, 0.0F, 10.0F, 8.0F}, {8.0F, 10.0F, 0.0F, 3.0F}};
    int o;
    int i;
    int which;

    for (o = 0; o < 4; o++) {
        model_setup();
        which = meshset(NJD_MESHSET_TRIMESH);
        for (i = 0; i < 4; i++) {
            square(which, orders[o][i]);
        }
        CHECK_INT(heights_at(1.0F, 5.0F, 2.0F), TRUE);
        CHECK_FLOAT(query.below.level, 3.0F);
        CHECK_FLOAT(query.above.level, 8.0F);
    }
}

TEST(a_level_at_the_point_is_above_it)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 5.0F);
    heights_at(1.0F, 5.0F, 2.0F);
    CHECK_INT(query.below.found, FALSE);
    CHECK_INT(query.above.found, TRUE);
    CHECK_FLOAT(query.above.level, 5.0F);
    heights_at(1.0F, 5.001F, 2.0F);
    CHECK_INT(query.below.found, TRUE);
    CHECK_INT(query.above.found, FALSE);
}

TEST(a_triangles_edges_and_corners_count_as_inside)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    CHECK_INT(heights_at(0.0F, 1.0F, 5.0F), TRUE);
    CHECK_INT(heights_at(5.0F, 1.0F, 0.0F), TRUE);
    CHECK_INT(heights_at(5.0F, 1.0F, 5.0F), TRUE);
    CHECK_INT(heights_at(0.0F, 1.0F, 0.0F), TRUE);
    CHECK_INT(heights_at(10.0F, 1.0F, 0.0F), TRUE);
    /* just past each edge */
    CHECK_INT(heights_at(-0.01F, 1.0F, 5.0F), FALSE);
    CHECK_INT(heights_at(5.0F, 1.0F, -0.01F), FALSE);
    CHECK_INT(heights_at(5.01F, 1.0F, 5.0F), FALSE);
}

TEST(each_edge_of_a_triangle_bounds_it)
{
    static const Float outside[][2] = {
        {-1.0F, 1.0F}, {1.0F, -1.0F}, {6.0F, 6.0F}, {-1.0F, -1.0F},
        {11.0F, -1.0F}, {-1.0F, 11.0F}};
    int which;
    int i;
    int turn;

    /* every corner first, and either winding */
    for (turn = 0; turn < 6; turn++) {
        static const int orders[6][3] = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1},
                                         {0, 2, 1}, {2, 1, 0}, {1, 0, 2}};
        static const Float corners[3][2] = {
            {0.0F, 0.0F}, {0.0F, 10.0F}, {10.0F, 0.0F}};
        const int *o = orders[turn];

        model_setup();
        which = meshset(NJD_MESHSET_3);
        triangle(which, corners[o[0]][0], 0.0F, corners[o[0]][1],
                 corners[o[1]][0], 0.0F, corners[o[1]][1], corners[o[2]][0],
                 0.0F, corners[o[2]][1]);
        CHECK_INT(heights_at(2.0F, 1.0F, 2.0F), TRUE);
        for (i = 0; i < 6; i++) {
            CHECK_INT(heights_at(outside[i][0], 1.0F, outside[i][1]), FALSE);
        }
    }
}

/* the test reads the normal before it's a unit one: (b - a) x (c - a),
 * whose y here is the triangle's width across x */
TEST(an_upright_triangle_has_no_level)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.009F, 1.0F, 0.0F);
    CHECK_INT(heights_at(0.002F, 20.0F, 0.25F), FALSE);
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.011F, 1.0F, 0.0F);
    CHECK_INT(heights_at(0.002F, 20.0F, 0.25F), TRUE);
    /* the same shape drawn ten times larger passes */
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 0.09F, 10.0F, 0.0F);
    CHECK_INT(heights_at(0.02F, 20.0F, 2.5F), TRUE);
}

TEST(a_slopes_level_and_angles)
{
    int which;
    Float n;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    /* rising 1 in 2 along x: y = x / 2 */
    triangle(which, -10.0F, -5.0F, -10.0F, -10.0F, -5.0F, 10.0F, 10.0F, 5.0F,
             -10.0F);
    CHECK_INT(heights_at(-4.0F, 10.0F, -4.0F), TRUE);
    CHECK_INT(query.above.found, FALSE);
    CHECK_INT(query.below.found, TRUE);
    CHECK_NEAR(query.below.level, -2.0F, 0.001F);
    n = 1.0F / sqrtf(1.25F);
    CHECK_POINT(query.below.normal, -0.5F * n, n, 0.0F);
    CHECK_INT(query.below.ang_z,
              -(Angle)(atan2f(-0.5F * n, n) * ANGLE_PER_RADIAN));
    CHECK(query.below.ang_z > 0);
    CHECK_INT(query.below.ang_x, 0);
    /* rising along z: an ang_x */
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, -10.0F, -5.0F, -10.0F, -10.0F, 5.0F, 10.0F, 10.0F, -5.0F,
             -10.0F);
    CHECK_INT(heights_at(-4.0F, 10.0F, -4.0F), TRUE);
    CHECK_NEAR(query.below.level, -2.0F, 0.001F);
    CHECK_POINT(query.below.normal, 0.0F, n, -0.5F * n);
    CHECK_INT(query.below.ang_x, (Angle)(asinf(-0.5F * n) * ANGLE_PER_RADIAN));
    CHECK(query.below.ang_x < 0);
    CHECK_INT(query.below.ang_z, 0);
}

TEST(a_triangle_facing_down_gives_a_normal_down)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, -10.0F, 0.0F, -10.0F, 10.0F, 0.0F, -10.0F, -10.0F, 0.0F,
             10.0F);
    heights_at(-1.0F, 3.0F, -1.0F);
    CHECK_POINT(query.below.normal, 0.0F, -1.0F, 0.0F);
    CHECK_INT((Uint16)query.below.ang_z, 0x8000);
}

/* only an object turning nothing and scaling nothing skips its matrix: one
 * that turns nothing but scales is scaled */
TEST(an_object_that_turns_nothing_but_scales_is_scaled)
{
    model_setup();
    square(meshset(NJD_MESHSET_TRIMESH), -3.0F);
    object.evalflags = NJD_EVAL_UNIT_ANG;
    object.pos[1] = 10.0F;
    object.scl[1] = 2.0F;
    CHECK_INT(heights_at(1.0F, 20.0F, 1.0F), TRUE);
    CHECK_NEAR(query.below.level, 4.0F, 0.0001F);
}

/* of two levels alike, the first found stays, below and above */
TEST(a_later_level_alike_keeps_the_first)
{
    int order;

    for (order = 0; order < 2; order++) {
        int which;
        int k;

        model_setup();
        which = meshset(NJD_MESHSET_3);
        for (k = 0; k < 2; k++) {
            int slots[3];

            if (k == order) {
                slots[0] = point(0.0F, 0.0F, 0.0F);
                slots[1] = point(0.0F, 0.0F, 10.0F);
                slots[2] = point(10.0F, 0.0F, 0.0F);
            } else {
                /* y = x / 2 - 1, 0 at x = 2 */
                slots[0] = point(0.0F, -1.0F, 0.0F);
                slots[1] = point(0.0F, -1.0F, 10.0F);
                slots[2] = point(10.0F, 4.0F, 0.0F);
            }
            polygon(which, 3, slots);
        }
        CHECK_INT(heights_at(2.0F, 5.0F, 2.0F), TRUE);
        CHECK_FLOAT(query.below.level, 0.0F);
        CHECK_INT(query.below.normal.x == 0.0F, order == 0);
        CHECK_INT(heights_at(2.0F, -5.0F, 2.0F), TRUE);
        CHECK_FLOAT(query.above.level, 0.0F);
        CHECK_INT(query.above.normal.x == 0.0F, order == 0);
    }
}

/* ---- every kind of meshset --------------------------------------------------- */

TEST(a_quads_two_triangles_cover_it)
{
    int which;
    int corners[4];

    model_setup();
    which = meshset(NJD_MESHSET_4);
    corners[0] = point(-10.0F, 0.0F, -10.0F);
    corners[1] = point(-10.0F, 0.0F, 10.0F);
    corners[2] = point(10.0F, 0.0F, -10.0F);
    corners[3] = point(10.0F, 0.0F, 10.0F);
    polygon(which, 4, corners);
    /* the first triangle's half, then the second's */
    CHECK_INT(heights_at(-5.0F, 1.0F, -5.0F), TRUE);
    CHECK_POINT(query.below.normal, 0.0F, 1.0F, 0.0F);
    CHECK_INT(heights_at(5.0F, 1.0F, 5.0F), TRUE);
    /* the second winds back the other way: up too */
    CHECK_POINT(query.below.normal, 0.0F, 1.0F, 0.0F);
}

TEST(a_meshsets_polygons_follow_each_other)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 20.0F, 1.0F, 20.0F, 20.0F, 1.0F, 30.0F, 30.0F, 1.0F, 20.0F);
    triangle(which, 0.0F, 2.0F, 0.0F, 0.0F, 2.0F, 10.0F, 10.0F, 2.0F, 0.0F);
    triangle(which, -20.0F, 3.0F, -20.0F, -20.0F, 3.0F, -10.0F, -10.0F, 3.0F,
             -20.0F);
    CHECK_INT(heights_at(21.0F, 9.0F, 21.0F), TRUE);
    CHECK_FLOAT(query.below.level, 1.0F);
    CHECK_INT(heights_at(1.0F, 9.0F, 1.0F), TRUE);
    CHECK_FLOAT(query.below.level, 2.0F);
    CHECK_INT(heights_at(-19.0F, 9.0F, -19.0F), TRUE);
    CHECK_FLOAT(query.below.level, 3.0F);
}

TEST(the_models_meshsets_follow_each_other)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_N,
                                   NJD_MESHSET_TRIMESH, NJD_MESHSET_4};
    int k;

    model_setup();
    for (k = 0; k < 4; k++) {
        int which = meshset(kinds[k]);
        Float x = k * 30.0F;
        int corners[4];

        corners[0] = point(x, (Float)k, 0.0F);
        corners[1] = point(x, (Float)k, 10.0F);
        corners[2] = point(x + 10.0F, (Float)k, 0.0F);
        corners[3] = point(x + 10.0F, (Float)k, 10.0F);
        if (kinds[k] == NJD_MESHSET_3) {
            polygon(which, 3, corners);
        } else if (kinds[k] == NJD_MESHSET_4) {
            polygon(which, 4, corners);
        } else {
            strip(which, 4, corners, FALSE);
        }
    }
    for (k = 0; k < 4; k++) {
        CHECK_INT(heights_at(k * 30.0F + 2.0F, 9.0F, 2.0F), TRUE);
        CHECK_FLOAT(query.below.level, (Float)k);
        CHECK_INT(heights_at(k * 30.0F + 8.0F, 9.0F, 8.0F), k != 0);
    }
}

TEST(a_strips_triangles_alternate_their_winding)
{
    int which;
    int corners[6];
    int i;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    for (i = 0; i < 6; i++) {
        corners[i] = point((Float)(10 * (i / 2)), 0.0F, (Float)(10 * (i % 2)));
    }
    strip(which, 6, corners, FALSE);
    /* each of the four triangles faces up */
    for (i = 0; i < 4; i++) {
        Float x = 10.0F * (i / 2) + ((i % 2) ? 7.0F : 3.0F);
        Float z = (i % 2) ? 7.0F : 3.0F;

        CHECK_INT(heights_at(x, 1.0F, z), TRUE);
        CHECK_POINT(query.below.normal, 0.0F, 1.0F, 0.0F);
    }
    /* reversed, each faces down */
    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    for (i = 0; i < 6; i++) {
        corners[i] = point((Float)(10 * (i / 2)), 0.0F, (Float)(10 * (i % 2)));
    }
    strip(which, 6, corners, TRUE);
    for (i = 0; i < 4; i++) {
        Float x = 10.0F * (i / 2) + ((i % 2) ? 7.0F : 3.0F);
        Float z = (i % 2) ? 7.0F : 3.0F;

        CHECK_INT(heights_at(x, 1.0F, z), TRUE);
        CHECK_POINT(query.below.normal, 0.0F, -1.0F, 0.0F);
    }
}

TEST(a_meshset_of_n_reads_each_polygons_count)
{
    int which;
    int corners[5];

    model_setup();
    which = meshset(NJD_MESHSET_N);
    corners[0] = point(0.0F, 4.0F, 0.0F);
    corners[1] = point(0.0F, 4.0F, 10.0F);
    corners[2] = point(10.0F, 4.0F, 0.0F);
    strip(which, 3, corners, FALSE);
    corners[0] = point(20.0F, 6.0F, 0.0F);
    corners[1] = point(20.0F, 6.0F, 10.0F);
    corners[2] = point(30.0F, 6.0F, 0.0F);
    corners[3] = point(30.0F, 6.0F, 10.0F);
    corners[4] = point(40.0F, 6.0F, 0.0F);
    strip(which, 5, corners, FALSE);
    CHECK_INT(heights_at(1.0F, 9.0F, 1.0F), TRUE);
    CHECK_FLOAT(query.below.level, 4.0F);
    CHECK_INT(heights_at(31.0F, 9.0F, 1.0F), TRUE);
    CHECK_FLOAT(query.below.level, 6.0F);
    CHECK_INT(heights_at(39.0F, 9.0F, 0.5F), TRUE);
}

TEST(a_strip_past_1024_points_is_cut_short_and_warns)
{
    /* as the model has it, moved by its position, or through the matrix */
    static const Uint32 flags[] = {
        NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL,
        NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL, 0};
    static Sint16 big[1 + 1030];
    int f;

    for (f = 0; f < 3; f++) {
        int count;

        for (count = 1024; count <= 1030; count += 6) {
            int which;
            int i;

            model_setup();
            object.evalflags = flags[f];
            which = meshset(NJD_MESHSET_TRIMESH);
            point(0.0F, 0.0F, 0.0F);
            point(0.0F, 0.0F, 10.0F);
            point(10.0F, 0.0F, 0.0F);
            big[0] = (Sint16)count;
            for (i = 0; i < count; i++) {
                big[1 + i] = (Sint16)(i < 3 ? i : 2);
            }
            meshsets[which].meshes = big;
            meshsets[which].nbMesh = 1;
            debug_hidden = 0;
            CHECK_INT(heights_at(1.0F, 1.0F, 1.0F), TRUE);
            CHECK_STR(printed,
                      count > 1024 ? "20012:WARNING: STRIP buf is FULL" : "");
            /* not while the debug display hides */
            debug_hidden = -1;
            printed[0] = '\0';
            heights_at(1.0F, 1.0F, 1.0F);
            CHECK_STR(printed, "");
            /* nor while it shows at 1 */
            debug_hidden = 1;
            heights_at(1.0F, 1.0F, 1.0F);
            CHECK_STR(printed,
                      count > 1024 ? "20012:WARNING: STRIP buf is FULL" : "");
        }
    }
}

/* ---- the object's place ------------------------------------------------------- */

static void placed_square(Uint32 evalflags)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    object.evalflags = evalflags;
    object.pos[0] = 100.0F;
    object.pos[1] = 50.0F;
    object.pos[2] = -100.0F;
}

TEST(a_moved_objects_model_moves_with_it)
{
    /* by its position alone, or through the matrix */
    static const Uint32 flags[] = {NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL, 0,
                                   NJD_EVAL_UNIT_ANG, NJD_EVAL_UNIT_SCL};
    int i;

    for (i = 0; i < 4; i++) {
        placed_square(flags[i]);
        CHECK_INT(heights_at(1.0F, 60.0F, 1.0F), FALSE);
        CHECK_INT(heights_at(105.0F, 60.0F, -95.0F), TRUE);
        CHECK_FLOAT(query.below.level, 50.0F);
        CHECK_INT(heights_at(109.0F, 60.0F, -109.0F), TRUE);
    }
    /* unmoved, it stays */
    placed_square(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL);
    CHECK_INT(heights_at(1.0F, 60.0F, 1.0F), TRUE);
    CHECK_FLOAT(query.below.level, 0.0F);
    placed_square(NJD_EVAL_UNIT_POS);
    CHECK_INT(heights_at(1.0F, 60.0F, 1.0F), TRUE);
}

TEST(a_turned_objects_model_turns_z_then_y_then_x)
{
    int which;
    int corners[3];

    /* a triangle along +x, at y 0 */
    model_setup();
    which = meshset(NJD_MESHSET_3);
    corners[0] = point(0.0F, 0.0F, -1.0F);
    corners[1] = point(0.0F, 0.0F, 1.0F);
    corners[2] = point(10.0F, 0.0F, 0.0F);
    polygon(which, 3, corners);
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
    /* a quarter about y takes +x to -z */
    object.ang[1] = 0x4000;
    CHECK_INT(heights_at(0.0F, 5.0F, -5.0F), TRUE);
    CHECK_INT(heights_at(5.0F, 5.0F, 0.0F), FALSE);
    /* a tilt about z alone raises the tip */
    object.ang[1] = 0;
    object.ang[2] = 0x1000;
    CHECK_INT(heights_at(5.0F, 10.0F, 0.0F), TRUE);
    CHECK_NEAR(query.below.level, 5.0F * tanf(6.283185F / 16.0F), 0.01F);
    /* applied last, after y's quarter has laid the tip along -z, it leaves
     * the tip where it was */
    object.ang[1] = 0x4000;
    CHECK_INT(heights_at(0.0F, 10.0F, -5.0F), TRUE);
    CHECK_NEAR(query.below.level, 0.0F, 0.01F);
    /* and an x turn, applied first: a slope across z, then turned by y's
     * quarter to lie across x */
    object.ang[2] = 0;
    object.ang[0] = 0x1000;
    CHECK_INT(heights_at(0.0F, 10.0F, -5.0F), TRUE);
    CHECK_NEAR(query.below.level, 0.0F, 0.01F);
    CHECK(query.below.normal.x != 0.0F);
    /* with UNIT_ANG, no turn */
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    CHECK_INT(heights_at(5.0F, 5.0F, 0.0F), TRUE);
}

TEST(a_scaled_objects_model_scales)
{
    placed_square(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG);
    object.scl[0] = 2.0F;
    object.scl[2] = 3.0F;
    CHECK_INT(heights_at(19.0F, 5.0F, 29.0F), TRUE);
    CHECK_INT(heights_at(21.0F, 5.0F, 0.0F), FALSE);
    CHECK_INT(heights_at(0.0F, 5.0F, 31.0F), FALSE);
    /* UNIT_SCL leaves it */
    placed_square(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL);
    object.scl[0] = 2.0F;
    CHECK_INT(heights_at(19.0F, 5.0F, 0.0F), FALSE);
}

TEST(the_test_leaves_the_matrix_as_it_was)
{
    NJS_MATRIX before;
    NJS_MATRIX after;

    placed_square(0);
    object.ang[1] = 0x1234;
    njTranslate(NULL, 3.0F, 4.0F, 5.0F);
    njGetMatrix(&before);
    heights_at(105.0F, 60.0F, -95.0F);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
}

/* ---- the plain geometry ---------------------------------------------------- */

TEST(a_triangles_normal_is_twice_its_area_long)
{
    NJS_POINT3 a = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 b = {1.0F, 2.0F, 7.0F};
    NJS_POINT3 c = {4.0F, 2.0F, 3.0F};
    NJS_POINT3 d = {2.0F, 5.0F, -1.0F};
    NJS_VECTOR normal;

    polygon_normal((const char *)&a, (const char *)&b, (const char *)&c,
                   &normal);
    CHECK_POINT(normal, 0.0F, 12.0F, 0.0F);
    polygon_normal((const char *)&a, (const char *)&c, (const char *)&b,
                   &normal);
    CHECK_POINT(normal, 0.0F, -12.0F, 0.0F);
    /* (b - a) x (d - a) = (0,0,4) x (1,3,-4) */
    polygon_normal((const char *)&a, (const char *)&b, (const char *)&d,
                   &normal);
    CHECK_POINT(normal, -12.0F, 4.0F, 0.0F);
    polygon_normal((const char *)&d, (const char *)&a, (const char *)&c,
                   &normal);
    /* (a - d) x (c - d) = (-1,-3,4) x (2,-3,4) */
    CHECK_POINT(normal, 0.0F, 12.0F, 9.0F);
}

TEST(the_squared_distances)
{
    NJS_POINT3 a = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 b = {4.0F, -2.0F, 15.0F};
    Float fa[3] = {1.0F, 2.0F, 3.0F};
    Float fb[3] = {4.0F, -2.0F, 15.0F};

    CHECK_FLOAT(polygon_point_distance2(&a, &b), 9.0F + 16.0F + 144.0F);
    CHECK_FLOAT(polygon_point_distance2(&b, &a), 9.0F + 16.0F + 144.0F);
    CHECK_FLOAT(polygon_point_distance2_across(&a, &b), 9.0F + 144.0F);
    CHECK_FLOAT(polygon_distance2(fa, fb), 9.0F + 16.0F + 144.0F);
    CHECK_FLOAT(polygon_distance2(fb, fa), 9.0F + 16.0F + 144.0F);
}

TEST(a_point_beside_a_segment_has_a_nearest_point)
{
    NJS_POINT3 start = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 end = {10.0F, 0.0F, 0.0F};
    NJS_POINT3 point = {4.0F, 3.0F, 4.0F};
    NJS_POINT3 nearest = {99.0F, 99.0F, 99.0F};
    Float distance2 = -1.0F;

    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_POINT(nearest, 4.0F, 0.0F, 0.0F);
    CHECK_FLOAT(distance2, 25.0F);
    /* along a slant */
    {
        NJS_POINT3 s = {1.0F, 1.0F, 1.0F};
        NJS_POINT3 e = {5.0F, 5.0F, 1.0F};
        NJS_POINT3 p = {1.0F, 5.0F, 4.0F};

        CHECK_INT(collision_segment_nearest(&s, &e, &p, &nearest, &distance2),
                  TRUE);
        CHECK_POINT(nearest, 3.0F, 3.0F, 1.0F);
        CHECK_FLOAT(distance2, 8.0F + 9.0F);
        p.x = 3.0F;
        p.y = 3.0F;
        p.z = 4.0F;
        CHECK_INT(collision_segment_nearest(&s, &e, &p, &nearest, &distance2),
                  TRUE);
        CHECK_POINT(nearest, 3.0F, 3.0F, 1.0F);
        CHECK_FLOAT(distance2, 9.0F);
    }
}

TEST(a_point_past_either_end_has_none)
{
    NJS_POINT3 start = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 end = {10.0F, 0.0F, 0.0F};
    NJS_POINT3 point = {-0.01F, 3.0F, 0.0F};
    NJS_POINT3 nearest = {99.0F, 99.0F, 99.0F};
    Float distance2 = -1.0F;

    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              FALSE);
    point.x = 10.01F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              FALSE);
    CHECK_FLOAT(distance2, -1.0F);
    CHECK_FLOAT(nearest.x, 99.0F);
    /* the ends themselves count */
    point.x = 0.0F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_POINT(nearest, 0.0F, 0.0F, 0.0F);
    point.x = 10.0F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_POINT(nearest, 10.0F, 0.0F, 0.0F);
    /* past the end along y, z too */
    {
        NJS_POINT3 s = {0.0F, 0.0F, 0.0F};
        NJS_POINT3 ey = {0.0F, 10.0F, 0.0F};
        NJS_POINT3 ez = {0.0F, 0.0F, 10.0F};
        NJS_POINT3 py = {3.0F, 11.0F, 0.0F};
        NJS_POINT3 pz = {3.0F, 0.0F, -1.0F};

        CHECK_INT(collision_segment_nearest(&s, &ey, &py, &nearest, &distance2),
                  FALSE);
        CHECK_INT(collision_segment_nearest(&s, &ez, &pz, &nearest, &distance2),
                  FALSE);
        py.y = 9.0F;
        CHECK_INT(collision_segment_nearest(&s, &ey, &py, &nearest, &distance2),
                  TRUE);
        CHECK_FLOAT(distance2, 9.0F);
        pz.z = 1.0F;
        CHECK_INT(collision_segment_nearest(&s, &ez, &pz, &nearest, &distance2),
                  TRUE);
        CHECK_FLOAT(distance2, 9.0F);
    }
}

TEST(a_segment_under_a_hundredth_each_way_is_its_start)
{
    NJS_POINT3 start = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 end = {1.009F, 2.009F, 3.009F};
    NJS_POINT3 point = {1.005F, 6.0F, 3.005F};
    NJS_POINT3 nearest = {99.0F, 99.0F, 99.0F};
    Float distance2 = -1.0F;

    point.x = 1.005F;
    point.y = 2.005F;
    point.z = 3.005F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_NEAR(distance2, 3.0F * 0.005F * 0.005F, 0.000001F);
    CHECK_FLOAT(nearest.x, 99.0F);
    /* a hundredth along any one axis is a segment */
    end.x = 1.011F;
    end.y = 2.0F;
    end.z = 3.0F;
    point.x = 1.005F;
    point.y = 2.0F;
    point.z = 3.0F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_FLOAT(nearest.x, 1.005F);
    end.x = 1.0F;
    end.y = 2.011F;
    point.x = 1.0F;
    point.y = 2.005F;
    nearest.x = 99.0F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_FLOAT(nearest.x, 1.0F);
    end.y = 2.0F;
    end.z = 3.011F;
    point.y = 2.0F;
    point.z = 3.005F;
    nearest.x = 99.0F;
    CHECK_INT(collision_segment_nearest(&start, &end, &point, &nearest,
                                        &distance2),
              TRUE);
    CHECK_FLOAT(nearest.x, 1.0F);
}

TEST(a_points_distance_from_a_segment)
{
    NJS_POINT3 start = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 end = {10.0F, 0.0F, 0.0F};
    NJS_POINT3 point = {4.0F, 3.0F, 4.0F};
    NJS_POINT3 nearest = {99.0F, 99.0F, 99.0F};

    CHECK_NEAR(collision_segment_distance(&point, &start, &end, &nearest), 5.0F,
               0.001F);
    CHECK_POINT(nearest, 4.0F, 0.0F, 0.0F);
    /* past the start: from the start */
    point.x = -3.0F;
    point.y = 4.0F;
    point.z = 0.0F;
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, &nearest), 5.0F,
               0.001F);
    CHECK_POINT(nearest, 0.0F, 0.0F, 0.0F);
    /* past the end: from the end */
    point.x = 13.0F;
    nearest.x = 99.0F;
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, &nearest), 5.0F,
               0.001F);
    CHECK_POINT(nearest, 10.0F, 0.0F, 0.0F);
    /* no nearest wanted */
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, NULL), 5.0F,
               0.001F);
    point.x = -3.0F;
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, NULL), 5.0F,
               0.001F);
    point.x = 4.0F;
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, NULL), 4.0F,
               0.001F);
    /* from a start not at the origin */
    start.x = 2.0F;
    start.y = 1.0F;
    start.z = 1.0F;
    end.x = 2.0F;
    end.y = 1.0F;
    end.z = 11.0F;
    point.x = 5.0F;
    point.y = 5.0F;
    point.z = 6.0F;
    CHECK_NEAR(collision_segment_distance(&point, &start, &end, &nearest), 5.0F,
               0.001F);
    CHECK_POINT(nearest, 2.0F, 1.0F, 6.0F);
}

/* ---- the nearest surface along y --------------------------------------------- */

static struct line_query line;

static Bool nearest_at(Float x, Float y, Float z)
{
    memset(&line, 0, sizeof line);
    line.pos.x = x;
    line.pos.y = y;
    line.pos.z = z;
    line.level = 777.0F;
    line.normal.x = 7.0F;
    line.ang_x = 0x777;
    line.ang_z = 0x777;
    return polygon_find_nearest_height(&line, &object, 0);
}

TEST(the_nearest_surface_either_way)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    square(which, 10.0F);
    /* the squares' corners lie within reach of any point between them */
    CHECK_INT(nearest_at(1.0F, 3.0F, 1.0F), TRUE);
    CHECK_NEAR(line.level, 0.0F, 0.0001F);
    CHECK_POINT(line.normal, 0.0F, 1.0F, 0.0F);
    CHECK_INT(line.ang_x, 0);
    CHECK_INT(line.ang_z, 0);
    CHECK_INT(nearest_at(1.0F, 7.0F, 1.0F), TRUE);
    CHECK_FLOAT(line.level, 10.0F);
    /* the same the other way round */
    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 10.0F);
    square(which, 0.0F);
    CHECK_INT(nearest_at(1.0F, 3.0F, 1.0F), TRUE);
    CHECK_NEAR(line.level, 0.0F, 0.0001F);
    CHECK_INT(nearest_at(1.0F, 7.0F, 1.0F), TRUE);
    CHECK_FLOAT(line.level, 10.0F);
    /* halfway, the first found stays */
    CHECK_INT(nearest_at(1.0F, 5.0F, 1.0F), TRUE);
    CHECK_FLOAT(line.level, 10.0F);
}

TEST(the_queries_own_level_never_counts)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    memset(&line, 0, sizeof line);
    line.pos.y = 3.0F;
    line.level = 3.0F;
    CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
    CHECK_NEAR(line.level, 0.0F, 0.0001F);
}

TEST(no_surface_keeps_the_query)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    CHECK_INT(nearest_at(10.5F, 3.0F, 1.0F), FALSE);
    CHECK_FLOAT(line.level, 777.0F);
    CHECK_FLOAT(line.normal.x, 7.0F);
    CHECK_INT(line.ang_x, 0x777);
    CHECK_INT(line.ang_z, 0x777);
}

TEST(an_upright_triangle_is_no_surface_but_any_slant_is)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 1.0F, 0.0F);
    CHECK_INT(nearest_at(0.0F, 0.5F, 0.25F), FALSE);
    /* far under 0.005 of area */
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.001F, 1.0F, 0.0F);
    CHECK_INT(nearest_at(0.0002F, 0.5F, 0.25F), TRUE);
    CHECK_NEAR(line.level, 0.2F, 0.001F);
}

TEST(a_slope_and_a_face_down)
{
    int which;
    Float n;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, -10.0F, -5.0F, -10.0F, -10.0F, -5.0F, 10.0F, 10.0F, 5.0F,
             -10.0F);
    CHECK_INT(nearest_at(-4.0F, 1.0F, -4.0F), TRUE);
    CHECK_NEAR(line.level, -2.0F, 0.001F);
    n = 1.0F / sqrtf(1.25F);
    CHECK_POINT(line.normal, -0.5F * n, n, 0.0F);
    CHECK_INT(line.ang_z, -(Angle)(atan2f(-0.5F * n, n) * ANGLE_PER_RADIAN));
    CHECK_INT(line.ang_x, 0);
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, -10.0F, -5.0F, -10.0F, -10.0F, 5.0F, 10.0F, 10.0F, -5.0F,
             -10.0F);
    CHECK_INT(nearest_at(-4.0F, 1.0F, -4.0F), TRUE);
    CHECK_POINT(line.normal, 0.0F, n, -0.5F * n);
    CHECK_INT(line.ang_x, (Angle)(asinf(-0.5F * n) * ANGLE_PER_RADIAN));
    CHECK_INT(line.ang_z, 0);
    /* facing down */
    model_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, -10.0F, 0.0F, -10.0F, 10.0F, 0.0F, -10.0F, -10.0F, 0.0F,
             10.0F);
    CHECK_INT(nearest_at(-1.0F, 3.0F, -1.0F), TRUE);
    CHECK_POINT(line.normal, 0.0F, -1.0F, 0.0F);
}

TEST(a_strips_windings_and_each_kind)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_N,
                                   NJD_MESHSET_TRIMESH, NJD_MESHSET_4};
    int corners[6];
    int which;
    int i;
    int k;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    for (i = 0; i < 6; i++) {
        corners[i] = point((Float)(10 * (i / 2)), 0.0F, (Float)(10 * (i % 2)));
    }
    strip(which, 6, corners, TRUE);
    for (i = 0; i < 4; i++) {
        Float x = 10.0F * (i / 2) + ((i % 2) ? 7.0F : 3.0F);
        Float z = (i % 2) ? 7.0F : 3.0F;

        CHECK_INT(nearest_at(x, 1.0F, z), TRUE);
        CHECK_POINT(line.normal, 0.0F, -1.0F, 0.0F);
    }
    model_setup();
    for (k = 0; k < 4; k++) {
        Float x = k * 30.0F;

        which = meshset(kinds[k]);
        corners[0] = point(x, (Float)k, 0.0F);
        corners[1] = point(x, (Float)k, 10.0F);
        corners[2] = point(x + 10.0F, (Float)k, 0.0F);
        corners[3] = point(x + 10.0F, (Float)k, 10.0F);
        if (kinds[k] == NJD_MESHSET_3) {
            polygon(which, 3, corners);
        } else if (kinds[k] == NJD_MESHSET_4) {
            polygon(which, 4, corners);
        } else {
            strip(which, 4, corners, FALSE);
        }
    }
    for (k = 0; k < 4; k++) {
        CHECK_INT(nearest_at(k * 30.0F + 2.0F, 5.0F, 2.0F), TRUE);
        CHECK_FLOAT(line.level, (Float)k);
        CHECK_POINT(line.normal, 0.0F, 1.0F, 0.0F);
        CHECK_INT(nearest_at(k * 30.0F + 8.0F, 5.0F, 8.0F), k != 0);
    }
}

/* a long thin triangle, its far corner at (20, 0, 0) in slot far of its
 * three: a point over its narrow end lies beyond the reach of its longest
 * edge from that corner alone */
static Float thin_at[3];

static void thin_triangle(int far)
{
    static const Float corners[3][3] = {
        {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {20.0F, 0.0F, 0.0F}};
    static const int orders[3][3] = {{2, 0, 1}, {0, 2, 1}, {0, 1, 2}};
    int which;
    int i;
    int slots[3];

    model_setup();
    which = meshset(NJD_MESHSET_3);
    for (i = 0; i < 3; i++) {
        const Float *c = corners[orders[far][i]];

        slots[i] = point(c[0] + thin_at[0], c[1] + thin_at[1],
                         c[2] + thin_at[2]);
    }
    polygon(which, 3, slots);
}

static void each_corner_reach(Float ax, Float ay, Float az)
{
    int far;
    Float longest2 = 20.0F * 20.0F + 1.0F;
    Float h;

    thin_at[0] = ax;
    thin_at[1] = ay;
    thin_at[2] = az;
    for (far = 0; far < 3; far++) {
        /* 19.9 across and 0.5 along z from the far corner: just past the
         * longest edge's reach, just within it, then within by the radius
         * and by the speed */
        h = sqrtf(longest2 - (19.9F * 19.9F) - 0.25F);
        thin_triangle(far);
        memset(&line, 0, sizeof line);
        line.pos.x = ax + 0.1F;
        line.pos.z = az + 0.5F;
        line.pos.y = ay + h + 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), FALSE);
        line.pos.y = ay + h - 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
        line.pos.y = ay + 5.0F;
        line.radius = sqrtf(25.0F - h * h) - 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), FALSE);
        line.radius += 0.02F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
        line.radius = 0.0F;
        line.speed.z = sqrtf(25.0F - h * h) - 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), FALSE);
        line.speed.z = 0.0F;
        line.speed.x = sqrtf(25.0F - h * h) + 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
        line.speed.x = 0.0F;
        line.speed.y = sqrtf(25.0F - h * h) + 0.01F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
    }
}

TEST(each_corner_must_lie_within_the_reach)
{
    each_corner_reach(0.0F, 0.0F, 0.0F);
}

/* the same away from the origin, where each edge's sides count */
TEST(each_corner_must_lie_within_the_reach_of_a_moved_triangle)
{
    each_corner_reach(100.0F, 30.0F, 100.0F);
    each_corner_reach(-100.0F, -30.0F, -100.0F);
}

TEST(the_reach_is_the_longest_edges)
{
    int far;

    /* the same point, each edge in turn the longest: a triangle with its
     * longest edge from each corner */
    for (far = 0; far < 3; far++) {
        static const int orders[3][3] = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}};
        static const Float corners[3][3] = {
            {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {20.0F, 0.0F, 0.0F}};
        int slots[3];
        int which;
        int i;

        model_setup();
        which = meshset(NJD_MESHSET_3);
        for (i = 0; i < 3; i++) {
            const Float *c = corners[orders[far][i]];

            slots[i] = point(c[0], c[1], c[2]);
        }
        polygon(which, 3, slots);
        /* 400.67 from the far corner, squared: past the edge of 20 along x,
         * within the 401 of the edge to (0, 0, 1) */
        memset(&line, 0, sizeof line);
        line.pos.x = 0.1F;
        line.pos.z = 0.5F;
        line.pos.y = 2.1F;
        CHECK_INT(polygon_find_nearest_height(&line, &object, 0), TRUE);
    }
}

TEST(a_moved_object_for_the_nearest)
{
    placed_square(0);
    object.ang[1] = 0x8000;
    CHECK_INT(nearest_at(105.0F, 53.0F, -95.0F), TRUE);
    CHECK_NEAR(line.level, 50.0F, 0.001F);
    CHECK_INT(nearest_at(1.0F, 3.0F, 1.0F), FALSE);
    placed_square(NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL);
    CHECK_INT(nearest_at(105.0F, 53.0F, -95.0F), TRUE);
    placed_square(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG);
    object.scl[0] = 2.0F;
    CHECK_INT(nearest_at(15.0F, 3.0F, 0.0F), TRUE);
    CHECK_INT(nearest_at(25.0F, 3.0F, 0.0F), FALSE);
    placed_square(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL);
    object.ang[2] = 0x1000;
    CHECK_INT(nearest_at(5.0F, 10.0F, 0.0F), TRUE);
    CHECK_NEAR(line.level, 5.0F * tanf(6.283185F / 16.0F), 0.01F);
}

/* each of an object's turns is its own: about y the floor still faces y,
 * about x or z it stands upright */
TEST(a_turned_objects_nearest_turns_by_each_angle)
{
    int t;
    Float low;
    Float high;

    for (t = 0; t < 3; t++) {
        model_setup();
        square(meshset(NJD_MESHSET_TRIMESH), -3.0F);
        object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
        object.ang[t] = 0x4000;
        object.scl[0] = 7.0F;
        CHECK_INT(nearest_at(0.5F, 0.5F, 0.5F), t == 1);
        if (t == 1) {
            CHECK_NEAR(line.level, -3.0F, 0.0001F);
        }
    }
    /* tilted a sixteenth about x, the floor rises along z */
    model_setup();
    square(meshset(NJD_MESHSET_TRIMESH), 0.0F);
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
    object.ang[0] = 0x1000;
    CHECK_INT(nearest_at(0.0F, 10.0F, 5.0F), TRUE);
    high = line.level;
    CHECK_INT(nearest_at(0.0F, 10.0F, -5.0F), TRUE);
    low = line.level;
    CHECK_NEAR(njAbs(high - low), 10.0F * tanf(6.283185F / 16.0F), 0.01F);
    CHECK_NEAR(high + low, 0.0F, 0.001F);
}

/* each polygon of a meshset of triangles or quads is read in turn */
TEST(the_nearest_of_each_polygon_of_a_meshset)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_4};
    int k;

    for (k = 0; k < 2; k++) {
        int which;
        int f;

        model_setup();
        which = meshset(kinds[k]);
        for (f = 0; f < 3; f++) {
            Float x = f * 30.0F;
            int corners[4];

            corners[0] = point(x, (Float)f, 0.0F);
            corners[1] = point(x, (Float)f, 10.0F);
            corners[2] = point(x + 10.0F, (Float)f, 0.0F);
            corners[3] = point(x + 10.0F, (Float)f, 10.0F);
            polygon(which, k == 0 ? 3 : 4, corners);
        }
        for (f = 0; f < 3; f++) {
            CHECK_INT(nearest_at(f * 30.0F + 2.0F, 9.0F, 2.0F), TRUE);
            CHECK_FLOAT(line.level, (Float)f);
            CHECK_INT(nearest_at(f * 30.0F + 8.0F, 9.0F, 8.0F), k == 1);
        }
    }
}

TEST(the_nearest_leaves_the_matrix)
{
    NJS_MATRIX before;
    NJS_MATRIX after;

    placed_square(0);
    object.ang[0] = 0x1234;
    njTranslate(NULL, 3.0F, 4.0F, 5.0F);
    njGetMatrix(&before);
    nearest_at(105.0F, 60.0F, -95.0F);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
}

/* ---- the sides along each axis ----------------------------------------------- */

static struct sides_query sides;

static Bool sides_at(Float x, Float y, Float z, Uint32 flags)
{
    int s;

    memset(&sides, 0, sizeof sides);
    for (s = 0; s < SIDES; s++) {
        sides.sides[s].found = TRUE;
        sides.sides[s].level = 500.0F + s;
        sides.sides[s].flags = 0x100 + s;
    }
    sides.pos.x = x;
    sides.pos.y = y;
    sides.pos.z = z;
    return polygon_find_model_sides(&sides, &object, flags);
}

/* a square across axis at level, from -10 to 10 on the other two */
static void wall(int which, int axis, Float level)
{
    int corners[4];
    int i;

    for (i = 0; i < 4; i++) {
        Float a = (i & 2) ? 10.0F : -10.0F;
        Float b = (i & 1) ? 10.0F : -10.0F;

        corners[i] = axis == 0   ? point(level, a, b)
                     : axis == 1 ? point(a, level, b)
                                 : point(a, b, level);
    }
    strip(which, 4, corners, FALSE);
}

TEST(a_box_gives_each_side)
{
    int which;
    int axis;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    for (axis = 0; axis < 3; axis++) {
        wall(which, axis, -5.0F + axis);
        wall(which, axis, 5.0F + axis);
    }
    CHECK_INT(sides_at(1.0F, 2.0F, 3.0F, WORLD_HUGE), TRUE);
    CHECK_INT(sides.sides[SIDE_MINUS_X].found, TRUE);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_X].level, -5.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_X].level, 5.0F);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -4.0F);
    CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, 6.0F);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, -3.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, 7.0F);
    /* the strip's winding faces x and z one way, and y the other */
    CHECK_POINT(sides.sides[SIDE_MINUS_X].normal, -1.0F, 0.0F, 0.0F);
    CHECK_POINT(sides.sides[SIDE_BELOW].normal, 0.0F, 1.0F, 0.0F);
    CHECK_POINT(sides.sides[SIDE_PLUS_Z].normal, 0.0F, 0.0F, -1.0F);
    CHECK_INT(sides.sides[SIDE_MINUS_X].ang_z, 0x4000);
    CHECK_INT(sides.sides[SIDE_MINUS_X].ang_x, 0);
    CHECK_INT(sides.sides[SIDE_PLUS_Z].ang_x, -0x4000);
    CHECK_INT(sides.sides[SIDE_PLUS_Z].ang_z, 0);
    for (axis = 0; axis < SIDES; axis++) {
        CHECK_INT(sides.sides[axis].found, TRUE);
        /* no surface's flags change */
        CHECK_INT(sides.sides[axis].flags, 0x100 + axis);
    }
}

TEST(sides_with_no_surface_are_cleared_alone)
{
    int which;
    int s;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    wall(which, 1, -5.0F);
    CHECK_INT(sides_at(1.0F, 2.0F, 3.0F, WORLD_HUGE), TRUE);
    for (s = 0; s < SIDES; s++) {
        CHECK_INT(sides.sides[s].found, s == SIDE_BELOW);
        if (s != SIDE_BELOW) {
            CHECK_FLOAT(sides.sides[s].level, 500.0F + s);
        }
    }
    CHECK_INT(sides_at(11.0F, 2.0F, 3.0F, WORLD_HUGE), FALSE);
    for (s = 0; s < SIDES; s++) {
        CHECK_INT(sides.sides[s].found, FALSE);
        CHECK_FLOAT(sides.sides[s].level, 500.0F + s);
    }
}

TEST(a_level_at_the_point_is_on_its_plus_side)
{
    int which;
    int axis;

    for (axis = 0; axis < 3; axis++) {
        static const int plus[3] = {SIDE_PLUS_X, SIDE_ABOVE, SIDE_PLUS_Z};
        static const int minus[3] = {SIDE_MINUS_X, SIDE_BELOW, SIDE_MINUS_Z};

        model_setup();
        which = meshset(NJD_MESHSET_TRIMESH);
        wall(which, axis, 2.0F);
        sides_at(2.0F, 2.0F, 2.0F, WORLD_HUGE);
        CHECK_INT(sides.sides[plus[axis]].found, TRUE);
        CHECK_FLOAT(sides.sides[plus[axis]].level, 2.0F);
        CHECK_INT(sides.sides[minus[axis]].found, FALSE);
    }
}

TEST(the_nearest_on_each_side_wins_in_any_order)
{
    static const Float orders[][4] = {
        {-8.0F, -3.0F, 4.0F, 9.0F}, {9.0F, 4.0F, -3.0F, -8.0F},
        {-3.0F, -8.0F, 9.0F, 4.0F}, {4.0F, 9.0F, -8.0F, -3.0F}};
    int o;
    int axis;
    int i;
    int which;

    for (axis = 0; axis < 3; axis++) {
        static const int plus[3] = {SIDE_PLUS_X, SIDE_ABOVE, SIDE_PLUS_Z};
        static const int minus[3] = {SIDE_MINUS_X, SIDE_BELOW, SIDE_MINUS_Z};

        for (o = 0; o < 4; o++) {
            model_setup();
            which = meshset(NJD_MESHSET_TRIMESH);
            for (i = 0; i < 4; i++) {
                wall(which, axis, orders[o][i]);
            }
            CHECK_INT(sides_at(0.5F, 0.5F, 0.5F, WORLD_HUGE), TRUE);
            CHECK_FLOAT(sides.sides[minus[axis]].level, -3.0F);
            CHECK_FLOAT(sides.sides[plus[axis]].level, 4.0F);
        }
    }
}

TEST(a_side_needs_a_slant_of_a_hundredth_along_its_axis)
{
    static const int sides_of[3] = {SIDE_MINUS_X, SIDE_BELOW, SIDE_MINUS_Z};
    int axis;

    /* a triangle whose unscaled normal along the axis is 0.009, then
     * 0.011 */
    for (axis = 0; axis < 3; axis++) {
        int t;

        for (t = 0; t < 2; t++) {
            Float tilt = t ? 0.011F : 0.009F;
            Float c[3][3] = {{0}};
            int slots[3];
            int which;
            int i;
            int u = (axis + 1) % 3;
            int v = (axis + 2) % 3;

            /* (0, 0), (1, 0) and (0, tilt) across the axis, rising along it
             * from the first two corners to the third */
            c[0][axis] = -1.0F;
            c[1][axis] = -1.0F;
            c[1][u] = 1.0F;
            c[2][v] = tilt;
            model_setup();
            which = meshset(NJD_MESHSET_3);
            for (i = 0; i < 3; i++) {
                slots[i] = point(c[i][0], c[i][1], c[i][2]);
            }
            polygon(which, 3, slots);
            {
                Float p[3];

                p[u] = 0.1F;
                p[v] = tilt * 0.25F;
                p[axis] = 5.0F;
                sides_at(p[0], p[1], p[2], WORLD_HUGE);
            }
            CHECK_INT(sides.sides[sides_of[axis]].found, t == 1);
        }
    }
}

static void far_triangle(Float x0)
{
    int which;
    int slots[3];

    model_setup();
    which = meshset(NJD_MESHSET_3);
    slots[0] = point(-x0, -5.0F, -1.0F);
    slots[1] = point(-x0, -5.0F, 1.0F);
    slots[2] = point(40.0F, -5.0F, 0.0F);
    polygon(which, 3, slots);
}

TEST(the_reach_comes_from_the_size)
{
    static const Uint32 sizes[] = {WORLD_HUGE, WORLD_LARGE, WORLD_MEDIUM,
                                   WORLD_SMALL};
    static const Float reaches[] = {220.0F, 202.0F, 101.0F, 30.3F};
    int s;

    for (s = 0; s < 4; s++) {
        Float x0 = sqrtf(reaches[s] * reaches[s] - 26.0F);

        far_triangle(x0 - 0.05F);
        CHECK_INT(sides_at(0.0F, 0.0F, 0.0F, sizes[s] | WORLD_SOLID), TRUE);
        CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -5.0F);
        far_triangle(x0 + 0.05F);
        CHECK_INT(sides_at(0.0F, 0.0F, 0.0F, sizes[s] | 0x1fffffff), FALSE);
    }
}

TEST(only_the_first_corner_is_measured)
{
    int which;
    int slots[3];

    model_setup();
    which = meshset(NJD_MESHSET_3);
    slots[0] = point(0.0F, -5.0F, -1.0F);
    slots[1] = point(0.0F, -5.0F, 1.0F);
    slots[2] = point(-1000.0F, -5.0F, 0.0F);
    polygon(which, 3, slots);
    CHECK_INT(sides_at(-1.0F, 0.0F, 0.0F, WORLD_SMALL), TRUE);
}

TEST(sides_of_a_strip_and_each_kind)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_N,
                                   NJD_MESHSET_TRIMESH, NJD_MESHSET_4};
    int corners[4];
    int which;
    int k;

    model_setup();
    for (k = 0; k < 4; k++) {
        Float x = k * 30.0F;

        which = meshset(kinds[k]);
        corners[0] = point(x, (Float)k, 0.0F);
        corners[1] = point(x, (Float)k, 10.0F);
        corners[2] = point(x + 10.0F, (Float)k, 0.0F);
        corners[3] = point(x + 10.0F, (Float)k, 10.0F);
        if (kinds[k] == NJD_MESHSET_3) {
            polygon(which, 3, corners);
        } else if (kinds[k] == NJD_MESHSET_4) {
            polygon(which, 4, corners);
        } else {
            strip(which, 4, corners, TRUE);
        }
    }
    for (k = 0; k < 4; k++) {
        CHECK_INT(sides_at(k * 30.0F + 2.0F, 9.0F, 2.0F, WORLD_HUGE), TRUE);
        CHECK_FLOAT(sides.sides[SIDE_BELOW].level, (Float)k);
        CHECK_FLOAT(sides.sides[SIDE_BELOW].normal.y,
                    (kinds[k] & NJD_MESHSET_N) ? -1.0F : 1.0F);
        CHECK_INT(sides_at(k * 30.0F + 8.0F, 9.0F, 8.0F, WORLD_HUGE), k != 0);
    }
}

TEST(a_moved_objects_sides)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    wall(which, 0, 3.0F);
    object.evalflags = 0;
    object.pos[0] = 100.0F;
    object.ang[1] = 0x8000;
    CHECK_INT(sides_at(100.0F, 0.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_NEAR(sides.sides[SIDE_MINUS_X].level, 97.0F, 0.001F);
    object.evalflags = NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    CHECK_INT(sides_at(100.0F, 0.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_NEAR(sides.sides[SIDE_PLUS_X].level, 103.0F, 0.001F);
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG;
    object.scl[0] = 2.0F;
    CHECK_INT(sides_at(0.0F, 0.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_NEAR(sides.sides[SIDE_PLUS_X].level, 6.0F, 0.001F);
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
    object.ang[1] = 0x4000;
    CHECK_INT(sides_at(0.0F, 0.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_NEAR(sides.sides[SIDE_MINUS_Z].level, -3.0F, 0.001F);
}

/* a triangle across z, slanted along x and y, (0, 0), (10, 0) and (0, 10)
 * across, at dz along it */
static void slanted_z(int which, Float dz)
{
    int slots[3];

    slots[0] = point(0.0F, 0.0F, 50.0F + dz);
    slots[1] = point(10.0F, 0.0F, 52.0F + dz);
    slots[2] = point(0.0F, 10.0F, 54.0F + dz);
    polygon(which, 3, slots);
}

static void check_turned(const struct surface *side, NJS_VECTOR normal)
{
    CHECK_NEAR(side->normal.x, normal.x, 0.0001F);
    CHECK_NEAR(side->normal.y, normal.y, 0.0001F);
    CHECK_NEAR(side->normal.z, normal.z, 0.0001F);
    CHECK_INT(side->ang_z,
              -(Angle)(atan2f(normal.x, normal.y) * ANGLE_PER_RADIAN));
    CHECK_INT(side->ang_x, (Angle)(asinf(normal.z) * ANGLE_PER_RADIAN));
}

TEST(a_slanted_side_along_z_and_its_angles)
{
    /* the plane z = 50 + x / 5 + 2y / 5, its unit normal (-1, -2, 5) / sqrt 30
     * by the corners' winding */
    NJS_VECTOR normal = {-0.18257419F, -0.36514837F, 0.91287093F};

    model_setup();
    slanted_z(meshset(NJD_MESHSET_3), 0.0F);
    CHECK_INT(sides_at(2.0F, 2.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_INT(sides.sides[SIDE_PLUS_Z].found, TRUE);
    CHECK_NEAR(sides.sides[SIDE_PLUS_Z].level, 51.2F, 0.0001F);
    check_turned(&sides.sides[SIDE_PLUS_Z], normal);
    CHECK_INT(sides.sides[SIDE_MINUS_Z].found, FALSE);
    CHECK_INT(sides_at(2.0F, 2.0F, 100.0F, WORLD_HUGE), TRUE);
    CHECK_INT(sides.sides[SIDE_MINUS_Z].found, TRUE);
    CHECK_NEAR(sides.sides[SIDE_MINUS_Z].level, 51.2F, 0.0001F);
    check_turned(&sides.sides[SIDE_MINUS_Z], normal);
    CHECK_INT(sides.sides[SIDE_PLUS_Z].found, FALSE);
}

/* a point past any one edge, looking along z, is beside the triangle: and
 * along x and y it lies beside it too */
TEST(a_point_past_any_edge_along_z_has_no_side)
{
    static const Float past[3][2] = {{3.0F, -1.0F}, {6.0F, 6.0F},
                                     {-1.0F, 3.0F}};
    int e;

    model_setup();
    slanted_z(meshset(NJD_MESHSET_3), 0.0F);
    for (e = 0; e < 3; e++) {
        CHECK_INT(sides_at(past[e][0], past[e][1], 0.0F, WORLD_HUGE), FALSE);
        CHECK_INT(sides.sides[SIDE_PLUS_Z].found, FALSE);
    }
}

/* of two sides at the same level, the first found stays */
TEST(a_later_side_along_z_at_the_same_level_keeps_the_first)
{
    NJS_VECTOR flat = {0.0F, 0.0F, 1.0F};
    NJS_VECTOR slant = {0.4472136F, 0.0F, -0.8944272F};
    int order;

    for (order = 0; order < 2; order++) {
        int which;
        int k;

        model_setup();
        which = meshset(NJD_MESHSET_3);
        for (k = 0; k < 2; k++) {
            int slots[3];

            if (k == order) {
                /* z = 50 */
                slots[0] = point(0.0F, 0.0F, 50.0F);
                slots[1] = point(10.0F, 0.0F, 50.0F);
                slots[2] = point(0.0F, 10.0F, 50.0F);
            } else {
                /* z = 49 + x / 2, 50 at x = 2 */
                slots[0] = point(0.0F, 0.0F, 49.0F);
                slots[1] = point(0.0F, 10.0F, 49.0F);
                slots[2] = point(10.0F, 0.0F, 54.0F);
            }
            polygon(which, 3, slots);
        }
        CHECK_INT(sides_at(2.0F, 2.0F, 0.0F, WORLD_HUGE), TRUE);
        CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, 50.0F);
        check_turned(&sides.sides[SIDE_PLUS_Z], order == 0 ? flat : slant);
        CHECK_INT(sides_at(2.0F, 2.0F, 100.0F, WORLD_HUGE), TRUE);
        CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, 50.0F);
        check_turned(&sides.sides[SIDE_MINUS_Z], order == 0 ? flat : slant);
    }
}

/* the reach to the first corner counts its distance along z, and holds at
 * the reach exactly: 132 across and 176 down, 220 */
TEST(the_sides_reach_along_z_and_at_its_end)
{
    int slots[3];
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_3);
    slots[0] = point(0.0F, -5.0F, 49.0F);
    slots[1] = point(0.0F, -5.0F, 51.0F);
    slots[2] = point(10.0F, -5.0F, 50.0F);
    polygon(which, 3, slots);
    CHECK_INT(sides_at(1.0F, 0.0F, 50.0F, WORLD_SMALL), TRUE);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -5.0F);
    model_setup();
    which = meshset(NJD_MESHSET_3);
    slots[0] = point(132.0F, -176.0F, 0.0F);
    slots[1] = point(-100.0F, -176.0F, -100.0F);
    slots[2] = point(-100.0F, -176.0F, 100.0F);
    polygon(which, 3, slots);
    CHECK_INT(sides_at(0.0F, 0.0F, 0.0F, WORLD_HUGE), TRUE);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -176.0F);
    CHECK_INT(sides_at(0.0F, 0.01F, 0.0F, WORLD_HUGE), FALSE);
}

/* each of an object's turns is its own: about z, then y, then x */
TEST(a_turned_objects_sides_turn_by_each_angle)
{
    static const Angle turns[3][3] = {
        {0x4000, 0, 0}, {0, 0x4000, 0}, {0, 0, 0x4000}};
    int t;

    for (t = 0; t < 3; t++) {
        NJS_POINT3 at;
        NJS_POINT3 found;

        model_setup();
        /* a floor 3 below, as far as x and z reach */
        square(meshset(NJD_MESHSET_TRIMESH), -3.0F);
        object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
        object.ang[0] = turns[t][0];
        object.ang[1] = turns[t][1];
        object.ang[2] = turns[t][2];
        object.scl[0] = 7.0F;
        /* turned about x, the floor faces z; about z, x; about y, it stays */
        at.x = t == 2 ? 0.5F : 0.0F;
        at.y = 0.5F;
        at.z = t == 0 ? 0.5F : 0.0F;
        CHECK_INT(sides_at(at.x, at.y, at.z, WORLD_HUGE), TRUE);
        found.x = sides.sides[SIDE_MINUS_X].found ||
                  sides.sides[SIDE_PLUS_X].found;
        found.y = sides.sides[SIDE_BELOW].found ||
                  sides.sides[SIDE_ABOVE].found;
        found.z = sides.sides[SIDE_MINUS_Z].found ||
                  sides.sides[SIDE_PLUS_Z].found;
        CHECK_INT(found.x != 0.0F, t == 2);
        CHECK_INT(found.y != 0.0F, t == 1);
        CHECK_INT(found.z != 0.0F, t == 0);
    }
}

/* each polygon of a meshset of triangles or quads is read in turn */
TEST(sides_of_each_polygon_of_a_meshset)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_4};
    int k;

    for (k = 0; k < 2; k++) {
        int count = k == 0 ? 3 : 4;
        int which;
        int f;

        model_setup();
        which = meshset(kinds[k]);
        for (f = 0; f < 3; f++) {
            Float x = f * 30.0F;
            int corners[4];

            corners[0] = point(x, (Float)f, 0.0F);
            corners[1] = point(x, (Float)f, 10.0F);
            corners[2] = point(x + 10.0F, (Float)f, 0.0F);
            corners[3] = point(x + 10.0F, (Float)f, 10.0F);
            polygon(which, count, corners);
        }
        for (f = 0; f < 3; f++) {
            CHECK_INT(sides_at(f * 30.0F + 2.0F, 9.0F, 2.0F, WORLD_HUGE), TRUE);
            CHECK_FLOAT(sides.sides[SIDE_BELOW].level, (Float)f);
            /* a quad's second triangle, a triangle's none */
            CHECK_INT(sides_at(f * 30.0F + 8.0F, 9.0F, 8.0F, WORLD_HUGE),
                      k == 1);
        }
    }
}

/* a point on an edge is inside, whichever way the triangle winds: one
 * edge's side is 0 there, the other two of a sign */
TEST(a_point_on_an_edge_is_inside_either_winding)
{
    static const int windings[2][3] = {{0, 1, 2}, {0, 2, 1}};
    static const Float on[3][2] = {{5.0F, 0.0F}, {5.0F, 5.0F}, {0.0F, 5.0F}};
    int w;

    for (w = 0; w < 2; w++) {
        int e;

        for (e = 0; e < 3; e++) {
            const Float c[3][2] = {{0.0F, 0.0F}, {10.0F, 0.0F}, {0.0F, 10.0F}};
            int slots[3];
            int i;

            /* along y */
            model_setup();
            for (i = 0; i < 3; i++) {
                const Float *k = c[windings[w][i]];

                slots[i] = point(k[0], -2.0F, k[1]);
            }
            polygon(meshset(NJD_MESHSET_3), 3, slots);
            CHECK_INT(heights_at(on[e][0], 1.0F, on[e][1]), TRUE);
            CHECK_FLOAT(query.below.level, -2.0F);
            CHECK_INT(nearest_at(on[e][0], 1.0F, on[e][1]), TRUE);
            CHECK_FLOAT(line.level, -2.0F);
            /* along z */
            model_setup();
            for (i = 0; i < 3; i++) {
                const Float *k = c[windings[w][i]];

                slots[i] = point(k[0], k[1], 50.0F);
            }
            polygon(meshset(NJD_MESHSET_3), 3, slots);
            CHECK_INT(sides_at(on[e][0], on[e][1], 0.0F, WORLD_HUGE), TRUE);
            CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, 50.0F);
        }
    }
}

TEST(the_sides_leave_the_matrix)
{
    NJS_MATRIX before;
    NJS_MATRIX after;
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    wall(which, 0, 3.0F);
    object.evalflags = 0;
    object.ang[0] = 0x1234;
    njTranslate(NULL, 3.0F, 4.0F, 5.0F);
    njGetMatrix(&before);
    sides_at(0.0F, 0.0F, 0.0F, WORLD_HUGE);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
}

/* ---- a ball swept over a model's tree ------------------------------------------ */

static NJS_MATERIAL mats[4];
static struct polygon_ball ball;

static void sweep_setup(void)
{
    model_setup();
    memset(mats, 0, sizeof mats);
    model.mats = mats;
    model.nbMat = 4;
    memset(polygon_contacts, 0, sizeof polygon_contacts);
    memset(&ball, 0, sizeof ball);
    ball.count = 99;
    ball.hit_index = 99;
}

static Bool sweep_from(Float x, Float y, Float z, Float radius, Float vx,
                       Float vy, Float vz)
{
    ball.pos.x = x;
    ball.pos.y = y;
    ball.pos.z = z;
    ball.radius = radius;
    ball.speed.x = vx;
    ball.speed.y = vy;
    ball.speed.z = vz;
    return polygon_sweep_model(&ball, &object, 0);
}

/* what a touch of the plane through corner with unit normal front gives a
 * ball at pos, its speed, and a normal on the ball's side */
static void expect_touch(const struct polygon_hit *hit, NJS_POINT3 corner,
                         NJS_VECTOR front, NJS_VECTOR normal, Float radius)
{
    Float height = ((ball.pos.x - corner.x) * front.x) +
                   ((ball.pos.y - corner.y) * front.y) +
                   ((ball.pos.z - corner.z) * front.z);
    Float along = (ball.speed.x * front.x) + (ball.speed.y * front.y) +
                  (ball.speed.z * front.z);
    NJS_POINT3 point;

    point.x = ball.pos.x - (height * front.x);
    point.y = ball.pos.y - (height * front.y);
    point.z = ball.pos.z - (height * front.z);
    CHECK_POINT(hit->front, front.x, front.y, front.z);
    CHECK_POINT(hit->normal, normal.x, normal.y, normal.z);
    CHECK_POINT(hit->point, point.x, point.y, point.z);
    CHECK_POINT(hit->pos, point.x + (radius * normal.x),
                point.y + (radius * normal.y), point.z + (radius * normal.z));
    CHECK_POINT(hit->speed, ball.speed.x - (along * front.x),
                ball.speed.y - (along * front.y),
                ball.speed.z - (along * front.z));
    CHECK_POINT(hit->normal_speed, along * front.x, along * front.y,
                along * front.z);
    /* as 16-bit angles: a normal straight down may give -0x8000 or
     * 0x8000 by the sign of its x's 0 */
    CHECK_INT((Uint16)hit->ang_z,
              (Uint16)-(Angle)(atan2f(normal.x, normal.y) * ANGLE_PER_RADIAN));
    CHECK_INT((Uint16)hit->ang_x,
              (Uint16)(Angle)(asinf(normal.z) * ANGLE_PER_RADIAN));
}

static const NJS_VECTOR up = {0.0F, 1.0F, 0.0F};
static const NJS_VECTOR down = {0.0F, -1.0F, 0.0F};

TEST(a_ball_falling_onto_a_floor)
{
    NJS_POINT3 corner = {0.0F, 0.0F, 0.0F};
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 2.0F, 0.5F, -2.0F, 0.25F), TRUE);
    CHECK_INT(ball.count, 1);
    CHECK_INT(ball.hit_index, 0);
    CHECK_FLOAT(polygon_contacts[0].height, 3.0F);
    CHECK_FLOAT(polygon_contacts[0].height_after, 1.0F);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    expect_touch(&ball.hit, corner, up, up, 2.0F);
    /* the sweep leaves the rest of the ball */
    CHECK_FLOAT(ball.pos.y, 3.0F);
    CHECK_FLOAT(ball.speed.y, -2.0F);
}

TEST(a_ball_that_never_comes_within_its_radius_touches_nothing)
{
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 0.5F, 0.0F, 2.0F, 0.0F), FALSE);
    CHECK_INT(ball.count, 99);
    CHECK_INT(ball.hit_index, 99);
    CHECK_FLOAT(polygon_contacts[0].height, 0.0F);
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 0.5F, 0.0F, -2.45F, 0.0F), FALSE);
    /* within it at its end */
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 0.5F, 0.0F, -2.5F, 0.0F), TRUE);
    CHECK_INT(ball.count, 1);
    /* a radius of exactly the height */
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 3.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(sweep_from(1.0F, 3.0F, 2.0F, 2.99F, 0.0F, 0.0F, 0.0F), FALSE);
    CHECK_INT(sweep_from(1.0F, -3.0F, 2.0F, 3.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(sweep_from(1.0F, -3.0F, 2.0F, 2.99F, 0.0F, 0.0F, 0.0F), FALSE);
}

TEST(the_ball_steps_half_its_radius_and_ends_where_its_speed_does)
{
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    /* at height 0, from outside the square toward its edge at x -10:
     * steps of 1 to -10.5, then the end at -10.05, outside */
    CHECK_INT(sweep_from(-12.5F, 0.0F, 0.0F, 2.0F, 2.45F, 0.0F, 0.0F), FALSE);
    /* the end at -9.95, inside */
    CHECK_INT(sweep_from(-12.5F, 0.0F, 0.0F, 2.0F, 2.55F, 0.0F, 0.0F), TRUE);
    /* a step that lands on the edge counts */
    CHECK_INT(sweep_from(-12.0F, 0.0F, 0.0F, 2.0F, 2.05F, 0.0F, 0.0F), TRUE);
    /* past the square from one side to the other: a step lands in it */
    CHECK_INT(sweep_from(-12.0F, 0.0F, 0.0F, 2.0F, 40.0F, 0.0F, 0.0F), TRUE);
    /* a speed shorter than a step: only its start and its end */
    CHECK_INT(sweep_from(-10.6F, 0.0F, 0.0F, 2.0F, 0.5F, 0.0F, 0.0F), FALSE);
    CHECK_INT(sweep_from(-10.4F, 0.0F, 0.0F, 2.0F, 0.5F, 0.0F, 0.0F), TRUE);
    /* along the diagonal, each axis's stride */
    CHECK_INT(sweep_from(-12.5F, 0.0F, -12.5F, 2.0F, 2.45F, 0.0F, 2.45F),
              FALSE);
    CHECK_INT(sweep_from(-12.5F, 0.0F, -12.5F, 2.0F, 2.55F, 0.0F, 2.55F),
              TRUE);
    CHECK_INT(sweep_from(0.0F, 5.0F, 0.0F, 2.0F, 0.0F, -3.01F, 0.0F), TRUE);
    CHECK_INT(sweep_from(0.0F, 5.0F, 0.0F, 2.0F, 0.0F, -2.99F, 0.0F), FALSE);
}

TEST(a_strips_two_triangles_both_touch_on_their_shared_edge)
{
    NJS_POINT3 first = {-10.0F, 0.0F, -10.0F};
    NJS_POINT3 second = {-10.0F, 0.0F, 10.0F};
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    CHECK_INT(sweep_from(-5.0F, 1.0F, 5.0F, 2.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 2);
    expect_touch(&polygon_contacts[0].hit, first, up, up, 2.0F);
    expect_touch(&polygon_contacts[1].hit, second, up, up, 2.0F);
    CHECK_INT(ball.hit_index, 0);
}

TEST(the_hit_is_the_nearest_touch_and_the_points_are_averaged)
{
    int which;

    /* the first touch's height before the move, then each other's after */
    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    triangle(which, 0.0F, -0.1F, 0.0F, 0.0F, -0.1F, 10.0F, 10.0F, -0.1F, 0.0F);
    CHECK_INT(sweep_from(1.0F, 1.9F, 1.0F, 2.0F, 0.0F, -1.9F, 0.0F), TRUE);
    CHECK_INT(ball.count, 2);
    CHECK_INT(ball.hit_index, 1);
    CHECK_NEAR(polygon_contacts[1].height, 2.0F, 0.0001F);
    CHECK_NEAR(polygon_contacts[1].height_after, 0.1F, 0.0001F);
    CHECK_NEAR(ball.hit.point.y, -0.05F, 0.0001F);
    CHECK_NEAR(ball.hit.pos.y, 1.95F, 0.0001F);
    CHECK_FLOAT(ball.hit.point.x, 1.0F);
    CHECK_FLOAT(ball.hit.pos.z, 1.0F);
    /* a later touch no nearer keeps the first */
    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    triangle(which, 0.0F, -1.0F, 0.0F, 0.0F, -1.0F, 10.0F, 10.0F, -1.0F, 0.0F);
    CHECK_INT(sweep_from(1.0F, 1.0F, 1.0F, 2.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.hit_index, 0);
    /* three, the last nearest, the middle not */
    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    triangle(which, 0.0F, 0.5F, 0.0F, 0.0F, 0.5F, 10.0F, 10.0F, 0.5F, 0.0F);
    triangle(which, 0.0F, -0.8F, 0.0F, 0.0F, -0.8F, 10.0F, 10.0F, -0.8F, 0.0F);
    CHECK_INT(sweep_from(1.0F, 1.0F, 1.0F, 2.0F, 0.0F, -1.5F, 0.0F), TRUE);
    CHECK_INT(ball.count, 3);
    CHECK_INT(ball.hit_index, 2);
    CHECK_NEAR(ball.hit.point.y, -0.1F, 0.0001F);
    CHECK_NEAR(ball.hit.point.z, 1.0F, 0.0001F);
    CHECK_NEAR(ball.hit.pos.x, 1.0F, 0.0001F);
}

TEST(the_hit_copies_the_nearest_touch_whole)
{
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    /* a slope, nearer after the move */
    triangle(which, 0.0F, -1.0F, 0.0F, 0.0F, -1.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    CHECK_INT(sweep_from(1.0F, 0.5F, 1.0F, 2.0F, 0.3F, -1.2F, 0.2F), TRUE);
    CHECK_INT(ball.hit_index, 1);
    CHECK_INT(ball.hit.ang_x, polygon_contacts[1].hit.ang_x);
    CHECK_INT(ball.hit.ang_z, polygon_contacts[1].hit.ang_z);
    CHECK(ball.hit.ang_z != 0);
    CHECK(memcmp(&ball.hit.front, &polygon_contacts[1].hit.front,
                 sizeof ball.hit.front) == 0);
    CHECK(memcmp(&ball.hit.normal, &polygon_contacts[1].hit.normal,
                 sizeof ball.hit.normal) == 0);
    CHECK(memcmp(&ball.hit.speed, &polygon_contacts[1].hit.speed,
                 sizeof ball.hit.speed) == 0);
    CHECK(memcmp(&ball.hit.normal_speed, &polygon_contacts[1].hit.normal_speed,
                 sizeof ball.hit.normal_speed) == 0);
}

TEST(a_slope_touch_against_its_plane)
{
    static const Float corners[][3][3] = {
        /* rising along x, then along z, then both, then a steep wall */
        {{-10.0F, -5.0F, -10.0F}, {-10.0F, -5.0F, 10.0F}, {10.0F, 5.0F, -10.0F}},
        {{-10.0F, -5.0F, -10.0F}, {-10.0F, 5.0F, 10.0F}, {10.0F, -5.0F, -10.0F}},
        {{-10.0F, -8.0F, -10.0F}, {-10.0F, 2.0F, 10.0F}, {10.0F, 3.0F, -10.0F}},
        {{-1.0F, -10.0F, -10.0F}, {-1.0F, 10.0F, -10.0F}, {1.0F, -10.0F, 10.0F}},
    };
    int c;

    for (c = 0; c < 4; c++) {
        const Float(*t)[3] = corners[c];
        NJS_POINT3 corner;
        NJS_VECTOR front;
        Float length;
        int which;

        sweep_setup();
        which = meshset(NJD_MESHSET_3);
        triangle(which, t[0][0], t[0][1], t[0][2], t[1][0], t[1][1], t[1][2],
                 t[2][0], t[2][1], t[2][2]);
        corner.x = t[0][0];
        corner.y = t[0][1];
        corner.z = t[0][2];
        polygon_normal((const char *)t[0], (const char *)t[1],
                       (const char *)t[2], &front);
        length = sqrtf((front.x * front.x) + (front.y * front.y) +
                       (front.z * front.z));
        front.x /= length;
        front.y /= length;
        front.z /= length;
        /* from 1.5 along front over a point inside */
        {
            Float px = (t[0][0] + t[1][0] + t[2][0]) / 3.0F;
            Float py = (t[0][1] + t[1][1] + t[2][1]) / 3.0F;
            Float pz = (t[0][2] + t[1][2] + t[2][2]) / 3.0F;

            CHECK_INT(sweep_from(px + 1.5F * front.x, py + 1.5F * front.y,
                                 pz + 1.5F * front.z, 2.0F, 0.7F, -0.4F,
                                 0.3F),
                      TRUE);
        }
        CHECK_NEAR(polygon_contacts[0].height, 1.5F, 0.001F);
        CHECK_NEAR(polygon_contacts[0].height_after,
                   1.5F + (0.7F * front.x) - (0.4F * front.y) +
                       (0.3F * front.z),
                   0.001F);
        expect_touch(&polygon_contacts[0].hit, corner, front, front, 2.0F);
    }
}

TEST(a_one_sided_surface_puts_the_ball_on_its_front)
{
    NJS_POINT3 corner = {0.0F, 0.0F, 0.0F};
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    CHECK_INT(sweep_from(1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F), TRUE);
    CHECK_FLOAT(polygon_contacts[0].height, -1.0F);
    CHECK_FLOAT(polygon_contacts[0].height_after, -0.5F);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    CHECK_FLOAT(polygon_contacts[0].hit.pos.y, 2.0F);
}

TEST(a_two_sided_surface_turns_to_the_ball)
{
    NJS_POINT3 corner = {0.0F, 0.0F, 0.0F};
    int which;

    sweep_setup();
    which = meshset(NJD_MESHSET_3 | 2);
    mats[2].attrflags = NJD_FLAG_DOUBLE_SIDE;
    triangle(which, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    CHECK_INT(sweep_from(1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F), TRUE);
    CHECK_FLOAT(polygon_contacts[0].height, -1.0F);
    expect_touch(&polygon_contacts[0].hit, corner, up, down, 2.0F);
    CHECK_INT((Uint16)polygon_contacts[0].hit.ang_z, 0x8000);
    /* over it, as one-sided */
    CHECK_INT(sweep_from(1.0F, 1.0F, 1.0F, 2.0F, 0.0F, -0.5F, 0.0F), TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    /* on it, its front */
    CHECK_INT(sweep_from(1.0F, 0.0F, 1.0F, 2.0F, 0.0F, -0.5F, 0.0F), TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    /* another material's flag counts for nothing */
    mats[2].attrflags = ~NJD_FLAG_DOUBLE_SIDE;
    mats[0].attrflags = NJD_FLAG_DOUBLE_SIDE;
    mats[3].attrflags = NJD_FLAG_DOUBLE_SIDE;
    CHECK_INT(sweep_from(1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F), TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
}

TEST(a_triangle_with_two_corners_alike_is_skipped)
{
    static const int pairs[3][2] = {{0, 1}, {0, 2}, {1, 2}};
    int p;

    for (p = 0; p < 3; p++) {
        Float c[3][3] = {
            {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 10.0F}, {10.0F, 0.0F, 0.0F}};
        int which;

        {
            int i;
            int slots[3];

            sweep_setup();
            which = meshset(NJD_MESHSET_3);
            for (i = 0; i < 3; i++) {
                slots[i] = point(c[i][0], c[i][1], c[i][2]);
            }
            points[slots[pairs[p][1]]] = points[slots[pairs[p][0]]];
            polygon(which, 3, slots);
            CHECK_INT(sweep_from(points[slots[pairs[p][0]]].x, 0.0F,
                                 points[slots[pairs[p][0]]].z, 2.0F, 0.0F,
                                 0.0F, 0.0F),
                      FALSE);
        }
    }
}

/* a long thin triangle with its far corner in slot far, as thin_triangle */
TEST(each_corner_must_lie_within_the_sweeps_reach)
{
    int far;

    for (far = 0; far < 3; far++) {
        static const int orders[3][3] = {{2, 0, 1}, {0, 2, 1}, {0, 1, 2}};
        static const Float corners[3][3] = {
            {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {20.0F, 0.0F, 0.0F}};
        int slots[3];
        int which;
        int i;

        sweep_setup();
        which = meshset(NJD_MESHSET_3);
        for (i = 0; i < 3; i++) {
            const Float *c = corners[orders[far][i]];

            slots[i] = point(c[0], c[1], c[2]);
        }
        polygon(which, 3, slots);
        /* 529.25 from the far corner, squared: past 401 + 3.1 * 3.1 + 1 */
        CHECK_INT(sweep_from(-3.0F, 0.0F, 0.5F, 1.0F, 3.1F, 0.0F, 0.0F),
                  FALSE);
        /* within it by the radius, or by the speed */
        CHECK_INT(sweep_from(-3.0F, 0.0F, 0.5F, 11.0F, 3.1F, 0.0F, 0.0F),
                  TRUE);
        CHECK_INT(sweep_from(-3.0F, 0.0F, 0.5F, 1.0F, 11.5F, 0.0F, 0.0F),
                  TRUE);
        CHECK_INT(sweep_from(-3.0F, 0.0F, 0.5F, 1.0F, 11.0F, 0.0F, 0.0F),
                  FALSE);
        /* the longest edge's reach, from each corner: 400.67 */
        CHECK_INT(sweep_from(0.1F, 2.1F, 0.5F, 2.1F, 0.0F, 0.0F, 0.0F), TRUE);
    }
}

TEST(sixteen_touches_end_the_sweep)
{
    int which;
    int i;

    sweep_setup();
    which = meshset(NJD_MESHSET_3);
    for (i = 0; i < 20; i++) {
        Float y = -0.1F * i;

        triangle(which, 0.0F, y, 0.0F, 0.0F, y, 10.0F, 10.0F, y, 0.0F);
    }
    CHECK_INT(sweep_from(1.0F, 0.0F, 1.0F, 5.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 16);
    CHECK_NEAR(polygon_contacts[15].height, 1.5F, 0.0001F);
    /* in a strip too, and across meshsets */
    sweep_setup();
    for (i = 0; i < 3; i++) {
        int corners[12];
        int k;

        which = meshset(NJD_MESHSET_TRIMESH);
        for (k = 0; k < 12; k++) {
            corners[k] = point((Float)(k / 2), -0.1F * i, (Float)(k % 2));
        }
        strip(which, 12, corners, FALSE);
        strip(which, 12, corners, FALSE);
    }
    /* three triangles of each strip meet at (3, 0, 0): the 16th touch is
     * the first of the sixth strip's three */
    CHECK_INT(sweep_from(3.0F, 0.0F, 0.0F, 50.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 16);
}

TEST(a_sweep_over_each_kind_of_meshset)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_N,
                                   NJD_MESHSET_TRIMESH, NJD_MESHSET_4};
    int corners[4];
    int which;
    int k;

    sweep_setup();
    for (k = 0; k < 4; k++) {
        Float x = k * 30.0F;

        which = meshset(kinds[k]);
        corners[0] = point(x, 0.0F, 0.0F);
        corners[1] = point(x, 0.0F, 10.0F);
        corners[2] = point(x + 10.0F, 0.0F, 0.0F);
        corners[3] = point(x + 10.0F, 0.0F, 10.0F);
        if (kinds[k] == NJD_MESHSET_3) {
            polygon(which, 3, corners);
        } else if (kinds[k] == NJD_MESHSET_4) {
            polygon(which, 4, corners);
        } else {
            strip(which, 4, corners, TRUE);
        }
    }
    for (k = 0; k < 4; k++) {
        CHECK_INT(sweep_from(k * 30.0F + 2.0F, 1.0F, 2.0F, 2.0F, 0.0F, 0.0F,
                             0.0F),
                  TRUE);
        CHECK_POINT(polygon_contacts[0].hit.front, 0.0F,
                    (kinds[k] & NJD_MESHSET_N) ? -1.0F : 1.0F, 0.0F);
        CHECK_INT(sweep_from(k * 30.0F + 8.0F, 1.0F, 8.0F, 2.0F, 0.0F, 0.0F,
                             0.0F),
                  k != 0);
    }
}

/* ---- the tree ------------------------------------------------------------------ */

static NJS_MODEL branch_models[3];
static NJS_OBJECT branches[3];

/* object's root model holds a square at y 0, and each branch a square at y
 * 10 * (i + 1), its own model's copy */
static void tree_setup(void)
{
    int which;
    int i;

    sweep_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    memset(branches, 0, sizeof branches);
    for (i = 0; i < 3; i++) {
        branch_models[i] = model;
        branches[i].model = &branch_models[i];
        branches[i].evalflags = NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
        branches[i].pos[1] = 10.0F;
        branches[i].scl[0] = branches[i].scl[1] = branches[i].scl[2] = 1.0F;
    }
}

TEST(a_sweep_reads_the_children_and_their_siblings_first)
{
    tree_setup();
    object.child = &branches[0];
    branches[0].sibling = &branches[1];
    /* a grandchild, under the first child's place */
    branches[0].child = &branches[2];
    CHECK_INT(sweep_from(1.0F, 20.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 1);
    CHECK_INT(sweep_from(1.0F, 10.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 2);
    /* the deepest first, then its parent, the sibling, and the root */
    CHECK_INT(sweep_from(1.0F, 10.0F, 1.0F, 30.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 4);
    CHECK_FLOAT(polygon_contacts[0].height, -10.0F);
    CHECK_FLOAT(polygon_contacts[1].height, 0.0F);
    CHECK_FLOAT(polygon_contacts[2].height, 0.0F);
    CHECK_FLOAT(polygon_contacts[3].height, 10.0F);
    CHECK_INT(sweep_from(1.0F, 40.0F, 1.0F, 5.0F, 0.0F, 0.0F, 0.0F), FALSE);
}

TEST(the_roots_siblings_are_not_swept)
{
    tree_setup();
    object.sibling = &branches[0];
    CHECK_INT(sweep_from(1.0F, 10.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), FALSE);
}

TEST(each_node_of_the_tree_is_placed_by_its_own_flags)
{
    /* a child unmoved shares its parent's place */
    tree_setup();
    object.child = &branches[0];
    object.evalflags = NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    object.pos[0] = 100.0F;
    branches[0].evalflags = EVAL_UNIT;
    CHECK_INT(sweep_from(101.0F, 0.5F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 2);
    CHECK_POINT(polygon_contacts[0].hit.point, 101.0F, 0.0F, 1.0F);
    /* a child turned: half a turn about x lays its square upside down,
     * where UNIT_POS leaves it, at its parent's */
    tree_setup();
    object.child = &branches[0];
    branches[0].evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
    branches[0].ang[0] = 0x8000;
    CHECK_INT(sweep_from(1.0F, -0.5F, -2.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 2);
    CHECK_POINT(polygon_contacts[0].hit.front, 0.0F, -1.0F, 0.0F);
    /* and scaled */
    tree_setup();
    object.child = &branches[0];
    branches[0].evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG;
    branches[0].scl[0] = 3.0F;
    CHECK_INT(sweep_from(25.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 1);
    /* each turn in place, for the root */
    tree_setup();
    object.evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL;
    object.ang[2] = 0x4000;
    CHECK_INT(sweep_from(0.5F, 1.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_POINT(polygon_contacts[0].hit.front, -1.0F, 0.0F, 0.0F);
    object.ang[2] = 0;
    object.ang[0] = 0x4000;
    CHECK_INT(sweep_from(1.0F, 1.0F, 0.5F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_POINT(polygon_contacts[0].hit.front, 0.0F, 0.0F, 1.0F);
    object.ang[0] = 0;
    object.ang[1] = 0x4000;
    object.evalflags = NJD_EVAL_UNIT_POS;
    object.scl[0] = 3.0F;
    CHECK_INT(sweep_from(1.0F, 0.5F, 25.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(sweep_from(25.0F, 0.5F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), FALSE);
    /* and a turned child's own turns */
    tree_setup();
    object.child = &branches[0];
    branches[0].evalflags = NJD_EVAL_UNIT_SCL;
    branches[0].pos[1] = 0.0F;
    branches[0].pos[0] = 50.0F;
    branches[0].ang[2] = 0x4000;
    CHECK_INT(sweep_from(50.5F, 1.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_POINT(polygon_contacts[0].hit.front, -1.0F, 0.0F, 0.0F);
    branches[0].ang[2] = 0;
    branches[0].ang[1] = 0x2000;
    branches[0].ang[0] = 0x4000;
    CHECK_INT(sweep_from(50.0F, 0.5F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_NEAR(polygon_contacts[0].hit.front.y, 0.0F, 0.001F);
    /* stood up about x, then turned an eighth about y */
    CHECK_NEAR(njAbs(polygon_contacts[0].hit.front.x), 0.70710678F, 0.001F);
    CHECK_NEAR(njAbs(polygon_contacts[0].hit.front.z), 0.70710678F, 0.001F);
    /* a child with no unit flags is placed by all three */
    tree_setup();
    object.child = &branches[0];
    branches[0].evalflags = 0;
    CHECK_INT(sweep_from(1.0F, 10.5F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_INT(ball.count, 1);
    CHECK_POINT(polygon_contacts[0].hit.point, 1.0F, 10.0F, 1.0F);
}

TEST(the_sweep_leaves_the_matrix)
{
    NJS_MATRIX before;
    NJS_MATRIX after;

    tree_setup();
    object.child = &branches[0];
    object.evalflags = 0;
    object.ang[1] = 0x1234;
    branches[0].evalflags = 0;
    njTranslate(NULL, 3.0F, 4.0F, 5.0F);
    njGetMatrix(&before);
    sweep_from(1.0F, 10.0F, 1.0F, 30.0F, 0.0F, 0.0F, 0.0F);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
    sweep_from(1.0F, 100.0F, 1.0F, 1.0F, 0.0F, 0.0F, 0.0F);
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
}

/* ---- the levels of the world's objects near a point ---------------------------- */

static Float listed[4];
static int lists;

/* the world's near objects are those the test puts in world_objects */
void world_list_near(Float x, Float y, Float z, Float radius)
{
    listed[0] = x;
    listed[1] = y;
    listed[2] = z;
    listed[3] = radius;
    lists++;
}

static NJS_MODEL level_models[4];
static NJS_OBJECT levels[4];

/* world object i, a square at level, its flags 0x10 + i */
static void near_level(int i, Float level)
{
    level_models[i] = model;
    levels[i] = object;
    levels[i].model = &level_models[i];
    levels[i].evalflags = NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL;
    levels[i].pos[1] = level;
    world_objects[i].object = &levels[i];
    world_objects[i].flags = 0x10 + i;
    world_count = (Sint16)(i + 1);
}

static Float above;
static Float below;
static Angle angles[4];

static void levels_at(Float x, Float y, Float z, Float radius)
{
    NJS_POINT3 pos;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    angles[0] = angles[1] = angles[2] = angles[3] = 0x777;
    above = below = 777.0F;
    polygon_find_near_levels(&pos, radius, &above, &angles[0], &angles[1],
                             &below, &angles[2], &angles[3]);
}

static void levels_setup(void)
{
    int which;

    model_setup();
    which = meshset(NJD_MESHSET_TRIMESH);
    square(which, 0.0F);
    memset(world_objects, 0, sizeof world_objects);
    world_count = 0;
    lists = 0;
}

TEST(the_nearest_level_above_and_below_among_the_objects)
{
    levels_setup();
    near_level(0, 20.0F);
    near_level(1, -3.0F);
    near_level(2, 4.0F);
    near_level(3, -1.0F);
    levels_at(1.0F, 2.0F, 1.0F, 50.0F);
    CHECK_INT(lists, 1);
    CHECK_FLOAT(listed[0], 1.0F);
    CHECK_FLOAT(listed[1], 2.0F);
    CHECK_FLOAT(listed[2], 1.0F);
    CHECK_FLOAT(listed[3], 50.0F);
    CHECK_FLOAT(above, 4.0F);
    CHECK_FLOAT(below, -1.0F);
    CHECK_INT(angles[0], 0);
    CHECK_INT(angles[1], 0);
    CHECK_INT(angles[2], 0);
    CHECK_INT(angles[3], 0);
}

TEST(each_object_gives_only_its_own_nearest)
{
    /* each object's model has surfaces at 0 and 4. at 2.5, the first's
     * nearest is its 4, and not its 0 under the point, so below comes from
     * the second's -6 */
    levels_setup();
    square(0, 4.0F);
    near_level(0, 0.0F);
    near_level(1, -10.0F);
    levels_at(1.0F, 2.5F, 1.0F, 50.0F);
    CHECK_FLOAT(above, 4.0F);
    CHECK_FLOAT(below, -6.0F);
}

TEST(a_level_at_the_point_is_below_it)
{
    levels_setup();
    near_level(0, 2.0F);
    levels_at(1.0F, 2.0F, 1.0F, 50.0F);
    CHECK_FLOAT(below, 2.0F);
    CHECK_FLOAT(above, 2.0F - 100000.0F);
}

TEST(no_level_on_a_side_ends_past_the_point_the_wrong_way)
{
    levels_setup();
    levels_at(1.0F, 2.0F, 1.0F, 50.0F);
    CHECK_FLOAT(above, 2.0F - 100000.0F);
    CHECK_FLOAT(below, 2.0F + 100000.0F);
    CHECK_INT(angles[0], 0x777);
    CHECK_INT(angles[1], 0x777);
    CHECK_INT(angles[2], 0x777);
    CHECK_INT(angles[3], 0x777);
    near_level(0, 5.0F);
    levels_at(1.0F, 2.0F, 1.0F, 50.0F);
    CHECK_FLOAT(above, 5.0F);
    CHECK_FLOAT(below, 2.0F + 100000.0F);
    near_level(0, -5.0F);
    levels_at(1.0F, 2.0F, 1.0F, 50.0F);
    CHECK_FLOAT(above, 2.0F - 100000.0F);
    CHECK_FLOAT(below, -5.0F);
    /* an object off to the side gives nothing */
    levels_at(30.0F, 2.0F, 1.0F, 50.0F);
    CHECK_FLOAT(below, 2.0F + 100000.0F);
}

TEST(the_levels_angles_come_with_them)
{
    int i;

    levels_setup();
    near_level(0, 5.0F);
    near_level(1, -5.0F);
    levels[0].evalflags = NJD_EVAL_UNIT_SCL;
    levels[0].ang[2] = 0x800;
    levels[1].evalflags = NJD_EVAL_UNIT_SCL;
    levels[1].ang[0] = 0x400;
    levels_at(0.0F, 0.0F, 0.0F, 50.0F);
    CHECK_INT(angles[0], 0);
    CHECK_INT(angles[1], 0x800);
    CHECK_INT(angles[2], 0x400);
    CHECK_INT(angles[3], 0);
    CHECK_NEAR(above, 5.0F, 0.001F);
    CHECK_NEAR(below, -5.0F, 0.001F);
    /* without the pointers for them */
    {
        NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

        for (i = 0; i < 4; i++) {
            angles[i] = 0x777;
        }
        polygon_find_near_levels(&pos, 50.0F, &above, NULL, NULL, &below,
                                 NULL, NULL);
        CHECK_NEAR(above, 5.0F, 0.001F);
        CHECK_NEAR(below, -5.0F, 0.001F);
    }
}

TEST(a_later_level_no_nearer_keeps_the_first)
{
    levels_setup();
    near_level(0, 5.0F);
    near_level(1, 5.0F);
    levels[1].evalflags = NJD_EVAL_UNIT_SCL;
    levels[1].ang[2] = 0x10;
    near_level(2, -5.0F);
    near_level(3, -5.0F);
    levels[3].evalflags = NJD_EVAL_UNIT_SCL;
    levels[3].ang[0] = 0x10;
    levels_at(0.0F, 0.0F, 0.0F, 50.0F);
    CHECK_INT(angles[1], 0);
    CHECK_INT(angles[2], 0);
}
