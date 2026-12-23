/* the crowds of Station Square, the past and Mystic Ruins: the people who
 * stand, their talks and knocks, and, but for Mystic Ruins, which defines
 * CROWD_PATHS, a walker's route, list, lanes, turns and stops. the test
 * includes its crowd's source, then defines what tells the crowds
 * apart, then includes this */
#ifndef TESTS_GAME_ADV00_CROWD_CASES_H
#define TESTS_GAME_ADV00_CROWD_CASES_H

#include <math.h>
#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define PI 3.14159265358979F
#define NODES 128
#define BLOCKS 512

/* a task with its work, and the collision record it may be given */
static struct node {
    struct task task; /* first, so that a task gives its node */
    union {
        struct task_work work;
        struct walker_work walker;
    } body;
    struct collision_work collision;
    struct collision_shape shapes[2];
    Bool alive;
    int level;
} nodes[NODES];
static int made, tasks_left; /* tasks_left: how many more may be made */

static void *blocks[BLOCKS];
static int live, allocations_left;

static char fight_log[4096];
static NJS_MATRIX stack[16];
static struct player hero_player;
static NJS_POINT3 hero;
static Bool event_on, editing, in_view, second_picture;
static Uint16 stage;
static int character, read_result, points_read;
static int next_rand;
static int registered, picked_row, texts;
static Bool row_has_lines;
static Uint8 *shown;
static NJS_POINT3 look;
static NJS_TEXLIST *texture;

static struct drawing {
    int count;
    char kind; /* m a motion, l a blend, t the plain model */
    NJS_POINT3 at;
    NJS_MOTION *motion, *into;
    Float frame, last, ratio;
    int palette;
} drawing;
static int palette;

static void say(const char *format, ...)
{
    size_t used = strlen(fight_log);
    va_list list;

    va_start(list, format);
    vsnprintf(fight_log + used, sizeof fight_log - used, format, list);
    va_end(list);
}

#define CHECK_LOG(text)                                                        \
    do {                                                                       \
        CHECK_STR(fight_log, (text));                                          \
        fight_log[0] = 0;                                                      \
    } while (0)

/* ---- the fakes -------------------------------------------------------------
 */

int rand(void)
{
    return next_rand;
}

void *heap_alloc(int size)
{
    int i;

    if (allocations_left == 0) {
        return NULL;
    }
    allocations_left--;
    for (i = 0; blocks[i] != NULL; i++) {
        CHECK(i < BLOCKS - 1);
    }
    blocks[i] = malloc((size_t)size);
    memset(blocks[i], 0xcc, (size_t)size);
    live++;
    return blocks[i];
}

void *heap_calloc(int count, int size)
{
    void *block = heap_alloc(count * size);

    if (block != NULL) {
        memset(block, 0, (size_t)(count * size));
    }
    return block;
}

/* a block freed twice, or never given, fails */
void heap_free(void *mem)
{
    int i;

    if (mem == NULL) {
        return;
    }
    for (i = 0; i < BLOCKS && blocks[i] != mem; i++) {
    }
    CHECK(i < BLOCKS);
    blocks[i] = NULL;
    free(mem);
    live--;
}

static struct task *node_create(struct task *parent, int level,
                                void (*step)(struct task *task))
{
    struct node *node = &nodes[made];

    if (tasks_left == 0) {
        return NULL;
    }
    tasks_left--;
    CHECK(made < NODES);
    made++;
    node->task.work = &node->body.work;
    node->task.parent = parent;
    node->task.step = step;
    node->level = level;
    node->alive = TRUE;
    return &node->task;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, 0);
    return node_create(NULL, level, step);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_INT(flags, TASK_WORK);
    return node_create(parent, -1, step);
}

/* as system/task.c's: the destructor, the children, then the record */
void task_destroy(struct task *task)
{
    struct node *node = (struct node *)task;
    int i;

    CHECK(node->alive);
    if (task->destructor != NULL) {
        task->destructor(task);
    }
    node->alive = FALSE;
    for (i = 0; i < made; i++) {
        if (nodes[i].alive && nodes[i].task.parent == task) {
            task_destroy(&nodes[i].task);
        }
    }
    heap_free(task->extra);
}

void task_destroy_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (nodes[i].alive && nodes[i].task.parent == task) {
            task_destroy(&nodes[i].task);
        }
    }
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (nodes[i].alive && nodes[i].task.parent == task) {
            nodes[i].task.step(&nodes[i].task);
        }
    }
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    struct node *node = (struct node *)task;

    (void)unused;
    CHECK(count <= 2);
    memcpy(node->shapes, shapes, count * sizeof *shapes);
    node->collision.kind = kind;
    node->collision.count = count;
    node->collision.flags = 0;
    node->collision.shapes = node->shapes;
    WALKER(task)->collision = &node->collision;
}

void collision_free(struct task_work *work)
{
    struct walker_work *walker = (struct walker_work *)work;

    CHECK(walker->collision != NULL);
    walker->collision = NULL;
    say("uncollide;");
}

void collision_register(struct task_work *work)
{
    CHECK(((struct walker_work *)work)->collision != NULL);
    registered++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_player;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    *pos = hero;
    return TRUE;
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = to->x - from->x, z = to->z - from->z;

    return (x * x) + (z * z);
}

Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)lroundf(atan2f(y, x) * (32768.0F / PI));
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return stage;
}

Bool event_in_control(void)
{
    return event_on;
}

Bool placement_editing(struct task *task)
{
    (void)task;
    return editing;
}

int present_drawing(const struct task *task)
{
    (void)task;
    return second_picture;
}

