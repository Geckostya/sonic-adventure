/* modules/adv02/crowd.c: Mystic Ruins' people: the crowd task over the acts,
 * and the jungle's walkers, each on a path of its own, over the ground. the
 * cases it shares with the other crowds are in crowd_cases.h */
#include "check.h"

#include "object/common.h"

/* with 64-bit pointers walker_work's fields lie elsewhere than task_work's,
 * and no person would start. the port keeps the records' pointers 32 bits
 * wide, as the --m32 build does, which tests the game's own check */
#if __SIZEOF_POINTER__ == 8
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) 1
#endif

#include "adv02/crowd.c"

#define CROWD_PATHS
#define SPEED 0.33F /* the first model's, each frame */
#define WALK_RATE 1.0F /* its walk's motion frames */
#define LIFT walker_kinds[walker_models[0].kind].lift
#define EYE walker_kinds[walker_models[0].kind].eye
#define WAIST walker_kinds[walker_models[0].kind].shape.radius
#define LABELS 4 /* its update's */
#define STANDING MOVE_STAND
#define TALKING MOVE_TALK
#define STAND_MOTION (&dat_0cb2fd10)
#define TALK_MOTION (&dat_0cb36b14)
#define WALK_MOTION (&dat_0cb324fc)
#define KNOCK_MOTION (&dat_0cb34c08)
#define ROUTE_ACT MYSTIC_RUINS_JUNGLE
#define ROAD_POINTS 0
#define SHADOW_DRAW mystic_ruins_shadow_draw_person
#define SCRIPT_TABLE mystic_ruins_script_table
#define MESSAGES_LOAD mystic_ruins_messages_load
#define PEOPLE_PLACE mystic_ruins_people_place
#define PEOPLE_REMOVE mystic_ruins_people_remove

/* path_mr.bin: two paths of four points, each point 10 on along -x and 5 up,
 * the second path 100 off in z. the paths hold their points' offsets */
struct path_file {
    struct walk_path paths[3];
    NJS_POINT3 points[2][4];
};

static void lay_road(void *dest, int count)
{
    struct path_file *file = dest;
    int i, k;

    (void)count;
    memset(file, 0, sizeof *file);
    for (i = 0; i < 2; i++) {
        file->paths[i].points =
            (NJS_POINT3 *)offsetof(struct path_file, points[i]);
        file->paths[i].count = 4;
        for (k = 0; k < 4; k++) {
            file->points[i][k].x = -10.0F * (Float)k;
            file->points[i][k].y = 5.0F * (Float)k;
            file->points[i][k].z = 100.0F * (Float)i;
        }
    }
}

#include "modules/adv00/crowd_cases.h"

static int file_size = 700;
static Float floor_y, floor_asked;

int loader_file_size(char *name)
{
    CHECK_STR(name, "path_mr.bin");
    return file_size;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    (void)x;
    (void)z;
    CHECK(slope != NULL);
    floor_asked = y;
    return floor_y;
}

/* the jungle's route, player 0 far enough not to stop a walker */
static void begin_jungle(void)
{
    begin();
    floor_y = -1000.0F;
    stage = MYSTIC_RUINS_JUNGLE;
    route_task = crowd_route_create(MYSTIC_RUINS_JUNGLE);
    fight_log[0] = 0;
}

/* the second path's walker, of the first model */
#define WALKER_TASK (&nodes[2].task)
#define WORK WALKER(WALKER_TASK)
#define WAY PLACE(WALKER_TASK)

TEST(each_character_reads_its_messages)
{
    static const char *const files[CHARACTER_COUNT] = {
        "mr_mes_s.bin", "none",         "mr_mes_m.bin", "mr_mes_k.bin",
        "none",         "mr_mes_a.bin", "mr_mes_e.bin", "mr_mes_b.bin",
    };
    static struct script_row rows[1];
    char expected[128];
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        begin();
        character = i;
        stage = 0; /* an act of no route */
        field_messages.table = rows;
        MESSAGES_LOAD();
        snprintf(expected, sizeof expected, "read %s;lines;table;place;",
                 files[i]);
        CHECK_LOG(expected);
        CHECK_INT(made, 1);
        CHECK_INT(nodes[0].level, 1);
    }
}

