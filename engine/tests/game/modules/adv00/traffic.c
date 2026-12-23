/* modules/adv00/traffic.c: Station Square's traffic: when it runs, the
 * station road's light, the noise of the engines, and the cars: their places
 * on the road, their speed in a bend, behind another and at a stop, their
 * brakes, their colors and lights, and what they do to player 0 */
#include "check.h"

#include <math.h>
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "adv00/roads.h"
#include "adv00/texlists.h"
#include "adv00/traffic.h"
#include "camera/camera.h"
#include "collision/collision.h"
#include "collision/world.h"
#include "debug/editor.h"
#include "draw/draw.h"
#include "draw/model.h"
#include "draw/tree.h"
#include "effect/glare.h"
#include "object/models.h"
#include "path/path.h"
#include "player/player.h"
#include "progress/progress.h"
#include "sound/sound.h"
#include "stage/stage.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

/* the traffic steps through two positions by way of a Uint32, which must
 * hold the host's address. the lights' tables are for the tests to fill */
#if __SIZEOF_POINTER__ == 8
#define Uint32 unsigned long long
#endif
#define const
#include "adv00/traffic.c"
#undef const
#undef Uint32

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

static char fight_log[4096];
static NJS_MATRIX stack[16];
static struct task_work hero, view;
static struct task_motion hero_motion;
static struct collision_work toucher;
static struct task_force forces[CHILDREN];
static int act, character, day;
static Bool editing, unseen, no_objects;
static NJS_OBJECT solids[8];
static int lent, returned;
static NJS_MATERIAL paints[4][CAR_MAT_COUNT];
static NJS_MODEL models[4], solid_models[4];
static NJS_MOTION motions[4];
static NJS_OBJECT *const objects[4] = {&traffic_car_object, &police_car_object,
                                       &taxi_object, &parked_car_object};
static NJS_ACTION *const actions[4] = {&traffic_car_action, &police_car_action,
                                       &taxi_action, &parked_car_action};

/* the road runs along -x, and turns by bend past bend_at */
static Float bend_at;
static Angle bend;
static Float asked[16];
static int samples;

static struct glare {
    NJS_POINT3 pos;
    NJS_VECTOR dir;
    Float size, red, green;
} glares[8];
static int glared;
static NJS_ACTION *drawn;
static Float drawn_frame;
static NJS_POINT3 drawn_at, drawn_ahead, shadow_at;
static int draws, shadows;
static NJS_VECTOR flung;
static Angle flung_ang;

#define ROOT (&children[0].task)
#define BODY CHILD(0)
#define CAR_TASK (&children[1].task)
#define CAR_BODY CHILD(1)
#define DRIVE CAR_MOTION(CAR_TASK)
#define FORCE (&forces[1])
#define ALL_SAMPLES 16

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

/* ---- the fakes ---------------------------------------------------------- */

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task;

    CHECK_INT(flags, TASK_WORK | TASK_MOTION | TASK_FORCE);
    task = task_create(flags, 1, step);
    if (task != NULL) {
        task->parent = parent;
        task->next = parent->child;
        parent->child = task;
        task->force = &forces[made - 1];
    }
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, ROOT);
    say("cars;");
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, ROOT);
    say("no cars;");
}

void task_destroy(struct task *task)
{
    (void)task;
    CHECK(FALSE);
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)act;
}

int story_get_time(void)
{
    return day;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, ROOT);
    return editing;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    Float x = pos->x - hero.pos.x;
    Float y = pos->y - hero.pos.y;
    Float z = pos->z - hero.pos.z;

    return x * x + y * y + z * z < radius * radius;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 60);
    CHECK_INT(ang[0], 0);
    CHECK_INT(ang[2], 0);
    flung = *speed;
    flung_ang = ang[1];
    say("fling;");
}

Angle angle_distance(Angle from, Angle to)
{
    return abs((Sint16)(to - from));
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    say("sound %x;", se);
    return 0;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    say("hold %x;", se);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK(id != 0);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    say("loop %x;", se);
    return 0;
}

void sound_stop(int se)
{
    say("stop %x;", se);
}

NJS_OBJECT *world_object_alloc(void)
{
    CHECK(!no_objects);
    CHECK(lent < 8);
    return &solids[lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object >= solids && object < solids + 8);
    returned++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_MOVES);
    CHECK(task != NULL);
    CHECK(object >= solids && object < solids + 8);
    say("solid;");
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(CAR(task->work)->solid, object);
    say("unsolid;");
}

Bool path_sample_from(struct path *path, struct path_sample *sample,
                      struct path_mark *mark)
{
    Float along = sample->distance;
    Float past = along > bend_at ? along - bend_at : 0.0F;

    CHECK_PTR(mark, &car_mark);
    CHECK(path == &office_road || path == &station_road);
    CHECK(along >= 0.0F && along <= path->length);
    if (samples < ALL_SAMPLES) {
        asked[samples] = along;
    }
    samples++;
    memset(sample, 0, sizeof *sample);
    sample->distance = along;
    sample->pos_copy.x = -(along - past) - past * njCos(bend);
    sample->pos_copy.y = 3.0F;
    sample->pos_copy.z = past * njSin(bend);
    sample->smooth_x = (Angle)along;
    sample->smooth_z = (Angle)along + 1;
    return TRUE;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, CAR_BODY->pos.x);
    CHECK_FLOAT(y, CAR_BODY->pos.y);
    CHECK_FLOAT(z, CAR_BODY->pos.z);
    CHECK_FLOAT(radius, 30.0F);
    return !unseen;
}

void present_read(struct task *task, void *block, Uint32 bytes)
{
    CHECK_PTR(task, CAR_TASK);
    CHECK_PTR(block, &DRIVE->dip);
    CHECK_INT((int)bytes, 24);
}