#ifndef CROWD_PATHS
/* the route's file: points 10 apart along -x, the path 25 wide from z 0 */
static struct walk_point road[12];

static void lay_road(struct walk_point *points, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        points[i].along = i * 10;
        points[i].right.x = points[i].left.x = (Float)(-10 * i);
        points[i].right.y = 0.0F;
        points[i].left.y = 25.0F;
    }
}
#endif

int loader_read_file(char *name, void *dest)
{
    say("read %s;", name != NULL ? name : "none");
    if (dest != &field_messages && read_result != -1) {
        lay_road(dest, ROAD_POINTS);
        points_read++;
    }
    return read_result;
}

void script_set_lines_table(struct script_row *table)
{
    say(table != NULL ? "lines;" : "no lines;");
}

void script_set_table(struct script_row *table)
{
    CHECK_PTR(table, SCRIPT_TABLE);
    say("table;");
}

Bool script_pick_lines(int row, struct script_lines *lines)
{
    CHECK(lines != NULL);
    picked_row = row;
    return row_has_lines;
}

void script_show_lines(struct script_lines *lines)
{
    CHECK(lines != NULL);
    say("show;");
}

void message_set_shown(Uint8 *to)
{
    shown = to;
    *to = 1;
}

Bool talk_add(void *id, NJS_POINT3 *pos, Angle *ang, Bool *active, Float radius,
              Sint32 flags)
{
    struct walker_work *work = WALKER((struct task *)id);

    CHECK_PTR(pos, &work->pos);
    CHECK_PTR(ang, &work->ang_y);
    CHECK_PTR(active, &work->talking);
    CHECK_FLOAT(
        radius,
        ((struct walker *)((struct task *)id)->extra)->kind->shape.radius +
            20.0F);
    CHECK_INT(flags, TALK_LEVEL);
    return TRUE;
}

void talk_end(void)
{
    say("talk ends;");
}

void talk_remove(void *id)
{
    CHECK(id != NULL);
}

void player_set_look_point(Uint8 player, NJS_POINT3 *pos)
{
    CHECK_INT(player, 0);
    look = *pos;
    say("look;");
}

void player_clear_look(Uint8 player)
{
    CHECK_INT(player, 0);
    say("look away;");
}

void PEOPLE_PLACE(void)
{
    say("place;");
}

void PEOPLE_REMOVE(void)
{
    say("remove;");
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    (void)s;
    texts++;
}

void njPrint(Int loc, const char *format, ...)
{
    va_list list;

    CHECK_INT(loc, EDITOR_LABEL(EDITOR_ROW_SCL_Z));
    va_start(list, format);
    vsnprintf(fight_log, sizeof fight_log, format, list);
    va_end(list);
    texts++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture = list;
    return 0;
}

void draw_set_palette(int to)
{
    palette = to;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 15.0F);
    return in_view;
}

void SHADOW_DRAW(Float radius)
{
    CHECK_FLOAT(radius, WAIST);
    say("shadow;");
}

static void see(char kind)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    drawing.count++;
    drawing.kind = kind;
    drawing.palette = palette;
    njCalcPoint(NULL, &origin, &drawing.at);
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    see('t');
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, walker_models[0].object);
    see('m');
    drawing.motion = motion;
    drawing.frame = frame;
}

void draw_motion_link(NJS_OBJECT *object, NJS_MOTION_LINK *link, Float ratio)
{
    CHECK_PTR(object, walker_models[0].object);
    CHECK_FLOAT(link->frame[1], 0.0F);
    see('l');
    drawing.motion = link->motion[0];
    drawing.into = link->motion[1];
    drawing.last = link->frame[0];
    drawing.ratio = ratio;
}

/* ---- the setting
 * --------------------------------------------------------------- */

static void begin(void)
{
    memset(nodes, 0, sizeof nodes);
    memset(blocks, 0, sizeof blocks);
    memset(&hero_player, 0, sizeof hero_player);
    memset(&drawing, 0, sizeof drawing);
    njInitMatrix(stack, 16, 0);
    made = live = points_read = registered = texts = 0;
    tasks_left = allocations_left = 10000;
    fight_log[0] = 0;
    hero_player.consts.radius = 5.0F;
    hero.x = hero.y = 0.0F;
    hero.z = 300.0F; /* seen, and out of the walkers' way */
    event_on = editing = second_picture = FALSE;
    in_view = row_has_lines = TRUE;
    stage = 0;
    character = CHARACTER_SONIC;
    read_result = 0;
    next_rand = 0;
    palette = 0;
    frame_step = 0;
    edit_mode = 0;
    event_flags[FLAG_CROWD_IN_EVENT] = 0;
    field_messages.people = 30;
    STAND_MOTION->nbFrame = 11;
    TALK_MOTION->nbFrame = 11;
    WALK_MOTION->nbFrame = (Uint32)((20.0F * WALK_RATE) + 1.0F);
    KNOCK_MOTION->nbFrame = (Uint32)((20.0F * WALK_RATE) + 1.0F);
}

static struct task *route_task;

#define ROUTE ((struct walk_route *)route_task->extra)
#define WALKER_OF(task) ((struct walker *)(task)->extra)
#define PLACE(task) (WALKER_OF(task)->place)

#ifndef CROWD_PATHS
/* a route of 12 points, 110 long, with no walkers yet */
static void begin_route(void)
{
    begin();
    route_task = node_create(NULL, 3, route_step);
    route_task->extra = heap_calloc(1, sizeof(struct walk_route));
    lay_road(road, 12);
    ROUTE->points = road;
    ROUTE->count = 12;
}

