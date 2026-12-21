/* src/collision/polygon.c's tests of the world's meshes: how
 * collision_mesh_update builds and frees them, and the triangles
 * polygon_collect_near lists and polygon_find_sides looks along */
#include "check.h"

#include <math.h>
#include <string.h>

#include "collision/polygon.c"

/* ---- the stand-ins ------------------------------------------------------- */

static NJS_MATRIX matrix_stack[16];
static char printed[1024];

void njPrintC(Int loc, const char *text)
{
    size_t used = strlen(printed);

    snprintf(printed + used, sizeof printed - used, "%x:%s ", (unsigned)loc,
             text);
}

void njPrintD(Int loc, Int value, Int digits)
{
    size_t used = strlen(printed);

    snprintf(printed + used, sizeof printed - used, "%x:%d/%d ", (unsigned)loc,
             (int)value, (int)digits);
}

void njPrintColor(Uint32 color)
{
    size_t used = strlen(printed);

    snprintf(printed + used, sizeof printed - used, "color:%x ",
             (unsigned)color);
}

/* mesh.src's, as mesh.h gives it */
Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

static int near_players;
static int collect_all;
static Float listed[4];

void world_collect_near_players(void)
{
    near_players++;
}

void world_collect_all(void)
{
    collect_all++;
}

void world_list_near(Float x, Float y, Float z, Float radius)
{
    listed[0] = x;
    listed[1] = y;
    listed[2] = z;
    listed[3] = radius;
}

/* mesh.h's pools and buckets, as engine/native/mesh.c gives them to the
 * native port: every mesh to lend, a polygon pool's last record kept back,
 * and a mesh's last polygon followed by a terminator past every window */
#define BUCKETS 128
#define BUCKET_BITS 4

struct collision_mesh *collision_mesh_list;
static struct polygon *free_polygons;
static struct collision_mesh *free_meshes;
static struct {
    struct polygon *first;
    struct polygon *last;
} buckets[BUCKETS];
static struct polygon end_polygon = {.center = {INFINITY, INFINITY, INFINITY}};
/* the mark the first mesh's prev holds */
static struct collision_mesh list_mark;

void polygon_pool_init(struct polygon *polygons, int count)
{
    int i;

    for (i = 0; i < count - 1; i++) {
        polygons[i].next = &polygons[i + 1];
    }
    polygons[count - 1].next = NULL;
    free_polygons = polygons;
}

void collision_mesh_pool_init(struct collision_mesh *meshes, int count)
{
    int i;

    for (i = 0; i < count - 1; i++) {
        meshes[i].next = &meshes[i + 1];
    }
    meshes[count - 1].next = NULL;
    free_meshes = meshes;
    collision_mesh_list = NULL;
}

struct collision_mesh *collision_mesh_alloc(void)
{
    struct collision_mesh *mesh = free_meshes;

    if (mesh == NULL) {
        return NULL;
    }
    free_meshes = mesh->next;
    mesh->next = collision_mesh_list;
    if (mesh->next != NULL) {
        mesh->next->prev = mesh;
    }
    collision_mesh_list = mesh;
    mesh->prev = &list_mark;
    return mesh;
}

void collision_mesh_free(struct collision_mesh *mesh)
{
    if (mesh->polygons != NULL && mesh->last != NULL &&
        mesh->last != &end_polygon) {
        mesh->last->next = free_polygons;
        free_polygons = mesh->polygons;
    }
    mesh->object = NULL;
    if (mesh->next != NULL) {
        mesh->next->prev = mesh->prev;
    }
    if (mesh->prev == &list_mark) {
        collision_mesh_list = mesh->next;
    } else {
        mesh->prev->next = mesh->next;
    }
    mesh->next = free_meshes;
    free_meshes = mesh;
}

static struct polygon *take_polygon(struct polygon **first,
                                    struct polygon **last)
{
    struct polygon *polygon = free_polygons;

    if (polygon->next == NULL) {
        return NULL;
    }
    free_polygons = polygon->next;
    polygon->next = *first;
    if (*first != NULL && *first != &end_polygon) {
        (*first)->prev = polygon;
    } else {
        *last = polygon;
    }
    *first = polygon;
    polygon->prev = NULL;
    return polygon;
}

struct polygon *collision_mesh_add_polygon(struct collision_mesh *mesh)
{
    if (mesh->polygons == NULL) {
        mesh->polygons = mesh->last = &end_polygon;
    }
    return take_polygon(&mesh->polygons, &mesh->last);
}

void collision_mesh_clear_buckets(void)
{
    int i;

    for (i = 0; i < BUCKETS; i++) {
        buckets[i].first = buckets[i].last = NULL;
    }
}

static int allocs;
static Float alloc_z[64];

struct polygon *polygon_alloc(Float z)
{
    int bucket = ((int)z >> BUCKET_BITS) + (BUCKETS / 2);

    if (allocs < 64) {
        alloc_z[allocs] = z;
    }
    allocs++;
    bucket = bucket < 0 ? 0 : bucket > BUCKETS - 1 ? BUCKETS - 1 : bucket;
    return take_polygon(&buckets[bucket].first, &buckets[bucket].last);
}

void collision_mesh_take_buckets(struct collision_mesh *mesh)
{
    struct polygon *last = NULL;
    int i = 0;

    while (i < BUCKETS && buckets[i].first == NULL) {
        i++;
    }
    if (i < BUCKETS) {
        mesh->polygons = buckets[i].first;
        last = buckets[i].last;
        for (i++; i < BUCKETS; i++) {
            if (buckets[i].first != NULL) {
                last->next = buckets[i].first;
                buckets[i].first->prev = last;
                last = buckets[i].last;
            }
        }
    }
    if (last != NULL) {
        last->next = &end_polygon;
        mesh->last = last;
    } else {
        mesh->polygons = mesh->last = &end_polygon;
    }
}

#define CHECK_POINT(point, px, py, pz)                                         \
    do {                                                                       \
        CHECK_NEAR((point).x, (px), 0.001F);                                   \
        CHECK_NEAR((point).y, (py), 0.001F);                                   \
        CHECK_NEAR((point).z, (pz), 0.001F);                                   \
    } while (0)

/* ---- the models ------------------------------------------------------------
 */

#define OBJECTS 8
#define POINTS 512
#define INDICES 1024

/* each object's model: its points, one meshset, and its materials */
struct built {
    NJS_POINT3 points[POINTS];
    Sint16 indices[INDICES];
    NJS_MESHSET meshset;
    NJS_MATERIAL mats[2];
    NJS_MODEL model;
    NJS_OBJECT object;
    int point_count;
    int index_count;
};

static struct built built[OBJECTS];

static void world_setup(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    memset(built, 0, sizeof built);
    memset(world_objects, 0, sizeof world_objects);
    world_count = 0;
    near_players = collect_all = 0;
    allocs = 0;
    printed[0] = '\0';
    debug_hidden = -1;
    collision_mesh_init();
}

/* object o, holding a meshset of kind, its flags those of world entry o */
static NJS_OBJECT *build(int o, Uint16 kind, Sint32 flags)
{
    struct built *b = &built[o];

    b->meshset.type_matId = kind;
    b->meshset.meshes = b->indices;
    b->model.points = b->points;
    b->model.meshsets = &b->meshset;
    b->model.nbMeshset = 1;
    b->model.mats = b->mats;
    b->model.nbMat = 2;
    b->object.model = &b->model;
    b->object.scl[0] = b->object.scl[1] = b->object.scl[2] = 1.0F;
    world_objects[o].object = &b->object;
    world_objects[o].flags = flags;
    if (world_count < o + 1) {
        world_count = (Sint16)(o + 1);
    }
    return &b->object;
}

static int point_of(int o, Float x, Float y, Float z)
{
    struct built *b = &built[o];

    b->points[b->point_count].x = x;
    b->points[b->point_count].y = y;
    b->points[b->point_count].z = z;
    b->model.nbPoint = b->point_count + 1;
    return b->point_count++;
}

static void put(int o, int index)
{
    built[o].indices[built[o].index_count++] = (Sint16)index;
}

/* a triangle or quad of a NJD_MESHSET_3 or _4 */
static void polygon_of(int o, int count, const int *corners)
{
    int i;

    for (i = 0; i < count; i++) {
        put(o, corners[i]);
    }
    built[o].meshset.nbMesh++;
}

/* a strip, or an NJD_MESHSET_N polygon, with its count first */
static void strip_of(int o, int count, const int *corners, Bool reversed)
{
    int i;

    put(o, count | (reversed ? NJD_TRIMESH_END : 0));
    for (i = 0; i < count; i++) {
        put(o, corners[i]);
    }
    built[o].meshset.nbMesh++;
}

static void triangle_of(int o, Float ax, Float ay, Float az, Float bx, Float by,
                        Float bz, Float cx, Float cy, Float cz)
{
    int corners[3];

    corners[0] = point_of(o, ax, ay, az);
    corners[1] = point_of(o, bx, by, bz);
    corners[2] = point_of(o, cx, cy, cz);
    polygon_of(o, 3, corners);
}

/* a flat square at height y from -10 to 10 on x and z, as one strip, its
 * front up */
static void square_of(int o, Float y)
{
    int corners[4];

    corners[0] = point_of(o, -10.0F, y, -10.0F);
    corners[1] = point_of(o, -10.0F, y, 10.0F);
    corners[2] = point_of(o, 10.0F, y, -10.0F);
    corners[3] = point_of(o, 10.0F, y, 10.0F);
    strip_of(o, 4, corners, FALSE);
}

static struct collision_mesh *mesh_of(NJS_OBJECT *object)
{
    struct collision_mesh *mesh;

    for (mesh = collision_mesh_list; mesh != NULL; mesh = mesh->next) {
        if (mesh->object == object) {
            return mesh;
        }
    }
    return NULL;
}

static int meshes(void)
{
    struct collision_mesh *mesh;
    int count = 0;

    for (mesh = collision_mesh_list; mesh != NULL; mesh = mesh->next) {
        count++;
    }
    return count;
}

static int polygons_of(const struct collision_mesh *mesh)
{
    const struct polygon *polygon;
    int count = 0;

    for (polygon = mesh->polygons; polygon != &end_polygon;
         polygon = polygon->next) {
        count++;
    }
    return count;
}

static const struct polygon *polygon_at(const struct collision_mesh *mesh,
                                        int n)
{
    const struct polygon *polygon = mesh->polygons;

    while (n-- > 0) {
        polygon = polygon->next;
    }
    return polygon;
}

/* ---- the meshes' records ---------------------------------------------------
 */

TEST(an_init_empties_the_pools_and_the_list)
{
    world_setup();
    mesh_pool[5].object = &built[0].object;
    polygon_pool[7].radius = 3.0F;
    near_polygon_count = 9;
    collision_mesh_list = &mesh_pool[1];
    CHECK_INT(collision_mesh_init(), TRUE);
    CHECK(collision_mesh_list == NULL);
    CHECK(mesh_pool[5].object == NULL);
    CHECK_FLOAT(polygon_pool[7].radius, 0.0F);
    CHECK_FLOAT(polygon_pool[MESH_POLYGONS - 1].radius, 0.0F);
    CHECK(mesh_pool[MESHES - 1].object == NULL);
    CHECK_INT(near_polygon_count, 0);
    /* every mesh to lend, and the polygons but their last */
    {
        int i;

        for (i = 0; i < MESHES; i++) {
            CHECK(collision_mesh_alloc() != NULL);
        }
        CHECK(collision_mesh_alloc() == NULL);
    }
}

