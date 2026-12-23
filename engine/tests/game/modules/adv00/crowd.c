/* modules/adv00/crowd.c: Station Square's people: the crowd task over the
 * acts, and the routes, at whose ends the walkers turn back. the cases it
 * shares with the past's are in crowd_cases.h */
#include "check.h"

#include "object/common.h"

/* with 64-bit pointers walker_work's fields lie elsewhere than task_work's,
 * and no person would start. the port keeps the records' pointers 32 bits
 * wide, as the --m32 build does, which tests the game's own check */
#if __SIZEOF_POINTER__ == 8
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) 1
#endif

#include "adv00/crowd.c"

#define SPEED (0.34F * 1.9F) /* the first model's, each frame */
#define WALK_RATE 1.0F /* its walk's motion frames */
#define LIFT 9.8067F
#define EYE 16.4F
#define WAIST 3.0F
#define WAIST_HEIGHT 8.5F
#define LABELS 4 /* its update's */
#define ROAD_POINTS 59
#define STANDING MOVE_STAND_A
#define TALKING MOVE_TALK_A
#define STAND_MOTION (&dat_0cb0c214)
#define TALK_MOTION (&dat_0cb0dbfc)
#define WALK_MOTION (&dat_0cb0b2c8)
#define KNOCK_MOTION (&dat_0cb0f878)
#define ROUTE_ACT 0
#define SHADOW_DRAW shadow_draw_person
#define SCRIPT_TABLE station_square_script_table
#define MESSAGES_LOAD station_square_messages_load
#define PEOPLE_PLACE station_square_people_place
#define PEOPLE_REMOVE station_square_people_remove

#include "modules/adv00/crowd_cases.h"

TEST(each_character_reads_its_messages)
{
    static const char *const files[CHARACTER_COUNT] = {
        "ss_mes_s.bin", "none",         "ss_mes_m.bin", "ss_mes_k.bin",
        "none",         "ss_mes_a.bin", "ss_mes_e.bin", "ss_mes_b.bin",
    };
    static struct script_row rows[1];
    char expected[128];
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        begin();
        character = i;
        stage = 2; /* an act of no route */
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
    stage = 2;
    character = CHARACTER_KNUCKLES;
    event_flags[FLAG_LAST_STORY] = 1;
    read_result = -1;
    MESSAGES_LOAD();
    CHECK_LOG("read ss_mes_l.bin;no lines;table;place;");
    event_flags[FLAG_LAST_STORY] = 0;
}

TEST(each_act_has_its_own_route)
{
    static const struct {
        const char *log;
        int walkers, points;
    } acts[6] = {{"place;read ss_path_o.bin;", 15, 59},
                 {"place;read ss_path_c.bin;", 6, 31},
                 {"place;", 0, 0},
                 {"place;read ss_path_s.bin;", 15, 66},
                 {"place;", 0, 0},
                 {"place;", 0, 0}};
    struct crowd *crowd;
    int i;

    begin();
    stage = 5;
    MESSAGES_LOAD();
    crowd = nodes[0].task.extra;
    for (i = 0; i < 6; i++) {
        fight_log[0] = 0;
        stage = (Uint16)i;
        step(&nodes[0].task);
        CHECK_LOG("remove;");
        CHECK_INT(live, 1);
        made = 1;
        step(&nodes[0].task);
        CHECK_LOG(acts[i].log);
        CHECK_INT(crowd->act, i);
        CHECK_INT(made, acts[i].walkers != 0 ? acts[i].walkers + 2 : 1);
        if (acts[i].walkers != 0) {
            route_task = crowd->route;
            CHECK_INT(ROUTE->walkers, acts[i].walkers);
            CHECK_INT(ROUTE->count, acts[i].points);
            CHECK_INT(route_length(), acts[i].walkers);
        }
    }
}

TEST(walkers_start_toward_the_farther_end)
{
    struct walker_place *place;
    int i;

    begin();
    route_task = crowd_route_create(0);
    CHECK_INT(route_length(), 15);
    for (i = 0, place = ROUTE->first; i < 15; i++, place = place->next) {
        CHECK_FLOAT(place->along, 38.0F * (Float)i); /* 580 / 15 */
        CHECK_INT(place->way, 38 * i < 290 ? 1 : -1);
    }
}

TEST(the_casinos_walkers_are_of_their_own_models)
{
    static const int kinds[6] = {4, 4, 4, 0, 4, 4};
    static const int rows[6] = {2, 7, 12, 13, 19, 31};
    int i;

    begin();
    stage = 1;
    route_task = crowd_route_create(1);
    for (i = 0; i < 6; i++) { /* from the last to the first */
        struct task *task = &nodes[6 - i].task;

        CHECK_PTR(WALKER_OF(task)->kind, &walker_kinds[kinds[i]]);
        CHECK_FLOAT(WALKER(task)->row, (Float)(30 + rows[i]));
    }
}