static struct task *walker_at(int along, int lane, int way)
{
    struct walker_start start;
    struct task *task;

    start.along = (Sint16)along;
    start.model = 0;
    start.lane = (Sint8)lane;
    start.row = 30;
    start.way = (Sint8)way;
    task = task_create_child(TASK_WORK, walker_step, route_task);
    route_insert(ROUTE, walker_create(task, road, 12, &start));
    ROUTE->walkers++;
    WALKER(task)->ang_y = way == 1 ? 0 : 0x8000;
    return task;
}
#endif

/* one of the set's people, 100 from player 0 */
static struct task *person_at(Float model, Float row)
{
    struct task *task;

    task = node_create(NULL, 4, crowd_person_init);
    WALKER(task)->pos.z = 200.0F;
    WALKER(task)->model = (Sint32)model;
    WALKER(task)->row = row;
    crowd_person_init(task);
    return task;
}

static void step(struct task *task)
{
    drawing.count = 0;
    task->step(task);
}

#ifndef CROWD_PATHS
static int route_length(void)
{
    struct walker_place *place, *before = NULL;
    int count = 0;

    for (place = ROUTE->first; place != NULL; place = place->next) {
        CHECK_PTR(place->prev, before);
        if (before != NULL) {
            CHECK(before->along <= place->along);
        }
        before = place;
        count++;
    }
    CHECK_PTR(ROUTE->last, before);
    return count;
}
#endif

/* ---- the crowd over the acts
 * ------------------------------------------------------ */

TEST(without_room_the_crowd_does_not_run)
{
    begin();
    tasks_left = 0;
    MESSAGES_LOAD();
    CHECK_INT(made, 0);
    CHECK_INT(live, 0);
    begin();
    allocations_left = 0;
    MESSAGES_LOAD();
    CHECK(!nodes[0].alive);
    CHECK_INT(live, 0);
    CHECK(strstr(fight_log, "place;") == NULL);
}

TEST(a_route_that_cannot_start_frees_what_it_took)
{
    begin();
    read_result = -1;
    CHECK_PTR(crowd_route_create(ROUTE_ACT), NULL);
    CHECK_INT(live, 0);
    CHECK(!nodes[0].alive);
    begin();
    tasks_left = 0;
    CHECK_PTR(crowd_route_create(ROUTE_ACT), NULL);
    CHECK_INT(live, 0);
    begin();
    allocations_left = 0;
    CHECK_PTR(crowd_route_create(ROUTE_ACT), NULL);
    CHECK_INT(made, 0);
    CHECK_INT(live, 0);
    CHECK_LOG("");
}

/* ---- the route's list
 * --------------------------------------------------------------- */

#ifndef CROWD_PATHS
TEST(a_walker_that_cannot_start_leaves_the_route)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin_route();
        if (i < 3) {
            allocations_left = i; /* its place, its record and its lines */
        } else {
            row_has_lines = FALSE;
        }
        route_add_walker(route_task, 50, 0);
        CHECK_PTR(ROUTE->first, NULL);
        CHECK_INT(ROUTE->walkers, 0);
        CHECK(!nodes[1].alive);
        CHECK_INT(live, 1); /* the route's record */
    }
    begin_route();
    tasks_left = 0;
    route_add_walker(route_task, 50, 0);
    CHECK_INT(made, 1);
    CHECK_INT(live, 1);
}

TEST(places_keep_the_order_of_along)
{
    static const Float alongs[5] = {30.0F, 10.0F, 50.0F, 40.0F, 30.0F};
    struct walker_place places[5];
    struct walk_route route;
    struct walker_place *order[5];
    int i;

    begin();
    memset(&route, 0, sizeof route);
    memset(places, 0, sizeof places);
    for (i = 0; i < 5; i++) {
        places[i].along = alongs[i];
        route_insert(&route, &places[i]);
    }
    /* of two at one place, the later goes behind */
    order[0] = &places[1];
    order[1] = &places[0];
    order[2] = &places[4];
    order[3] = &places[3];
    order[4] = &places[2];
    for (i = 0; i < 5; i++) {
        CHECK_PTR(order[i]->prev, i > 0 ? order[i - 1] : NULL);
        CHECK_PTR(order[i]->next, i < 4 ? order[i + 1] : NULL);
    }
    CHECK_PTR(route.first, order[0]);
    CHECK_PTR(route.last, order[4]);
}

TEST(passing_a_neighbor_swaps_the_two)
{
    struct walker_place places[3];
    struct walk_route route;
    int i;

    begin();
    memset(&route, 0, sizeof route);
    memset(places, 0, sizeof places);
    for (i = 0; i < 3; i++) {
        places[i].along = (Float)(10 * i);
        route_insert(&route, &places[i]);
    }
    route_sort(&route, &places[1]); /* in order, it stays */
    CHECK_PTR(route.first->next, &places[1]);
    places[0].along = 15.0F;
    route_sort(&route, &places[0]);
    CHECK_PTR(route.first, &places[1]);
    CHECK_PTR(places[1].prev, NULL);
    CHECK_PTR(places[1].next, &places[0]);
    CHECK_PTR(places[0].prev, &places[1]);
    CHECK_PTR(places[0].next, &places[2]);
    CHECK_PTR(places[2].prev, &places[0]);
    places[2].along = 12.0F;
    route_sort(&route, &places[2]);
    CHECK_PTR(route.last, &places[0]);
    CHECK_PTR(places[0].next, NULL);
    CHECK_PTR(places[1].next, &places[2]);
    CHECK_PTR(places[2].prev, &places[1]);
    CHECK_PTR(places[2].next, &places[0]);
    CHECK_PTR(places[0].prev, &places[2]);
}