TEST(a_triangle_becomes_a_polygon_through_the_objects_transform)
{
    struct collision_mesh *mesh;
    const struct polygon *polygon;
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3, WORLD_SOLID);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 3.0F, 6.0F, 0.0F, 0.0F);
    object->pos[0] = 100.0F;
    object->pos[1] = 5.0F;
    built[0].model.center.x = 2.0F;
    built[0].model.center.z = 1.0F;
    built[0].model.r = 4.0F;
    CHECK_INT(collision_mesh_update(), TRUE);
    CHECK_INT(near_players, 1);
    CHECK_INT(collect_all, 0);
    CHECK_INT(meshes(), 1);
    mesh = collision_mesh_list;
    CHECK(mesh->object == object);
    CHECK_INT(mesh->flags, WORLD_SOLID);
    CHECK_POINT(mesh->center, 102.0F, 5.0F, 1.0F);
    CHECK_FLOAT(mesh->span, 3.0F);
    CHECK_FLOAT(mesh->unk_2c, 0.0F);
    CHECK(mesh->near == NULL);
    CHECK_INT(mesh->near_count, 0);
    CHECK_INT(mesh->unk_18, 0);
    CHECK_INT(polygons_of(mesh), 1);
    polygon = mesh->polygons;
    CHECK(polygon == mesh->last);
    CHECK(polygon->prev == NULL);
    CHECK_POINT(polygon->vertex[0], 100.0F, 5.0F, 0.0F);
    CHECK_POINT(polygon->vertex[1], 100.0F, 5.0F, 3.0F);
    CHECK_POINT(polygon->vertex[2], 106.0F, 5.0F, 0.0F);
    /* the corners' sum times 0.3333, and the farthest corner's squared
     * distance from it */
    CHECK_NEAR(polygon->center.x, 306.0F * 0.3333F, 0.001F);
    CHECK_NEAR(polygon->center.y, 15.0F * 0.3333F, 0.001F);
    CHECK_NEAR(polygon->center.z, 3.0F * 0.3333F, 0.001F);
    {
        Float cx = 306.0F * 0.3333F - 100.0F;
        Float cy = 15.0F * 0.3333F - 5.0F;
        Float cz = 3.0F * 0.3333F;

        CHECK_NEAR(polygon->radius,
                   ((6.0F - cx) * (6.0F - cx)) + (cy * cy) + (cz * cz), 0.001F);
    }
    CHECK_INT(polygon->attr, 0);
    /* sorted from the root model's center z */
    CHECK_NEAR(alloc_z[0], 3.0F * 0.3333F - 1.0F, 0.0001F);
}

TEST(a_polygons_radius_is_its_farthest_corners)
{
    static const Float corners[3][3] = {
        {0.0F, 0.0F, 0.0F}, {0.0F, 9.0F, 0.0F}, {1.0F, 0.0F, 1.0F}};
    int far;

    for (far = 0; far < 3; far++) {
        const struct polygon *polygon;
        const Float *a = corners[far];
        const Float *b = corners[(far + 1) % 3];
        const Float *c = corners[(far + 2) % 3];
        Float cy = 9.0F * 0.3333F;

        world_setup();
        build(0, NJD_MESHSET_3, 0);
        triangle_of(0, a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
        collision_mesh_update();
        polygon = collision_mesh_list->polygons;
        CHECK_NEAR(polygon->radius,
                   (0.3333F * 0.3333F) + ((9.0F - cy) * (9.0F - cy)) +
                       (0.3333F * 0.3333F),
                   0.0001F);
    }
}

TEST(a_meshs_span_is_its_longest_triangle_along_z)
{
    static const Float zs[3][3] = {
        {0.0F, 7.0F, 2.0F}, {2.0F, 0.0F, 7.0F}, {7.0F, 2.0F, 0.0F}};
    int t;

    for (t = 0; t < 3; t++) {
        world_setup();
        build(0, NJD_MESHSET_3, 0);
        triangle_of(0, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 1.0F, 0.0F, 1.0F, 2.0F);
        triangle_of(0, 0.0F, 0.0F, zs[t][0], 1.0F, 0.0F, zs[t][1], 2.0F, 0.0F,
                    zs[t][2]);
        triangle_of(0, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 3.0F, 0.0F, 1.0F, 0.0F);
        collision_mesh_update();
        CHECK_FLOAT(collision_mesh_list->span, 7.0F);
    }
}

TEST(a_polygons_attr_is_its_materials)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3 | 1, 0);
    built[0].mats[1].attrflags = 0x1234;
    built[0].mats[0].attrflags = 0x99;
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 3.0F, 6.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(collision_mesh_list->polygons->attr, 0x1234);
    /* a model without materials gives 0 */
    world_setup();
    object = build(0, NJD_MESHSET_3 | 1, 0);
    built[0].model.mats = NULL;
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 3.0F, 6.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK(mesh_of(object) != NULL);
    CHECK_INT(collision_mesh_list->polygons->attr, 0);
}

TEST(a_strip_turns_every_other_triangle_and_a_reversed_one_starts_turned)
{
    const struct polygon *polygon;
    int corners[5];
    int r;
    int i;

    for (r = 0; r < 2; r++) {
        world_setup();
        build(0, NJD_MESHSET_TRIMESH, 0);
        /* along x, so the buckets keep the strip's order */
        for (i = 0; i < 5; i++) {
            corners[i] = point_of(0, (Float)i, (Float)(i % 2), 0.0F);
        }
        strip_of(0, 5, corners, r);
        collision_mesh_update();
        CHECK_INT(polygons_of(collision_mesh_list), 3);
        /* one bucket: the newest first */
        for (i = 0; i < 3; i++) {
            Bool turned = (i + r) & 1;

            polygon = polygon_at(collision_mesh_list, 2 - i);
            CHECK_FLOAT(polygon->vertex[0].x, (Float)i);
            CHECK_FLOAT(polygon->vertex[1].x, (Float)(turned ? i + 2 : i + 1));
            CHECK_FLOAT(polygon->vertex[2].x, (Float)(turned ? i + 1 : i + 2));
        }
    }
}

TEST(each_kind_of_meshset_makes_its_triangles)
{
    static const Uint16 kinds[] = {NJD_MESHSET_3, NJD_MESHSET_4, NJD_MESHSET_N,
                                   NJD_MESHSET_TRIMESH};
    static const int made[] = {2, 4, 5, 5};
    int k;

    for (k = 0; k < 4; k++) {
        int corners[5];
        int i;

        world_setup();
        build(0, kinds[k], 0);
        for (i = 0; i < 5; i++) {
            corners[i] = point_of(0, (Float)i, 0.0F, (Float)(i % 2));
        }
        if (kinds[k] == NJD_MESHSET_3) {
            polygon_of(0, 3, corners);
            polygon_of(0, 3, corners + 2);
        } else if (kinds[k] == NJD_MESHSET_4) {
            polygon_of(0, 4, corners);
            polygon_of(0, 4, corners + 1);
        } else {
            strip_of(0, 5, corners, FALSE);
            strip_of(0, 4, corners, FALSE);
        }
        collision_mesh_update();
        CHECK_INT(polygons_of(collision_mesh_list), made[k]);
    }
}

TEST(a_strip_past_1024_points_warns_while_debugging)
{
    static Sint16 big[1 + 1030];
    int i;

    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    point_of(0, 0.0F, 0.0F, 0.0F);
    point_of(0, 0.0F, 0.0F, 1.0F);
    point_of(0, 1.0F, 0.0F, 0.0F);
    big[0] = 1030;
    for (i = 0; i < 1030; i++) {
        big[1 + i] = (Sint16)(i % 3);
    }
    built[0].meshset.meshes = big;
    built[0].meshset.nbMesh = 1;
    debug_hidden = 0;
    collision_mesh_update();
    CHECK(strstr(printed, "20012:WARNING: STRIP buf is FULL") != NULL);
    CHECK_INT(polygons_of(collision_mesh_list), 1022);
}

TEST(the_buckets_put_lower_centers_first)
{
    const struct polygon *polygon;
    Float last;
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    /* centers at z 300, -200, 40, -5000 and 9000 */
    triangle_of(0, 0.0F, 0.0F, 299.0F, 1.0F, 0.0F, 300.0F, 0.0F, 0.0F, 301.0F);
    triangle_of(0, 0.0F, 0.0F, -201.0F, 1.0F, 0.0F, -200.0F, 0.0F, 0.0F,
                -199.0F);
    triangle_of(0, 0.0F, 0.0F, 39.0F, 1.0F, 0.0F, 40.0F, 0.0F, 0.0F, 41.0F);
    triangle_of(0, 0.0F, 0.0F, -5001.0F, 1.0F, 0.0F, -5000.0F, 0.0F, 0.0F,
                -4999.0F);
    triangle_of(0, 0.0F, 0.0F, 8999.0F, 1.0F, 0.0F, 9000.0F, 0.0F, 0.0F,
                9001.0F);
    collision_mesh_update();
    CHECK_INT(polygons_of(collision_mesh_list), 5);
    last = -1e9F;
    for (i = 0; i < 5; i++) {
        polygon = polygon_at(collision_mesh_list, i);
        CHECK(polygon->center.z > last);
        last = polygon->center.z;
        if (i > 0) {
            CHECK(polygon->prev == polygon_at(collision_mesh_list, i - 1));
        }
    }
    CHECK(collision_mesh_list->last == polygon_at(collision_mesh_list, 4));
}

