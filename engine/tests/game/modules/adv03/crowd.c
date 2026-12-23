/* modules/adv03/crowd.c: the past's echidnas: the crowd task over the acts,
 * and the route, whose ends join. the cases it shares with Station Square's
 * are in crowd_cases.h */
#include "check.h"

#include "object/common.h"

/* with 64-bit pointers walker_work's fields lie elsewhere than task_work's,
 * and no person would start. the port keeps the records' pointers 32 bits
 * wide, as the --m32 build does, which tests the game's own check */
#if __SIZEOF_POINTER__ == 8
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) 1
#endif

#include "adv03/crowd.c"

#define SPEED 0.96F /* the first model's, each frame */
#define WALK_RATE 0.5F /* its walk's motion frames */
#define LIFT 7.0F
#define EYE 8.0F
#define WAIST 4.0F
#define WAIST_HEIGHT 7.0F
#define LABELS 8 /* its step's and its update's */
#define ROAD_POINTS 72
#define STANDING MOVE_STAND
#define TALKING MOVE_TALK
#define STAND_MOTION (&dat_0c9db040)
#define TALK_MOTION (&dat_0c9d9ec4)
#define WALK_MOTION (&dat_0c9d8d48)
#define KNOCK_MOTION (&dat_0c9d7bec)
#define ROUTE_ACT 0
#define SHADOW_DRAW shadow_draw_person
#define SCRIPT_TABLE past_script_table
#define MESSAGES_LOAD past_messages_load
#define PEOPLE_PLACE past_people_place
#define PEOPLE_REMOVE past_people_remove

#include "modules/adv00/crowd_cases.h"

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

TEST(a_walkers_row_follows_the_peoples)
{
    begin_route();
    walker_at(50, 0, 1);
    CHECK_INT(picked_row, 30);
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