Bool texture_set_regular(void)
{
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &sscar_texlist);
    return 0;
}

static void note(NJS_POINT3 *at, NJS_POINT3 *ahead)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 0.0F, 0.0F};

    njCalcPoint(NULL, &origin, at);
    njCalcPoint(NULL, &one, ahead);
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, shadow_object);
    note(&shadow_at, &drawn_ahead);
    shadows++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    drawn = action;
    drawn_frame = frame;
    note(&drawn_at, &drawn_ahead);
    draws++;
}

void glare_draw(NJS_POINT3 *pos, NJS_VECTOR *dir, Float size, NJS_ARGB *color)
{
    CHECK(glared < 8);
    glares[glared].pos = *pos;
    glares[glared].dir = *dir;
    glares[glared].size = size;
    glares[glared].red = color->r;
    glares[glared++].green = color->g;
}

/* ---- the setting -------------------------------------------------------- */

static void begin(int road)
{
    int i, k;

    children_begin();
    memset(&hero, 0, sizeof hero);
    memset(&view, 0, sizeof view);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&toucher, 0, sizeof toucher);
    memset(forces, 0, sizeof forces);
    memset(solids, 0, sizeof solids);
    njInitMatrix(stack, 16, 0);
    fight_log[0] = 0;
    lent = returned = samples = glared = draws = shadows = 0;
    drawn = NULL;
    editing = unseen = no_objects = FALSE;
    act = 0x1a00;
    day = TIME_DAY;
    character = CHARACTER_BIG;
    bend_at = 1e6F;
    bend = 0;
    office_road.length = 2800.0F;
    station_road.length = 4200.0F;
    player_work[0] = &hero;
    player_motion[0] = &hero_motion;
    camera_work = &view;
    hero.pos.z = view.pos.z = 5000.0F;
    _nj_far_clip_ = -10000.0F;
    first_crossing_cars = second_crossing_cars = 0;
    light_time = 0;
    event_flags[FLAG_TRAFFIC] = FALSE;
    roll_all(0.0F);
    for (i = 0; i < 4; i++) {
        for (k = 0; k < CAR_MAT_COUNT; k++) {
            paints[i][k].attr_texId = 100 + k;
            paints[i][k].attrflags = 0xffffffff;
        }
        models[i].mats = paints[i];
        objects[i]->model = &models[i];
        actions[i]->object = objects[i];
        actions[i]->motion = &motions[i];
        motions[i].nbFrame = 11;
        car_kinds[i].solid = &solid_models[i];
        solid_models[i].r = 10.0F;
    }
    CHECK_PTR(traffic_start(road), ROOT);
}

static void begin_cars(int road)
{
    int i;

    begin(road);
    ROOT->step(ROOT);
    for (i = 1; i < made; i++) {
        STEP_CHILD(i);
    }
    fight_log[0] = 0;
}

/* one car alone, at a distance along road, with the car ahead far off */
static void begin_car(int road, Float distance)
{
    begin(road);
    TRAFFIC_ROAD(BODY) = (Sint8)road;
    task_create_child(TASK_WORK | TASK_MOTION | TASK_FORCE, car_init, ROOT);
    task_create_child(TASK_WORK | TASK_MOTION | TASK_FORCE, car_init, ROOT);
    CAR(CAR_BODY)->ahead = CHILD(2);
    CAR_DISTANCE(CAR_BODY) = distance;
    CAR_DISTANCE(CHILD(2)) = distance + 1000.0F;
    CAR_SPEED(CHILD(2)) = 2.0F;
    CAR_SPEED(CAR_BODY) = 2.0F;
    CAR_TASK->step(CAR_TASK);
    CHECK_LOG("solid;");
    /* the lights are set by each test */
    traffic_light = LIGHT_CLEAR_FIRST;
}

/* ---- the traffic -------------------------------------------------------- */

TEST(the_story_opens_the_roads)
{
    static const struct {
        int character, sonic, tails;
        Bool open;
    } cases[] = {
        {CHARACTER_SONIC, 0, 1, FALSE},   {CHARACTER_SONIC, 1, 0, TRUE},
        {CHARACTER_TAILS, 1, 0, FALSE},   {CHARACTER_TAILS, 0, 1, TRUE},
        {CHARACTER_KNUCKLES, 0, 0, TRUE}, {CHARACTER_AMY, 0, 0, TRUE},
        {CHARACTER_E102, 0, 0, TRUE},     {CHARACTER_BIG, 0, 0, TRUE},
        {CHARACTER_TIKAL, 1, 1, FALSE},   {CHARACTER_EGGMAN, 1, 1, FALSE}};
    int i;

    for (i = 0; i < 10; i++) {
        begin(0);
        paints[1][5].attrflags = 0xffffffff;
        character = cases[i].character;
        event_flags[FLAG_SONIC_SS_BARRICADE] = (Uint8)cases[i].sonic;
        event_flags[FLAG_TAILS_SS_BARRICADE] = (Uint8)cases[i].tails;
        CHECK_INT(traffic_start(3) != NULL, cases[i].open);
        CHECK_INT(made, cases[i].open ? 2 : 1);
        if (cases[i].open) {
            CHECK_INT(CHILD(1)->mode, 1);
        }
        CHECK(!(paints[1][5].attrflags & NJD_FLAG_IGNORE_LIGHT));
        CHECK(paints[1][4].attrflags & NJD_FLAG_IGNORE_LIGHT);
    }
    begin(0);
    no_tasks = TRUE;
    CHECK_PTR(traffic_start(0), NULL);
}

