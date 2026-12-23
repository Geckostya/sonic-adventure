/* modules/adv03/crowd.c: the past's echidnas: the crowd task over the acts,
 * the route's walkers in their lanes, their list, turns and stops, the
 * people who stand, and their talks and knocks */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "object/common.h"

/* with 64-bit pointers walker_work's fields lie elsewhere than task_work's,
 * and no person would start. the port keeps the records' pointers 32 bits
 * wide, as the --m32 build does, which tests the game's own check */
#if __SIZEOF_POINTER__ == 8
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) 1
#endif

#include "adv03/crowd.c"

#define PI 3.14159265358979F
#define SPEED 0.96F /* the first model's, each frame */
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
static struct walk_point road[12];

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

/* the route's file: points 10 apart along -x, the path 25 wide from z 0 */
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

int loader_read_file(char *name, void *dest)
{
    say("read %s;", name != NULL ? name : "none");
    if (dest != &field_messages && read_result != -1) {
        lay_road(dest, 72);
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
    CHECK_PTR(table, past_script_table);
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
    CHECK_FLOAT(radius, 24.0F);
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

void past_people_place(void)
{
    say("place;");
}

void past_people_remove(void)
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

void shadow_draw_person(Float radius)
{
    CHECK_FLOAT(radius, 4.0F);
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
    CHECK_PTR(object, &dat_0c9d6958);
    see('m');
    drawing.motion = motion;
    drawing.frame = frame;
}

void draw_motion_link(NJS_OBJECT *object, NJS_MOTION_LINK *link, Float ratio)
{
    CHECK_PTR(object, &dat_0c9d6958);
    CHECK_FLOAT(link->frame[1], 0.0F);
    see('l');
    drawing.motion = link->motion[0];
    drawing.into = link->motion[1];
    drawing.last = link->frame[0];
    drawing.ratio = ratio;
}

/* ---- the setting
 * --------------------------------------------------------------- */

#define STAND_MOTION (&dat_0c9db040)
#define TALK_MOTION (&dat_0c9d9ec4)
#define WALK_MOTION (&dat_0c9d8d48)
#define KNOCK_MOTION (&dat_0c9d7bec)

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
    WALK_MOTION->nbFrame = 11;
    KNOCK_MOTION->nbFrame = 11;
}

static struct task *route_task;

#define ROUTE ((struct walk_route *)route_task->extra)
#define WALKER_OF(task) ((struct walker *)(task)->extra)
#define PLACE(task) (WALKER_OF(task)->place)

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
    struct task *task;

    next_rand = lane;
    route_add_walker(route_task, along, way == 1);
    next_rand = 0;
    task = &nodes[made - 1].task;
    WALKER(task)->ang_y = way == 1 ? 0 : 0x8000;
    return task;
}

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

/* ---- the crowd over the acts
 * ------------------------------------------------------ */

TEST(each_character_reads_its_messages)
{
    static const char *const files[CHARACTER_COUNT] = {
        "past_mes_s.bin", "none",           "past_mes_m.bin", "past_mes_k.bin",
        "none",           "past_mes_a.bin", "past_mes_e.bin", "past_mes_b.bin",
    };
    static struct script_row rows[1];
    char expected[128];
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        begin();
        character = i;
        stage = 1; /* an act of no route */
        field_messages.table = rows;
        past_messages_load();
        snprintf(expected, sizeof expected, "read %s;lines;table;place;",
                 files[i]);
        CHECK_LOG(expected);
        CHECK_INT(made, 1);
        CHECK_INT(nodes[0].level, 1);
    }
}

TEST(without_its_messages_it_has_no_lines)
{
    begin();
    stage = 1;
    read_result = -1;
    past_messages_load();
    CHECK_LOG("read past_mes_s.bin;no lines;table;place;");
}

TEST(without_room_the_crowd_does_not_run)
{
    begin();
    tasks_left = 0;
    past_messages_load();
    CHECK_INT(made, 0);
    CHECK_INT(live, 0);
    begin();
    allocations_left = 0;
    past_messages_load();
    CHECK(!nodes[0].alive);
    CHECK_INT(live, 0);
    CHECK(strstr(fight_log, "place;") == NULL);
}