TEST(a_tree_adds_its_children_first_each_in_its_place)
{
    struct collision_mesh *mesh;
    NJS_OBJECT *root;
    NJS_OBJECT *child;
    NJS_OBJECT *sibling;

    world_setup();
    root = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    /* two more models, children of the root, not world entries */
    child = build(1, NJD_MESHSET_3, 0);
    triangle_of(1, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    sibling = build(2, NJD_MESHSET_3, 0);
    triangle_of(2, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    world_count = 1;
    root->child = child;
    child->sibling = sibling;
    root->pos[0] = 10.0F;
    child->pos[1] = 5.0F;
    /* a quarter about y: +x goes to -z */
    sibling->ang[1] = 0x4000;
    sibling->scl[0] = 2.0F;
    /* flags that unit the place change nothing */
    child->evalflags = EVAL_UNIT;
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_INT(polygons_of(mesh), 3);
    /* in one bucket, newest first: the root, the sibling, the child */
    CHECK_POINT(polygon_at(mesh, 0)->vertex[2], 11.0F, 0.0F, 0.0F);
    CHECK_POINT(polygon_at(mesh, 1)->vertex[2], 10.0F, 0.0F, -2.0F);
    CHECK_POINT(polygon_at(mesh, 2)->vertex[2], 11.0F, 5.0F, 0.0F);
    CHECK_POINT(polygon_at(mesh, 1)->vertex[1], 11.0F, 0.0F, 0.0F);
}

TEST(a_root_turns_z_then_y_then_x)
{
    NJS_OBJECT *root;

    world_setup();
    root = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    root->ang[0] = 0x4000;
    root->ang[1] = 0x4000;
    root->ang[2] = 0x4000;
    built[0].model.center.x = 1.0F;
    collision_mesh_update();
    /* a point turns by x first, then y, then z. x: by x stays, by y to
     * -z, by z stays */
    CHECK_POINT(collision_mesh_list->polygons->vertex[2], 0.0F, 0.0F, -1.0F);
    CHECK_POINT(collision_mesh_list->center, 0.0F, 0.0F, -1.0F);
    /* z: by x to -y, by y stays, by z to x */
    CHECK_POINT(collision_mesh_list->polygons->vertex[1], 1.0F, 0.0F, 0.0F);
}

TEST(the_matrix_is_left_as_it_was)
{
    NJS_MATRIX before;
    NJS_MATRIX after;
    NJS_OBJECT *root;

    world_setup();
    root = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    root->ang[1] = 0x1234;
    root->pos[2] = 7.0F;
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    njGetMatrix(&before);
    collision_mesh_update();
    njGetMatrix(&after);
    CHECK(memcmp(before, after, sizeof before) == 0);
    /* the polygons don't take it */
    CHECK_POINT(collision_mesh_list->polygons->vertex[0], 0.0F, 0.0F, 7.0F);
}

/* ---- the meshes from step to step
 * -------------------------------------------- */

TEST(a_resting_objects_mesh_stays)
{
    struct collision_mesh *mesh;
    struct polygon *first;

    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    mesh = collision_mesh_list;
    first = mesh->polygons;
    built[0].object.pos[1] = 50.0F;
    collision_mesh_update();
    CHECK_INT(meshes(), 1);
    CHECK(collision_mesh_list == mesh);
    CHECK(mesh->polygons == first);
    CHECK_FLOAT(first->vertex[0].y, 0.0F);
    CHECK_INT(near_players, 2);
}

TEST(a_moving_objects_mesh_is_made_again_each_step)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, WORLD_MOVES);
    square_of(0, 0.0F);
    collision_mesh_update();
    built[0].object.pos[1] = 50.0F;
    collision_mesh_update();
    CHECK_INT(meshes(), 1);
    CHECK_FLOAT(collision_mesh_list->polygons->vertex[0].y, 50.0F);
    CHECK_INT(collision_mesh_list->flags, WORLD_MOVES);
    /* its polygons went back to the pool: a hundred steps need no more */
    {
        int i;

        for (i = 0; i < 100; i++) {
            collision_mesh_update();
        }
        CHECK_INT(polygons_of(collision_mesh_list), 2);
    }
}

TEST(an_object_no_longer_listed_loses_its_mesh)
{
    struct collision_mesh *first;

    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    build(1, NJD_MESHSET_TRIMESH, 0);
    square_of(1, 5.0F);
    build(2, NJD_MESHSET_TRIMESH, 0);
    square_of(2, 9.0F);
    collision_mesh_update();
    CHECK_INT(meshes(), 3);
    /* the middle entry leaves */
    world_objects[1] = world_objects[2];
    world_count = 2;
    first = mesh_of(&built[0].object);
    collision_mesh_update();
    CHECK_INT(meshes(), 2);
    CHECK(mesh_of(&built[1].object) == NULL);
    CHECK(mesh_of(&built[0].object) == first);
    CHECK(mesh_of(&built[2].object) != NULL);
    /* all of them */
    world_count = 0;
    collision_mesh_update();
    CHECK_INT(meshes(), 0);
    CHECK(collision_mesh_list == NULL);
}

TEST(a_forgotten_mesh_is_freed_and_made_again)
{
    struct collision_mesh *mesh;

    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    build(1, NJD_MESHSET_TRIMESH, 0);
    square_of(1, 3.0F);
    collision_mesh_update();
    mesh = mesh_of(&built[0].object);
    collision_mesh_forget(&built[0].object);
    CHECK(mesh->object == NULL);
    CHECK(mesh_of(&built[1].object) != NULL);
    collision_mesh_forget(&built[3].object);
    CHECK_INT(meshes(), 2);
    built[0].object.pos[1] = 7.0F;
    collision_mesh_update();
    CHECK_INT(meshes(), 2);
    CHECK_FLOAT(mesh_of(&built[0].object)->polygons->vertex[0].y, 7.0F);
}

TEST(collecting_all_once_takes_the_whole_world)
{
    world_setup();
    collision_mesh_collect_all();
    collision_mesh_update();
    CHECK_INT(collect_all, 1);
    CHECK_INT(near_players, 0);
    collision_mesh_update();
    CHECK_INT(collect_all, 1);
    CHECK_INT(near_players, 1);
}

TEST(only_the_first_192_entries_get_meshes)
{
    static NJS_OBJECT many[200];
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    for (i = 0; i < 200; i++) {
        many[i] = built[0].object;
        world_objects[i].object = &many[i];
        world_objects[i].flags = 0;
    }
    world_count = 200;
    collision_mesh_update();
    CHECK_INT(meshes(), MESHES);
    CHECK(mesh_of(&many[191]) != NULL);
    CHECK(mesh_of(&many[192]) == NULL);
    /* the next step frees none, and makes none */
    collision_mesh_update();
    CHECK_INT(meshes(), MESHES);
    /* moving ones when the pool is full: freed, then made again */
    for (i = 0; i < 200; i++) {
        world_objects[i].flags = WORLD_MOVES;
    }
    collision_mesh_update();
    CHECK_INT(meshes(), MESHES);
    CHECK(mesh_of(&many[192]) == NULL);
}

TEST(a_full_pool_stops_the_making)
{
    static NJS_OBJECT many[MESHES];
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    for (i = 0; i < MESHES; i++) {
        many[i] = built[0].object;
        world_objects[i].object = &many[i];
    }
    world_count = 100;
    collision_mesh_update();
    /* the other 92 need more than the pool has left, once the list frees
     * nothing: the first 100 stay listed */
    for (i = 0; i < 92; i++) {
        world_objects[100 + i].object = &many[100 + i];
    }
    collision_mesh_forget(&many[0]);
    world_count = MESHES;
    /* hold back a mesh from the pool */
    CHECK(collision_mesh_alloc() != NULL);
    collision_mesh_list->object = &built[7].object;
    collision_mesh_update();
    CHECK_INT(meshes(), MESHES);
}

TEST(the_polygons_running_out_stops_a_tree)
{
    struct collision_mesh *mesh;
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    for (i = 0; i < 40; i++) {
        triangle_of(0, 0.0F, (Float)i, 0.0F, 0.0F, (Float)i, 1.0F, 1.0F,
                    (Float)i, 0.0F);
    }
    /* leave the pool 11 polygons and its kept last */
    polygon_pool_init(polygon_pool, 12);
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_INT(polygons_of(mesh), 11);
    /* the root's children ran it out: its own model adds nothing */
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 99.0F, 0.0F, 0.0F, 99.0F, 1.0F, 1.0F, 99.0F, 0.0F);
    build(1, NJD_MESHSET_3, 0);
    for (i = 0; i < 20; i++) {
        triangle_of(1, 0.0F, (Float)i, 0.0F, 0.0F, (Float)i, 1.0F, 1.0F,
                    (Float)i, 0.0F);
    }
    build(2, NJD_MESHSET_3, 0);
    triangle_of(2, 0.0F, 50.0F, 0.0F, 0.0F, 50.0F, 1.0F, 1.0F, 50.0F, 0.0F);
    world_count = 1;
    built[0].object.child = &built[1].object;
    built[1].object.sibling = &built[2].object;
    polygon_pool_init(polygon_pool, 12);
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_INT(polygons_of(mesh), 11);
    for (i = 0; i < 11; i++) {
        CHECK(polygon_at(mesh, i)->vertex[0].y < 20.0F);
    }
}

/* ---- the debug display ------------------------------------------------------
 */

TEST(the_update_shows_its_pools_while_debugging)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    build(1, NJD_MESHSET_3, 0);
    triangle_of(1, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    debug_hidden = 0;
    collision_mesh_update();
    /* 2 of 192 meshes is 2%. the native port's terminator after each
     * mesh's last polygon counts as one more of its polygons */
    CHECK_STR(printed, "2001b:colbuf: a001a:obj: f001a:2/3 12001a:% "
                       "14001a:2/5 1b001a:polMAX: 23001a:3/4 a001b:r-p: "
                       "f001b:0/3 12001b:% 14001b:5/5 ");
    printed[0] = '\0';
    debug_hidden = -1;
    collision_mesh_update();
    CHECK_STR(printed, "");
}

TEST(a_pool_nearly_full_shows_its_warnings)
{
    static NJS_OBJECT many[MESHES];
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    for (i = 0; i < MESHES; i++) {
        many[i] = built[0].object;
        world_objects[i].object = &many[i];
    }
    world_count = MESHES;
    debug_hidden = 0;
    collision_mesh_update();
    CHECK_STR(printed,
              "2001b:colbuf: a001a:obj: color:ffff8080 f001a:100/3 12001a:% "
              "color:ffffffff 14001a:192/5 20013:WARNING: OBJECT buf is FULL "
              "1b001a:polMAX: 23001a:2/4 a001b:r-p: f001b:4/3 12001b:% "
              "14001b:384/5 20014:WARNING: RANGE-poly buf is FULL ");
}

TEST(the_debug_counts_at_the_edges)
{
    static NJS_OBJECT many[MESHES];
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    for (i = 0; i < MESHES; i++) {
        many[i] = built[0].object;
        world_objects[i].object = &many[i];
    }
    /* 180 of 192: 100 less the 6 that 12 free make, 94 */
    world_count = 180;
    debug_hidden = 0;
    collision_mesh_update();
    CHECK(strstr(printed, "f001a:94/3 12001a:% 14001a:180/5") != NULL);
    CHECK(strstr(printed, "color:") == NULL);
    CHECK(strstr(printed, "WARNING") == NULL);
    /* 181, 95: the warning color, and no warning while a mesh is free */
    world_count = 181;
    printed[0] = '\0';
    collision_mesh_update();
    CHECK(strstr(printed, "a001a:obj: color:ffff8080 f001a:95/3 12001a:% "
                          "color:ffffffff 14001a:181/5") != NULL);
    CHECK(strstr(printed, "WARNING") == NULL);
}

/* ---- the triangles near a ball
 * ------------------------------------------------ */

static struct polygon_ball ball;

static int near_of(Float x, Float y, Float z, Float radius, Float speed)
{
    memset(&ball, 0, sizeof ball);
    ball.pos.x = x;
    ball.pos.y = y;
    ball.pos.z = z;
    ball.radius = radius;
    ball.speed.y = speed;
    return polygon_collect_near(&ball);
}

/* a tiny triangle at (x, y, z): its center about there, its radius and
 * span 0.03 or less */
static void dot_of(int o, Float x, Float y, Float z)
{
    triangle_of(o, x, y, z, x + 0.03F, y, z, x, y, z + 0.03F);
}

/* a triangle 40 long along x, flat at z: its radius over 400, its span 0 */
static void bar_of(int o, Float y, Float z)
{
    triangle_of(o, -20.0F, y, z, 20.0F, y, z, 0.0F, y + 0.03F, z);
}

static Bool listed_near(const struct polygon *polygon)
{
    int i;

    for (i = 0; i < near_polygon_count; i++) {
        if (near_polygons[i] == polygon) {
            return TRUE;
        }
    }
    return FALSE;
}