TEST(each_road_makes_its_cars_in_a_ring)
{
    static const struct {
        int count;
        int kinds[6], colors[6];
    } roads[2] = {{4, {CAR_PLAIN, CAR_POLICE, CAR_TAXI, CAR_LIKE_PARKED}, {0}},
                  {6, {CAR_PLAIN}, {0, 1, 2, 3, 4, 5}}};
    static const Float speeds[4] = {2.4F, 2.0F, 3.5F, 2.4F};
    struct task *car;
    int road, i;

    for (road = 0; road < 2; road++) {
        begin(road);
        first_crossing_cars = 5;
        ROOT->step(ROOT);
        CHECK_LOG("hold 41f;");
        CHECK_INT(event_flags[FLAG_TRAFFIC], TRUE);
        CHECK_INT(TRAFFIC_ROAD(BODY), road);
        CHECK_INT(made, roads[road].count + 1);
        CHECK_INT(first_crossing_cars, 0);
        CHECK_PTR(ROOT->step, traffic_step);
        CHECK_PTR(TRAFFIC(BODY)->car, ROOT->child);
        car = ROOT->child;
        for (i = 0; i < roads[road].count; i++, car = car->next) {
            CHECK_INT(CAR_KIND(car->work), roads[road].kinds[i]);
            CHECK_INT(CAR_COLOR(car->work), roads[road].colors[i]);
            CHECK_FLOAT(CAR_DISTANCE(car->work), 700.0F * (Float)i);
            CHECK_FLOAT(CAR_SPEED(car->work), speeds[roads[road].kinds[i]]);
            CHECK_PTR(CAR(car->work)->ahead,
                      car->next ? car->next->work : ROOT->child->work);
        }
        CHECK_PTR(car, NULL);
    }
}

TEST(in_the_editor_there_are_no_cars)
{
    begin(0);
    editing = TRUE;
    ROOT->step(ROOT);
    CHECK_INT(made, 1);
    ROOT->destructor(ROOT);
    CHECK_LOG("hold 41f;stop 41f;");
}

TEST(the_traffic_ends_with_its_act)
{
    begin(0);
    ROOT->step(ROOT);
    fight_log[0] = 0;
    traffic_step(ROOT);
    CHECK_LOG("cars;");
    event_flags[FLAG_TRAFFIC] = FALSE;
    traffic_step(ROOT);
    CHECK_LOG("stop 41f;");
    act++;
    traffic_step(ROOT);
    CHECK_INT(killed, 1);
    CHECK_LOG("");
    traffic_destroy(ROOT);
    CHECK_LOG("no cars;stop 41f;");
}

TEST(the_light_goes_round)
{
    int i, turn;

    begin_cars(1);
    CHECK_INT(traffic_light, LIGHT_CLEAR_FIRST);
    first_crossing_cars = 1;
    traffic_step(ROOT);
    CHECK_INT(traffic_light, LIGHT_CLEAR_FIRST);
    first_crossing_cars = 0;
    second_crossing_cars = 1;
    traffic_step(ROOT);
    for (turn = 0; turn < 2; turn++) {
        CHECK_INT(traffic_light, turn ? LIGHT_FIRST : LIGHT_SECOND);
        for (i = 0; i < 600; i++) {
            traffic_step(ROOT);
        }
        CHECK_INT(traffic_light, turn ? LIGHT_FIRST : LIGHT_SECOND);
        traffic_step(ROOT);
        CHECK_INT(traffic_light, turn ? LIGHT_CLEAR_FIRST : LIGHT_CLEAR_SECOND);
        CHECK_INT(light_time, 0);
        if (turn == 0) {
            traffic_step(ROOT);
            CHECK_INT(traffic_light, LIGHT_CLEAR_SECOND);
        }
        second_crossing_cars = 0;
        traffic_step(ROOT);
    }
    CHECK_INT(traffic_light, LIGHT_SECOND);
}

TEST(the_office_road_has_no_light)
{
    begin_cars(0);
    traffic_step(ROOT);
    CHECK_INT(traffic_light, LIGHT_CLEAR_FIRST);
}

TEST(the_engines_sound_a_round_after_one_is_near)
{
    int i;

    begin_cars(0);
    for (i = 1; i < made; i++) {
        CHILD(i)->pos.x = CHILD(i)->pos.y = CHILD(i)->pos.z = 1000.0F;
    }
    view.pos.x = view.pos.y = view.pos.z = 0.0F;
    CHILD(3)->pos.x = 199.0F; /* the second car */
    CHILD(3)->pos.y = CHILD(3)->pos.z = 0.0F;
    for (i = 0; i < 3; i++) {
        traffic_step(ROOT);
        CHECK_LOG("cars;");
    }
    traffic_step(ROOT);
    CHECK_LOG("loop 21c;cars;");
    CHILD(3)->pos.x = 201.0F;
    for (i = 0; i < 3; i++) {
        traffic_step(ROOT);
        CHECK_LOG("loop 21c;cars;");
    }
    traffic_step(ROOT);
    CHECK_LOG("cars;");
    /* in each direction */
    CHILD(3)->pos.x = 0.0F;
    CHILD(3)->pos.y = -150.0F;
    CHILD(3)->pos.z = 150.0F;
    for (i = 0; i < 4; i++) {
        traffic_step(ROOT);
    }
    CHECK_LOG("cars;cars;cars;cars;");
    CHILD(3)->pos.y = -120.0F;
    for (i = 0; i < 4; i++) {
        traffic_step(ROOT);
    }
    CHECK_LOG("cars;cars;cars;loop 21c;cars;");
}

/* ---- a car starts ------------------------------------------------------- */