TEST(a_place_leaves_the_list_from_anywhere)
{
    int out, i;

    for (out = 0; out < 3; out++) {
        struct walker_place places[3];
        struct walk_route route;
        int a = out == 0 ? 1 : 0, b = out == 2 ? 1 : 2;

        begin();
        memset(&route, 0, sizeof route);
        memset(places, 0, sizeof places);
        for (i = 0; i < 3; i++) {
            places[i].along = (Float)i;
            route_insert(&route, &places[i]);
        }
        route_remove(&route, &places[out]);
        CHECK_PTR(route.first, &places[a]);
        CHECK_PTR(route.last, &places[b]);
        CHECK_PTR(places[a].prev, NULL);
        CHECK_PTR(places[a].next, &places[b]);
        CHECK_PTR(places[b].prev, &places[a]);
        CHECK_PTR(places[b].next, NULL);
        route_remove(&route, &places[b]);
        CHECK_PTR(route.last, &places[a]);
        CHECK_PTR(places[a].next, NULL);
        route_remove(&route, &places[a]);
        CHECK_PTR(route.first, NULL);
        CHECK_PTR(route.last, NULL);
    }
}

TEST(a_destroyed_walker_leaves_the_route_and_frees_all)
{
    struct task *a, *b;

    begin_route();
    a = walker_at(20, 0, 1);
    b = walker_at(60, 0, 1);
    CHECK_INT(ROUTE->walkers, 2);
    task_destroy(a);
    CHECK_INT(ROUTE->walkers, 1);
    CHECK_PTR(ROUTE->first, PLACE(b));
    task_destroy(b);
    CHECK_PTR(ROUTE->first, NULL);
    CHECK_INT(live, 1);
}
#endif

/* ---- the points and lanes
 * ------------------------------------------------------------- */

#ifndef CROWD_PATHS
TEST(a_place_on_the_route_gives_its_position_and_next_point)
{
    static const struct {
        Float along;
        int lane, way;
        Float x, z;
        int point;
    } cases[] = {
        {25.0F, 2, 1, -25.0F, 10.0F, 3}, /* between points 2 and 3 */
        {25.0F, 2, -1, -25.0F, 10.0F, 2},   {30.0F, 0, 1, -30.0F, 0.0F, 4},
        {30.0F, 4, -1, -30.0F, 20.0F, 2},   {5.0F, 1, 1, -10.0F, 5.0F, 2},
        {-3.0F, 1, -1, -10.0F, 5.0F, 0},    {10.0F, 1, 1, -10.0F, 5.0F, 2},
        {100.5F, 3, 1, -100.0F, 15.0F, 11}, {900.0F, 3, -1, -100.0F, 15.0F, 9},
        {99.0F, 0, 1, -99.0F, 0.0F, 10},
    };
    struct walker_work work;
    NJS_POINT2 out;
    int i;

    begin_route();
    for (i = 0; i < 10; i++) {
        memset(&work, 0, sizeof work);
        work.points = road;
        work.count = 12;
        CHECK_INT(walker_find_point(&work, &out, cases[i].way, cases[i].lane,
                                    cases[i].along),
                  cases[i].point);
        CHECK_NEAR(out.x, cases[i].x, 1e-4F);
        CHECK_NEAR(out.y, cases[i].z, 1e-4F);
        CHECK_FLOAT(work.pos.x, 0.0F); /* with an out, it stays */
        CHECK_INT(walker_find_point(&work, NULL, cases[i].way, cases[i].lane,
                                    cases[i].along),
                  cases[i].point);
        CHECK_NEAR(work.pos.x, cases[i].x, 1e-4F);
        CHECK_NEAR(work.pos.z, cases[i].z, 1e-4F);
    }
}

TEST(at_a_point_a_walker_faces_its_way_and_between_two_it_does_not)
{
    struct walker_work work;

    begin_route();
    memset(&work, 0, sizeof work);
    work.points = road;
    work.count = 12;
    walker_find_point(&work, NULL, 1, 2, 30.0F);
    CHECK_INT(work.ang_y, 0);
    walker_find_point(&work, NULL, -1, 2, 30.0F);
    CHECK_INT((Uint16)work.ang_y, 0x8000);
    /* the game's slip: it takes z 10 less x -30 for the way's z */
    walker_find_point(&work, NULL, 1, 2, 25.0F);
    CHECK_INT(work.ang_y, angle_arc_tan2(40.0F, -10.0F));
    walker_find_point(&work, NULL, -1, 2, 25.0F);
    CHECK_INT(work.ang_y, -angle_arc_tan2(40.0F, -10.0F));
}
#endif

/* ---- the walk
 * -------------------------------------------------------------------------------
 */

#ifndef CROWD_PATHS
TEST(a_walker_starts_with_its_shapes)
{
    struct task *task;

    begin_route();
    task = walker_at(25, 2, 1);
    CHECK_INT(WALKER_OF(task)->move, MOVE_WALK);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_WALK);
    CHECK_INT(WALKER(task)->model, -1);
    CHECK_FLOAT(WALKER(task)->reach2, 410.0F * 410.0F);
    CHECK_FLOAT(WALKER(task)->pos.y, 0.0F);
    CHECK_INT(nodes[1].collision.kind, COLLISION_OBJECT_MUTUAL);
    CHECK_INT(nodes[1].collision.count, 2);
    CHECK_FLOAT(nodes[1].shapes[0].radius, WAIST);
    CHECK_FLOAT(nodes[1].shapes[0].center.y, WAIST_HEIGHT);
    CHECK_FLOAT(nodes[1].shapes[1].radius, WAIST);
    CHECK_FLOAT(PLACE(task)->target.x, -30.0F);
    CHECK_FLOAT(PLACE(task)->target.y, 10.0F);
    CHECK_NEAR(PLACE(task)->advance, SPEED, 1e-4F);
}