TEST(a_triangle_is_near_within_1_3_times_its_limit)
{
    struct collision_mesh *mesh;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    /* with the ball's reach of 1, near within the root of 1.3, about 1.14,
     * plus a little for the dot's own radius. a bucket lists its newest
     * polygon first, so the highest z goes in first */
    dot_of(0, 0.0F, 0.0F, 0.6F);
    dot_of(0, 1.1F, 0.0F, 0.0F);
    dot_of(0, -1.18F, 0.0F, 0.0F);
    dot_of(0, 0.0F, 1.1F, 0.0F);
    dot_of(0, 0.0F, -1.18F, 0.0F);
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 3);
    CHECK_INT(near_polygon_count, 3);
    CHECK_INT(mesh->near_count, 3);
    CHECK(mesh->near == &near_polygons[0]);
    /* the dots at 1.1 on y and x, and the one at 0.6 on z */
    CHECK(listed_near(polygon_at(mesh, 1)));
    CHECK(listed_near(polygon_at(mesh, 3)));
    CHECK(listed_near(polygon_at(mesh, 4)));
    /* the list names the world near the ball's place and radius */
    CHECK_FLOAT(listed[0], 0.0F);
    CHECK_FLOAT(listed[3], 1.0F);
    /* the speed's length lengthens the reach, the radius only the reach */
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 0.5F, 0.5F), 3);
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 0.5F, -0.5F), 3);
    CHECK_FLOAT(listed[3], 0.5F);
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.1F, 0.0F), 5);
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 0.9F, 0.0F), 1);
    /* from another place, on each axis */
    CHECK_INT(near_of(1.1F, 0.0F, 0.0F, 0.2F, 0.0F), 1);
    CHECK_INT(near_of(0.0F, 1.1F, 0.0F, 0.2F, 0.0F), 1);
    CHECK_INT(near_of(0.0F, 0.0F, 0.6F, 0.2F, 0.0F), 1);
    CHECK_FLOAT(listed[0], 0.0F);
    CHECK_FLOAT(listed[1], 0.0F);
    CHECK_FLOAT(listed[2], 0.6F);
}

TEST(a_triangles_radius_widens_its_limit)
{
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    /* about 20 off along y, over a triangle reaching 20 from its center */
    bar_of(0, 20.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 1);
    CHECK_INT(near_of(0.0F, -5.0F, 0.0F, 1.0F, 0.0F), 0);
}

TEST(only_the_meshes_of_the_listed_objects_count)
{
    struct collision_mesh *first;
    struct collision_mesh *second;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    build(1, NJD_MESHSET_3, 0);
    dot_of(1, 0.1F, 0.0F, 0.0F);
    dot_of(1, 0.2F, 0.0F, 0.0F);
    collision_mesh_update();
    first = mesh_of(&built[0].object);
    second = mesh_of(&built[1].object);
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 3);
    /* the newest mesh comes first in the list */
    CHECK(second->near == &near_polygons[0]);
    CHECK_INT(second->near_count, 2);
    CHECK(first->near == &near_polygons[2]);
    CHECK_INT(first->near_count, 1);
    /* the second object leaves the world's list: its mesh is cleared */
    world_count = 1;
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 1);
    CHECK(second->near == NULL);
    CHECK_INT(second->near_count, 0);
    CHECK(first->near == &near_polygons[0]);
    /* a mesh with none near has none */
    world_count = 2;
    CHECK_INT(near_of(50.0F, 0.0F, 0.0F, 1.0F, 0.0F), 0);
    CHECK(first->near == NULL);
    CHECK(second->near == NULL);
    /* the listed entry is found anywhere in the list */
    world_objects[5] = world_objects[1];
    world_objects[1].object = &built[7].object;
    world_count = 6;
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 3);
    world_count = 5;
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 1);
}

TEST(a_walk_forward_stops_at_the_windows_high_end)
{
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    /* near by distance, but each past the window of z 0 plus 1 */
    bar_of(0, 0.0F, 5.0F);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 1);
    /* the window grows by the mesh's span */
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    bar_of(0, 0.0F, 5.0F);
    triangle_of(0, 0.0F, 30.0F, 0.0F, 0.0F, 30.0F, 4.5F, 0.1F, 30.0F, 0.0F);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 2);
}

/* the buckets sort by z only 16 at a time, and list the newest of a bucket
 * first. so a walk that meets a newer center past the window's high end
 * stops short of an older one within it */
TEST(a_newer_center_past_the_window_hides_an_older_one_in_its_bucket)
{
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    bar_of(0, 0.0F, 5.0F);
    collision_mesh_update();
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 0);
    /* a bucket apart, it's found */
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    bar_of(0, 0.0F, 17.0F);
    collision_mesh_update();
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 1);
}

TEST(a_walk_skips_the_centers_under_the_window)
{
    struct collision_mesh *mesh;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    bar_of(0, 0.0F, 5.0F);
    bar_of(0, 0.0F, 0.5F);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    bar_of(0, 0.0F, -3.0F);
    bar_of(0, 0.0F, -5.0F);
    collision_mesh_update();
    mesh = collision_mesh_list;
    /* from the first center over z -1: the dot and the bar at 0.5 */
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 2);
    CHECK(near_polygons[0] == polygon_at(mesh, 2));
    CHECK(near_polygons[1] == polygon_at(mesh, 3));
}

TEST(a_walk_back_from_the_last_tests_only_the_windows_low_end)
{
    struct collision_mesh *mesh;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    /* flat along z: centers at 0 and 4.9995, a span of 0 */
    bar_of(0, 0.0F, 5.0F);
    bar_of(0, 0.0F, 0.0F);
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_FLOAT(mesh->span, 0.0F);
    CHECK_FLOAT(polygon_at(mesh, 0)->center.z, 0.0F);
    /* the window from 0 to 2: the first center at its low end sends the
     * walk back from the last, which lists the bar past 2 */
    CHECK_INT(near_of(0.0F, 0.0F, 1.0F, 1.0F, 0.0F), 1);
    CHECK(near_polygons[0] == polygon_at(mesh, 1));
    /* from z 0.99, the walk goes forward, and lists the bar at 0 */
    CHECK_INT(near_of(0.0F, 0.0F, 0.99F, 1.0F, 0.0F), 1);
    CHECK(near_polygons[0] == polygon_at(mesh, 0));
    /* the first under the window and the last within it: back from the
     * last, to the first center not over the low end */
    world_setup();
    build(0, NJD_MESHSET_3, 0);
    bar_of(0, 0.0F, 1.5F);
    bar_of(0, 0.0F, 1.0F);
    bar_of(0, 0.0F, -5.0F);
    collision_mesh_update();
    mesh = collision_mesh_list;
    CHECK_INT(near_of(0.0F, 0.0F, 1.0F, 1.0F, 0.0F), 2);
    CHECK(near_polygons[0] == polygon_at(mesh, 2));
    CHECK(near_polygons[1] == polygon_at(mesh, 1));
}

TEST(the_list_holds_96_and_warns_when_full)
{
    struct collision_mesh *first;
    struct collision_mesh *second;
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    dot_of(0, 0.0F, 0.0F, 0.0F);
    build(1, NJD_MESHSET_3, 0);
    for (i = 0; i < 40; i++) {
        dot_of(1, 0.01F * i, 0.0F, 0.0F);
    }
    collision_mesh_update();
    first = mesh_of(&built[0].object);
    second = mesh_of(&built[1].object);
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 41);
    for (i = 0; i < 60; i++) {
        dot_of(1, 0.01F * i, 0.0F, 0.0F);
    }
    built[1].object.evalflags = 0;
    world_objects[1].flags = WORLD_MOVES;
    collision_mesh_update();
    second = mesh_of(&built[1].object);
    debug_hidden = 0;
    /* the second's 100 fill the list before the first's turn: the first
     * keeps what it had */
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 96);
    CHECK_INT(second->near_count, 96);
    CHECK(first->near == &near_polygons[40]);
    CHECK_INT(first->near_count, 1);
    CHECK(strstr(printed, "20015:WARNING: NEAR-poly is FULL") != NULL);
    printed[0] = '\0';
    debug_hidden = -1;
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 96);
    CHECK_STR(printed, "");
    /* a walk back fills it too */
    CHECK_INT(near_of(0.0F, 0.0F, 0.0F, 1.0F, 0.0F), 96);
}

TEST(a_walk_back_fills_the_list_too)
{
    int i;

    world_setup();
    build(0, NJD_MESHSET_3, 0);
    for (i = 0; i < 100; i++) {
        dot_of(0, 0.005F * i, 0.0F, 0.0F);
    }
    bar_of(0, 0.0F, -5.0F);
    collision_mesh_update();
    /* the bar first, under the window from -0.53, and the last dot within
     * its high end */
    CHECK_INT(near_of(0.0F, 0.0F, 0.5F, 1.0F, 0.0F), 96);
}

/* ---- the sides of a point in a mesh
 * ------------------------------------------- */

static struct sides_query sides;

static Bool mesh_sides_at(Float x, Float y, Float z, NJS_OBJECT *object)
{
    int s;

    memset(&sides, 0, sizeof sides);
    for (s = 0; s < SIDES; s++) {
        sides.sides[s].found = TRUE;
        sides.sides[s].flags = 0x100 + s;
        sides.sides[s].level = 500.0F;
    }
    sides.pos.x = x;
    sides.pos.y = y;
    sides.pos.z = z;
    return polygon_find_sides(&sides, object, 0);
}

/* a square across axis at level, from -10 to 10 on the other two */
static void wall_of(int o, int axis, Float level)
{
    int corners[4];
    int i;

    for (i = 0; i < 4; i++) {
        Float a = (i & 2) ? 10.0F : -10.0F;
        Float b = (i & 1) ? 10.0F : -10.0F;

        corners[i] = axis == 0   ? point_of(o, level, a, b)
                     : axis == 1 ? point_of(o, a, level, b)
                                 : point_of(o, a, b, level);
    }
    strip_of(o, 4, corners, FALSE);
}

TEST(a_mesh_box_gives_each_side_with_the_meshs_flags)
{
    NJS_OBJECT *object;
    int axis;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, WORLD_SOLID | WORLD_WATER);
    for (axis = 0; axis < 3; axis++) {
        wall_of(0, axis, -5.0F + axis);
        wall_of(0, axis, 5.0F + axis);
    }
    collision_mesh_update();
    CHECK_INT(mesh_sides_at(1.0F, 2.0F, 3.0F, object), TRUE);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_X].level, -5.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_X].level, 5.0F);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -4.0F);
    CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, 6.0F);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, -3.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, 7.0F);
    CHECK_POINT(sides.sides[SIDE_MINUS_X].normal, -1.0F, 0.0F, 0.0F);
    CHECK_POINT(sides.sides[SIDE_BELOW].normal, 0.0F, 1.0F, 0.0F);
    CHECK_POINT(sides.sides[SIDE_PLUS_Z].normal, 0.0F, 0.0F, -1.0F);
    CHECK_INT(sides.sides[SIDE_MINUS_X].ang_z, 0x4000);
    CHECK_INT(sides.sides[SIDE_PLUS_Z].ang_x, -0x4000);
    for (axis = 0; axis < SIDES; axis++) {
        CHECK_INT(sides.sides[axis].found, TRUE);
        CHECK_INT(sides.sides[axis].flags, WORLD_SOLID | WORLD_WATER);
    }
}