TEST(the_last_story_reads_messages_of_its_own)
{
    begin();
    stage = 0;
    character = CHARACTER_KNUCKLES;
    event_flags[FLAG_LAST_STORY] = 1;
    read_result = -1;
    MESSAGES_LOAD();
    CHECK_LOG("read mr_mes_l.bin;no lines;table;place;");
    event_flags[FLAG_LAST_STORY] = 0;
}

TEST(only_the_jungle_has_walkers)
{
    struct crowd *crowd;
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        stage = (Uint16)i;
        MESSAGES_LOAD();
        crowd = nodes[0].task.extra;
        CHECK_INT(made, i == MYSTIC_RUINS_JUNGLE ? 4 : 1);
        CHECK_INT(crowd->route != NULL, i == MYSTIC_RUINS_JUNGLE);
        fight_log[0] = 0;
        stage = 9;
        step(&nodes[0].task);
        CHECK_LOG("remove;");
        CHECK_PTR(crowd->route, NULL);
        CHECK_INT(live, 1);
    }
}

TEST(an_empty_path_file_makes_no_route)
{
    begin();
    file_size = 0;
    CHECK_PTR(crowd_route_create(MYSTIC_RUINS_JUNGLE), NULL);
    CHECK_INT(made, 0);
    CHECK_INT(live, 0);
}

TEST(each_path_gets_a_walker_at_its_start)
{
    int i;

    begin_jungle();
    CHECK_INT(made, 3);
    for (i = 0; i < 2; i++) {
        struct task *task = &nodes[i + 1].task;

        CHECK_NEAR(WALKER(task)->pos.x, 0.0F, 1e-6F);
        CHECK_FLOAT(WALKER(task)->pos.y, 0.0F);
        CHECK_FLOAT(WALKER(task)->pos.z, 100.0F * (Float)i);
        CHECK_INT(WALKER(task)->count, 4);
        CHECK_INT(WALKER_OF(task)->move, MOVE_WALK);
        CHECK_INT(PLACE(task)->way, 1);
        CHECK_INT(PLACE(task)->point, 0);
        CHECK_FLOAT(PLACE(task)->along, 0.0F);
        CHECK_INT(nodes[i + 1].collision.kind, COLLISION_OBJECT);
    }
    task_destroy(route_task);
    CHECK_INT(live, 0);
}

TEST(a_walker_without_room_or_lines_is_destroyed)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        /* the paths and the route, then its place, its record and its lines */
        allocations_left = i < 3 ? 2 + i : 100;
        row_has_lines = i < 3;
        route_task = crowd_route_create(MYSTIC_RUINS_JUNGLE);
        CHECK(route_task != NULL);
        CHECK(!nodes[1].alive);
        CHECK(!nodes[2].alive);
        CHECK_INT(live, 2);
    }
}

TEST(a_walker_climbs_as_its_path_does)
{
    int i;

    begin_jungle();
    WORK->ang_y = 0;
    for (i = 1; i <= 10; i++) {
        CHECK(walker_walk(WALKER_TASK));
        CHECK_NEAR(WORK->pos.x, -SPEED * (Float)i, 1e-3F);
        CHECK_NEAR(WORK->pos.y, 0.5F * SPEED * (Float)i, 1e-3F);
        CHECK_NEAR(WAY->along, 0.1F * SPEED * (Float)i, 1e-4F);
        CHECK_FLOAT(WORK->frame, (Float)i);
    }
    CHECK_INT(WAY->point, 1);
    frame_step = 1;
    CHECK(walker_walk(WALKER_TASK));
    CHECK_FLOAT(WORK->frame, 10.0F);
    frame_step = 0;
    while (WAY->along < 1.0F) {
        walker_walk(WALKER_TASK);
    }
    walker_walk(WALKER_TASK);
    CHECK_INT(WAY->point, 2);
    CHECK_FLOAT(WAY->target.x, -20.0F);
}