TEST(a_walker_walks_each_frame_toward_its_point)
{
    static const int ways[2] = {1, -1};
    int i, k;

    for (i = 0; i < 2; i++) {
        struct task *task;
        Float way = (Float)ways[i];

        begin_route();
        task = walker_at(25, 2, ways[i]);
        for (k = 1; k <= 5; k++) {
            CHECK(walker_walk(task));
            CHECK_NEAR(WALKER(task)->pos.x, -25.0F - (way * SPEED * (Float)k),
                       1e-3F);
            CHECK_NEAR(WALKER(task)->pos.z, 10.0F, 1e-2F);
            CHECK_NEAR(PLACE(task)->along, 25.0F + (way * SPEED * (Float)k),
                       1e-3F);
            CHECK_FLOAT(WALKER(task)->frame, WALK_RATE * (Float)k);
        }
        CHECK_INT(PLACE(task)->point, i == 0 ? 3 : 2);
        frame_step = 1; /* a frame's later steps stand */
        CHECK(walker_walk(task));
        CHECK_FLOAT(WALKER(task)->frame, 5.0F * WALK_RATE);
        frame_step = 0;
        while (way * (PLACE(task)->along - (Float)(i == 0 ? 30 : 20)) < 0.0F) {
            walker_walk(task);
        }
        walker_walk(task);
        CHECK_INT(PLACE(task)->point, i == 0 ? 4 : 1);
        CHECK_FLOAT(PLACE(task)->target.x, i == 0 ? -40.0F : -10.0F);
    }
}

TEST(the_walk_starts_its_motion_over_past_its_end)
{
    struct task *task;
    int i;

    begin_route();
    task = walker_at(25, 2, 1);
    for (i = 0; i < 20; i++) {
        walker_walk(task);
    }
    CHECK_FLOAT(WALKER(task)->frame, 20.0F * WALK_RATE);
    walker_walk(task);
    CHECK_FLOAT(WALKER(task)->frame, 0.0F);
}
TEST(a_walker_turns_at_most_five_degrees_a_frame)
{
    struct walker_place place;
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    Angle ang = 0;

    begin();
    memset(&place, 0, sizeof place);
    place.target.y = 100.0F; /* a quarter turn off */
    CHECK_INT(walker_turn(&pos, &place, 0), TURN_LIMIT);
    CHECK_INT(walker_turn(&pos, &place, 0x4000 - TURN_LIMIT), TURN_LIMIT);
    CHECK_INT(walker_turn(&pos, &place, 0x4000 - 100), 100);
    CHECK_INT(walker_turn(&pos, &place, 0x4000 + 100), -100);
    CHECK_INT(walker_turn(&pos, &place, 0x7000), -TURN_LIMIT);
    CHECK_INT(walker_turn(&pos, &place, 0x4000), 0);
    walker_go(&pos, &place, &ang, 2.0F);
    CHECK_INT(ang, TURN_LIMIT);
    CHECK_NEAR(pos.x, -2.0F * cosf(TURN_LIMIT * PI / 32768.0F), 1e-3F);
    CHECK_NEAR(pos.z, 2.0F * sinf(TURN_LIMIT * PI / 32768.0F), 1e-3F);
}

TEST(beyond_its_reach_a_walker_walks_unseen)
{
    struct task *task;

    begin_route();
    task = walker_at(25, 2, 1);
    hero.z = 10.0F + 420.0F;
    step(task);
    CHECK_NEAR(PLACE(task)->along, 25.0F + SPEED, 1e-3F);
    CHECK_INT(drawing.count, 0);
    CHECK_INT(registered, 0);
    hero.z = 10.0F + 400.0F;
    step(task);
    CHECK_INT(drawing.count, 1);
    CHECK_INT(registered, 1);
}
#endif

/* ---- keeping apart
 * -------------------------------------------------------------------------- */

#ifndef CROWD_PATHS
TEST(a_walker_turns_back_from_four_ahead)
{
    static const struct {
        int others, along, way;
        Bool turns;
    } cases[] = {{4, 50, 1, TRUE},   {3, 50, 1, FALSE}, {4, 50, -1, TRUE},
                 {3, 50, -1, FALSE}, {4, 1, 1, FALSE},  {4, 109, -1, FALSE}};
    int i, k;

    for (i = 0; i < 6; i++) {
        struct task *task;

        begin_route();
        task = walker_at(cases[i].along, 0, cases[i].way);
        for (k = 1; k <= cases[i].others; k++) {
            walker_at(cases[i].along + (k * cases[i].way), 4, 1);
        }
        walker_keep_apart(task);
        CHECK_INT(PLACE(task)->way,
                  cases[i].turns ? -cases[i].way : cases[i].way);
        if (cases[i].turns) {
            CHECK(PLACE(task)->switching);
            CHECK_FLOAT(PLACE(task)->switch_end,
                        (Float)(cases[i].along - cases[i].way));
        }
    }
}