TEST(a_side_without_a_surface_lies_220_the_other_way)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    wall_of(0, 1, -5.0F);
    collision_mesh_update();
    CHECK_INT(mesh_sides_at(1.0F, 2.0F, 3.0F, object), TRUE);
    CHECK_INT(sides.sides[SIDE_BELOW].found, TRUE);
    CHECK_INT(sides.sides[SIDE_ABOVE].found, FALSE);
    CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, 2.0F - 220.0F);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_X].level, 1.0F + 220.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_X].level, 1.0F - 220.0F);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, 3.0F + 220.0F);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, 3.0F - 220.0F);
    CHECK_INT(sides.sides[SIDE_ABOVE].flags, 0x103);
    /* an object without a mesh: every side so, and FALSE */
    CHECK_INT(mesh_sides_at(1.0F, 2.0F, 3.0F, &built[5].object), FALSE);
    CHECK_INT(sides.sides[SIDE_BELOW].found, FALSE);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, 2.0F + 220.0F);
    CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, 2.0F - 220.0F);
    /* a mesh with no surface on any side */
    CHECK_INT(mesh_sides_at(50.0F, 2.0F, 3.0F, object), FALSE);
}

TEST(a_triangle_counts_when_its_first_corner_lies_within_220)
{
    NJS_OBJECT *object;
    int corners[3];

    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    corners[0] = point_of(0, -219.0F, 0.0F, 0.0F);
    corners[1] = point_of(0, 300.0F, 0.0F, -1.0F);
    corners[2] = point_of(0, 300.0F, 0.0F, 1.0F);
    polygon_of(0, 3, corners);
    collision_mesh_update();
    /* on its plane, which counts above it */
    CHECK_INT(mesh_sides_at(0.99F, 0.0F, 0.0F, object), TRUE);
    CHECK_NEAR(sides.sides[SIDE_ABOVE].level, 0.0F, 0.0001F);
    CHECK_INT(mesh_sides_at(1.01F, 0.0F, 0.0F, object), FALSE);
    /* the other corners count for nothing */
    CHECK_INT(mesh_sides_at(299.0F, 0.0F, 0.0F, object), FALSE);
    /* along y and z */
    CHECK_INT(mesh_sides_at(-10.0F,
                            sqrtf(220.0F * 220.0F - 209.0F * 209.0F) - 0.01F,
                            0.0F, object),
              TRUE);
    CHECK_INT(mesh_sides_at(-10.0F,
                            sqrtf(220.0F * 220.0F - 209.0F * 209.0F) + 0.01F,
                            0.0F, object),
              FALSE);
}

TEST(the_nearest_side_wins_and_the_point_lies_under_its_plus_side)
{
    static const int plus[3] = {SIDE_PLUS_X, SIDE_ABOVE, SIDE_PLUS_Z};
    static const int minus[3] = {SIDE_MINUS_X, SIDE_BELOW, SIDE_MINUS_Z};
    static const Float orders[][4] = {{-8.0F, -3.0F, 4.0F, 9.0F},
                                      {9.0F, 4.0F, -3.0F, -8.0F},
                                      {-3.0F, -8.0F, 9.0F, 4.0F},
                                      {4.0F, 9.0F, -8.0F, -3.0F}};
    int axis;
    int o;
    int i;

    for (axis = 0; axis < 3; axis++) {
        for (o = 0; o < 4; o++) {
            NJS_OBJECT *object;

            world_setup();
            object = build(0, NJD_MESHSET_TRIMESH, 0);
            for (i = 0; i < 4; i++) {
                wall_of(0, axis, orders[o][i]);
            }
            collision_mesh_update();
            CHECK_INT(mesh_sides_at(0.5F, 0.5F, 0.5F, object), TRUE);
            CHECK_FLOAT(sides.sides[minus[axis]].level, -3.0F);
            CHECK_FLOAT(sides.sides[plus[axis]].level, 4.0F);
        }
        world_setup();
        build(0, NJD_MESHSET_TRIMESH, 0);
        wall_of(0, axis, 2.0F);
        collision_mesh_update();
        mesh_sides_at(2.0F, 2.0F, 2.0F, &built[0].object);
        CHECK_INT(sides.sides[plus[axis]].found, TRUE);
        CHECK_INT(sides.sides[minus[axis]].found, FALSE);
    }
}

TEST(a_mesh_side_needs_a_slant_of_a_hundredth_along_its_axis)
{
    static const int sides_of[3] = {SIDE_MINUS_X, SIDE_BELOW, SIDE_MINUS_Z};
    int axis;
    int t;

    for (axis = 0; axis < 3; axis++) {
        for (t = 0; t < 2; t++) {
            Float tilt = t ? 0.011F : 0.009F;
            Float c[3][3] = {{0}};
            Float p[3];
            int u = (axis + 1) % 3;
            int v = (axis + 2) % 3;
            NJS_OBJECT *object;

            /* (0, 0), (1, 0) and (0, tilt) across the axis */
            c[0][axis] = -1.0F;
            c[1][axis] = -1.0F;
            c[1][u] = 1.0F;
            c[2][v] = tilt;
            world_setup();
            object = build(0, NJD_MESHSET_3, 0);
            triangle_of(0, c[0][0], c[0][1], c[0][2], c[1][0], c[1][1], c[1][2],
                        c[2][0], c[2][1], c[2][2]);
            collision_mesh_update();
            p[u] = 0.1F;
            p[v] = tilt * 0.25F;
            p[axis] = 5.0F;
            mesh_sides_at(p[0], p[1], p[2], object);
            CHECK_INT(sides.sides[sides_of[axis]].found, t == 1);
        }
    }
}

TEST(only_the_first_mesh_of_the_object_is_read)
{
    NJS_OBJECT *object;
    struct collision_mesh *older;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 3);
    wall_of(0, 1, -5.0F);
    collision_mesh_update();
    older = collision_mesh_list;
    /* a second mesh of the same object, newer, so first in the list */
    build(1, NJD_MESHSET_TRIMESH, 4);
    wall_of(1, 1, -2.0F);
    world_count = 2;
    collision_mesh_update();
    collision_mesh_list->object = object;
    CHECK(older->next == NULL);
    CHECK_INT(mesh_sides_at(1.0F, 2.0F, 3.0F, object), TRUE);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -2.0F);
    CHECK_INT(sides.sides[SIDE_BELOW].flags, 4);
}

/* ---- a ball swept through a mesh ---------------------------------------------- */

extern Sint32 _stack_size_;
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

/* the touched triangles drawn: touch_triangle, whose data the tests leave
 * zero, so its corners are read from touch_points */
static int drawn_triangles;

void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &touch_triangle);
    CHECK_INT(n, 3);
    CHECK_INT(attr, NJD_FILL);
    drawn_triangles++;
}

static const NJS_VECTOR up = {0.0F, 1.0F, 0.0F};
static const NJS_VECTOR down = {0.0F, -1.0F, 0.0F};

/* the ball's near triangles listed, then the ball swept through object's
 * mesh */
static Bool sweep_at(NJS_OBJECT *object, Float x, Float y, Float z,
                     Float radius, Float vx, Float vy, Float vz)
{
    memset(&ball, 0, sizeof ball);
    ball.pos.x = x;
    ball.pos.y = y;
    ball.pos.z = z;
    ball.radius = radius;
    ball.speed.x = vx;
    ball.speed.y = vy;
    ball.speed.z = vz;
    polygon_collect_near(&ball);
    ball.count = 99;
    ball.hit_index = 99;
    memset(polygon_contacts, 0, sizeof polygon_contacts);
    return polygon_sweep(&ball, object, 0);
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
    CHECK_INT((Uint16)hit->ang_z,
              (Uint16)-(Angle)(atan2f(normal.x, normal.y) * ANGLE_PER_RADIAN));
    CHECK_INT((Uint16)hit->ang_x,
              (Uint16)(Angle)(asinf(normal.z) * ANGLE_PER_RADIAN));
}

TEST(a_ball_falling_onto_a_mesh_floor)
{
    NJS_POINT3 corner = {10.0F, 0.0F, 10.0F};
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, 1.0F, 3.0F, 2.0F, 2.0F, 0.5F, -2.0F, 0.25F),
              TRUE);
    CHECK_INT(ball.count, 1);
    CHECK_INT(touch_polygon_count, 1);
    CHECK_INT(ball.hit_index, 0);
    CHECK_FLOAT(polygon_contacts[0].height, 3.0F);
    CHECK_FLOAT(polygon_contacts[0].height_after, 1.0F);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    expect_touch(&ball.hit, corner, up, up, 2.0F);
    /* the touched triangle is kept */
    CHECK_POINT(touch_polygons[0].polygon.vertex[0], -10.0F, 0.0F, 10.0F);
    CHECK_FLOAT(ball.pos.y, 3.0F);
    CHECK_FLOAT(ball.speed.y, -2.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_sweep_needs_a_radius_and_the_objects_mesh)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    build(1, NJD_MESHSET_TRIMESH, 0);
    square_of(1, 50.0F);
    collision_mesh_update();
    touch_polygon_count = 7;
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 2.0F, 0.0F, 0.0F, -1.0F, 0.0F),
              FALSE);
    CHECK_INT(touch_polygon_count, 7);
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 2.0F, -2.0F, 0.0F, -1.0F, 0.0F),
              FALSE);
    CHECK_INT(ball.count, 99);
    /* an object with no mesh */
    CHECK_INT(sweep_at(&built[5].object, 1.0F, 1.0F, 2.0F, 2.0F, 0.0F, 0.0F,
                       0.0F),
              FALSE);
    CHECK_INT(ball.count, 99);
    /* the first object's mesh, though the second's lies first in the list */
    CHECK(collision_mesh_list->object == &built[1].object);
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 2.0F, 2.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_FLOAT(ball.hit.point.y, 0.0F);
    CHECK_INT(sweep_at(&built[1].object, 1.0F, 1.0F, 2.0F, 2.0F, 0.0F, 0.0F,
                       0.0F),
              FALSE);
    CHECK_INT(touch_polygon_count, 0);
    CHECK_INT(sweep_at(&built[1].object, 1.0F, 51.0F, 2.0F, 2.0F, 0.0F, 0.0F,
                       0.0F),
              TRUE);
    CHECK_FLOAT(ball.hit.point.y, 50.0F);
}

TEST(a_mesh_sweep_reads_only_the_near_triangles)
{
    NJS_OBJECT *object;
    struct collision_mesh *mesh;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    mesh = mesh_of(object);
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 2.0F, 2.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    /* none listed near */
    mesh->near_count = 0;
    CHECK_INT(polygon_sweep(&ball, object, 0), FALSE);
    CHECK_INT(touch_polygon_count, 0);
}