TEST(a_car_starts_with_its_solid)
{
    begin(0);
    task_create_child(TASK_WORK | TASK_MOTION | TASK_FORCE, car_init, ROOT);
    CAR_KIND(CAR_BODY) = CAR_TAXI;
    CAR_BODY->pos.x = 1.0F;
    CAR_BODY->pos.y = 2.0F;
    CAR_BODY->pos.z = 3.0F;
    CAR_BODY->ang.x = 4;
    CAR_BODY->ang.y = 5;
    CAR_BODY->ang.z = 6;
    solids[0].child = &solids[1];
    CAR_TASK->step(CAR_TASK);
    CHECK_PTR(CAR(CAR_BODY)->solid, &solids[0]);
    CHECK_PTR(solids[0].model, &solid_models[CAR_TAXI]);
    CHECK_PTR(solids[0].child, NULL);
    CHECK_INT(solids[0].evalflags, NJD_EVAL_BREAK);
    CHECK_FLOAT(solids[0].scl[1], 1.0F);
    CHECK_FLOAT(solids[0].pos[2], 3.0F);
    CHECK_INT(solids[0].ang[1], 5);
    CHECK_INT(children[1].collision.kind, COLLISION_OBJECT);
    CHECK_PTR(CAR_TASK->step, car_step);
    CHECK_PTR(CAR_TASK->draw, car_draw);
    CAR_TASK->destructor(CAR_TASK);
    CHECK_LOG("solid;unsolid;");
    CHECK_INT(returned, 1);
    CAR(CAR_BODY)->solid = NULL;
    CAR_TASK->destructor(CAR_TASK);
    CHECK_INT(returned, 1);
}

TEST(a_car_knows_its_place_on_the_station_road)
{
    static const struct {
        Float distance;
        int place, first, second;
    } cases[] = {{1499.0F, ROAD_ELSEWHERE, 0, 0},
                 {1500.0F, ROAD_FIRST_STOP, 0, 0},
                 {1579.0F, ROAD_FIRST_STOP, 0, 0},
                 {1580.0F, ROAD_FIRST_CROSSING, 1, 0},
                 {1850.0F, ROAD_PAST_FIRST, 0, 0},
                 {2000.0F, ROAD_CHANGE, 0, 0},
                 {2460.0F, ROAD_SECOND_STOP, 0, 0},
                 {2560.0F, ROAD_SECOND_CROSSING, 0, 1},
                 {2840.0F, ROAD_SECOND_CROSSING, 0, 1},
                 {2841.0F, ROAD_ELSEWHERE, 0, 0}};
    int i;

    for (i = 0; i < 10; i++) {
        begin_car(1, cases[i].distance);
        CHECK_INT(DRIVE->place, cases[i].place);
        CHECK_INT(first_crossing_cars, cases[i].first);
        CHECK_INT(second_crossing_cars, cases[i].second);
        begin_car(0, cases[i].distance);
        CHECK_INT(DRIVE->place, ROAD_ELSEWHERE);
    }
}

/* ---- a car on its road -------------------------------------------------- */

TEST(a_car_follows_its_road)
{
    begin_car(0, 100.0F);
    CAR_BODY->ang.y = 0;
    car_follow_road(CAR_TASK);
    CHECK_FLOAT(asked[0], 74.0F);
    CHECK_FLOAT(asked[1], 100.0F);
    CHECK_FLOAT(asked[2], 87.0F);
    CHECK_FLOAT(CAR_BODY->pos.x, -100.0F);
    CHECK_FLOAT(CAR_BODY->pos.y, 3.0F);
    CHECK_INT(CAR_BODY->ang.x, 87);
    CHECK_INT(CAR_BODY->ang.y, 0);
    CHECK_INT(CAR_BODY->ang.z, 88);
    CHECK_INT(FORCE->turn.y, 0);
    samples = 0;
    CAR_DISTANCE(CAR_BODY) = 10.0F; /* its tail is still on the last lap */
    car_follow_road(CAR_TASK);
    CHECK_FLOAT(asked[0], 2784.0F);
    CHECK_FLOAT(asked[2], 2797.0F);
}