TEST(an_act_starts_its_crowd_and_leaving_removes_it)
{
    struct crowd *crowd;
    int i;

    begin();
    past_messages_load();
    crowd = nodes[0].task.extra;
    CHECK(crowd->started);
    CHECK(crowd->route != NULL);
    CHECK_INT(crowd->act, 0);
    CHECK_INT(made, 22); /* the crowd, the route and 20 walkers */
    CHECK_INT(nodes[1].level, 3);
    fight_log[0] = 0;
    step(&nodes[0].task);
    CHECK_LOG("");
    stage = 1;
    step(&nodes[0].task);
    CHECK_LOG("remove;");
    CHECK_PTR(crowd->route, NULL);
    CHECK(!crowd->started);
    for (i = 1; i < 22; i++) {
        CHECK(!nodes[i].alive);
    }
    CHECK_INT(live, 1); /* the crowd's record */
    step(&nodes[0].task);
    CHECK_LOG("place;");
    CHECK_INT(crowd->act, 1);
    CHECK_PTR(crowd->route, NULL);
    CHECK_INT(made, 22);
}

TEST(a_route_that_cannot_start_frees_what_it_took)
{
    begin();
    read_result = -1;
    CHECK_PTR(crowd_route_create(0), NULL);
    CHECK_INT(live, 0);
    CHECK(!nodes[0].alive);
    begin();
    tasks_left = 0;
    CHECK_PTR(crowd_route_create(0), NULL);
    CHECK_INT(live, 0);
    begin();
    allocations_left = 0;
    CHECK_PTR(crowd_route_create(0), NULL);
    CHECK_INT(made, 0);
    CHECK_INT(live, 0);
    CHECK_LOG("");
}

/* ---- the route's list
 * --------------------------------------------------------------- */

TEST(the_route_fills_with_a_walker_in_each_stretch)
{
    struct walker_place *place;
    int i;

    begin();
    next_rand = 7; /* lane 2, and next to nothing of a stretch */
    route_task = crowd_route_create(0);
    CHECK_INT(points_read, 1);
    CHECK_INT(ROUTE->count, 72);
    CHECK_INT(ROUTE->walkers, 20);
    CHECK_INT(route_length(), 20);
    for (i = 0, place = ROUTE->first; i < 20; i++, place = place->next) {
        CHECK_FLOAT(place->along, 35.0F * (Float)i);
        CHECK_INT(place->way, i & 1 ? 1 : -1);
        CHECK_INT(place->lane, 2);
        CHECK_FLOAT(place->pace, 1.0F);
    }
    begin();
    next_rand = RAND_MAX;
    route_task = crowd_route_create(0);
    CHECK_FLOAT(ROUTE->first->along, 34.0F);
    CHECK_FLOAT(ROUTE->last->along, 699.0F);
}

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

TEST(a_walkers_row_follows_the_peoples)
{
    begin_route();
    walker_at(50, 0, 1);
    CHECK_INT(picked_row, 30);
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

/* ---- the points and lanes
 * ------------------------------------------------------------- */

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

TEST(the_next_point_ends_at_the_routes_ends)
{
    begin();
    CHECK_INT(walk_next_point(3, 1, 12), 4);
    CHECK_INT(walk_next_point(3, -1, 12), 2);
    CHECK_INT(walk_next_point(1, -1, 12), 0);
    CHECK_INT(walk_next_point(0, -1, 12), BEFORE_ROUTE);
    CHECK_INT(walk_next_point(10, 1, 12), 11);
    CHECK_INT(walk_next_point(11, 1, 12), PAST_ROUTE);
}

/* ---- the walk
 * -------------------------------------------------------------------------------
 */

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
    CHECK_FLOAT(nodes[1].shapes[0].radius, 4.0F);
    CHECK_FLOAT(nodes[1].shapes[0].center.y, 7.0F);
    CHECK_FLOAT(nodes[1].shapes[1].radius, 4.0F);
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
            CHECK_FLOAT(WALKER(task)->frame, 0.5F * (Float)k);
        }
        CHECK_INT(PLACE(task)->point, i == 0 ? 3 : 2);
        frame_step = 1; /* a frame's later steps stand */
        CHECK(walker_walk(task));
        CHECK_FLOAT(WALKER(task)->frame, 2.5F);
        frame_step = 0;
        walker_walk(task); /* 5.76 on, it has passed its point */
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
    CHECK_FLOAT(WALKER(task)->frame, 10.0F);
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