TEST(a_mesh_ball_steps_half_its_radius_and_ends_where_its_speed_does)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, -12.5F, 0.0F, 0.0F, 2.0F, 2.45F, 0.0F, 0.0F),
              FALSE);
    CHECK_INT(sweep_at(object, -12.5F, 0.0F, 0.0F, 2.0F, 2.55F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, -12.0F, 0.0F, 0.0F, 2.0F, 2.05F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, -10.6F, 0.0F, 0.0F, 2.0F, 0.5F, 0.0F, 0.0F),
              FALSE);
    CHECK_INT(sweep_at(object, -10.4F, 0.0F, 0.0F, 2.0F, 0.5F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, -12.5F, 0.0F, -12.5F, 2.0F, 2.45F, 0.0F, 2.45F),
              FALSE);
    CHECK_INT(sweep_at(object, -12.5F, 0.0F, -12.5F, 2.0F, 2.55F, 0.0F, 2.55F),
              TRUE);
    CHECK_INT(sweep_at(object, 0.0F, 5.0F, 0.0F, 2.0F, 0.0F, -3.01F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, 0.0F, 5.0F, 0.0F, 2.0F, 0.0F, -2.99F, 0.0F),
              FALSE);
    /* within the radius exactly, from either side */
    CHECK_INT(sweep_at(object, 1.0F, 3.0F, 2.0F, 3.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, 1.0F, 3.0F, 2.0F, 2.99F, 0.0F, 0.0F, 0.0F),
              FALSE);
    CHECK_INT(sweep_at(object, 1.0F, -3.0F, 2.0F, 3.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(sweep_at(object, 1.0F, -3.0F, 2.0F, 2.99F, 0.0F, 0.0F, 0.0F),
              FALSE);
}

TEST(a_mesh_sweeps_hit_is_the_nearest_and_its_points_averaged)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, -0.8F, 0.0F, 0.0F, -0.8F, 10.0F, 10.0F, -0.8F, 0.0F);
    triangle_of(0, 0.0F, 0.5F, 0.0F, 0.0F, 0.5F, 10.0F, 10.0F, 0.5F, 0.0F);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 1.0F, 2.0F, 0.0F, -1.5F, 0.0F),
              TRUE);
    CHECK_INT(ball.count, 3);
    /* the lowest after the move, wherever it lies in the list */
    {
        int i;
        int lowest = 0;

        for (i = 1; i < 3; i++) {
            if (polygon_contacts[i].height_after <
                polygon_contacts[lowest].height_after) {
                lowest = i;
            }
        }
        CHECK_INT(ball.hit_index, lowest);
        CHECK_NEAR(polygon_contacts[lowest].height_after, -1.0F, 0.0001F);
        CHECK(memcmp(&ball.hit.normal_speed,
                     &polygon_contacts[lowest].hit.normal_speed,
                     sizeof ball.hit.normal_speed) == 0);
        CHECK_INT(ball.hit.ang_z, polygon_contacts[lowest].hit.ang_z);
        CHECK_INT(ball.hit.ang_x, polygon_contacts[lowest].hit.ang_x);
    }
    CHECK_NEAR(ball.hit.point.y, -0.1F, 0.0001F);
    CHECK_NEAR(ball.hit.pos.y, 1.9F, 0.0001F);
    CHECK_NEAR(ball.hit.point.x, 1.0F, 0.0001F);
    CHECK_NEAR(ball.hit.point.z, 1.0F, 0.0001F);
    CHECK_NEAR(ball.hit.pos.x, 1.0F, 0.0001F);
    CHECK_NEAR(ball.hit.pos.z, 1.0F, 0.0001F);
}

TEST(a_mesh_slope_touches_against_its_plane)
{
    static const Float corners[][3][3] = {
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
        NJS_OBJECT *object;
        Float length;
        Float px = (t[0][0] + t[1][0] + t[2][0]) / 3.0F;
        Float py = (t[0][1] + t[1][1] + t[2][1]) / 3.0F;
        Float pz = (t[0][2] + t[1][2] + t[2][2]) / 3.0F;

        world_setup();
        object = build(0, NJD_MESHSET_3, 0);
        triangle_of(0, t[0][0], t[0][1], t[0][2], t[1][0], t[1][1], t[1][2],
                    t[2][0], t[2][1], t[2][2]);
        collision_mesh_update();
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
        CHECK_INT(sweep_at(object, px + 1.5F * front.x, py + 1.5F * front.y,
                           pz + 1.5F * front.z, 2.0F, 0.7F, -0.4F, 0.3F),
                  TRUE);
        CHECK_NEAR(polygon_contacts[0].height, 1.5F, 0.001F);
        CHECK_NEAR(polygon_contacts[0].height_after,
                   1.5F + (0.7F * front.x) - (0.4F * front.y) +
                       (0.3F * front.z),
                   0.001F);
        expect_touch(&polygon_contacts[0].hit, corner, front, front, 2.0F);
        expect_touch(&ball.hit, corner, front, front, 2.0F);
        CHECK_INT(_stack_size_, 1);
    }
}

TEST(a_one_sided_mesh_surface_puts_the_ball_on_its_front)
{
    NJS_POINT3 corner = {0.0F, 0.0F, 0.0F};
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, 1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F),
              TRUE);
    CHECK_FLOAT(polygon_contacts[0].height, -1.0F);
    CHECK_FLOAT(polygon_contacts[0].height_after, -0.5F);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    CHECK_FLOAT(polygon_contacts[0].hit.pos.y, 2.0F);
}

TEST(a_two_sided_mesh_surface_turns_to_the_ball)
{
    NJS_POINT3 corner = {0.0F, 0.0F, 0.0F};
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3 | 1, 0);
    built[0].mats[1].attrflags = NJD_FLAG_DOUBLE_SIDE;
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, 1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F),
              TRUE);
    CHECK_FLOAT(polygon_contacts[0].height, -1.0F);
    expect_touch(&polygon_contacts[0].hit, corner, up, down, 2.0F);
    CHECK_INT((Uint16)polygon_contacts[0].hit.ang_z, 0x8000);
    CHECK_INT(sweep_at(object, 1.0F, 1.0F, 1.0F, 2.0F, 0.0F, -0.5F, 0.0F),
              TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    CHECK_INT(sweep_at(object, 1.0F, 0.0F, 1.0F, 2.0F, 0.0F, -0.5F, 0.0F),
              TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
    /* the other material's flag counts for nothing */
    world_setup();
    object = build(0, NJD_MESHSET_3 | 1, 0);
    built[0].mats[0].attrflags = NJD_FLAG_DOUBLE_SIDE;
    built[0].mats[1].attrflags = ~NJD_FLAG_DOUBLE_SIDE;
    triangle_of(0, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 10.0F, 10.0F, 0.0F, 0.0F);
    collision_mesh_update();
    CHECK_INT(sweep_at(object, 1.0F, -1.0F, 1.0F, 2.0F, 0.0F, 0.5F, 0.0F),
              TRUE);
    expect_touch(&polygon_contacts[0].hit, corner, up, up, 2.0F);
}

/* the 16th touch ends the sweep, and leaves that triangle's matrix pushed */
TEST(sixteen_mesh_touches_end_the_sweep_and_leave_a_matrix_pushed)
{
    NJS_OBJECT *object;
    int i;

    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    for (i = 0; i < 20; i++) {
        Float y = -0.1F * i;

        triangle_of(0, 0.0F, y, 0.0F, 0.0F, y, 10.0F, 10.0F, y, 0.0F);
    }
    collision_mesh_update();
    debug_hidden = 0;
    CHECK_INT(sweep_at(object, 1.0F, 0.0F, 1.0F, 5.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(ball.count, 16);
    CHECK_INT(touch_polygon_count, 16);
    CHECK(strstr(printed, "20016:WARNING: TOUCH-poly buf is FULL") != NULL);
    CHECK_INT(_stack_size_, 2);
    /* each touch drawn while debugging */
    CHECK_INT(drawn_triangles, 16);
    /* fifteen don't */
    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    for (i = 0; i < 15; i++) {
        Float y = -0.1F * i;

        triangle_of(0, 0.0F, y, 0.0F, 0.0F, y, 10.0F, 10.0F, y, 0.0F);
    }
    collision_mesh_update();
    debug_hidden = 0;
    CHECK_INT(sweep_at(object, 1.0F, 0.0F, 1.0F, 5.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(ball.count, 15);
    CHECK_STR(printed, "");
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(drawn_triangles, 31);
    /* nor without the debug */
    debug_hidden = -1;
    CHECK_INT(sweep_at(object, 1.0F, 0.0F, 1.0F, 5.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_INT(drawn_triangles, 31);
}

/* while debugging, the touched triangle is drawn a unit along its front */
TEST(a_debugged_touch_draws_the_triangle_off_its_face)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_3, 0);
    triangle_of(0, 0.0F, 2.0F, 0.0F, 0.0F, 2.0F, 10.0F, 10.0F, 2.0F, 0.0F);
    collision_mesh_update();
    debug_hidden = 0;
    CHECK_INT(sweep_at(object, 1.0F, 3.0F, 1.0F, 2.0F, 0.0F, 0.0F, 0.0F),
              TRUE);
    CHECK_POINT(touch_points[0], 0.0F, 3.0F, 0.0F);
    CHECK_POINT(touch_points[1], 0.0F, 3.0F, 10.0F);
    CHECK_POINT(touch_points[2], 10.0F, 3.0F, 0.0F);
    CHECK_INT(drawn_triangles, 1);
    CHECK_INT(_stack_size_, 1);
}

/* ---- a ray cast at the world's meshes -------------------------------------------- */

static struct ray_query ray;

static Bool ray_from(Float x, Float y, Float z, Float dx, Float dy, Float dz,
                     Float length)
{
    Float scale = 1.0F / sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    memset(&ray, 0, sizeof ray);
    ray.origin.x = x;
    ray.origin.y = y;
    ray.origin.z = z;
    ray.dir.x = dx * scale;
    ray.dir.y = dy * scale;
    ray.dir.z = dz * scale;
    ray.length = length;
    ray.distance = -1.0F;
    ray.surface.found = 7;
    return polygon_cast_ray(&ray);
}

TEST(a_ray_down_meets_a_floor)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, WORLD_SOLID | WORLD_WATER);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 10.0F), TRUE);
    CHECK_FLOAT(ray.distance, 5.0F);
    CHECK_POINT(ray.hit, 1.0F, 0.0F, 2.0F);
    CHECK_INT(ray.surface.found, TRUE);
    CHECK_INT(ray.surface.flags, WORLD_SOLID | WORLD_WATER);
    CHECK_POINT(ray.surface.normal, 0.0F, 1.0F, 0.0F);
    CHECK_INT(ray.surface.ang_x, 0);
    CHECK_INT(ray.surface.ang_z, 0);
    CHECK_FLOAT(ray.length, 10.0F);
    /* the world near its origin, as far as it reaches */
    CHECK_FLOAT(listed[0], 1.0F);
    CHECK_FLOAT(listed[1], 5.0F);
    CHECK_FLOAT(listed[2], 2.0F);
    CHECK_FLOAT(listed[3], 10.0F);
    CHECK_INT(_stack_size_, 1);
    /* past its edge, nothing; and found cleared */
    CHECK_INT(ray_from(11.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 10.0F), FALSE);
    CHECK_INT(ray.surface.found, FALSE);
    CHECK_FLOAT(ray.distance, -1.0F);
    /* on a slant */
    CHECK_INT(ray_from(-3.0F, 4.0F, 0.0F, 3.0F, -4.0F, 0.0F, 10.0F), TRUE);
    CHECK_FLOAT(ray.distance, 5.0F);
    CHECK_POINT(ray.hit, 0.0F, 0.0F, 0.0F);
}

TEST(a_rays_length_reaches_its_hit_and_is_kept_from_0_01_to_400)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 5.0F), TRUE);
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 4.99F), FALSE);
    CHECK_FLOAT(ray.length, 4.99F);
    /* too short or too long: 400 */
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 0.0F), TRUE);
    CHECK_FLOAT(ray.length, 400.0F);
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 0.0099F), TRUE);
    CHECK_FLOAT(ray.length, 400.0F);
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 0.01F), FALSE);
    CHECK_FLOAT(ray.length, 0.01F);
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 400.0F), TRUE);
    CHECK_FLOAT(ray.length, 400.0F);
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 400.5F), TRUE);
    CHECK_FLOAT(ray.length, 400.0F);
    CHECK_FLOAT(listed[3], 400.0F);
    /* a floor 400 down is met, 400.1 down isn't */
    CHECK_INT(ray_from(1.0F, 400.0F, 2.0F, 0.0F, -1.0F, 0.0F, 1000.0F), TRUE);
    CHECK_INT(ray_from(1.0F, 400.1F, 2.0F, 0.0F, -1.0F, 0.0F, 1000.0F), FALSE);
}