TEST(a_walker_leaves_the_lane_of_the_one_ahead)
{
    static const struct {
        int lane, ahead, after;
    } cases[] = {{2, 2, 1}, {1, 1, 2}, {0, 1, 1}, {0, 0, 1}, {4, 4, 3},
                 {3, 4, 2}, {2, 3, 1}, {2, 1, 3}, {0, 2, 0}, {4, 2, 4}};
    int i;

    for (i = 0; i < 10; i++) {
        struct task *task;

        begin_route();
        task = walker_at(50, cases[i].lane, 1);
        walker_at(80, cases[i].ahead, 1);
        walker_keep_apart(task);
        CHECK_INT(PLACE(task)->lane, cases[i].after);
        CHECK_INT(PLACE(task)->switching, cases[i].lane != cases[i].after);
        if (cases[i].lane != cases[i].after) {
            CHECK_FLOAT(PLACE(task)->switch_end, 51.0F);
            CHECK_NEAR(PLACE(task)->target.y, 5.0F * (Float)cases[i].after,
                       1e-4F);
        }
    }
}

TEST(a_switch_ends_past_its_end)
{
    struct task *task;

    begin_route();
    task = walker_at(50, 0, 1);
    walker_at(80, 4, 1);
    PLACE(task)->switching = TRUE;
    PLACE(task)->switch_end = 50.0F;
    walker_keep_apart(task);
    CHECK(PLACE(task)->switching); /* at it, not yet */
    PLACE(task)->along = 50.5F;
    walker_keep_apart(task);
    CHECK(!PLACE(task)->switching);
    CHECK_FLOAT(PLACE(task)->target.x, -60.0F);
    PLACE(task)->way = -1; /* the other way it is still ahead */
    PLACE(task)->switching = TRUE;
    walker_keep_apart(task);
    CHECK(PLACE(task)->switching);
}

TEST(walkers_stop_for_player_0_and_walk_on)
{
    struct task *task;
    int steps;

    begin_route();
    task = walker_at(50, 0, 1);
    walker_at(100, 4, 1);
    hero.x = -50.0F;
    hero.z = 15.1F; /* 5 of player 0's and 10 more */
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_WALK);
    hero.x = WALKER(task)->pos.x;
    hero.z = 14.9F;
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, STANDING);
    CHECK_INT(WALKER_OF(task)->move, MOVE_WALK);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, WALK_RATE);
    CHECK_NEAR(WALKER(task)->frame, 1.0F / 30.0F, 1e-6F);
    CHECK_INT(drawing.kind, 'l');
    CHECK_PTR(drawing.motion, WALK_MOTION);
    CHECK_PTR(drawing.into, STAND_MOTION);
    CHECK_FLOAT(drawing.last, WALK_RATE);
    for (steps = 1; WALKER_OF(task)->move == MOVE_WALK; steps++) {
        step(task);
        CHECK(steps < 40);
    }
    CHECK(steps == 30 || steps == 31); /* as the thirtieths round */
    CHECK_FLOAT(WALKER(task)->frame, 0.0F);
    hero.z = 24.9F;
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, STANDING);
    hero.z = 25.1F;
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_WALK);
}
#endif

/* ---- the people who stand
 * ------------------------------------------------------------------- */

TEST(a_person_starts_from_its_set_entry)
{
    struct task *task;

    begin();
    task = person_at(1.0F, 29.0F);
    CHECK_PTR(task->step, walker_step);
    CHECK_PTR(task->draw, walker_draw);
    CHECK_PTR(task->destructor, walker_destroy);
    CHECK_INT(picked_row, 29);
    CHECK_INT(WALKER_OF(task)->move, STANDING);
    CHECK_PTR(WALKER_OF(task)->object, walker_models[1].object);
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[walker_models[1].kind]);
    CHECK_INT(nodes[0].collision.kind, COLLISION_OBJECT);
    CHECK_INT(nodes[0].collision.count, 1);
    CHECK_FLOAT(WALKER(task)->reach2, 410.0F * 410.0F);
    task_destroy(task);
    CHECK_INT(live, 0);
}

TEST(a_person_keeps_a_reach_of_its_own_and_a_model_that_exists)
{
    static const struct {
        Float model, reach2, reach2_after;
        int kind;
    } cases[] = {{2.0F, 0.01F, 0.01F, 2},
                 {(Float)WALKER_MODELS, 0.0099F, 168100.0F, 0},
                 {-1.0F, 2500.0F, 2500.0F, 0}};
    int i;

    for (i = 0; i < 3; i++) {
        struct task *task;

        begin();
        task = node_create(NULL, 4, crowd_person_init);
        WALKER(task)->model = (Sint32)cases[i].model;
        WALKER(task)->reach2 = cases[i].reach2;
        crowd_person_init(task);
        CHECK_FLOAT(WALKER(task)->reach2, cases[i].reach2_after);
        CHECK_PTR(WALKER_OF(task)->kind,
                  &walker_kinds[walker_models[cases[i].kind].kind]);
    }
}

TEST(a_person_without_lines_or_room_waits)
{
    struct task *task;
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        row_has_lines = i != 0;
        allocations_left = i == 1 ? 0 : i == 2 ? 1 : 100;
        task = person_at(0.0F, i == 3 ? 30.0F : 0.0F); /* 30: a walker's */
        CHECK_PTR(task->step, crowd_person_init);
        CHECK_PTR(task->extra, NULL);
        CHECK_INT(live, 0);
        CHECK_INT(drawing.count, 0);
        edit_mode = 1; /* the open editor shows its plain model */
        WALKER(task)->pos.y = 3.0F;
        allocations_left = i == 1 ? 0 : i == 2 ? 1 : 100;
        crowd_person_init(task);
        CHECK_INT(drawing.count, 1);
        CHECK_INT(drawing.kind, 't');
        CHECK_NEAR(drawing.at.y, 3.0F + LIFT, 1e-4F);
        CHECK_PTR(texture, walker_models[0].texlist);
        CHECK_INT(texts, 0);
        editing = TRUE;
        crowd_person_init(task);
        CHECK_INT(texts, 4);
    }
}

