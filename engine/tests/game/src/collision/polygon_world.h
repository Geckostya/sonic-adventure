/* the stand-ins and the model builders of src/collision/polygon.c's tests
 * of the world's meshes, which include it after polygon.c: the native
 * port's pools and buckets, the world's list, and objects whose models a
 * test builds a triangle at a time */
#ifndef POLYGON_WORLD_H
#define POLYGON_WORLD_H

#include <math.h>
#include <string.h>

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

#endif