TEST(a_ray_meets_only_a_one_sided_surfaces_front)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(ray_from(1.0F, -5.0F, 2.0F, 0.0F, 1.0F, 0.0F, 10.0F), FALSE);
    /* along it, or nearly so, nothing */
    CHECK_INT(ray_from(-20.0F, 0.1F, 2.0F, 1.0F, 0.0F, 0.0F, 100.0F), FALSE);
    CHECK_INT(ray_from(-15.0F, 0.1F, 0.0F, 1.0F, -0.0099F, 0.0F, 100.0F),
              FALSE);
    CHECK_INT(ray_from(-15.0F, 0.1F, 0.0F, 1.0F, -0.0101F, 0.0F, 100.0F),
              TRUE);
    CHECK_NEAR(ray.hit.x, -15.0F + (0.1F / 0.0101F), 0.01F);
}

TEST(a_ray_meets_a_two_sided_surface_from_behind)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH | 1, 3);
    built[0].mats[1].attrflags = NJD_FLAG_DOUBLE_SIDE;
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_INT(ray_from(1.0F, -5.0F, 2.0F, 0.0F, 1.0F, 0.0F, 10.0F), TRUE);
    CHECK_FLOAT(ray.distance, 5.0F);
    CHECK_POINT(ray.hit, 1.0F, 0.0F, 2.0F);
    /* its normal still its front's */
    CHECK_POINT(ray.surface.normal, 0.0F, 1.0F, 0.0F);
    CHECK_INT(ray.surface.flags, 3);
    /* from above too */
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 10.0F), TRUE);
    /* but not along it */
    CHECK_INT(ray_from(-15.0F, 0.1F, 0.0F, 1.0F, -0.0099F, 0.0F, 100.0F),
              FALSE);
    CHECK_INT(ray_from(-15.0F, -0.1F, 0.0F, 1.0F, 0.0099F, 0.0F, 100.0F),
              FALSE);
    CHECK_INT(ray_from(-15.0F, -0.1F, 0.0F, 1.0F, 0.0101F, 0.0F, 100.0F),
              TRUE);
}

TEST(a_ray_takes_the_nearest_meeting_in_any_order)
{
    static const Float levels[][3] = {
        {0.0F, 2.0F, -3.0F}, {2.0F, -3.0F, 0.0F}, {-3.0F, 0.0F, 2.0F}};
    int order;

    for (order = 0; order < 3; order++) {
        int i;

        world_setup();
        for (i = 0; i < 3; i++) {
            build(i, NJD_MESHSET_TRIMESH, 0x10 << i);
            square_of(i, levels[order][i]);
        }
        collision_mesh_update();
        CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 20.0F), TRUE);
        CHECK_FLOAT(ray.distance, 3.0F);
        CHECK_POINT(ray.hit, 1.0F, 2.0F, 2.0F);
        for (i = 0; i < 3; i++) {
            if (levels[order][i] == 2.0F) {
                CHECK_INT(ray.surface.flags, 0x10 << i);
            }
        }
        /* one object's mesh, two levels */
        world_setup();
        build(0, NJD_MESHSET_TRIMESH, 0);
        for (i = 0; i < 3; i++) {
            square_of(0, levels[order][i]);
        }
        collision_mesh_update();
        CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 20.0F), TRUE);
        CHECK_FLOAT(ray.distance, 3.0F);
    }
}

TEST(a_ray_reads_only_the_meshes_of_the_listed_objects)
{
    world_setup();
    build(0, NJD_MESHSET_TRIMESH, 1);
    square_of(0, 0.0F);
    build(1, NJD_MESHSET_TRIMESH, 2);
    square_of(1, 2.0F);
    collision_mesh_update();
    world_count = 1;
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 20.0F), TRUE);
    CHECK_INT(ray.surface.flags, 1);
    /* an object listed without a mesh is passed over */
    world_objects[0].object = &built[6].object;
    world_count = 2;
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 20.0F), TRUE);
    CHECK_INT(ray.surface.flags, 2);
    world_count = 1;
    CHECK_INT(ray_from(1.0F, 5.0F, 2.0F, 0.0F, -1.0F, 0.0F, 20.0F), FALSE);
}

TEST(a_ray_meets_a_slope_where_it_crosses_its_plane)
{
    static const Float corners[][3][3] = {
        {{-10.0F, -5.0F, -10.0F}, {-10.0F, -5.0F, 10.0F}, {10.0F, 5.0F, -10.0F}},
        {{-10.0F, -8.0F, -10.0F}, {-10.0F, 2.0F, 10.0F}, {10.0F, 3.0F, -10.0F}},
        {{-1.0F, -10.0F, -10.0F}, {-1.0F, 10.0F, -10.0F}, {1.0F, -10.0F, 10.0F}},
    };
    static const Float dirs[][3] = {
        {0.0F, -1.0F, 0.0F}, {0.3F, -1.0F, 0.2F}, {-1.0F, -0.2F, 0.1F}};
    int c;

    for (c = 0; c < 3; c++) {
        const Float(*t)[3] = corners[c];
        NJS_VECTOR front;
        Float length;
        Float px = (t[0][0] + t[1][0] + t[2][0]) / 3.0F;
        Float py = (t[0][1] + t[1][1] + t[2][1]) / 3.0F;
        Float pz = (t[0][2] + t[1][2] + t[2][2]) / 3.0F;
        NJS_POINT3 origin;
        NJS_VECTOR dir;
        Float along;

        world_setup();
        build(0, NJD_MESHSET_3, 0);
        triangle_of(0, t[0][0], t[0][1], t[0][2], t[1][0], t[1][1], t[1][2],
                    t[2][0], t[2][1], t[2][2]);
        collision_mesh_update();
        polygon_normal((const char *)t[0], (const char *)t[1],
                       (const char *)t[2], &front);
        length = sqrtf((front.x * front.x) + (front.y * front.y) +
                       (front.z * front.z));
        front.x /= length;
        front.y /= length;
        front.z /= length;
        length = sqrtf((dirs[c][0] * dirs[c][0]) + (dirs[c][1] * dirs[c][1]) +
                       (dirs[c][2] * dirs[c][2]));
        dir.x = dirs[c][0] / length;
        dir.y = dirs[c][1] / length;
        dir.z = dirs[c][2] / length;
        /* 4 back along the ray from the centroid */
        origin.x = px - (4.0F * dir.x);
        origin.y = py - (4.0F * dir.y);
        origin.z = pz - (4.0F * dir.z);
        along = (dir.x * front.x) + (dir.y * front.y) + (dir.z * front.z);
        CHECK(along < -0.01F);
        CHECK_INT(ray_from(origin.x, origin.y, origin.z, dir.x, dir.y, dir.z,
                           50.0F),
                  TRUE);
        CHECK_NEAR(ray.distance, 4.0F, 0.001F);
        CHECK_POINT(ray.hit, px, py, pz);
        CHECK_POINT(ray.surface.normal, front.x, front.y, front.z);
        CHECK_INT((Uint16)ray.surface.ang_x,
                  (Uint16)(Angle)(asinf(front.z) * ANGLE_PER_RADIAN));
        CHECK_INT((Uint16)ray.surface.ang_z,
                  (Uint16)-(Angle)(atan2f(front.x, front.y) *
                                   ANGLE_PER_RADIAN));
        CHECK_INT(_stack_size_, 1);
        /* the other way along the same line, from past it: its back */
        CHECK_INT(ray_from(px + (4.0F * dir.x), py + (4.0F * dir.y),
                           pz + (4.0F * dir.z), -dir.x, -dir.y, -dir.z, 50.0F),
                  FALSE);
        /* turned away: nothing behind the origin */
        CHECK_INT(ray_from(origin.x, origin.y, origin.z, -dir.x, -dir.y,
                           -dir.z, 50.0F),
                  FALSE);
    }
}

/* ---- a segment cast at the world's meshes ------------------------------------------ */

void vector_cross(NJS_VECTOR *first, NJS_VECTOR *second, NJS_VECTOR *out)
{
    out->x = (first->y * second->z) - (first->z * second->y);
    out->y = (first->z * second->x) - (first->x * second->z);
    out->z = (first->x * second->y) - (first->y * second->x);
}

/* the vector it was given, and angles that name it */
static NJS_VECTOR aimed;

void vector_aim_y(NJS_VECTOR *vector, Angle *ang_x, Angle *ang_z)
{
    aimed = *vector;
    *ang_x = (Angle)(vector->x + 0x100);
    *ang_z = (Angle)(vector->z + 0x200);
}

static struct segment_query segment;

static void segment_from(Float x, Float y, Float z, Float dx, Float dy,
                         Float dz)
{
    memset(&segment, 0, sizeof segment);
    segment.pos.x = x;
    segment.pos.y = y;
    segment.pos.z = z;
    segment.dir.x = dx;
    segment.dir.y = dy;
    segment.dir.z = dz;
    segment.flags = 0x77;
    segment.distance = 9.0F;
    memset(listed, 0, sizeof listed);
}

static NJS_OBJECT *cast(Float x, Float y, Float z, Float dx, Float dy, Float dz)
{
    segment_from(x, y, z, dx, dy, dz);
    return polygon_cast_segment(&segment, NULL);
}

TEST(a_segment_down_crosses_a_floor)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, WORLD_SOLID);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
    CHECK_POINT(segment.hit, 1.0F, 0.0F, 2.0F);
    CHECK_FLOAT(segment.distance, 0.5F);
    /* the normal as long as twice the triangle */
    CHECK_POINT(segment.normal, 0.0F, 400.0F, 0.0F);
    CHECK_POINT(aimed, 0.0F, 400.0F, 0.0F);
    CHECK_INT(segment.ang_x, 0x100);
    CHECK_INT(segment.ang_z, 0x200);
    CHECK_INT(segment.flags, WORLD_SOLID);
    /* the world near its start, within 5 */
    CHECK_FLOAT(listed[0], 1.0F);
    CHECK_FLOAT(listed[1], 5.0F);
    CHECK_FLOAT(listed[2], 2.0F);
    CHECK_FLOAT(listed[3], 5.0F);
    /* a slant */
    CHECK_PTR(cast(-3.0F, 4.0F, 1.0F, 6.0F, -8.0F, 0.0F), object);
    CHECK_POINT(segment.hit, 0.0F, 0.0F, 1.0F);
    CHECK_FLOAT(segment.distance, 0.5F);
}

