/* modules/al_race/racer.c: a Chao in the race and what it is told */
#include "check.h"

#include "al_race/racer.c"

#include "src/object/objects.h"

static struct racer racer;
static struct alife_chao chao;
static struct race_path path;
static struct task thing; /* the item that asks */
static struct task_work thing_work;

static struct race_segment segments[17];
static NJS_POINT3 starts[5][8], targets[20];
const struct race_course race_course = {5, starts, NULL, segments, targets};
struct path *race_paths[3];
static struct path other;

static Angle off; /* how far the Chao faces off its target */
static Bool no_heading;
static int answer = 1;
static int followed = -1;
static Bool finish;
static Float along, distance_found;
static struct path *path_found;
static int located, located_mode;

int race_chao_angle_to_target(struct task *task, Angle *angle)
{
    *angle = off;
    return !no_heading;
}

int item_tell(struct task *task, struct task *other, Sint8 command, Sint8 kind)
{
    CHECK_PTR(task, task ? &thing : NULL);
    say("tell %d %d;", command, kind);
    return answer;
}

int race_get_followed_lane(int *lane)
{
    *lane = followed;
    return followed >= 0;
}

void race_path_locate(struct race_path *of, NJS_POINT3 *point,
                      struct race_path_position *position, int mode)
{
    position->path = path_found;
    position->along = along;
    position->distance = distance_found;
    located++;
    located_mode = mode;
}

int race_path_get_target(struct race_path *of, NJS_POINT3 *point)
{
    place(point, 7.0F, 8.0F, 9.0F);
    return finish;
}

Bool path_sample(struct path *of, struct path_sample *sample)
{
    place(&sample->pos, sample->distance, 0.0F, 0.0F);
    return TRUE;
}

static NJS_POINT3 rest;
static int rested = 1;

int palm_coconut_get_rest(NJS_POINT3 *pos, int lane)
{
    *pos = rest;
    return rested;
}

int race_chao_node_pos(NJS_POINT3 *pos, struct task_work *work,
                       struct alife_chao *of, int node)
{
    place(pos, node, 0.0F, 0.0F);
    return 1;
}

static void begin(int state)
{
    int i;

    world_begin();
    chao.task = SELF;
    racer_attach(&racer, WORK, &chao);
    racer_init(&racer, 3);
    racer.state = state;
    thing.work = &thing_work;
    for (i = 0; i < 17; i++) {
        segments[i].distance = (i + 1) * 10.0F;
    }
}

static void step(int steps)
{
    while (steps-- > 0) {
        racer_step(&racer, &path, 2);
    }
}

TEST(a_racer_has_its_chao_once_both_halves_ran)
{
    world_begin();
    racer_init(&racer, 1);
    CHECK_INT(racer_has_chao(&racer), 0);
    CHECK_PTR(racer_chao(&racer), NULL);
    CHECK_PTR(racer_work(&racer), NULL);
    racer_attach(&racer, WORK, &chao);
    CHECK_INT(racer_has_chao(&racer), 1);
    CHECK_PTR(racer_chao(&racer), &chao);
    CHECK_PTR(racer_work(&racer), WORK);
    racer_detach(&racer);
    CHECK_INT(racer.flags, 0);
    racer_attach(&racer, WORK, &chao);
    CHECK_INT(racer_has_chao(&racer), 0);
    racer_init(&racer, 1);
    CHECK_INT(racer_has_chao(&racer), 1);
    CHECK_PTR(racer.chao, &chao);
    chao.task = SELF;
    racer_destroy_chao(&racer);
    CHECK_LOG("destroy;");
    CHECK_INT(racer.flags, 0);
}