TEST(past_the_routes_end_a_walker_comes_round)
{
    struct task *task, *other;

    begin_route();
    other = walker_at(50, 0, 1);
    task = walker_at(105, 4, 1);
    PLACE(task)->along = 110.5F;
    PLACE(task)->point = 11;
    WALKER(task)->frame = 3.0F;
    CHECK(walker_walk(task));
    CHECK_FLOAT(PLACE(task)->along, 0.5F);
    CHECK_FLOAT(PLACE(task)->switch_end, 2.5F);
    CHECK(PLACE(task)->switching);
    CHECK_INT(PLACE(task)->point, 2);
    CHECK_FLOAT(PLACE(task)->target.x, -10.0F);
    CHECK_FLOAT(PLACE(task)->target.y, 20.0F);
    CHECK_FLOAT(WALKER(task)->frame, 3.0F); /* it doesn't move that step */
    CHECK_PTR(ROUTE->first, PLACE(task));
    CHECK_PTR(ROUTE->last, PLACE(other));
    CHECK_INT(route_length(), 2);
}

TEST(before_the_routes_start_a_walker_comes_round)
{
    struct task *task, *other;

    begin_route();
    task = walker_at(5, 4, -1);
    other = walker_at(50, 0, 1);
    PLACE(task)->along = -0.5F;
    PLACE(task)->point = 0;
    CHECK(walker_walk(task));
    CHECK_FLOAT(PLACE(task)->along, 109.5F);
    CHECK_FLOAT(PLACE(task)->switch_end, 107.5F);
    CHECK_INT(PLACE(task)->point, 9);
    CHECK_FLOAT(PLACE(task)->target.x, -100.0F);
    CHECK_PTR(ROUTE->last, PLACE(task));
    CHECK_PTR(ROUTE->first, PLACE(other));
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

/* ---- keeping apart
 * -------------------------------------------------------------------------- */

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

TEST(only_walkers_within_five_make_a_crowd)
{
    struct task *task;
    int k;

    begin_route();
    task = walker_at(50, 0, 1);
    for (k = 0; k < 4; k++) {
        walker_at(55, 4, 1);
    }
    CHECK_INT(walker_count_near(task, PLACE(task), 5.0F), 4);
    CHECK_INT(walker_count_near(task, PLACE(task), 4.9F), 0);
    /* over the route's end, and back round to itself */
    PLACE(task)->along = 108.0F;
    begin_route();
    task = walker_at(108, 0, 1);
    walker_at(1, 0, 1);
    walker_at(2, 0, 1);
    CHECK_INT(walker_count_near(task, PLACE(task), 5.0F), 2);
    task = walker_at(1, 0, -1);
    CHECK_INT(walker_count_near(task, PLACE(task), 5.0F), 2);
    /* all the route within range, it counts to the points' number */
    CHECK_INT(walker_count_near(task, PLACE(task), 500.0F), 12);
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

TEST(alone_on_the_route_a_walker_keeps_changing_lanes)
{
    static const int lanes[5] = {3, 2, 1, 2, 1};
    struct task *task;
    int i;

    begin_route();
    task = walker_at(50, 4, 1);
    for (i = 0; i < 5; i++) { /* it is itself the one ahead */
        walker_keep_apart(task);
        CHECK_INT(PLACE(task)->lane, lanes[i]);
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
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND);
    CHECK_INT(WALKER_OF(task)->move, MOVE_WALK);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 0.5F);
    CHECK_NEAR(WALKER(task)->frame, 1.0F / 30.0F, 1e-6F);
    CHECK_INT(drawing.kind, 'l');
    CHECK_PTR(drawing.motion, WALK_MOTION);
    CHECK_PTR(drawing.into, STAND_MOTION);
    CHECK_FLOAT(drawing.last, 0.5F);
    for (steps = 1; WALKER_OF(task)->move == MOVE_WALK; steps++) {
        step(task);
        CHECK(steps < 40);
    }
    CHECK(steps == 30 || steps == 31); /* as the thirtieths round */
    CHECK_FLOAT(WALKER(task)->frame, 0.0F);
    hero.z = 24.9F;
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND);
    hero.z = 25.1F;
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_WALK);
}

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
    CHECK_INT(WALKER_OF(task)->move, MOVE_STAND);
    CHECK_PTR(WALKER_OF(task)->object, &dat_0c9ce390);
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[1]);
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
                 {3.0F, 0.0099F, 168100.0F, 0},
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
        CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[cases[i].kind]);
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
        CHECK_FLOAT(drawing.at.y, 10.0F);
        CHECK_PTR(texture, &past_kn_fam_texlist);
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
    CHECK_FLOAT(drawing.at.y, 7.0F);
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
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND);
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
    CHECK_FLOAT(look.y, 10.0F); /* its eye 8 above it */
    CHECK_FLOAT(look.z, 200.0F);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_TALK);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 0.5F);
    for (i = 0; i < 40; i++) {
        step(task);
    }
    CHECK_INT(WALKER_OF(task)->move, MOVE_TALK);
    fight_log[0] = 0;
    *shown = 0;
    step(task);
    CHECK_LOG("talk ends;look away;shadow;");
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND);
    for (i = 0; i < 15; i++) {
        step(task);
    }
    CHECK_INT(WALKER_OF(task)->move, MOVE_STAND);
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
                  cases[i].knocks ? MOVE_KNOCKED : MOVE_STAND);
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
    CHECK_FLOAT(WALKER(task)->frame, 10.0F);
    step(task);
    CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND);
    CHECK_FLOAT(WALKER_OF(task)->last_frame, 10.0F);
    CHECK_NEAR(WALKER_OF(task)->blend, 1.0F / 12.0F, 1e-6F);
}