TEST(at_the_routes_ends_a_walker_turns_back)
{
    static const struct {
        int along, way;
        Float past, switch_end, target;
        int point;
    } cases[] = {{105, 1, 110.5F, 109.5F, -100.0F, 9},
                 {5, -1, -0.5F, 0.5F, -10.0F, 2}};
    int i;

    for (i = 0; i < 2; i++) {
        struct task *task;

        begin_route();
        task = walker_at(cases[i].along, 4, cases[i].way);
        PLACE(task)->along = cases[i].past;
        PLACE(task)->point = i == 0 ? 11 : 0;
        CHECK(walker_walk(task));
        CHECK_INT(PLACE(task)->way, -cases[i].way);
        CHECK_FLOAT(PLACE(task)->along, cases[i].past);
        CHECK(PLACE(task)->switching);
        CHECK_FLOAT(PLACE(task)->switch_end, cases[i].switch_end);
        CHECK_INT(PLACE(task)->point, cases[i].point);
        CHECK_FLOAT(PLACE(task)->target.x, cases[i].target);
        CHECK_FLOAT(PLACE(task)->target.y, 20.0F);
        CHECK_FLOAT(WALKER(task)->frame, 0.0F); /* it doesn't move */
    }
    CHECK_INT(walk_next_point(11, 1, 12), -1);
    CHECK_INT(walk_next_point(0, -1, 12), -1);
    CHECK_INT(walk_next_point(10, 1, 12), 11);
    CHECK_INT(walk_next_point(1, -1, 12), 0);
}

TEST(only_walkers_within_ten_and_ahead_make_a_crowd)
{
    struct task *task;
    int k;

    begin_route();
    task = walker_at(50, 0, 1);
    for (k = 0; k < 3; k++) {
        walker_at(52 + (4 * k), 4, 1);
    }
    walker_at(49, 4, 1);
    CHECK_INT(walker_count_near(PLACE(task), 1, 10.1F), 3);
    CHECK_INT(walker_count_near(PLACE(task), 1, 10.0F), 2);
    CHECK_INT(walker_count_near(PLACE(task), -1, 10.0F), 1);
    CHECK_INT(walker_count_near(PLACE(task), 1, 1.0F), 0);
}

TEST(alone_on_the_route_a_walker_keeps_its_lane)
{
    struct task *task;

    begin_route();
    task = walker_at(50, 2, 1);
    walker_at(40, 2, 1); /* one behind doesn't count */
    walker_keep_apart(task);
    CHECK_INT(PLACE(task)->lane, 2);
    PLACE(task)->way = -1;
    walker_keep_apart(task);
    CHECK_INT(PLACE(task)->lane, 1);
}

TEST(after_an_event_new_walkers_replace_the_old)
{
    int i;

    begin();
    route_task = crowd_route_create(0);
    event_on = TRUE;
    step(route_task);
    CHECK_PTR(route_task->step, route_wait);
    step(route_task);
    CHECK_INT(registered, 0);
    event_on = FALSE;
    step(route_task);
    CHECK_PTR(route_task->step, route_step);
    CHECK_INT(made, 31);
    for (i = 1; i < 31; i++) {
        CHECK_INT(nodes[i].alive, i > 15);
    }
    CHECK_INT(ROUTE->walkers, 15);
    CHECK_INT(route_length(), 15);
    CHECK_INT(live, 2 + (3 * 15));
}

/* rand's share of its range */
static void roll(Float share)
{
    next_rand = (int)(share * ((Float)RAND_MAX + 1.0F));
}

TEST(it_stands_in_one_of_three_moves)
{
    static const struct {
        Float share;
        int move;
    } cases[] = {{0.0F, MOVE_STAND_A},  {0.33F, MOVE_STAND_A},
                 {0.34F, MOVE_STAND_B}, {0.66F, MOVE_STAND_B},
                 {0.67F, MOVE_STAND_C}, {0.999F, MOVE_STAND_C}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        roll(cases[i].share);
        CHECK_INT(WALKER_OF(person_at(0.0F, 0.0F))->move, cases[i].move);
    }
}

TEST(a_standing_move_changes_one_time_in_ten)
{
    struct task *task;
    int i, k;

    for (k = 0; k < 2; k++) {
        begin();
        task = person_at(0.0F, 0.0F);
        WALKER_OF(task)->move = WALKER_OF(task)->next_move = MOVE_STAND_C;
        dat_0cb0d3a0.nbFrame = 11;
        roll(k == 0 ? 0.09F : 0.11F);
        for (i = 0; i < 21; i++) {
            CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND_C);
            step(task);
        }
        CHECK_INT(WALKER_OF(task)->next_move,
                  k == 0 ? MOVE_STAND_A : MOVE_STAND_C);
    }
}

TEST(it_talks_in_one_of_two_moves)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct task *task;

        begin();
        task = person_at(0.0F, 0.0F);
        next_rand = i;
        WALKER(task)->talking = TRUE;
        step(task);
        CHECK_INT(WALKER_OF(task)->next_move, MOVE_TALK_A + i);
        *shown = 0; /* either ends with its lines */
        WALKER_OF(task)->move = MOVE_TALK_A + i;
        fight_log[0] = 0;
        step(task);
        CHECK_LOG("talk ends;look away;shadow;");
        CHECK_INT(WALKER_OF(task)->next_move, MOVE_STAND_A);
    }
}