TEST(each_state_issues_its_command)
{
    static const struct {
        int state, command, next;
    } states[] = {
        {RACER_TO_WAIT, COMMAND_WAIT, RACER_WAITING},
        {RACER_WAITING, COMMAND_NONE, RACER_WAITING},
        {RACER_TO_REST, COMMAND_REST, RACER_RESTING},
        {RACER_RESTING, COMMAND_NONE, RACER_RESTING},
        {RACER_TO_WALK, COMMAND_WALK, RACER_WALKING},
        {RACER_WALKING, COMMAND_WALK, RACER_WALKING},
        {RACER_TO_RACE, COMMAND_RACE, RACER_RACING},
        {RACER_RACING, COMMAND_NONE, RACER_RACING},
        {RACER_FINISHING, COMMAND_NONE, RACER_FINISHING},
        {RACER_TO_GOAL, COMMAND_HAPPY, RACER_AT_GOAL},
        {RACER_AT_GOAL, COMMAND_NONE, RACER_AT_GOAL},
        {RACER_TO_PODIUM, COMMAND_COMMENDATION, RACER_ON_PODIUM},
        {RACER_ON_PODIUM, COMMAND_COMMENDATION, RACER_ON_PODIUM},
    };
    int i;

    begin(0);
    place(&targets[8 + 2], 1.0F, 2.0F, 3.0F);
    racer.place = 2;
    for (i = 0; i < 13; i++) {
        racer.state = states[i].state;
        racer.command = COMMAND_NONE;
        step(1);
        CHECK_INT(racer.command, states[i].command);
        CHECK_INT(racer.state, states[i].next);
        CHECK_INT(racer_is_active(&racer), i >= 2 && i <= 8);
        CHECK_INT(racer_at_goal(&racer), i == 9 || i == 10);
        CHECK_INT(racer_at_podium(&racer), i >= 11);
    }
    CHECK_VEC(WORK->pos, 1.0F, 2.0F, 3.0F, 0.0F);
}

TEST(a_command_is_taken_once)
{
    begin(RACER_TO_RACE);
    step(1);
    CHECK_INT(racer_take_command(&racer, COMMAND_WAIT), 0);
    CHECK_INT(racer_take_command(&racer, COMMAND_RACE), 1);
    CHECK_INT(racer_take_command(&racer, COMMAND_RACE), 0);
}

TEST(a_restart_puts_it_at_its_start)
{
    begin(RACER_TO_RESTART);
    place(&starts[2][3], 4.0F, 5.0F, 6.0F);
    racer.effect = EFFECT_BOOST;
    racer.flags |= RACER_CHEERED | RACER_AIMED | RACER_CURIOUS;
    step(1);
    CHECK_VEC(WORK->pos, 4.0F, 5.0F, 6.0F, 0.0F);
    CHECK_INT(racer.state, RACER_TO_WAIT);
    CHECK_INT(racer.effect, EFFECT_NONE);
    CHECK_INT(racer.flags & (RACER_CHEERED | RACER_AIMED | RACER_CURIOUS), 0);
    CHECK_INT(racer.lane, 3);
    CHECK_INT(stub_calls("race_chao_reset"), 1);
}

TEST(a_restart_without_a_chao_waits)
{
    racer_init(&racer, 0);
    racer.state = RACER_TO_RESTART;
    step(2);
    CHECK_INT(racer.state, RACER_RESTARTING);
}

TEST(a_chao_near_the_camera_hides)
{
    begin(RACER_RACING);
    place(&camera_place.pos, 14.9F, 20.0F, 30.0F);
    step(1);
    CHECK_INT(racer.flags & RACER_SHOWN, 0);
    camera_place.pos.x = 15.0F;
    step(1);
    CHECK_INT(racer.flags & RACER_SHOWN, RACER_SHOWN);
}

TEST(the_section_follows_the_distance)
{
    static const struct {
        Float distance;
        int segment;
    } ways[] = {{0.0F, 0},    {9.9F, 0},  {10.0F, 1}, {55.0F, 5}, {169.0F, 16},
                {900.0F, 16}, {30.0F, 3}, {29.9F, 2}, {-5.0F, 0}};
    int i;

    begin(RACER_RACING);
    for (i = 0; i < 9; i++) {
        racer.distance = ways[i].distance;
        racer_update_segment(&racer, 0);
        CHECK_INT(racer.segment, ways[i].segment);
    }
}