TEST(a_segment_crosses_from_its_start_to_its_end_only)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -4.99F, 0.0F), NULL);
    CHECK_FLOAT(segment.distance, 9.0F);
    CHECK_INT(segment.flags, 0x77);
    /* ending on it */
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -5.0F, 0.0F), object);
    CHECK_FLOAT(segment.distance, 1.0F);
    /* starting on it, or under it */
    CHECK_PTR(cast(1.0F, 0.0F, 2.0F, 0.0F, -5.0F, 0.0F), NULL);
    CHECK_PTR(cast(1.0F, -1.0F, 2.0F, 0.0F, -5.0F, 0.0F), NULL);
    /* from behind, up through it */
    CHECK_PTR(cast(1.0F, -5.0F, 2.0F, 0.0F, 10.0F, 0.0F), NULL);
    /* along it */
    CHECK_PTR(cast(-15.0F, 1.0F, 2.0F, 30.0F, 0.0F, 0.0F), NULL);
    /* backward, away from it */
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, 10.0F, 0.0F), NULL);
}

/* the crossing must lie strictly inside a triangle: on its edge it misses.
 * so a segment down the seam between a strip's two triangles crosses
 * neither */
TEST(a_segment_down_an_edge_or_the_seam_of_a_strip_crosses_nothing)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK_PTR(cast(-10.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    CHECK_PTR(cast(-9.99F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
    CHECK_PTR(cast(10.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    CHECK_PTR(cast(2.0F, 5.0F, -10.0F, 0.0F, -10.0F, 0.0F), NULL);
    CHECK_PTR(cast(2.0F, 5.0F, 10.0F, 0.0F, -10.0F, 0.0F), NULL);
    /* the seam from (-10, 10) to (10, -10) */
    CHECK_PTR(cast(3.0F, 5.0F, -3.0F, 0.0F, -10.0F, 0.0F), NULL);
    CHECK_PTR(cast(3.0F, 5.0F, -2.99F, 0.0F, -10.0F, 0.0F), object);
    CHECK_PTR(cast(3.0F, 5.0F, -3.01F, 0.0F, -10.0F, 0.0F), object);
}

TEST(a_segment_takes_the_nearest_crossing_of_a_mesh)
{
    static const Float levels[][3] = {
        {0.0F, 2.0F, -3.0F}, {2.0F, -3.0F, 0.0F}, {-3.0F, 0.0F, 2.0F}};
    int order;

    for (order = 0; order < 3; order++) {
        NJS_OBJECT *object;
        int i;

        world_setup();
        object = build(0, NJD_MESHSET_TRIMESH, 0);
        for (i = 0; i < 3; i++) {
            square_of(0, levels[order][i]);
        }
        collision_mesh_update();
        CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
        CHECK_POINT(segment.hit, 1.0F, 2.0F, 2.0F);
        CHECK_FLOAT(segment.distance, 0.3F);
    }
}

/* the first object listed that the segment crosses, not the nearest */
TEST(a_segment_takes_the_first_listed_object_it_crosses)
{
    NJS_OBJECT *low;
    NJS_OBJECT *high;

    world_setup();
    low = build(0, NJD_MESHSET_TRIMESH, 1);
    square_of(0, 0.0F);
    high = build(1, NJD_MESHSET_TRIMESH, 2);
    square_of(1, 2.0F);
    collision_mesh_update();
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), low);
    CHECK_FLOAT(segment.hit.y, 0.0F);
    CHECK_INT(segment.flags, 1);
    /* past the end of the first, the second */
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -4.0F, 0.0F), high);
    CHECK_INT(segment.flags, 2);
    /* empty entries are passed over, and an empty world crosses nothing */
    world_objects[0].object = NULL;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), high);
    world_count = 0;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    CHECK_FLOAT(listed[3], 5.0F);
}

TEST(a_segments_first_object_is_tried_first_with_the_querys_flags)
{
    NJS_OBJECT *low;
    NJS_OBJECT *high;

    world_setup();
    low = build(0, NJD_MESHSET_TRIMESH, 1);
    square_of(0, 0.0F);
    high = build(1, NJD_MESHSET_TRIMESH, 2);
    square_of(1, 2.0F);
    collision_mesh_update();
    segment_from(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F);
    CHECK_PTR(polygon_cast_segment(&segment, high), high);
    CHECK_INT(segment.flags, 0x77);
    CHECK_FLOAT(segment.hit.y, 2.0F);
    /* found without listing the world */
    CHECK_FLOAT(listed[3], 0.0F);
    /* missed, it's skipped among the rest */
    segment_from(1.0F, 5.0F, 2.0F, 0.0F, -4.0F, 0.0F);
    CHECK_PTR(polygon_cast_segment(&segment, low), high);
    CHECK_INT(segment.flags, 2);
    CHECK_FLOAT(listed[3], 5.0F);
    segment_from(1.0F, 1.0F, 2.0F, 0.0F, -4.0F, 0.0F);
    CHECK_PTR(polygon_cast_segment(&segment, high), low);
    segment_from(1.0F, 1.0F, 2.0F, 0.0F, -4.0F, 0.0F);
    CHECK_PTR(polygon_cast_segment(&segment, low), low);
    CHECK_FLOAT(listed[3], 0.0F);
    /* a first that crosses nothing, and nothing else crossed */
    segment_from(1.0F, 30.0F, 2.0F, 0.0F, -4.0F, 0.0F);
    CHECK_PTR(polygon_cast_segment(&segment, low), NULL);
}

/* an object with an owner is tried only when its model's reach, by its
 * largest scale, and the segment's run across x and z come within 1 of the
 * start */
TEST(an_owned_object_is_tried_only_within_its_models_reach)
{
    static struct task owner;
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    world_objects[0].owner = &owner;
    built[0].model.r = 10.0F;
    object->scl[0] = 1.0F;
    object->scl[1] = 2.0F;
    object->scl[2] = 1.5F;
    /* 20 by the scale of 2, then 3 across from 0, 4 down: 24 */
    object->pos[0] = 25.0F - 1.0F;
    object->pos[2] = 2.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 3.0F, -10.0F, 0.0F), object);
    object->pos[0] = 25.01F - 1.0F + 1.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 3.0F, -10.0F, 0.0F), NULL);
    /* along z, each scale */
    object->pos[0] = 1.0F;
    object->pos[2] = 2.0F + 22.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    object->pos[2] = 2.0F + 21.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
    object->scl[1] = 1.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    object->pos[2] = 2.0F + 16.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
    object->scl[2] = 1.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), NULL);
    object->scl[0] = 1.5F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
    /* the land's entries, without an owner, are tried wherever they lie */
    world_objects[0].owner = NULL;
    object->pos[2] = 500.0F;
    CHECK_PTR(cast(1.0F, 5.0F, 2.0F, 0.0F, -10.0F, 0.0F), object);
}

/* ---- the pools, and the heights near a point ----------------------------------------- */

TEST(linking_the_pools_hands_both_whole_to_the_engine)
{
    NJS_OBJECT *object;

    world_setup();
    object = build(0, NJD_MESHSET_TRIMESH, 0);
    square_of(0, 0.0F);
    collision_mesh_update();
    CHECK(collision_mesh_list != NULL);
    free_polygons = NULL;
    free_meshes = NULL;
    collision_mesh_link_pools();
    CHECK_PTR(free_polygons, &polygon_pool[0]);
    CHECK_PTR(polygon_pool[0].next, &polygon_pool[1]);
    CHECK_PTR(polygon_pool[MESH_POLYGONS - 2].next,
              &polygon_pool[MESH_POLYGONS - 1]);
    CHECK_PTR(polygon_pool[MESH_POLYGONS - 1].next, NULL);
    /* every mesh freed, the list emptied; the freed meshes keep their
     * objects */
    CHECK_PTR(free_meshes, &mesh_pool[0]);
    CHECK_PTR(mesh_pool[MESHES - 1].next, NULL);
    CHECK_PTR(collision_mesh_list, NULL);
    CHECK_PTR(mesh_pool[0].object, object);
}

/* nothing calls it in the game, and nothing points its cursor at the pool:
 * here the cursor is set by hand */
TEST(seeking_a_free_polygon_passes_those_with_a_radius)
{
    int i;

    memset(polygon_pool, 0, sizeof polygon_pool);
    for (i = 0; i < 3; i++) {
        polygon_pool[i].radius = 1.0F;
    }
    polygon_cursor = &polygon_pool[0];
    polygon_cursor_index = 0;
    polygon_pool_seek_free();
    CHECK_PTR(polygon_cursor, &polygon_pool[3]);
    CHECK_INT(polygon_cursor_index, 3);
    /* already free, it stays */
    polygon_pool_seek_free();
    CHECK_PTR(polygon_cursor, &polygon_pool[3]);
    /* a negative radius is taken too */
    polygon_pool[3].radius = -1.0F;
    polygon_pool_seek_free();
    CHECK_INT(polygon_cursor_index, 4);
    /* none free to the end: no cursor */
    for (i = 0; i < MESH_POLYGONS; i++) {
        polygon_pool[i].radius = 1.0F;
    }
    polygon_cursor = &polygon_pool[MESH_POLYGONS - 2];
    polygon_cursor_index = MESH_POLYGONS - 2;
    polygon_pool_seek_free();
    CHECK_PTR(polygon_cursor, NULL);
    CHECK_INT(polygon_cursor_index, MESH_POLYGONS);
    /* the last one free */
    polygon_pool[MESH_POLYGONS - 1].radius = 0.0F;
    polygon_cursor = &polygon_pool[MESH_POLYGONS - 2];
    polygon_cursor_index = MESH_POLYGONS - 2;
    polygon_pool_seek_free();
    CHECK_PTR(polygon_cursor, &polygon_pool[MESH_POLYGONS - 1]);
    CHECK_INT(polygon_cursor_index, MESH_POLYGONS - 1);
}

/* the ports' find_model_heights_near finds no floor, as the game's finds
 * none past WORLD_HUGE's reach: the query comes back with nothing found */
TEST(the_heights_near_a_point_are_never_found)
{
    struct height_query query;

    world_setup();
    build(0, NJD_MESHSET_TRIMESH, WORLD_SOLID);
    square_of(0, 0.0F);
    collision_mesh_update();
    memset(&query, 0, sizeof query);
    query.pos.x = 1.0F;
    query.pos.y = 3.0F;
    query.pos.z = 2.0F;
    query.below.found = TRUE;
    query.above.found = TRUE;
    CHECK_INT(polygon_find_near_heights(&query, 30.0F), FALSE);
    CHECK_INT(query.below.found, FALSE);
    CHECK_INT(query.above.found, FALSE);
    CHECK_FLOAT(listed[0], 1.0F);
    CHECK_FLOAT(listed[1], 3.0F);
    CHECK_FLOAT(listed[2], 2.0F);
    CHECK_FLOAT(listed[3], 30.0F);
    /* with no world either */
    world_count = 0;
    CHECK_INT(polygon_find_near_heights(&query, 30.0F), FALSE);
}