TEST(a_knocked_or_talking_walker_does_not_keep_apart)
{
    static const int moves[2] = {MOVE_KNOCKED, MOVE_TALK};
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

TEST(after_an_event_the_route_fills_again_beside_the_old)
{
    begin();
    route_task = crowd_route_create(0);
    event_on = TRUE;
    step(route_task);
    CHECK_PTR(route_task->step, route_wait);
    step(route_task);
    CHECK_INT(registered, 0);
    CHECK_FLOAT(ROUTE->last->along, 665.0F);
    event_flags[FLAG_CROWD_IN_EVENT] = 1;
    step(route_task); /* each walker now sees the event itself */
    CHECK_PTR(nodes[1].task.step, walker_wait);
    event_on = FALSE;
    step(route_task);
    CHECK_PTR(route_task->step, route_step);
    CHECK_INT(ROUTE->walkers, 40);
    CHECK_INT(route_length(), 40);
}

TEST(the_editor_labels_a_person_and_changes_its_model)
{
    struct task *task;

    begin();
    task = person_at(0.0F, 7.0F);
    editing = TRUE;
    step(task);
    CHECK_INT(texts, 8); /* its step's and its update's */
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
    CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[2]);
    CHECK_PTR(WALKER_OF(task)->object, &dat_0c9d260c);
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
    CHECK_FLOAT(drawing.frame, 0.25F);
    CHECK_FLOAT(PLACE(task)->along, 25.0F); /* the place stays */
    /* half the turn, and none of a frame the step would start over */
    WALKER(task)->pos.x = -25.0F;
    WALKER(task)->ang_y = 0x1000;
    WALKER(task)->frame = 9.9F;
    walker_draw(task);
    CHECK_INT(WALKER(task)->ang_y, 0x1000 - (TURN_LIMIT / 2));
    CHECK_FLOAT(drawing.frame, 9.9F);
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
    WALKER_OF(task)->next_move = MOVE_STAND;
    PLACE(task)->point = 3;
    PLACE(task)->along = 25.0F;
    WALKER(task)->pos.x = -25.0F;
    walker_draw(task);
    CHECK_NEAR(drawing.at.x, -25.0F, 1e-4F);
}