TEST(a_car_turns_480_at_most)
{
    static const struct {
        int from, bend, to, turn;
    } cases[] = {{0, 0x100, 0x100, -0x100},
                 {0, 0x1000, 480, -480},
                 {0x1000, 0x100, 0x1000 - 480, 480},
                 {0xff00, 0x180, 0xff00 + 480, -480}, /* the short way */
                 {0x100, 0xfe80, 0x100 - 480, 480},
                 {0xff80, 0x40, 0x40, -0xc0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_car(0, 200.0F);
        bend_at = 100.0F;
        bend = cases[i].bend;
        CAR_BODY->ang.y = cases[i].from;
        car_follow_road(CAR_TASK);
        CHECK_NEAR((Sint16)(CAR_BODY->ang.y - cases[i].to), 0, 1.0F);
        CHECK_NEAR(FORCE->turn.y, cases[i].turn, 1.0F);
    }
}

TEST(a_car_counts_itself_through_the_crossings)
{
    static const struct {
        int from;
        Float at, past;
        int to, first, second;
    } cases[] = {
        {ROAD_ELSEWHERE, 1500.0F, 1501.0F, ROAD_FIRST_STOP, 0, 0},
        {ROAD_FIRST_STOP, 1580.0F, 1581.0F, ROAD_FIRST_CROSSING, 1, 0},
        {ROAD_FIRST_CROSSING, 1850.0F, 1851.0F, ROAD_PAST_FIRST, -1, 0},
        {ROAD_PAST_FIRST, 2000.0F, 2001.0F, ROAD_CHANGE, 0, 0},
        {ROAD_CHANGE, 2460.0F, 2461.0F, ROAD_SECOND_STOP, 0, 0},
        {ROAD_SECOND_STOP, 2560.0F, 2561.0F, ROAD_SECOND_CROSSING, 0, 1},
        {ROAD_SECOND_CROSSING, 2840.0F, 2841.0F, ROAD_ELSEWHERE, 0, -1}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_car(1, 0.0F);
        DRIVE->place = cases[i].from;
        CAR_KIND(CAR_BODY) = CAR_POLICE;
        CAR_DISTANCE(CAR_BODY) = cases[i].at;
        car_follow_road(CAR_TASK);
        CHECK_INT(DRIVE->place, cases[i].from);
        CAR_DISTANCE(CAR_BODY) = cases[i].past;
        car_follow_road(CAR_TASK);
        CHECK_INT(DRIVE->place, cases[i].to);
        CHECK_INT(first_crossing_cars, cases[i].first);
        CHECK_INT(second_crossing_cars, cases[i].second);
        CHECK_INT(CAR_KIND(CAR_BODY),
                  cases[i].to == ROAD_CHANGE ? CAR_PLAIN : CAR_POLICE);
    }
    begin_car(1, 0.0F);
    CAR_DISTANCE(CAR_BODY) = 1600.0F; /* past the stop it is not found */
    car_follow_road(CAR_TASK);
    CHECK_INT(DRIVE->place, ROAD_ELSEWHERE);
}

TEST(its_wheels_turn_with_its_speed)
{
    begin_car(0, 100.0F);
    DRIVE->frame = 8.0F;
    CAR_SPEED(CAR_BODY) = 2.0F;
    car_follow_road(CAR_TASK);
    CHECK_NEAR(DRIVE->frame, 8.8F, 1e-4F);
    DRIVE->frame = 9.5F;
    car_follow_road(CAR_TASK);
    CHECK_NEAR(DRIVE->frame, 0.3F, 1e-4F);
}

/* ---- a car drives ------------------------------------------------------- */

/* the car's speed after a step of car_drive from speed */
static Float driven(Float speed)
{
    CAR_SPEED(CAR_BODY) = speed;
    car_drive(CAR_TASK);
    return CAR_SPEED(CAR_BODY);
}

TEST(a_car_nears_its_kinds_speed)
{
    static const Float tops[4] = {2.4F, 2.0F, 3.5F, 2.4F};
    int kind;

    for (kind = 0; kind < 4; kind++) {
        begin_car(0, 100.0F);
        CAR_SPEED(CHILD(2)) = 9.0F;
        CAR_KIND(CAR_BODY) = (Uint8)kind;
        CHECK_NEAR(driven(1.0F), 1.0F + (tops[kind] - 1.0F) * 0.01F, 1e-5F);
        CHECK_NEAR(CAR_DISTANCE(CAR_BODY), 101.0F + (tops[kind] - 1.0F) * 0.01F,
                   1e-3F);
        CHECK_FLOAT(driven(tops[kind]), tops[kind]);
        CHECK_FLOAT(driven(tops[kind] + 5.0F), tops[kind]);
    }
    begin_car(0, 100.0F);
    CAR_SPEED(CHILD(2)) = 9.0F;
    car_kinds[0].speed = 20.0F;
    CHECK_NEAR(driven(0.0F), 0.08F, 1e-5F); /* the most it gains */
    car_kinds[0].speed = 2.4F;
}

TEST(a_car_slows_for_a_bend)
{
    static const struct {
        Float half; /* of the bend, in degrees */
        Float aim;
    } cases[] = {{3.0F, 2.4F}, {4.5F, 1.6F}, {5.4F, 1.2F}, {6.0F, 0.8F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_car(0, 100.0F);
        CAR_SPEED(CHILD(2)) = 9.0F;
        bend_at = 190.0F; /* at the middle of the three it looks at */
        bend = (Angle)(cases[i].half * 2.0F * 65536.0F / 360.0F);
        CHECK_NEAR(driven(0.5F), 0.5F + (cases[i].aim - 0.5F) * 0.01F, 1e-5F);
        CHECK_NEAR(driven(2.4F), 2.4F + (cases[i].aim - 2.4F) * 0.04F, 1e-5F);
    }
}

TEST(a_car_keeps_behind_the_one_ahead)
{
    begin_car(0, 100.0F);
    CAR_SPEED(CHILD(2)) = 1.0F;
    CAR_DISTANCE(CHILD(2)) = 234.0F; /* 134 off, within 1 * 80 + 55 */
    CHECK_NEAR(driven(1.0F), 1.0F - 6.0F / 134.0F * 0.04F, 1e-5F);
    begin_car(0, 100.0F);
    CAR_SPEED(CHILD(2)) = 1.0F;
    CAR_DISTANCE(CHILD(2)) = 236.0F;
    CHECK_NEAR(driven(1.0F), 1.014F, 1e-5F);
    begin_car(0, 2750.0F); /* over the road's end */
    CAR_SPEED(CHILD(2)) = 1.0F;
    CAR_DISTANCE(CHILD(2)) = 50.0F;
    CHECK_NEAR(driven(1.0F), 1.0F - 0.06F * 0.04F, 1e-5F);
    CHECK(asked[samples - 1] < 200.0F); /* it looks past the end too */
    begin_car(0, 100.0F);
    CAR_SPEED(CHILD(2)) = 5.0F; /* a faster one doesn't slow it */
    CAR_DISTANCE(CHILD(2)) = 110.0F;
    CHECK_NEAR(driven(1.0F), 1.014F, 1e-5F);
}

TEST(the_light_holds_a_car_at_its_stop)
{
    static const struct {
        int place, light;
        Bool held;
    } cases[] = {{ROAD_FIRST_STOP, LIGHT_FIRST, FALSE},
                 {ROAD_FIRST_STOP, LIGHT_SECOND, TRUE},
                 {ROAD_FIRST_STOP, LIGHT_CLEAR_FIRST, TRUE},
                 {ROAD_SECOND_STOP, LIGHT_SECOND, FALSE},
                 {ROAD_SECOND_STOP, LIGHT_FIRST, TRUE},
                 {ROAD_SECOND_STOP, LIGHT_CLEAR_SECOND, TRUE},
                 {ROAD_FIRST_CROSSING, LIGHT_SECOND, FALSE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_car(1, 100.0F);
        CAR_SPEED(CHILD(2)) = 9.0F;
        DRIVE->place = cases[i].place;
        traffic_light = cases[i].light;
        CHECK_NEAR(driven(1.0F), cases[i].held ? 0.96F : 1.014F, 1e-5F);
    }
}

TEST(a_car_stops_for_a_player_ahead)
{
    static const struct {
        Float ahead; /* the player's place, along the road from the car */
        Bool touch;
        Float speed, after;
        int mode;
    } cases[] = {
        {48.0F, FALSE, 1.0F, 0.96F, CAR_DRIVE}, /* 22 from the point ahead */
        {48.0F, FALSE, 1.3F, 1.248F, CAR_BRAKE},
        {48.0F, FALSE, 1.2F, 1.152F, CAR_DRIVE},
        {4.0F, FALSE, 1.3F, 1.248F, CAR_BRAKE},
        {2.0F, FALSE, 1.3F, 1.311F, CAR_DRIVE}, /* beside its nose */
        {2.0F, TRUE, 1.3F, 1.248F, CAR_BRAKE},
        {51.0F, TRUE, 1.3F, 1.311F, CAR_DRIVE},
        {-49.0F, TRUE, 1.0F, 0.96F, CAR_DRIVE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_car(0, 100.0F);
        CAR_SPEED(CHILD(2)) = 9.0F;
        car_follow_road(CAR_TASK);
        hero.pos = CAR_BODY->pos;
        hero.pos.x -= cases[i].ahead;
        CAR_BODY->flags = cases[i].touch ? COLLISION_TOUCHING : 0;
        CHECK_NEAR(driven(cases[i].speed), cases[i].after, 1e-5F);
        CHECK_INT(CAR_BODY->mode, cases[i].mode);
        CHECK_LOG(cases[i].mode == CAR_BRAKE ? "sound 21d;" : "");
    }
}

TEST(a_new_lap_brings_a_new_kind)
{
    begin_car(0, 2799.0F);
    CAR_SPEED(CHILD(2)) = 9.0F;
    CAR_KIND(CAR_BODY) = CAR_POLICE;
    driven(2.0F);
    CHECK_FLOAT(CAR_DISTANCE(CAR_BODY), 1.0F);
    CHECK_INT(CAR_KIND(CAR_BODY), CAR_PLAIN);
}

TEST(a_new_kind_comes_by_chance)
{
    static const struct {
        Float pick, paint;
        int kind, color;
    } cases[] = {
        {0.0F, 0.99F, CAR_PLAIN, 5},        {0.39F, 0.0F, CAR_PLAIN, 0},
        {0.41F, 0.51F, CAR_LIKE_PARKED, 3}, {0.79F, 0.49F, CAR_LIKE_PARKED, 2},
        {0.81F, 0.99F, CAR_TAXI, 0},        {0.94F, 0.99F, CAR_TAXI, 0},
        {0.96F, 0.99F, CAR_POLICE, 0}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_car(0, 0.0F);
        roll_all(cases[i].paint);
        rolls[0] = cases[i].pick;
        car_pick_kind(CAR_BODY);
        CHECK_INT(CAR_KIND(CAR_BODY), cases[i].kind);
        CHECK_INT(CAR_COLOR(CAR_BODY), cases[i].color);
        CHECK_PTR(CAR(CAR_BODY)->solid->model, &solid_models[cases[i].kind]);
    }
}

TEST(a_braking_car_dips_waits_and_drives_on)
{
    int i;

    begin_car(0, 2799.5F);
    CAR_BODY->mode = CAR_BRAKE;
    CAR_BODY->timer = 7;
    CAR_SPEED(CAR_BODY) = 0.9F;
    car_brake(CAR_TASK);
    CHECK_NEAR(CAR_SPEED(CAR_BODY), 0.7F, 1e-5F);
    CHECK_INT(DRIVE->dip, 53);
    CHECK_NEAR(CAR_DISTANCE(CAR_BODY), 0.2F, 1e-3F); /* round the lap */
    for (i = 0; i < 4; i++) {
        car_brake(CAR_TASK);
    }
    CHECK_FLOAT(CAR_SPEED(CAR_BODY), 0.0F);
    CHECK_INT(DRIVE->dip, 265);
    CHECK_INT(CAR_BODY->timer, 0);
    car_brake(CAR_TASK);
    CHECK_INT(DRIVE->dip, 65);
    car_brake(CAR_TASK);
    CHECK_INT(DRIVE->dip, 0);
    for (i = 2; i < 50; i++) {
        car_brake(CAR_TASK);
    }
    CHECK_INT(CAR_BODY->mode, CAR_BRAKE);
    car_brake(CAR_TASK);
    CHECK_INT(CAR_BODY->mode, CAR_DRIVE);
    CHECK_INT(CAR_BODY->timer, 0);
}

/* ---- a car and player 0 ------------------------------------------------- */

TEST(a_cars_solid_goes_with_it)
{
    NJS_OBJECT *solid;

    begin_car(0, 100.0F);
    solid = CAR(CAR_BODY)->solid;
    CAR_BODY->pos.x = 10.0F;
    CAR_BODY->pos.y = 20.0F;
    CAR_BODY->pos.z = 30.0F;
    CAR_BODY->ang.x = 1;
    CAR_BODY->ang.y = 2;
    CAR_BODY->ang.z = 3;
    hero.pos = CAR_BODY->pos;
    hero.pos.y += 29.0F; /* its radius, 10, plus 20 */
    car_collide(CAR_TASK);
    CHECK_FLOAT(solid->pos[0], 10.0F);
    CHECK_FLOAT(solid->pos[1], 20.0F);
    CHECK_FLOAT(solid->pos[2], 30.0F);
    CHECK_INT(solid->ang[0], 1);
    CHECK_INT(solid->ang[1], 2);
    CHECK_INT(solid->ang[2], 3);
    CHECK(CAR_BODY->flags & WORLD_TESTED);
    hero.pos.y += 2.0F;
    car_collide(CAR_TASK);
    CHECK(!(CAR_BODY->flags & WORLD_TESTED));
}

TEST(a_fast_car_would_fling_a_player_from_its_second_shape)
{
    static const struct {
        int shape, kind, flags;
        Float speed, hero_x;
        int hero_ang;
        Bool flies;
    } cases[] = {
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 2.0F, 0.0F, 0, TRUE},
        {0, COLLISION_PLAYER, COLLISION_TOUCHING, 2.0F, 0.0F, 0, FALSE},
        {1, COLLISION_OBJECT, COLLISION_TOUCHING, 2.0F, 0.0F, 0, FALSE},
        {1, COLLISION_PLAYER, 0, 2.0F, 0.0F, 0, FALSE},
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 1.0F, 9.0F, 0, FALSE},
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 1.3F, 0.0F, 0, FALSE},
        /* what counts is how fast the two close */
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 2.0F, 1.0F, 0, FALSE},
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 1.3F, 1.0F, 0x8000, TRUE},
        {1, COLLISION_PLAYER, COLLISION_TOUCHING, 1.3F, 1.0F, 0x4000, TRUE},
    };
    int i;

    for (i = 0; i < 9; i++) {
        begin_car(0, 100.0F);
        toucher.kind = (Uint8)cases[i].kind;
        CAR_BODY->collision->hit = &toucher;
        CAR_BODY->collision->own_shape = (Sint16)cases[i].shape;
        CAR_BODY->flags = (Sint16)cases[i].flags;
        CAR_SPEED(CAR_BODY) = cases[i].speed;
        hero_motion.speed.x = cases[i].hero_x;
        hero.ang.y = cases[i].hero_ang;
        car_collide(CAR_TASK);
        CHECK_LOG(cases[i].flies ? "fling;sound 21e;" : "");
    }
}