TEST(a_racer_aims_ahead_on_its_path)
{
    begin(RACER_RACING);
    race_paths[1] = path_found = &other;
    along = 100.0F;
    distance_found = 60.0F;
    racer.phase = 0;
    step(1);
    CHECK_VEC(chao.target, 125.0F, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(racer.distance, 60.0F);
    CHECK_INT(racer.phase, WEAVE_STEP);
    CHECK_INT(racer_path_index(&racer), 1);
    CHECK_INT(located_mode, LOCATE_ALL);
    racer.flags |= RACER_SKIPS_FIRST_PATH;
    step(1);
    CHECK_INT(located_mode, LOCATE_SKIP_FIRST);
    WORK->mode = MODE_SWIM;
    step(1);
    CHECK_INT(located_mode, LOCATE_ALL);
}

TEST(a_held_path_waits_a_step)
{
    begin(RACER_RACING);
    racer_hold_path(&racer);
    step(1);
    CHECK_INT(located, 0);
    step(1);
    CHECK_INT(located, 1);
}

/* an aim takes the distance, and leaves the target */
TEST(an_aimed_racer_keeps_its_target)
{
    NJS_POINT3 target = {1.0F, 2.0F, 3.0F};

    begin(RACER_RACING);
    path_found = &other;
    distance_found = 44.0F;
    racer.phase = 5;
    racer_face_target(&racer, &target);
    CHECK_INT(racer.phase, 0);
    CHECK_INT(stub_calls("race_chao_face_target"), 1);
    racer_hold_path(&racer);
    step(1);
    CHECK_VEC(chao.target, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_FLOAT(racer.distance, 44.0F);
    CHECK_INT(racer.flags & RACER_AIMED, 0);
    CHECK_INT(racer.flags & RACER_HOLD_PATH, RACER_HOLD_PATH);
}

TEST(a_finishing_racer_heads_for_the_goal)
{
    begin(RACER_FINISHING);
    finish = TRUE;
    step(1);
    CHECK_VEC(chao.target, 7.0F, 8.0F, 9.0F, 0.0F);
    CHECK_INT(located, 0);
    finish = FALSE;
    step(1);
    CHECK_INT(located, 1);
}

static void marked(struct racer *of)
{
    of->behavior.state++;
}

TEST(only_a_higher_priority_takes_over)
{
    struct racer_behavior *behavior = &racer.behavior;

    begin(RACER_RACING);
    CHECK_INT(racer_set_behavior(behavior, marked, 0), 0);
    CHECK_INT(racer_set_behavior(behavior, marked, 1), 1);
    step(2);
    CHECK_INT(behavior->state, 2);
    CHECK_INT(racer_set_behavior(behavior, marked, 1), 0);
    CHECK_INT(behavior->state, 2);
    behavior->priority = 255;
    racer_override_behavior(behavior, marked);
    CHECK_INT(behavior->priority, 0);
    CHECK_INT(behavior->state, 0);
    racer.state = RACER_FINISHING; /* runs none */
    step(1);
    CHECK_INT(behavior->state, 0);
}

TEST(going_to_a_point)
{
    NJS_POINT3 target = {13.0F, 500.0F, 34.0F}; /* 5 across */

    begin(RACER_RACING);
    CHECK_INT(racer_go_to(&racer, &target, 4.9F, 3), PROGRESS_GOING);
    CHECK_INT(racer.command, COMMAND_RETURN);
    CHECK_VEC(chao.target, 13.0F, 500.0F, 34.0F, 0.0F);
    CHECK_INT(racer_go_to(&racer, &target, 5.0F, 3), PROGRESS_DONE);
    CHECK_INT(racer_go_to(&racer, &target, 4.9F, 3), PROGRESS_GOING);
    /* late, even there */
    CHECK_INT(racer_go_to(&racer, &target, 5.0F, 3), PROGRESS_TIMED_OUT);
    racer.behavior.timer = 0;
    CHECK_INT(racer_go_to(&racer, &target, 5.0F, 0), PROGRESS_TIMED_OUT);
}

TEST(a_swing_turns_first_then_sways_the_palm)
{
    begin(RACER_RACING);
    off = 0x4000;
    racer_tell(&racer, ITEM_SWING, &thing, COCONUT_PALM_KIND);
    step(200);
    CHECK_INT(racer_item_behavior(&racer), 3);
    CHECK_INT(racer.behavior.state, 0);
    CHECK_INT(racer.flags & RACER_TURNING, RACER_TURNING);
    off = -FACING_ANGLE;
    step(1);
    CHECK_INT(racer.behavior.state, 0);
    off = 1 - FACING_ANGLE;
    step(1);
    CHECK_INT(racer.behavior.state, 1);
    CHECK_INT(racer.flags & RACER_TURNING, 0);
    step(1);
    CHECK_INT(racer.command, COMMAND_SWING);
    step(58);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("tell 1 0;");
    step(360);
    CHECK_INT(racer_item_behavior(&racer), 3);
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
    CHECK_INT(racer.command, COMMAND_RETURN);
    CHECK_INT(racer.reaction.status, REACTION_DONE);
    CHECK_PTR(racer.reaction.source, NULL);
    step(5);
    CHECK_INT(racer_item_behavior(&racer), 0);
}

TEST(a_palm_that_won_t_sway_ends_the_swing)
{
    begin(RACER_RACING);
    answer = 0;
    racer_tell(&racer, ITEM_SWING, &thing, COCONUT_PALM_KIND);
    step(61);
    CHECK_INT(racer_item_behavior(&racer), 0);
    CHECK_INT(racer.reaction.status, REACTION_DONE);
}

/* the mode outlives the swing. a late ITEM_LET_GO no longer matches the
 * dropped source, but sets the reaction pending, so the swing starts again
 * with no palm to swing */
TEST(a_late_let_go_starts_the_swing_over)
{
    begin(RACER_RACING);
    answer = 0;
    racer_tell(&racer, ITEM_SWING, &thing, COCONUT_PALM_KIND);
    step(61);
    racer_tell(&racer, ITEM_LET_GO, &thing, COCONUT_PALM_KIND);
    CHECK_INT(racer.reaction.mode, ITEM_SWING);
    racer_take_up_item(&racer);
    CHECK_INT(racer_item_behavior(&racer), 3);
    CHECK_PTR(racer.reaction.source, NULL);
}

TEST(only_its_own_item_lets_go)
{
    begin(RACER_WAITING);
    racer_tell(&racer, ITEM_PUSH, &thing, BALL_KIND);
    racer_tell(&racer, ITEM_LET_GO, SELF, BALL_KIND);
    CHECK_INT(racer.reaction.mode, ITEM_PUSH);
    racer_tell(&racer, ITEM_LET_GO, &thing, SCOOP_KIND);
    CHECK_INT(racer.reaction.mode, ITEM_PUSH);
    CHECK_INT(racer_tell(&racer, ITEM_LET_GO, &thing, BALL_KIND), 1);
    CHECK_INT(racer.reaction.mode, -1);
    CHECK_INT(racer.reaction.kind, -1);
    CHECK_PTR(racer.reaction.source, NULL);
}

TEST(a_let_go_midway_ends_the_item)
{
    static const int modes[] = {ITEM_SWING, ITEM_EAT, ITEM_PUSH, ITEM_TAKE};
    int i;

    begin(RACER_RACING);
    for (i = 0; i < 4; i++) {
        racer_tell(&racer, modes[i], &thing, 3);
        step(5);
        CHECK(racer_item_behavior(&racer) != 0);
        racer_tell(&racer, ITEM_LET_GO, &thing, 3);
        step(1);
        CHECK_INT(racer_item_behavior(&racer), 0);
    }
}

TEST(an_eaten_coconut_leaves_an_effect)
{
    int seen[3] = {0};
    int i;

    begin(RACER_RACING);
    for (i = 0; i < 200; i++) {
        racer.effect = EFFECT_NONE;
        racer.effect_timer = 0;
        world_log[0] = 0;
        racer_tell(&racer, ITEM_EAT, &thing, PALM_COCONUT_KIND);
        step(1);
        CHECK_LOG("tell 3 1;");
        step(1);
        CHECK_INT(racer.command, COMMAND_EAT);
        step(59);
        CHECK_INT(racer_item_behavior(&racer), 2);
        world_log[0] = 0;
        step(1);
        CHECK_LOG("tell 4 1;");
        CHECK_INT(racer_item_behavior(&racer), 0);
        seen[racer.effect]++;
    }
    CHECK(seen[0] > 20 && seen[1] > 20 && seen[2] > 20);
}

TEST(a_coconut_that_won_t_be_eaten)
{
    begin(RACER_RACING);
    answer = 0;
    racer_tell(&racer, ITEM_EAT, &thing, PALM_COCONUT_KIND);
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
    CHECK_INT(racer.effect, EFFECT_NONE);
}

/* a dance runs 300 steps, and the next is a step short and never told */
TEST(a_second_dance_goes_untold)
{
    begin(RACER_RACING);
    racer.effect = EFFECT_DANCE;
    step(1);
    CHECK_INT(racer.command, COMMAND_DANCE);
    step(299);
    CHECK_INT(racer.effect, EFFECT_DANCE);
    step(1);
    CHECK_INT(racer.effect, EFFECT_NONE);
    CHECK_INT(racer.command, COMMAND_RETURN);
    CHECK_INT(racer.effect_timer, 1);
    racer.command = COMMAND_NONE;
    racer.effect = EFFECT_DANCE;
    step(1);
    CHECK_INT(racer.command, COMMAND_NONE);
    step(299);
    CHECK_INT(racer.effect, EFFECT_NONE);
}

TEST(a_boost_cheers_the_racer)
{
    begin(RACER_RACING);
    racer.effect = EFFECT_BOOST;
    step(1);
    CHECK_INT(racer.flags & RACER_CHEERED, RACER_CHEERED);
    step(299);
    CHECK_INT(racer.effect, EFFECT_BOOST);
    step(1);
    CHECK_INT(racer.effect, EFFECT_NONE);
    CHECK_INT(racer.flags & RACER_CHEERED, 0);
}

TEST(a_command_to_race_ends_a_dance)
{
    begin(RACER_RACING);
    racer.effect = EFFECT_DANCE;
    step(10);
    racer.command = COMMAND_RACE;
    step(1);
    CHECK_INT(racer.effect, EFFECT_NONE);
    CHECK_INT(racer.effect_timer, 0);
    racer.effect = EFFECT_DANCE;
    racer.command = COMMAND_NONE;
    racer_clear_effect(&racer);
    CHECK_INT(racer.command, COMMAND_RACE);
    CHECK_INT(racer.effect, EFFECT_NONE);
}

TEST(a_push_ends_at_the_target_or_past_it)
{
    begin(RACER_RACING);
    place(&targets[3], 1000.0F, 0.0F, 0.0F);
    racer_tell(&racer, ITEM_PUSH, &thing, BALL_KIND);
    step(1);
    CHECK_LOG("tell 5 2;");
    step(1);
    CHECK_INT(racer.command, COMMAND_RETURN); /* over its COMMAND_PUSH */
    step(1);
    CHECK_INT(racer.command, COMMAND_PUSH);
    WORK->pos.x = 1000.0F;
    WORK->pos.z = 0.0F;
    step(1);
    CHECK_LOG("tell 6 2;");
    CHECK_INT(racer.command, COMMAND_RACE);
    CHECK_INT(racer_item_behavior(&racer), 0);
    WORK->pos.x = 0.0F;
    racer_tell(&racer, ITEM_PUSH, &thing, BALL_KIND);
    step(3);
    distance_found = 217.0F;
    step(2);
    CHECK_INT(racer_item_behavior(&racer), 0);
}

/* past the 1800 steps, arriving is not enough */
TEST(a_late_push_never_arrives)
{
    begin(RACER_RACING);
    place(&targets[3], 1000.0F, 0.0F, 0.0F);
    racer_tell(&racer, ITEM_PUSH, &thing, BALL_KIND);
    step(1900);
    WORK->pos = targets[3];
    step(100);
    CHECK_INT(racer_item_behavior(&racer), 5);
}

TEST(each_toy_is_played_its_time)
{
    static const struct {
        int kind, steps, command, done;
        Angle x, z;
        Float at;
    } toys[] = {
        {BUGLE_KIND, 540, COMMAND_PLAY_RAPPA, BUGLE_DONE, 0, 0, 14.0F},
        {WATERING_CAN_KIND, 480, COMMAND_PLAY_JYOURO, WATERING_CAN_DONE, 0, 0,
         17.0F},
        {SCOOP_KIND, 420, COMMAND_PLAY_SCOOP, SCOOP_DONE, 0x4000, 0x4000,
         16.8F},
    };
    int i;

    begin(RACER_RACING);
    WORK->ang.y = 0x1000;
    for (i = 0; i < 3; i++) {
        racer_tell(&racer, ITEM_TAKE, &thing, toys[i].kind);
        step(2);
        CHECK_INT(racer.command, toys[i].command);
        CHECK_VEC(thing_work.pos, toys[i].at, 20.0F, 30.0F, 1e-5F);
        CHECK_INT(thing_work.ang.y, -0x1000);
        CHECK_INT(thing_work.ang.x, toys[i].x);
        CHECK_INT(thing_work.ang.z, toys[i].z);
        step(toys[i].steps - 1);
        CHECK_LOG("%s", "");
        CHECK_INT(racer_item_behavior(&racer), 1);
        step(1);
        CHECK_LOG("tell %d %d;", toys[i].done, toys[i].kind);
        CHECK_INT(racer_item_behavior(&racer), 0);
        CHECK_INT(racer.command, COMMAND_RACE);
        world_log[0] = 0;
    }
}

TEST(a_cheered_racer_won_t_play)
{
    begin(RACER_RACING);
    racer.flags |= RACER_CHEERED;
    racer_tell(&racer, ITEM_TAKE, &thing, BUGLE_KIND);
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
    CHECK_INT(racer.reaction.status, REACTION_DONE);
}

TEST(it_walks_to_its_coconut)
{
    begin(RACER_RACING);
    place(&rest, 50.0F, 0.0F, 30.0F);
    racer_tell(&racer, ITEM_GO_TO, &thing, PALM_COCONUT_KIND);
    step(1);
    CHECK_LOG("tell 2 0;"); /* though no palm was bound */
    CHECK_INT(racer_item_behavior(&racer), 4);
    CHECK_FLOAT(chao.target.x, 50.0F);
    WORK->pos.x = 47.0F;
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
    WORK->pos.x = 0.0F;
    racer_tell(&racer, ITEM_GO_TO, &thing, PALM_COCONUT_KIND);
    step(120);
    CHECK_INT(racer_item_behavior(&racer), 4);
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
    rested = 0;
    racer_tell(&racer, ITEM_GO_TO, &thing, PALM_COCONUT_KIND);
    step(1);
    CHECK_INT(racer_item_behavior(&racer), 0);
}

TEST(a_cancelled_item_is_let_go)
{
    begin(RACER_RACING);
    racer_cancel_item(&racer);
    CHECK_LOG("%s", "");
    racer_tell(&racer, ITEM_TAKE, &thing, SCOOP_KIND);
    step(3);
    racer_cancel_item(&racer);
    CHECK_LOG("tell 0 5;");
    CHECK_INT(racer.reaction.mode, -1);
    CHECK_INT(racer_item_behavior(&racer), 0);
}

TEST(the_camera_s_lane)
{
    begin(RACER_RACING);
    CHECK_INT(racer_is_followed(&racer), 0);
    followed = 2;
    CHECK_INT(racer_is_followed(&racer), 0);
    followed = 3;
    CHECK_INT(racer_is_followed(&racer), 1);
}

TEST(a_spray_steps_once_a_step)
{
    NJS_POINT3 pos = {0};

    begin(RACER_RACING);
    step(1);
    CHECK_INT(stub_calls("spray_step"), 1);
    racer_spray(&racer, &pos, &pos);
    step(1);
    CHECK_INT(stub_calls("spray_step"), 2);
    step(1);
    CHECK_INT(stub_calls("spray_step"), 3);
}