TEST(a_standing_person_moves_only_near_player_0)
{
    struct task *task;

    begin();
    task = person_at(0.0F, 0.0F);
    hero.z = 200.0F + 149.9F;
    step(task);
    CHECK_INT(drawing.kind, 'm');
    CHECK_PTR(drawing.motion, STAND_MOTION);
    CHECK_FLOAT(drawing.frame, 0.5F);
    CHECK_NEAR(drawing.at.y, LIFT, 1e-4F);
    CHECK_FLOAT(drawing.at.z, 200.0F);
    CHECK_INT(drawing.palette, DRAW_PLAYER_PALETTE);
    CHECK_INT(palette, 0);
    CHECK_LOG("shadow;");
    CHECK_INT(registered, 1);
    hero.z = 200.0F + 150.1F;
    step(task);
    CHECK_INT(drawing.kind, 't');
    hero.z = 200.0F + 411.0F;
    step(task);
    CHECK_INT(drawing.count, 0);
    CHECK_INT(registered, 2);
    editing = TRUE; /* the editor steps it at any distance */
    step(task);
    CHECK_INT(registered, 3);
    CHECK_FLOAT(WALKER(task)->frame, 1.5F);
}

TEST(the_standing_motion_starts_over)
{
    struct task *task;
    int i;

    begin();
    task = person_at(0.0F, 0.0F);
    for (i = 0; i < 20; i++) {
        step(task);
    }
    CHECK_FLOAT(WALKER(task)->frame, 10.0F);
    step(task);
    CHECK_FLOAT(WALKER(task)->frame, 0.0F);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 10.0F);
    CHECK_INT(WALKER_OF(task)->next_move, STANDING);
}

TEST(a_talk_shows_the_lines_until_they_end)
{
    struct script_lines *old;
    struct task *task;
    int i;

    begin();
    task = person_at(0.0F, 5.0F);
    WALKER(task)->pos.y = 2.0F;
    step(task);
    fight_log[0] = 0;
    old = WALKER_OF(task)->lines;
    WALKER(task)->talking = TRUE;
    step(task);
    CHECK_LOG("show;look;shadow;");
    CHECK(!WALKER(task)->talking);
    CHECK(WALKER_OF(task)->lines != old);
    CHECK_INT(live, 2);
    CHECK_PTR(shown, &WALKER(task)->shown);
    CHECK_FLOAT(look.y, 2.0F + EYE);
    CHECK_FLOAT(look.z, 200.0F);
    CHECK_INT(WALKER_OF(task)->next_move, TALKING);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 0.5F);
    for (i = 0; i < 40; i++) {
        step(task);
    }
    CHECK_INT(WALKER_OF(task)->move, TALKING);
    fight_log[0] = 0;
    *shown = 0;
    step(task);
    CHECK_LOG("talk ends;look away;shadow;");
    CHECK_INT(WALKER_OF(task)->next_move, STANDING);
    for (i = 0; i < 15; i++) {
        step(task);
    }
    CHECK_INT(WALKER_OF(task)->move, STANDING);
}

TEST(a_talk_without_new_lines_repeats_the_old)
{
    struct script_lines *old;
    struct task *task;
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        task = person_at(0.0F, 5.0F);
        old = WALKER_OF(task)->lines;
        WALKER(task)->talking = TRUE;
        if (i == 0) {
            row_has_lines = FALSE;
        } else {
            allocations_left = 0;
        }
        step(task);
        CHECK_PTR(WALKER_OF(task)->lines, old);
        CHECK_INT(live, 2);
        CHECK_LOG("show;look;shadow;");
    }
}

TEST(only_a_guarding_players_hit_knocks_it)
{
    static const struct {
        int flags, kind, guard;
        Bool knocks;
    } cases[] = {{COLLISION_HIT, COLLISION_PLAYER, PLAYER_GUARD, TRUE},
                 {0, COLLISION_PLAYER, PLAYER_GUARD, FALSE},
                 {COLLISION_HIT, COLLISION_OBJECT, PLAYER_GUARD, FALSE},
                 {COLLISION_HIT, COLLISION_PLAYER, 0, FALSE}};
    struct collision_work hit;
    int i;

    for (i = 0; i < 4; i++) {
        struct task *task;
        struct node *player;

        begin();
        task = person_at(0.0F, 0.0F);
        player = (struct node *)node_create(NULL, 0, NULL);
        player->body.work.flags = (Sint16)cases[i].guard;
        memset(&hit, 0, sizeof hit);
        hit.kind = (Uint16)cases[i].kind;
        hit.owner = &player->task;
        nodes[0].collision.flags = (Uint16)cases[i].flags;
        nodes[0].collision.hit = &hit;
        step(task);
        CHECK_INT(WALKER_OF(task)->next_move,
                  cases[i].knocks ? MOVE_KNOCKED : STANDING);
        CHECK_LOG(cases[i].knocks ? "talk ends;shadow;" : "shadow;");
    }
}