TEST(it_settles_on_a_floor_within_fifteen)
{
    static const struct {
        Float floor;
        Bool settles;
    } cases[] = {{-14.8F, TRUE},
                 {-14.9F, FALSE},
                 {3.0F, TRUE},
                 {15.1F, TRUE},
                 {15.2F, FALSE}};
    NJS_POINT3 target = {-10.0F, 5.0F, 0.0F};
    int i;

    for (i = 0; i < 5; i++) {
        NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
        Angle ang = 0;

        begin();
        floor_y = cases[i].floor;
        walker_go(&pos, &target, &ang, SPEED, 0.033F); /* to 0.165 up */
        CHECK_NEAR(floor_asked, 5.165F, 1e-4F);
        CHECK_NEAR(pos.y, cases[i].settles ? cases[i].floor : 0.165F, 1e-4F);
        CHECK_NEAR(pos.x, -SPEED, 1e-4F);
    }
}

TEST(it_turns_at_most_five_degrees_a_frame)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 target = {0.0F, 0.0F, 100.0F}; /* a quarter turn off */
    Angle ang = 0;

    begin();
    CHECK_INT(walker_turn(&pos, &target, 0), TURN_LIMIT);
    CHECK_INT(walker_turn(&pos, &target, 0x4000 - TURN_LIMIT + 1),
              TURN_LIMIT - 1);
    CHECK_INT(walker_turn(&pos, &target, 0x4000 + 100), -100);
    CHECK_INT(walker_turn(&pos, &target, 0x7000), -TURN_LIMIT);
    floor_y = -1000.0F;
    walker_go(&pos, &target, &ang, 2.0F, 0.0F);
    CHECK_INT(ang, TURN_LIMIT);
    CHECK_NEAR(pos.x, -2.0F * cosf(TURN_LIMIT * PI / 32768.0F), 1e-3F);
    CHECK_NEAR(pos.z, 2.0F * sinf(TURN_LIMIT * PI / 32768.0F), 1e-3F);
}

TEST(at_its_paths_ends_a_walker_turns_back)
{
    begin_jungle();
    WORK->pos.x = -30.0F;
    WORK->pos.y = 15.0F;
    WAY->along = 3.0F;
    WAY->point = 3;
    CHECK(walker_walk(WALKER_TASK));
    CHECK_INT(WAY->way, -1);
    CHECK_FLOAT(WAY->along, 3.0F);
    CHECK(WAY->switching);
    CHECK_FLOAT(WAY->switch_end, 2.0F);
    CHECK_INT(WAY->point, 1);
    CHECK_FLOAT(WAY->target.x, -20.0F);
    /* the game's slip: on the turn the target's y is the point's height, not
     * the rise to it, so the walker sinks at twice the path's slope */
    CHECK_FLOAT(WAY->target.y, 10.0F);
    CHECK_NEAR(WAY->advance, -0.1F * SPEED, 1e-5F);
    CHECK_FLOAT(WORK->frame, 0.0F); /* it doesn't move that step */
    WORK->pos.x = 0.0F;
    WAY->along = 0.0F;
    WAY->point = 0;
    CHECK(walker_walk(WALKER_TASK));
    CHECK_INT(WAY->way, 1);
    CHECK_FLOAT(WAY->switch_end, 1.0F);
    CHECK_INT(WAY->point, 2);
    CHECK_FLOAT(WAY->target.x, -10.0F);
}

TEST(the_turn_ends_past_its_end_and_aims_at_the_rise)
{
    begin_jungle();
    WAY->way = -1;
    WAY->point = 1;
    WAY->switching = TRUE;
    WAY->switch_end = 2.0F;
    WAY->along = 2.0F;
    WORK->pos.x = -20.0F;
    WORK->pos.y = 9.0F;
    WORK->distance2 = 90000.0F;
    walker_update(WALKER_TASK);
    CHECK(WAY->switching);
    WAY->along = 1.9F;
    walker_update(WALKER_TASK);
    CHECK(!WAY->switching);
    CHECK_FLOAT(WAY->target.x, -10.0F);
    CHECK_FLOAT(WAY->target.y, -4.0F);
}