TEST(a_flung_player_keeps_the_nearer_facing)
{
    begin_car(0, 100.0F);
    CAR_BODY->ang.y = 0x3000;
    hero.ang.y = 0x1000;
    car_hit_player(CAR_BODY);
    CHECK_INT(flung_ang, 0x1000);
    CHECK_FLOAT(flung.x, 2.7F);
    CHECK_FLOAT(flung.y, 2.4F);
    CHECK_FLOAT(flung.z, 0.0F);
    CHECK_FLOAT(hero.pos.y, 1.0F);
    hero.ang.y = 0x9000;
    car_hit_player(CAR_BODY);
    CHECK_INT(flung_ang, 0x9000);
    CHECK_FLOAT(flung.x, -2.7F);
}

TEST(a_car_carries_the_player_on_it)
{
    struct task_force *force;

    begin_car(0, 100.0F);
    force = FORCE;
    CAR_BODY->pos.x = 10.0F;
    DRIVE->last_pos.x = 12.0F;
    DRIVE->last_pos.y = 1.0F;
    DRIVE->last_pos.z = -1.0F;
    hero.pos.x = 30.0F; /* 20 along the car */
    hero.pos.y = 5.0F;
    hero.pos.z = 0.0F;
    force->turn.y = -0x4000; /* the car has turned a quarter */
    car_carry(CAR_TASK);
    CHECK_NEAR(force->speed.x, -22.0F, 1e-3F);
    CHECK_NEAR(force->speed.y, -1.0F, 1e-3F);
    CHECK_NEAR(force->speed.z, -19.0F, 1e-3F);
}