TEST(a_knock_plays_once_and_returns_to_the_move)
{
    struct collision_work hit;
    struct node *player;
    struct task *task;
    int i;

    begin();
    task = person_at(0.0F, 0.0F);
    player = (struct node *)node_create(NULL, 0, NULL);
    player->body.work.flags = PLAYER_GUARD;
    memset(&hit, 0, sizeof hit);
    hit.owner = &player->task;
    nodes[0].collision.hit = &hit;
    nodes[0].collision.flags = COLLISION_HIT;
    for (i = 0; i < 4; i++) { /* struck still, it isn't knocked anew */
        step(task);
        CHECK_FLOAT(WALKER(task)->frame, 0.25F * (Float)(i + 1));
    }
    nodes[0].collision.flags = 0;
    step(task);
    CHECK_INT(WALKER_OF(task)->move, MOVE_KNOCKED);
    for (i = 0; i < 20; i++) {
        step(task);
    }
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_KNOCKED);
    CHECK_FLOAT(WALKER(task)->frame, 20.0F * WALK_RATE);
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, STANDING);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 20.0F * WALK_RATE);
    CHECK_NEAR(WALKER_OF(task)->blend, 1.0F / 12.0F, 1e-6F);
}

#ifndef CROWD_PATHS
TEST(a_knocked_or_talking_walker_does_not_keep_apart)
{
    static const int moves[2] = {MOVE_KNOCKED, TALKING};
    int i;

    for (i = 0; i < 2; i++) {
        struct task *task;

        begin_route();
        task = walker_at(50, 2, 1);
        WALKER_OF(task)->next_move = moves[i];
        CHECK(!walker_update(task));
        CHECK_INT(PLACE(task)->lane, 2);
    }
}
#endif

/* ---- the events and the editor
 * ------------------------------------------------------------------ */

TEST(in_an_event_a_person_waits_and_then_picks_new_lines)
{
    struct task *task;

    begin();
    task = person_at(0.0F, 7.0F);
    event_on = TRUE;
    step(task);
    step(task);
    CHECK_INT(registered, 0);
    CHECK_FLOAT(WALKER(task)->frame, 0.0F);
    event_flags[FLAG_CROWD_IN_EVENT] = 1;
    step(task);
    CHECK_INT(registered, 1);
    CHECK_INT(drawing.count, 1);
    event_on = FALSE;
    picked_row = -1;
    step(task);
    CHECK_INT(picked_row, 7);
    CHECK_PTR(task->step, walker_step);
    CHECK_INT(registered, 1);
    event_on = TRUE;
    step(task);
    event_on = FALSE;
    row_has_lines = FALSE;
    step(task);
    CHECK(!nodes[0].alive);
    CHECK_INT(live, 0);
}

TEST(the_editor_labels_a_person_and_changes_its_model)
{
    struct task *task;

    begin();
    task = person_at(0.0F, 7.0F);
    editing = TRUE;
    step(task);
    CHECK_INT(texts, LABELS);
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[0]);
    fight_log[0] = 0;
    WALKER(task)->model = 2;
    WALKER(task)->frame = 4.0F;
    WALKER(task)->row = 30.0F; /* a walker's row holds it back */
    walker_step(task);
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[0]);
    WALKER(task)->row = 7.0F;
    in_view = FALSE;
    walker_step(task);
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[walker_models[2].kind]);
    CHECK_PTR(WALKER_OF(task)->object, walker_models[2].object);
    CHECK_INT(WALKER(task)->model, -1);
    CHECK_FLOAT(WALKER(task)->frame, 0.5F);
    walker_print(task);
    CHECK_LOG("<-Message ID = 7");
}

/* ---- the draw
 * -------------------------------------------------------------------------------------
 */

TEST(a_walker_draws_only_when_it_shows)
{
    int i;

    for (i = 0; i < 6; i++) {
        struct task *task;

        begin();
        task = person_at(0.0F, 0.0F);
        frame_step = i == 1;
        in_view = i != 2;
        event_on = i == 3 || i == 4;
        event_flags[FLAG_CROWD_IN_EVENT] = i == 4;
        WALKER(task)->distance2 = i == 5 ? 168101.0F : 168100.0F;
        walker_draw(task);
        CHECK_INT(drawing.count, i == 0 || i == 4);
    }
}

#ifndef CROWD_PATHS
TEST(the_second_picture_shows_half_the_next_step)
{
    struct task *task;

    begin_route();
    task = walker_at(25, 2, 1);
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -25.0F, 1e-4F);
    second_picture = TRUE;
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -25.0F - (SPEED / 2.0F), 1e-3F);
    CHECK_FLOAT(drawing.frame, 0.5F * WALK_RATE);
    CHECK_FLOAT(PLACE(task)->along, 25.0F); /* the place stays */
    /* half the turn, and none of a frame the step would start over */
    WALKER(task)->pos.x = -25.0F;
    WALKER(task)->ang_y = 0x1000;
    WALKER(task)->frame = (20.0F * WALK_RATE) - 0.1F;
    walker_draw(task);
    CHECK_INT(WALKER(task)->ang_y, 0x1000 - (TURN_LIMIT / 2));
    CHECK_FLOAT(drawing.frame, (20.0F * WALK_RATE) - 0.1F);
    /* past its point it aims at the next, and past the route it stays */
    WALKER(task)->pos.x = -30.5F;
    WALKER(task)->pos.z = 10.0F;
    WALKER(task)->ang_y = 0;
    PLACE(task)->along = 30.5F;
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -30.5F - (SPEED / 2.0F), 1e-3F);
    CHECK_INT(PLACE(task)->point, 3);
    WALKER(task)->pos.x = -110.5F;
    PLACE(task)->along = 110.5F;
    PLACE(task)->point = 11;
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -110.5F, 1e-4F);
    /* a blend draws as it is */
    WALKER_OF(task)->next_move = STANDING;
    PLACE(task)->point = 3;
    PLACE(task)->along = 25.0F;
    WALKER(task)->pos.x = -25.0F;
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -25.0F, 1e-4F);
}
#endif

#endif