TEST(a_place_on_a_path_is_a_point_of_it)
{
    static const struct {
        Float along;
        int way;
        Float x;
        int point;
    } cases[] = {{-1.0F, 1, -10.0F, 2}, {0.5F, -1, -10.0F, 0},
                 {1.0F, 1, -10.0F, 2},  {2.0F, 1, -20.0F, 3},
                 {2.0F, -1, -20.0F, 1}, {2.5F, 1, -20.0F, 3},
                 {9.0F, -1, -20.0F, 1}};
    NJS_POINT3 out;
    int i;

    begin_jungle();
    for (i = 0; i < 7; i++) {
        CHECK_INT(walker_find_point(WORK, &out, cases[i].along, cases[i].way),
                  cases[i].point);
        CHECK_FLOAT(out.x, cases[i].x);
        CHECK_FLOAT(out.y, -0.5F * cases[i].x);
    }
    CHECK_INT(walk_next_point(3, 1, 4), -1);
    CHECK_INT(walk_next_point(0, -1, 4), -1);
    CHECK_INT(walk_next_point(2, 1, 4), 3);
    CHECK_INT(walk_next_point(1, -1, 4), 0);
}

TEST(a_walker_stops_for_player_0_and_walks_on)
{
    static const struct {
        int next;
        Float distance;
        int after;
    } cases[] = {{MOVE_WALK, 14.9F, MOVE_STAND},
                 {MOVE_WALK, 15.1F, MOVE_WALK},
                 {MOVE_STAND, 24.9F, MOVE_STAND},
                 {MOVE_STAND, 25.1F, MOVE_WALK}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_jungle();
        WALKER_OF(WALKER_TASK)->next_move = cases[i].next;
        WORK->distance2 = cases[i].distance * cases[i].distance;
        WORK->frame = 3.0F;
        CHECK_INT(walker_update(WALKER_TASK), cases[i].next == cases[i].after);
        CHECK_INT(WALKER_OF(WALKER_TASK)->next_move, cases[i].after);
        if (cases[i].next != cases[i].after) {
            CHECK_FLOAT(WALKER_OF(WALKER_TASK)->last_frame, 3.0F);
            CHECK_FLOAT(WORK->frame, 0.0F);
            CHECK_FLOAT(WALKER_OF(WALKER_TASK)->blend, 1.0F / 30.0F);
        }
    }
}

TEST(after_an_event_new_walkers_replace_the_old)
{
    begin_jungle();
    event_on = TRUE;
    step(route_task);
    CHECK_PTR(route_task->step, route_wait);
    step(route_task);
    CHECK_INT(registered, 0);
    event_on = FALSE;
    step(route_task);
    CHECK_PTR(route_task->step, route_step);
    CHECK_INT(made, 5);
    CHECK(!nodes[1].alive);
    CHECK(!nodes[2].alive);
    CHECK(nodes[3].alive);
    CHECK_INT(live, 2 + (3 * 2));
}

TEST(the_second_picture_shows_half_the_next_step)
{
    begin_jungle();
    second_picture = TRUE;
    walker_draw(WALKER_TASK);
    CHECK_NEAR(drawing.at.x, -SPEED / 2.0F, 1e-3F);
    CHECK_NEAR(drawing.at.y, LIFT, 1e-4F); /* on its height as it was */
    CHECK_FLOAT(drawing.frame, 0.5F);
    CHECK_INT(WAY->point, 0);
    WAY->along = 3.0F; /* at its path's end it stays */
    WAY->point = 3;
    WORK->pos.x = -30.0F;
    walker_draw(WALKER_TASK);
    CHECK_NEAR(drawing.at.x, -30.0F, 1e-4F);
}