TEST(a_step_draws_the_car_then_moves_it)
{
    begin_car(0, 100.0F);
    _nj_far_clip_ = 1000.0F;
    CAR_BODY->pos.x = -99.0F;
    CAR_BODY->pos.y = 3.0F;
    hero.pos.z = 0.0F;
    view.pos.z = 0.0F;
    hero.pos.x = 5000.0F;
    FORCE->speed.x = 77.0F;
    car_mark.index = 5;
    registered = 0;
    CAR_TASK->step(CAR_TASK);
    CHECK_INT(car_mark.index, -1);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(CAR_BODY->pos.x, -100.0F);
    CHECK_FLOAT(FORCE->speed.x, -1.0F);
    CHECK_FLOAT(FORCE->speed.y, 0.0F);
    CHECK(CAR_DISTANCE(CAR_BODY) > 101.0F);
    CHECK_INT(registered, 1);
    CAR_BODY->mode = CAR_BRAKE;
    CAR_SPEED(CAR_BODY) = 1.0F;
    CAR_TASK->step(CAR_TASK);
    CHECK_NEAR(CAR_SPEED(CAR_BODY), 0.8F, 1e-5F);
}

/* ---- a car's draw ------------------------------------------------------- */

static void begin_draw(void)
{
    begin_car(0, 100.0F);
    view.pos.z = 0.0F;
}

TEST(a_car_far_off_or_out_of_view_draws_nothing)
{
    begin_draw();
    _nj_far_clip_ = 100.0F;
    CAR_BODY->pos.x = 101.0F;
    car_draw(CAR_TASK);
    CHECK_INT(draws + shadows, 0);
    CAR_BODY->pos.x = 99.0F;
    unseen = TRUE;
    car_draw(CAR_TASK);
    CHECK_INT(draws + shadows, 0);
    unseen = FALSE;
    car_draw(CAR_TASK);
    CHECK_INT(draws, 1);
    CHECK_INT(shadows, 1);
}

TEST(a_car_draws_from_its_middle_and_dips_as_it_brakes)
{
    begin_draw();
    _nj_far_clip_ = 1000.0F;
    CAR_BODY->pos.y = 7.0F;
    CAR_BODY->ang.y = 0x4000;
    DRIVE->frame = 4.5F;
    DRIVE->dip = 0x4000;
    car_draw(CAR_TASK);
    CHECK_NEAR(shadow_at.x, 0.0F, 1e-3F);
    CHECK_NEAR(shadow_at.y, 7.2F, 1e-3F);
    CHECK_NEAR(shadow_at.z, -13.0F, 1e-3F);
    CHECK_NEAR(drawn_at.z, -13.0F, 1e-3F);
    CHECK_NEAR(drawn_at.y, 7.0F, 1e-3F);
    CHECK_NEAR(drawn_ahead.z, -14.0F, 1e-3F);
    CHECK_FLOAT(drawn_frame, 4.5F);
    CAR_BODY->mode = CAR_BRAKE;
    car_draw(CAR_TASK);
    CHECK_NEAR(drawn_ahead.y, 8.0F, 1e-3F);
}

TEST(each_color_has_its_own_paint)
{
    static const Uint32 colors[6] = {9, 11, 8, 6, 12, 7};
    NJS_ACTION *seen[12];
    int kind, color, i;

    begin_draw();
    _nj_far_clip_ = 1000.0F;
    for (i = 0; i < 12; i++) {
        kind = i < 6 ? CAR_PLAIN : CAR_LIKE_PARKED;
        color = i % 6;
        CAR_KIND(CAR_BODY) = (Uint8)kind;
        CAR_COLOR(CAR_BODY) = (Sint8)color;
        car_draw(CAR_TASK);
        seen[i] = drawn;
        CHECK(drawn != actions[kind]);
        CHECK_PTR(drawn->motion, &motions[kind]);
        CHECK_INT(
            drawn->object->model->mats[kind == CAR_PLAIN ? 0 : 2].attr_texId,
            colors[color]);
        CHECK_INT(drawn->object->model->mats[1].attr_texId, 101);
        CHECK_INT(drawn->object->model->mats[8].attr_texId, 108);
        CHECK_INT(paints[kind][0].attr_texId, 100);
        CHECK_INT(paints[kind][2].attr_texId, 102);
    }
    CAR_KIND(CAR_BODY) = CAR_PLAIN;
    CAR_COLOR(CAR_BODY) = 3;
    car_draw(CAR_TASK);
    CHECK_PTR(drawn, seen[3]); /* made once */
    CAR_COLOR(CAR_BODY) = 6;
    car_draw(CAR_TASK);
    CHECK_PTR(drawn, actions[CAR_PLAIN]);
    CAR_COLOR(CAR_BODY) = -1;
    car_draw(CAR_TASK);
    CHECK_PTR(drawn, actions[CAR_PLAIN]);
    for (kind = CAR_POLICE; kind <= CAR_TAXI; kind++) {
        CAR_KIND(CAR_BODY) = (Uint8)kind;
        CAR_COLOR(CAR_BODY) = 0;
        car_draw(CAR_TASK);
        CHECK_PTR(drawn, actions[kind]);
    }
}

TEST(the_headlights_burn_at_night_and_the_tail_lights_as_it_brakes)
{
    static const struct {
        int day, mode, lights;
    } cases[] = {{TIME_DAY, CAR_DRIVE, 0},     {TIME_DAY, CAR_BRAKE, 2},
                 {TIME_EVENING, CAR_DRIVE, 2}, {TIME_NIGHT, CAR_DRIVE, 2},
                 {TIME_NIGHT, CAR_BRAKE, 4},   {3, CAR_BRAKE, 0}};
    int i, k;

    for (i = 0; i < 6; i++) {
        begin_draw();
        _nj_far_clip_ = 1000.0F;
        for (k = 0; k < 6; k++) {
            car_headlights[CAR_TAXI][k] = (Float)k + 1.0F;
            car_tail_lights[CAR_TAXI][k] = (Float)k + 21.0F;
        }
        CAR_KIND(CAR_BODY) = CAR_TAXI;
        CAR_BODY->mode = (Sint8)cases[i].mode;
        CAR_BODY->pos.x = 50.0F;
        CAR_BODY->ang.y = 0x8000;
        day = cases[i].day;
        car_draw(CAR_TASK);
        CHECK_INT(glared, cases[i].lights);
        k = 0;
        if (cases[i].day == TIME_EVENING || cases[i].day == TIME_NIGHT) {
            CHECK_NEAR(glares[0].pos.x, 50.0F - 14.0F, 1e-2F);
            CHECK_NEAR(glares[0].pos.y, 2.0F, 1e-2F);
            CHECK_NEAR(glares[0].pos.z, -3.0F, 1e-2F);
            CHECK_NEAR(glares[1].pos.x, 50.0F - 17.0F, 1e-2F);
            CHECK_NEAR(glares[1].pos.y, 5.0F, 1e-2F);
            CHECK_NEAR(glares[0].dir.x, 1.0F, 1e-3F); /* the front, turned */
            CHECK_FLOAT(glares[0].size, 1.6F);
            CHECK_FLOAT(glares[1].green, 1.0F);
            k = 2;
        }
        if (glared > k) {
            CHECK_NEAR(glares[k].pos.x, 50.0F - 34.0F, 1e-2F);
            CHECK_NEAR(glares[k + 1].pos.y, 25.0F, 1e-2F);
            CHECK_NEAR(glares[k].dir.x, -1.0F, 1e-3F);
            CHECK_FLOAT(glares[k].size, 0.4F);
            CHECK_FLOAT(glares[k].green, 0.2F);
        }
    }
}
