/* src/player/race.c: Tails' race, its racers, its bar and its banner */
#include <math.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/race.c"

#define ACTION 0x4
#define JUMP 0x2
#define LAST 9

static NJS_MATRIX stack[8];
static struct task tasks[4], players[2];
static struct {
    struct task_work work;
    char room[64];
} works[4];
static struct task_motion motions[4];
static struct task_work player, sonic;
static struct player record;
static struct collision_work collisions[2];
static struct collision_shape shapes[2][2];
static struct race_voices extra;
/* ten points, 100 apart along x */
static struct race_point line[LAST + 1];
static int made, kills, stage_act, clears, mode_set, modes_set, pads_off,
    placed, missions, voice, voices_said, shapes_off;
static NJS_POINT3 was, put, pushed;
static Bool pushes;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK(made < 4);
    CHECK_INT(flags, step == sonic_step ? TASK_MOTION | TASK_WORK | TASK_FORCE
                     : step == sonic_board_start ? TASK_WORK | TASK_MOTION
                                                 : TASK_EXTRA | TASK_WORK);
    CHECK_INT(level, step == sonic_step          ? 1
                     : step == sonic_board_start ? 2
                                                 : 0);
    tasks[made].work = &works[made].work;
    tasks[made].motion = &motions[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    kills++;
}

struct task *player_get_task(Uint8 number)
{
    return &players[number];
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 1);
    return &record;
}

void player_set_mode(Uint8 number, Uint8 mode)
{
    CHECK_INT(number, 1);
    mode_set = mode;
    modes_set++;
}

void player_set_position(Uint8 number, Float x, Float y, Float z)
{
    CHECK_INT(number, 1);
    put.x = x;
    put.y = y;
    put.z = z;
    sonic.pos = put;
    placed++;
}

void player_set_accel(Sint8 number, Float x, Float y, Float z)
{
    CHECK_INT(number, 1);
    pushed.x = x;
    pushed.y = y;
    pushed.z = z;
    pushes = TRUE;
}

Bool player_get_history(Uint8 number, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(steps, 120);
    *pos = was;
    return TRUE;
}

/* a player's heading of 0 faces +x, and 0x4000 faces +z */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    Float x = vector->x, z = vector->z;

    vector->x = (x * njCos(work->ang.y)) - (z * njSin(work->ang.y));
    vector->z = (x * njSin(work->ang.y)) + (z * njCos(work->ang.y));
}

void pad_disable_player(Uint8 number)
{
    CHECK_INT(number, 1);
    pads_off++;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void stage_clear(void)
{
    clears++;
}

Bool emblem_check_mission(struct save *save, int character, int stage,
                          int mission)
{
    CHECK_INT(character, CHARACTER_TAILS);
    CHECK_INT(stage, stage_act >> 8);
    return mission == MISSION_C ? missions & 1 : missions >> 1 & 1;
}

void stream_request_voice(int say)
{
    voice = say;
    voices_said++;
}

void vector_between(const NJS_VECTOR *from, const NJS_VECTOR *to,
                    NJS_VECTOR *out)
{
    NJS_VECTOR way = {to->x - from->x, to->y - from->y, to->z - from->z};

    *out = way;
}

void vector_add(const NJS_VECTOR *first, const NJS_VECTOR *second,
                NJS_VECTOR *sum)
{
    sum->x = first->x + second->x;
    sum->y = first->y + second->y;
    sum->z = first->z + second->z;
}

void vector_copy(const Float *from, Float *to)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}

Float vector_normalize(NJS_VECTOR *v)
{
    Float size = sqrtf((v->x * v->x) + (v->y * v->y) + (v->z * v->z));

    if (size > 0.0F) {
        v->x /= size;
        v->y /= size;
        v->z /= size;
    }
    return size;
}

/* the turns about z, then x, that take y to vector */
void vector_aim_y(NJS_VECTOR *vector, Angle *ang_x, Angle *ang_z)
{
    NJS_VECTOR v = *vector;

    vector_normalize(&v);
    *ang_x = (Angle)(asinf(v.z) * 65536.0F / 6.2831853F);
    *ang_z = (Angle)(atan2f(-v.x, v.y) * 65536.0F / 6.2831853F);
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = (Sint16)(to - from);

    return way > step ? from + step : way < -step ? from - step : to;
}

/* the leap: jump_landed says landing once its steps are out */
static enum jump_state landing;

void jump_aim(struct jump *jump)
{
    jump->speed.x = 1.0F;
    jump->speed.y = 2.0F;
    jump->speed.z = 3.0F;
}

enum jump_state jump_landed(struct jump *jump)
{
    return jump->steps-- > 0 ? JUMP_FLYING : landing;
}

void collision_shapes_off(struct task_work *work)
{
    CHECK_PTR(work, &sonic);
    shapes_off = TRUE;
}

void collision_shapes_on(struct task_work *work)
{
    CHECK_PTR(work, &sonic);
    shapes_off = FALSE;
}

/* the drawing */
static struct {
    NJS_SPRITE sprite;
    int n;
    Float pri;
} sprites[8];
static int sprite_count, trees;
static NJS_MATRIX tree_at;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp->tlist, &milesrace_texlist);
    CHECK_PTR(sp->tanim, race_sprites);
    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    sprites[sprite_count % 8].sprite = *sp;
    sprites[sprite_count % 8].n = n;
    sprites[sprite_count % 8].pri = pri;
    sprite_count++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, trees & 1 ? &highway_eggmobile_jets_object
                                : &highway_eggmobile_object);
    njGetMatrix(&tree_at);
    trees++;
}

static NJS_POINT3 glare_pos;
static NJS_VECTOR glare_dir;

void glare_draw(NJS_POINT3 *pos, NJS_VECTOR *dir, Float size, NJS_ARGB *color)
{
    CHECK_FLOAT(size, 0.6F);
    CHECK_FLOAT(color->b, 1.0F);
    glare_pos = *pos;
    glare_dir = *dir;
}

static struct dust_params sparks[3];
static int spark_count;

void panlight_create(struct dust_params *params)
{
    sparks[spark_count++ % 3] = *params;
}

/* a race on the ten points, with Sonic at the first of them, aimed at the
 * second by attr. its work is works[0]'s */
static struct task_work *racing(int attr)
{
    struct task_work *work = &works[0].work;
    int i;

    njInitMatrix(stack, 8, 0);
    tasks[0].work = work;
    tasks[0].extra = &extra;
    for (i = 0; i <= LAST; i++) {
        line[i].pos.x = 100.0F * i;
        line[i].attr = POINT_RUN;
    }
    line[1].attr = attr;
    race_player_line = race_racer_line = line;
    race_course = COURSE_WINDY;
    race_result = RACE_RUNNING;
    race_sonic_pace = 0.6F;
    stage_act = STAGE_ACT(STAGE_WINDY, 2);
    players[0].work = player_work[0] = &player;
    players[1].work = player_work[1] = &sonic;
    player.collision = &collisions[0];
    sonic.collision = &collisions[1];
    collisions[0].shapes = shapes[0];
    collisions[1].shapes = shapes[1];
    collisions[1].count = 2;
    sonic.flags = PLAYER_ON_LAND;
    pad_action_buttons = ACTION;
    pad_jump_buttons = JUMP;
    pad_jump_buttons_signed = JUMP;
    world_gravity.y = -1.0F;
    record.ground_normal.y = 1.0F;
    record.speed.x = 1.0F;
    was.y = 9999.0F;
    work->mode = RACE_RUN;
    memset(VARS(work), 0, sizeof *VARS(work));
    VARS(work)->last[0] = VARS(work)->last[1] = LAST;
    race_aim_at(0);
    /* keeps the player's point as given */
    frame_step = 1;
    return work;
}

/* one step of the race with Sonic at x, y, z. it returns the last point he
 * has reached */
static int step_at(Float x, Float y, Float z)
{
    sonic.pos.x = x;
    sonic.pos.y = y;
    sonic.pos.z = z;
    shapes[1][0].center = sonic.pos;
    pad_records[1].on = pad_records[1].press = 0;
    pad_records[1].x1 = pad_records[1].y1 = 0;
    pad_sticks[1].ang = 0x123;
    pad_sticks[1].stroke = -1.0F;
    pushes = FALSE;
    race_run(&tasks[0], &sonic, &player);
    return VARS(&works[0].work)->point[1];
}

/* the same with the race just started, by attr */
static int first_at(int attr, Float x, Float y, Float z)
{
    racing(attr);
    return step_at(x, y, z);
}

TEST(a_race_makes_sonic_on_each_of_its_acts)
{
    static const struct {
        int stage, act, course;
    } races[] = {
        {STAGE_WINDY, 2, COURSE_WINDY},
        {STAGE_SKY_DECK, 0, COURSE_SKY_DECK},
        {STAGE_ICECAP, 2, COURSE_ICECAP},
        {STAGE_CASINO, 1, COURSE_CASINO},
    };
    unsigned i;
    int act;

    race_result = RACE_LOST;
    for (i = 0; i < sizeof races / sizeof races[0]; i++) {
        for (act = 0; act < 4; act++) {
            made = pads_off = 0;
            stage_act = STAGE_ACT(races[i].stage, act);
            race_course = -1;
            race_create(CHARACTER_TAILS, 1, races[i].stage);
            CHECK_INT(race_outcome(), RACE_RUNNING);
            if (act != races[i].act) {
                CHECK_INT(made, 0);
                continue;
            }
            CHECK_INT(made, 2);
            CHECK_INT(race_course, races[i].course);
            CHECK(tasks[0].step == race_start);
            CHECK(tasks[1].step == sonic_step);
            CHECK_INT(PLAYER_VARS(&works[1].work)->character, CHARACTER_SONIC);
            CHECK_INT(PLAYER_VARS(&works[1].work)->player, 1);
            CHECK_INT(works[1].work.id, RACER_ID);
            CHECK_INT(pads_off, 1);
        }
    }
}

TEST(speed_highways_race_is_eggman)
{
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 1);
    race_create(CHARACTER_TAILS, 1, STAGE_HIGHWAY);
    CHECK_INT(made, 0);
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    race_create(CHARACTER_TAILS, 1, STAGE_HIGHWAY);
    CHECK_INT(made, 1);
    CHECK(tasks[0].step == race_eggman_start);
    CHECK_INT(race_course, COURSE_HIGHWAY);
}

TEST(only_tails_races_as_player_1)
{
    race_result = RACE_WON;
    stage_act = STAGE_ACT(STAGE_WINDY, 2);
    race_create(CHARACTER_SONIC, 1, STAGE_WINDY);
    race_create(CHARACTER_TAILS, 0, STAGE_WINDY);
    CHECK_INT(made, 0);
    CHECK_INT(race_outcome(), RACE_WON);
    race_create(CHARACTER_TAILS, 1, STAGE_BEACH);
    CHECK_INT(made, 0);
    CHECK_INT(race_outcome(), RACE_RUNNING);
    /* nor in Ice Cap as a mini game */
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    game_mode = GAME_MODE_TRIAL;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    race_create(CHARACTER_TAILS, 1, STAGE_ICECAP);
    CHECK_INT(made, 0);
    menu_state.trial[0] = 0;
    race_create(CHARACTER_TAILS, 1, STAGE_ICECAP);
    CHECK_INT(made, 2);
}

TEST(mission_a_needs_both_missions_before_it)
{
    int i;

    stage_act = STAGE_ACT(STAGE_WINDY, 2);
    for (i = 0; i < 4; i++) {
        made = 0;
        missions = i;
        race_create(CHARACTER_TAILS, 1, STAGE_WINDY);
        CHECK_INT(race_mission_a, i == 3);
    }
    tasks[0].extra = &extra;
    trial_count = 5;
    race_start(&tasks[0]);
    CHECK_FLOAT(race_sonic_pace, 1.0F);
    CHECK_INT(trial_count, 1);
    race_mission_a = FALSE;
    trial_count = 5;
    race_start(&tasks[0]);
    CHECK_FLOAT(race_sonic_pace, 0.6F);
    CHECK_INT(trial_count, 5);
    CHECK(tasks[0].step == race_step);
}

TEST(a_race_takes_its_courses_lines)
{
    struct task_work *work = racing(POINT_RUN);
    static const struct {
        int course, last;
        const struct race_point *points;
    } courses[] = {{COURSE_WINDY, 248, race_windy_points},
                   {COURSE_HIGHWAY, 255, race_highway_points},
                   {COURSE_ICECAP, 254, race_icecap_points},
                   {COURSE_CASINO, 98, race_casino_points}};
    unsigned i, j;

    for (i = 0; i < 4; i++) {
        race_set_course(courses[i].course);
        race_start(&tasks[0]);
        CHECK_PTR(race_player_line, courses[i].points);
        CHECK_PTR(race_racer_line, courses[i].points);
        CHECK_INT(VARS(work)->last[0], courses[i].last);
        CHECK_INT(VARS(work)->last[1], courses[i].last);
        /* every point's kind is one the drive knows, and the way there is
         * no farther than would count as astray */
        for (j = 0; j <= VARS(work)->last[1]; j++) {
            CHECK(POINT_KIND(race_racer_line[j].attr) <= POINT_GOAL);
            CHECK(POINT_KIND(race_racer_line[j].attr) != POINT_SPIN_UP);
        }
        CHECK_INT(POINT_KIND(race_racer_line[VARS(work)->last[1]].attr),
                  /* Eggman's line has no kinds to follow */
                  courses[i].course == COURSE_HIGHWAY ? POINT_RUN : POINT_END);
    }
    race_set_course(COURSE_SKY_DECK);
    race_set_lines();
    CHECK_PTR(race_racer_line, sky_deck_race_points);
}

TEST(sonic_starts_beside_tails)
{
    static const int courses[] = {COURSE_WINDY, COURSE_SKY_DECK, COURSE_CASINO};
    struct task_work *work;
    int i;

    for (i = 0; i < 3; i++) {
        work = racing(POINT_RUN);
        race_course = courses[i];
        work->mode = RACE_START;
        player.pos.x = 210.0F;
        player.pos.y = 3.0F;
        player.ang.y = 0x4000;
        line[3].attr = POINT_DASH;
        race_aim.jumps = 5;
        shapes[1][1].levels = ~0;
        frame_step = 0;
        race_step(&tasks[0]);
        CHECK_INT(work->mode, RACE_RUN);
        CHECK_NEAR(sonic.pos.x, 200.0F, 0.001F);
        CHECK_NEAR(sonic.pos.y, 4.0F, 0.001F);
        CHECK_NEAR(sonic.pos.z, 0.0F, 0.001F);
        CHECK_INT(sonic.ang.y, 0x4000);
        CHECK_INT(VARS(work)->point[0], 2);
        CHECK_INT(VARS(work)->point[1], 2);
        CHECK_FLOAT(race_aim.from.x, 200.0F);
        CHECK_FLOAT(race_aim.to.x, 300.0F);
        CHECK_INT(race_aim.attr, POINT_DASH);
        CHECK_INT(race_aim.jumps, 0);
        /* his attacks can't hurt Tails */
        CHECK_INT(shapes[1][1].levels & SHAPE_HURTS_PLAYERS, 0);
        CHECK(shapes[1][1].levels != 0);
        CHECK_INT(modes_set, 0);
        /* the race's own step then runs */
        work->submode = 7;
        shapes[1][0].center.x = 210.0F;
        race_step(&tasks[0]);
        CHECK_FLOAT(race_aim.ahead.x, 90.0F);
        work->mode = RACE_OVER;
        race_aim.ahead.x = 0.0F;
        race_step(&tasks[0]);
        CHECK_FLOAT(race_aim.ahead.x, 0.0F);
    }
    CHECK_INT(kills, 0);
}

TEST(sonic_starts_ice_cap_on_his_board)
{
    struct task_work *work = racing(POINT_BOARD);

    race_course = COURSE_ICECAP;
    work->mode = RACE_START;
    player.pos.x = 210.0F;
    made = 1;
    race_step(&tasks[0]);
    CHECK_INT(mode_set, PLAYER_MODE_BOARD);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == sonic_board_start);
    CHECK_INT(works[1].work.vars.b[0], 1);
    CHECK_FLOAT(sonic.pos.x, 210.0F);
    CHECK_FLOAT(sonic.pos.y, 1.0F);
    CHECK_FLOAT(sonic.pos.z, 10.0F);
    CHECK_FLOAT(race_aim.from.x, 0.0F);
    CHECK_FLOAT(race_aim.to.x, 100.0F);
    CHECK_INT(race_aim.attr, POINT_BOARD);
    CHECK_INT(work->mode, RACE_RUN);
    race_step(&tasks[0]);
    CHECK_FLOAT(race_aim.ahead.x, 100.0F);
}

TEST(a_race_ends_without_either_racer_or_course)
{
    racing(POINT_RUN);
    player_work[1] = NULL;
    race_step(&tasks[0]);
    CHECK_INT(kills, 1);
    player_work[1] = &sonic;
    player_work[0] = NULL;
    race_step(&tasks[0]);
    CHECK_INT(kills, 2);
    player_work[0] = &player;
    race_course = COURSE_COUNT;
    race_step(&tasks[0]);
    CHECK_INT(kills, 3);
    CHECK_INT(sprite_count, 0);
    race_course = COURSE_HIGHWAY;
    race_step(&tasks[0]);
    CHECK_INT(kills, 3);
    CHECK_INT(sprite_count, 3);
}

TEST(the_players_point_is_his_nearest)
{
    struct task_work *work = racing(POINT_RUN);

    player.pos.x = 449.0F;
    player.pos.y = 30.0F;
    VARS(work)->point[0] = 7;
    CHECK_INT(race_player_point(work, &player), 7);
    frame_step = 0;
    CHECK_INT(race_player_point(work, &player), 4);
    player.pos.x = 451.0F;
    CHECK_INT(race_player_point(work, &player), 5);
    /* the last point is never his nearest */
    player.pos.x = 950.0F;
    CHECK_INT(race_player_point(work, &player), 8);
    player.pos.x = 20000.0F;
    CHECK_INT(race_player_point(work, &player), 0);
}

TEST(sonic_reaches_a_point_past_or_near)
{
    static const struct {
        int kind;
        Bool past, near;
    } kinds[] = {
        {POINT_RUN, TRUE, TRUE},         {POINT_RUN_LEVEL, TRUE, TRUE},
        {POINT_EASE, TRUE, TRUE},        {POINT_SPIN_UP, TRUE, TRUE},
        {POINT_BOARD, TRUE, TRUE},       {POINT_DASH, TRUE, FALSE},
        {POINT_COAST, TRUE, FALSE},      {POINT_PATH, TRUE, FALSE},
        {POINT_COAST_NEAR, FALSE, TRUE}, {POINT_DASH_NEAR, FALSE, TRUE},
        {POINT_PUSH, FALSE, TRUE},       {POINT_REQUESTED, FALSE, FALSE},
        {POINT_LAUNCHED, FALSE, FALSE},  {POINT_LEDGE, FALSE, FALSE},
        {POINT_WAIT, FALSE, FALSE},      {POINT_GOAL, FALSE, FALSE},
        {POINT_LEAP, FALSE, FALSE},
    };
    unsigned i;

    for (i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        /* 94.9 is beyond near, and 95.1 is within it */
        CHECK_INT(first_at(kinds[i].kind, 94.9F, 0.0F, 0.0F), 0);
        CHECK_INT(first_at(kinds[i].kind, 95.1F, 0.0F, 0.0F), kinds[i].near);
        CHECK_INT(first_at(kinds[i].kind, 100.1F, 0.0F, 30.0F), kinds[i].past);
        if (kinds[i].past) {
            CHECK_FLOAT(race_aim.from.x, 100.0F);
            CHECK_FLOAT(race_aim.to.x, 200.0F);
        }
    }
    /* a push takes no height */
    CHECK_INT(first_at(POINT_PUSH, 97.0F, 50.0F, 0.0F), 1);
    CHECK_INT(first_at(POINT_COAST_NEAR, 97.0F, 50.0F, 0.0F), 0);
}

TEST(a_level_run_is_past_by_x_and_z)
{
    racing(POINT_RUN);
    /* the way climbs; he is past across but far below */
    race_aim.to.y = 100.0F;
    CHECK_INT(step_at(101.0F, 0.0F, 0.0F), 0);
    racing(POINT_RUN_LEVEL);
    race_aim.to.y = 100.0F;
    CHECK_INT(step_at(101.0F, 0.0F, 0.0F), 1);
}

TEST(some_points_are_reached_by_his_mode)
{
    static const int launches[] = {PLAYER_MODE_LAUNCH, PLAYER_MODE_SPRING,
                                   PLAYER_MODE_LAUNCH_SPEED};
    int i;

    for (i = 0; i < 3; i++) {
        sonic.submode = launches[i];
        CHECK_INT(first_at(POINT_LAUNCHED, 0.0F, 0.0F, 0.0F), 1);
    }
    sonic.submode = PLAYER_MODE_LEDGE;
    CHECK_INT(first_at(POINT_LAUNCHED, 0.0F, 0.0F, 0.0F), 0);
    CHECK_INT(first_at(POINT_LEDGE, 0.0F, 0.0F, 0.0F), 1);
    CHECK_INT(first_at(POINT_LAND, 0.0F, 0.0F, 0.0F), 1);
    racing(POINT_LAND);
    sonic.flags = 0;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 0);
    racing(POINT_REQUESTED);
    sonic.flags = PLAYER_REQUEST;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 1);
}

TEST(reaching_a_point_jumps_or_leaps_as_it_says)
{
    struct task_work *work = racing(POINT_COAST | POINT_JUMP_OFF);

    work->submode = 3;
    work->timer = 4;
    VARS(work)->steps = 5;
    race_aim.speed = 9.0F;
    line[2].attr = POINT_COAST;
    CHECK_INT(step_at(101.0F, 0.0F, 0.0F), 1);
    CHECK_INT(pad_records[1].press, JUMP);
    CHECK_INT(work->submode, 0);
    CHECK_INT(work->timer, 0);
    CHECK_INT(VARS(work)->steps, 0);
    CHECK_FLOAT(race_aim.ahead.x, 99.0F);
    CHECK_FLOAT(race_aim.distance, 9801.0F);
    CHECK_INT(race_aim.attr, POINT_COAST);
    CHECK_INT(modes_set, 0);
    racing(POINT_COAST | POINT_LEAP_NEXT);
    line[2].attr = POINT_PUSH;
    CHECK_INT(step_at(101.0F, 0.0F, 0.0F), 1);
    CHECK_INT(race_aim.attr, POINT_LEAP);
    CHECK_INT(race_aim.resume, POINT_PUSH);
    CHECK_INT(mode_set, PLAYER_MODE_BALL);
    CHECK_FLOAT(race_leap.target.x, 200.0F);
    CHECK_INT(shapes_off, TRUE);
}

TEST(the_line_ends_a_point_short_of_its_last)
{
    struct task_work *work = racing(POINT_COAST);

    VARS(work)->point[1] = 7;
    race_aim_at(7);
    race_aim.attr = POINT_COAST;
    CHECK_INT(step_at(801.0F, 0.0F, 0.0F), 8);
    CHECK_FLOAT(race_aim.to.x, 900.0F);
    race_aim.attr = POINT_COAST;
    CHECK_INT(step_at(901.0F, 0.0F, 0.0F), 9);
    CHECK_FLOAT(race_aim.from.x, 800.0F);
}

TEST(sonic_waits_until_tails_passes_or_his_time_is_out)
{
    struct task_work *work = racing(POINT_WAIT | POINT_WAIT_TIME(2));
    int i;

    CHECK_INT(step_at(50.0F, 0.0F, 0.0F), 0);
    CHECK_NEAR(pad_sticks[1].stroke, 0.6F, 0.001F);
    CHECK_INT(work->submode, WAIT_ARRIVE);
    CHECK_INT(step_at(96.0F, 0.0F, 0.0F), 0);
    CHECK_INT(work->submode, WAIT_READY);
    CHECK_INT(mode_set, PLAYER_MODE_READY);
    for (i = 2; i <= 240; i++) {
        CHECK_INT(step_at(96.0F, 0.0F, 0.0F), 0);
    }
    CHECK_INT(step_at(96.0F, 0.0F, 0.0F), 1);
    racing(POINT_WAIT);
    VARS(work)->point[1] = 0;
    VARS(work)->point[0] = 1;
    CHECK_INT(step_at(96.0F, 0.0F, 0.0F), 1);
    /* with no limit he keeps getting ready */
    racing(POINT_WAIT);
    VARS(work)->point[0] = VARS(work)->point[1] = 0;
    work->submode = WAIT_READY;
    modes_set = 0;
    for (i = 0; i < 301; i++) {
        CHECK_INT(step_at(96.0F, 0.0F, 0.0F), 0);
    }
    CHECK_INT(modes_set, 0);
    step_at(96.0F, 0.0F, 0.0F);
    CHECK_INT(modes_set, 1);
    CHECK_INT(work->timer, 0);
    /* mission A doesn't wait */
    race_mission_a = TRUE;
    CHECK_INT(first_at(POINT_WAIT, 50.0F, 0.0F, 0.0F), 1);
}

TEST(sonic_is_moved_on_when_astray_or_far_behind)
{
    struct task_work *work = racing(POINT_COAST);

    CHECK_INT(step_at(-899.0F, 0.0F, 0.0F), 0);
    CHECK_INT(placed, 0);
    CHECK_INT(step_at(-901.0F, 0.0F, 0.0F), 1);
    CHECK_INT(placed, 1);
    CHECK_FLOAT(put.x, 100.0F);
    CHECK_FLOAT(put.y, 5.0F);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
    racing(POINT_COAST);
    VARS(work)->point[1] = 0;
    VARS(work)->point[0] = 40;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 0);
    VARS(work)->point[0] = 41;
    modes_set = 0;
    line[2].attr = POINT_BOARD;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 1);
    /* he stays on his board */
    CHECK_INT(modes_set, 0);
    CHECK_INT(placed, 2);
    race_mission_a = TRUE;
    racing(POINT_COAST);
    VARS(work)->point[1] = 0;
    VARS(work)->point[0] = 20;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 0);
    VARS(work)->point[0] = 21;
    CHECK_INT(step_at(0.0F, 0.0F, 0.0F), 1);
}

TEST(a_run_steers_at_the_pace_its_flags_ask)
{
    CHECK_INT(first_at(POINT_RUN, 50.0F, 0.0F, 0.0F), 0);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.6F);
    CHECK_INT(pad_sticks[1].ang, 0);
    first_at(POINT_RUN | POINT_STROKE_MOST, 50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.8F);
    first_at(POINT_RUN_LEVEL | POINT_STROKE_FULL | POINT_STROKE_MOST, 50.0F,
             0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 1.0F);
    first_at(POINT_DASH, 90.0F, 0.0F, 10.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 1.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0xe000, 1);
    first_at(POINT_DASH_NEAR, 90.0F, 0.0F, -10.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0x2000, 1);
    CHECK_FLOAT(race_aim.speed, 1.0F);
    /* coasting leaves the stick alone */
    first_at(POINT_COAST, 50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, -1.0F);
}

TEST(a_stick_eases_near_its_point)
{
    first_at(POINT_EASE, 50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.6F);
    first_at(POINT_EASE, 80.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].stroke, 0.3F, 0.001F);
    first_at(POINT_EASE, 92.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.2F);
    first_at(POINT_LAUNCHED, 80.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].stroke, 0.5F, 0.001F);
    first_at(POINT_REQUESTED, 80.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].stroke, 0.5F, 0.001F);
}

TEST(in_the_air_he_steers_and_on_the_ground_he_leaps)
{
    racing(POINT_AIR);
    sonic.flags = 0;
    step_at(80.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].stroke, 0.3F, 0.001F);
    CHECK_INT(race_aim.attr, POINT_AIR);
    first_at(POINT_AIR, 80.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, -1.0F);
    CHECK_INT(race_aim.attr, POINT_LEAP);
    CHECK_INT(race_aim.resume, POINT_AIR);
}

TEST(facing_along_the_way_past_a_point_he_keeps_his_heading)
{
    struct task_work *work = racing(POINT_RUN);

    /* the point is behind him, though the way isn't past: it climbs */
    race_aim.to.y = 200.0F;
    race_aim.heading = 0x321;
    step_at(110.0F, 0.0F, 0.0F);
    CHECK_INT(pad_sticks[1].ang, 0x321);
    sonic.ang.y = 0x8000;
    step_at(110.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0x8000, 1);
    sonic.ang.y = 0;
    race_aim.heading = 0x321;
    sonic.flags = 0;
    step_at(110.0F, 0.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0x8000, 1);
    sonic.flags = PLAYER_ON_LAND;
    race_aim.heading = 0x321;
    race_aim.attr = POINT_RUN_LEVEL;
    CHECK_NEAR(race_sonic_heading(work, &sonic, &race_aim), 0x8000, 1);
    race_aim.heading = 0x321;
    race_aim.attr = POINT_RUN;
    VARS(work)->point[1] = 8;
    CHECK_NEAR(race_sonic_heading(work, &sonic, &race_aim), 0x8000, 1);
    race_aim.heading = 0x321;
    VARS(work)->point[1] = 7;
    CHECK_INT(race_sonic_heading(work, &sonic, &race_aim), 0x321);
}

TEST(stalled_on_a_slope_he_spins_up)
{
    struct task_work *work = racing(POINT_RUN | POINT_STROKE_MOST);
    int i;

    race_aim.speed = 1.0F;
    record.speed.x = 0.05F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(POINT_KIND(race_aim.attr), POINT_RUN);
    /* 35 degrees */
    record.ground_normal.y = 0.819F;
    race_aim.speed = 0.05F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(POINT_KIND(race_aim.attr), POINT_RUN);
    race_aim.speed = 1.0F;
    record.speed.y = 1.0F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(POINT_KIND(race_aim.attr), POINT_RUN);
    record.speed.y = 0.0F;
    race_aim.speed = 1.0F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(race_aim.attr, POINT_SPIN_UP);
    CHECK_INT(pad_records[1].press, ACTION);
    for (i = 0; i < 61; i++) {
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(pad_records[1].on, ACTION);
        CHECK_FLOAT(pad_sticks[1].stroke, 1.0F);
    }
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(pad_records[1].on, 0);
    CHECK_INT(race_aim.attr, POINT_RUN | POINT_STROKE_MOST);
    CHECK_INT(VARS(work)->spin_steps, 62);
    /* steeper or gentler, he doesn't */
    record.ground_normal.y = 0.70F;
    race_aim.speed = 1.0F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(POINT_KIND(race_aim.attr), POINT_RUN);
    record.ground_normal.y = 0.91F;
    race_aim.speed = 1.0F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(POINT_KIND(race_aim.attr), POINT_RUN);
}

TEST(stuck_120_steps_he_leaps)
{
    static const int kinds[] = {
        POINT_RUN,      POINT_RUN_LEVEL, POINT_DASH, POINT_DASH_NEAR,
        POINT_LAUNCHED, POINT_REQUESTED, POINT_EASE, POINT_PATH};
    int i;

    record.consts.gravity = 0.08F;
    for (i = 0; i < 8; i++) {
        racing(kinds[i]);
        was.x = 45.1F;
        was.y = 0.0F;
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(race_aim.attr, i < 6 ? POINT_LEAP : kinds[i]);
        racing(kinds[i]);
        was.x = 44.9F;
        was.y = 0.0F;
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(race_aim.attr, kinds[i]);
        racing(kinds[i] | POINT_NEVER_STUCK);
        was.x = 50.0F;
        was.y = 0.0F;
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(POINT_KIND(race_aim.attr), kinds[i]);
    }
    /* heading for a launch, only from the ground */
    racing(POINT_LAUNCHED);
    sonic.flags = 0;
    was = sonic.pos;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(race_aim.attr, POINT_LAUNCHED);
    racing(POINT_RUN);
    was.x = 50.0F;
    was.y = 0.0F;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(race_leap.pos.x, 50.0F);
    CHECK_FLOAT(race_leap.target.x, 100.0F);
    CHECK_FLOAT(race_leap.gravity, 0.08F);
    CHECK_INT(race_leap.steps, 60);
    CHECK_INT(race_aim.resume, POINT_RUN);
}

TEST(too_many_steps_on_the_way_leap_him_on)
{
    static const struct {
        int kind, most;
    } kinds[] = {
        {POINT_RUN, 420},        {POINT_RUN_LEVEL, 420},
        {POINT_LAUNCHED, 420},   {POINT_EASE, 600},
        {POINT_LAND, 600},       {POINT_PATH, 600},
        {POINT_GOAL, 600},       {POINT_PUSH, 900},
        {POINT_LEDGE, 900},      {POINT_COAST_NEAR, 1200},
        {POINT_DASH, 1200},      {POINT_COAST, 1200},
        {POINT_REQUESTED, 1200}, {POINT_AIR, 1200},
        {POINT_DASH_NEAR, 9999}, {POINT_WAIT, 9999},
        {POINT_LEAP, 9999},
    };
    struct task_work *work;
    unsigned i;

    for (i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        work = racing(kinds[i].kind);
        sonic.flags = 0;
        race_leap.steps = 9;
        VARS(work)->steps = kinds[i].most - 1;
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(race_aim.attr, kinds[i].kind);
        step_at(50.0F, 0.0F, 0.0F);
        if (kinds[i].most == 9999) {
            CHECK_INT(race_aim.attr, kinds[i].kind);
        } else {
            CHECK_INT(race_aim.attr, POINT_LEAP);
            CHECK_INT(race_aim.resume, kinds[i].kind);
            CHECK_INT(VARS(work)->steps, 0);
        }
    }
}

TEST(a_push_and_a_path_push_the_points_way)
{
    static const struct {
        int x, y;
    } ways[] = {{128, 0}, {-128, 0}, {0, -128}, {0, 128}};
    int i;

    for (i = 0; i < 4; i++) {
        first_at(POINT_PUSH | POINT_WAY(i), 50.0F, 0.0F, 0.0F);
        CHECK_INT(pad_records[1].x1, ways[i].x);
        CHECK_INT(pad_records[1].y1, ways[i].y);
        racing(POINT_PATH | POINT_WAY(i));
        sonic.flags |= PLAYER_ON_PATH;
        step_at(50.0F, 0.0F, 0.0F);
        CHECK_INT(pad_records[1].x1, ways[i].x);
        CHECK_FLOAT(pad_sticks[1].stroke, -1.0F);
    }
    first_at(POINT_PATH | POINT_WAY(3), 50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(pad_sticks[1].stroke, 0.6F);
    CHECK_INT(pad_records[1].y1, 0);
}

TEST(he_jumps_at_a_ledge)
{
    first_at(POINT_LEDGE, 80.0F, -30.0F, 0.0F);
    CHECK_NEAR(pad_sticks[1].stroke, 0.3F, 0.001F);
    CHECK_INT(pad_records[1].press, 0);
    first_at(POINT_LEDGE, 95.1F, -30.0F, 0.0F);
    CHECK_INT(pad_records[1].press, JUMP);
    racing(POINT_LEDGE);
    sonic.flags = 0;
    step_at(95.1F, -30.0F, 0.0F);
    CHECK_INT(pad_records[1].press, 0);
}

TEST(a_leap_flies_him_to_its_target)
{
    int i;

    racing(POINT_RUN);
    race_leap.steps = 2;
    race_leap.gravity = 1.5F;
    race_leap.target.x = 77.0F;
    race_leap.speed.x = 1.0F;
    race_leap.speed.y = 2.0F;
    race_leap.speed.z = 3.0F;
    race_aim.attr = POINT_LEAP;
    race_aim.resume = POINT_PUSH;
    landing = JUMP_OFF_TARGET;
    shapes_off = TRUE;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_FLOAT(put.x, 51.0F);
    CHECK_FLOAT(put.y, 2.0F);
    CHECK_FLOAT(put.z, 3.0F);
    CHECK_INT(shapes_off, TRUE);
    step_at(put.x, put.y, put.z);
    /* falling, he can be hit again */
    CHECK_FLOAT(put.y, 2.5F);
    CHECK_INT(shapes_off, FALSE);
    CHECK_INT(modes_set, 0);
    CHECK_INT(race_aim.attr, POINT_LEAP);
    step_at(put.x, put.y, put.z);
    CHECK_FLOAT(put.x, 77.0F);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
    CHECK_INT(race_aim.attr, POINT_PUSH);
    /* on its target already, he stays where he fell */
    landing = JUMP_ON_TARGET;
    i = placed;
    race_leap.steps = 0;
    sonic.pos.x = 5.0F;
    CHECK_INT(race_sonic_fly(&sonic), TRUE);
    CHECK_INT(placed, i + 1);
    CHECK_FLOAT(put.x, 6.0F);
}

TEST(tails_ahead_pushes_sonics_board)
{
    static const struct {
        int lead;
        Float push;
    } leads[] = {{1, 0.05F}, {3, 0.05F}, {4, 0.1F}, {6, 0.1F}, {7, 0.2F}};
    struct task_work *work;
    int i;

    for (i = 0; i < 5; i++) {
        work = racing(POINT_BOARD);
        VARS(work)->point[1] = 0;
        VARS(work)->point[0] = leads[i].lead;
        CHECK_INT(step_at(50.0F, 40.0F, 50.0F), 0);
        CHECK_INT(pushes, TRUE);
        CHECK_NEAR(pushed.x, leads[i].push * 0.70711F, 0.0001F);
        CHECK_NEAR(pushed.y, -leads[i].push, 0.0001F);
        CHECK_NEAR(pushed.z, -leads[i].push * 0.70711F, 0.0001F);
        CHECK_FLOAT(pad_sticks[1].stroke, 0.6F);
    }
    VARS(work)->point[0] = 0;
    step_at(50.0F, 40.0F, 50.0F);
    CHECK_INT(pushes, FALSE);
    /* no more from his point 210 */
    VARS(work)->last[1] = 300;
    VARS(work)->point[1] = 210;
    VARS(work)->point[0] = 212;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(pushes, FALSE);
    VARS(work)->point[1] = 209;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(pushes, TRUE);
    /* mission A always pushes */
    race_mission_a = TRUE;
    VARS(work)->point[1] = VARS(work)->point[0] = 0;
    step_at(50.0F, 0.0F, 0.0F);
    CHECK_INT(pushes, TRUE);
    CHECK_FLOAT(pushed.x, 0.05F);
}

TEST(stuck_on_his_board_he_jumps_or_skips)
{
    struct task_work *work = racing(POINT_BOARD);

    VARS(work)->steps = 180;
    VARS(work)->point[0] = 19;
    CHECK_INT(step_at(50.0F, 0.0F, 0.0F), 0);
    CHECK_INT(pad_records[1].press, 0);
    CHECK_INT(step_at(50.0F, 0.0F, 0.0F), 0);
    CHECK_INT(pad_records[1].press, JUMP);
    VARS(work)->point[0] = 20;
    line[2].attr = POINT_BOARD;
    CHECK_INT(step_at(50.0F, 0.0F, 0.0F), 1);
    CHECK_FLOAT(sonic.pos.x, 100.0F);
    CHECK_INT(modes_set, 0);
}

TEST(he_gets_off_his_board_where_the_next_point_says)
{
    racing(POINT_BOARD);
    line[2].attr = POINT_RUN | POINT_STAND;
    CHECK_INT(step_at(101.0F, 0.0F, 0.0F), 1);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
    CHECK_INT(pads_off, 1);
}

TEST(at_the_goal_he_jumps_until_the_race_is_over)
{
    struct task_work *work = racing(POINT_GOAL);
    int i, jump;

    race_aim.jumps = 3;
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_JUMP);
    CHECK_INT(pad_records[1].press, JUMP);
    for (jump = 0; jump < 5; jump++) {
        sonic.flags = 0;
        step_at(90.0F, 0.0F, 0.0F);
        CHECK_INT(work->submode, GOAL_JUMP);
        CHECK_INT(pad_records[1].on, JUMP);
        CHECK_FLOAT(pad_sticks[1].stroke, 0.2F);
        sonic.flags = PLAYER_ON_LAND;
        step_at(90.0F, 0.0F, 0.0F);
        CHECK_INT(work->submode, GOAL_LANDED);
        for (i = 0; i < 33; i++) {
            step_at(90.0F, 0.0F, 0.0F);
            CHECK_INT(work->submode, GOAL_LANDED);
        }
        step_at(90.0F, 0.0F, 0.0F);
        CHECK_INT(pad_records[1].press, JUMP);
        CHECK_INT(work->submode, jump < 4 ? GOAL_JUMP : GOAL_LEAP);
    }
    CHECK_FLOAT(race_leap.target.x, 100.0F);
    CHECK_FLOAT(race_leap.target.y, 45.0F);
    CHECK_INT(race_aim.attr, POINT_GOAL);
    race_leap.steps = 1;
    landing = JUMP_ON_TARGET;
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_LEAP);
    sonic.flags = 0;
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_FALL);
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_FALL);
    sonic.flags = PLAYER_ON_LAND;
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_LANDED);
    CHECK_INT(work->timer, 0);
}

TEST(the_race_over_he_rests_and_is_pushed_off_tails)
{
    struct task_work *work = racing(POINT_GOAL);
    int i;

    race_set_won();
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_DONE);
    step_at(90.0F, 0.0F, 0.0F);
    CHECK_INT(work->submode, GOAL_DONE);
    work->submode = GOAL_LANDED;
    race_set_lost();
    player.pos.x = 86.0F;
    for (i = 0; i < 40; i++) {
        step_at(90.0F, 1.0F, 0.0F);
    }
    CHECK_INT(work->submode, GOAL_LANDED);
    CHECK_FLOAT(pushed.x, 4.0F);
    CHECK_FLOAT(pushed.y, 1.0F);
    player.pos.x = 84.0F;
    step_at(90.0F, 1.0F, 0.0F);
    CHECK_INT(pushes, FALSE);
    /* and the goal is his last point, however he is moved on */
    work->submode = GOAL_DONE;
    CHECK_INT(step_at(1101.0F, 0.0F, 0.0F), LAST);
    CHECK_FLOAT(put.x, 0.0F);
}

/* Eggman */

static struct task_work *flying(void)
{
    struct task_work *work = racing(POINT_RUN);

    race_course = COURSE_HIGHWAY;
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    work->mode = RACE_START;
    frame_step = 0;
    player.pos.x = 210.0F;
    return work;
}

TEST(eggman_takes_the_highways_line)
{
    struct task_work *work = flying();

    race_eggman_start(&tasks[0]);
    CHECK_PTR(race_racer_line, race_highway_points);
    CHECK_INT(VARS(work)->last[1], 255);
    CHECK(tasks[0].step == race_eggman_step);
    CHECK(tasks[0].draw == race_eggman_draw);
}

TEST(eggman_starts_at_tails_point_and_speeds_up)
{
    struct task_work *work = flying();
    int i;

    race_eggman.bob = 5.0F;
    race_eggman_step(&tasks[0]);
    CHECK_INT(work->mode, RACE_RUN);
    CHECK_INT(VARS(work)->point[0], 2);
    CHECK_INT(VARS(work)->point[1], 2);
    CHECK_FLOAT(race_eggman.to.x, 300.0F);
    CHECK_NEAR(work->pos.x, 200.08F, 0.001F);
    CHECK_FLOAT(work->pos.y, 0.0F);
    CHECK_INT((Uint16)work->ang.y, 0x4000);
    CHECK_INT(stub_calls("collision_init"), 1);
    CHECK_INT(stub_calls("collision_register"), 1);
    CHECK_INT(stub_calls("object_step_draw"), 1);
    CHECK_INT(spark_count, 3);
    CHECK_INT(sprite_count, 0);
    for (i = 1; i < 40; i++) {
        race_eggman_step(&tasks[0]);
    }
    /* 2 a step at most */
    CHECK_NEAR(race_eggman.speed.x, 2.0F, 0.001F);
    CHECK_INT(trial_count, 0);
    race_mission_a = TRUE;
    work->mode = RACE_START;
    race_eggman_step(&tasks[0]);
    CHECK_NEAR(race_eggman.speed.x, 2.2F, 0.001F);
    race_eggman_step(&tasks[0]);
    CHECK_NEAR(race_eggman.speed.x, 3.5F, 0.001F);
    CHECK_INT(trial_count, 1);
    player_work[0] = NULL;
    race_eggman_step(&tasks[0]);
    CHECK_INT(kills, 1);
}

TEST(eggmans_speed_is_capped_along_its_own_way)
{
    struct task_work *work = flying();

    race_eggman_top_speed = 5.0F;
    race_eggman_turn_speed = 0.0F;
    race_eggman.to.x = 100.0F;
    race_eggman.speed.x = 6.0F;
    race_eggman.speed.y = -6.0F;
    race_eggman.speed.z = 3.0F;
    race_eggman_steer(work, &race_eggman);
    CHECK_NEAR(work->pos.x, 5.0F * 2.0F / 3.0F, 0.002F);
    CHECK_NEAR(work->pos.y, -5.0F * 2.0F / 3.0F, 0.002F);
    CHECK_NEAR(work->pos.z, 5.0F / 3.0F, 0.002F);
    CHECK_NEAR(race_eggman.speed.x, work->pos.x, 0.0001F);
    CHECK_INT(_stack_size_, 1);
}

TEST(eggman_reaches_a_point_past_it_or_too_close)
{
    struct task_work *work = flying();

    race_eggman_place(work, 0, &race_eggman);
    work->pos.x = 99.0F;
    CHECK_INT(race_eggman_reach(work, &race_eggman), 0);
    work->pos.x = 100.0F;
    CHECK_INT(race_eggman_reach(work, &race_eggman), 1);
    CHECK_FLOAT(race_eggman.from.x, 100.0F);
    CHECK_FLOAT(race_eggman.to.x, 200.0F);
    race_eggman.to.x = 104.0F;
    work->pos.x = 50.0F;
    CHECK_INT(race_eggman_reach(work, &race_eggman), 1);
    CHECK_FLOAT(race_eggman.to.x, 200.0F);
    /* the last keeps his aim */
    VARS(work)->point[1] = 8;
    race_eggman_place(work, 8, &race_eggman);
    work->pos.x = 901.0F;
    CHECK_INT(race_eggman_reach(work, &race_eggman), 9);
    CHECK_FLOAT(race_eggman.to.x, 900.0F);
}

TEST(the_highway_ends_as_either_nears_its_last_point)
{
    struct task_work *work = flying();

    race_eggman_step(&tasks[0]);
    player.pos.x = 749.0F;
    race_eggman_step(&tasks[0]);
    CHECK_INT(work->mode, RACE_RUN);
    player.pos.x = 751.0F;
    work->pos.x = 899.0F;
    race_eggman_step(&tasks[0]);
    CHECK_INT(work->mode, RACE_OVER);
    CHECK_INT(race_outcome(), RACE_WON);
    CHECK_INT(clears, 1);
    race_eggman_step(&tasks[0]);
    CHECK_INT(clears, 1);
    player.pos.x = 0.0F;
    work->mode = RACE_RUN;
    work->pos.x = 751.0F;
    race_eggman_step(&tasks[0]);
    CHECK_INT(work->mode, RACE_OVER);
    CHECK_INT(race_outcome(), RACE_LOST);
    CHECK_INT(clears, 2);
}

TEST(eggman_bobs_about_his_height)
{
    struct task_work *work = flying();
    int i;

    work->pos.y = 10.0F;
    for (i = 0; i < 17; i++) {
        race_eggman_bob(work, &race_eggman);
        CHECK_NEAR(work->pos.y, 10.0F + (3.0F * njSin(i * 0x400)), 0.001F);
    }
}

TEST(eggman_faces_his_way_and_leans_into_a_turn)
{
    struct task_work *work = flying();

    race_eggman.speed.z = 1.0F;
    race_eggman.to.x = 100.0F;
    race_eggman_turn(work, &race_eggman);
    CHECK_INT(work->ang.y, 0);
    CHECK_INT(work->ang.z, -0x40);
    race_eggman.to.x = -100.0F;
    race_eggman_turn(work, &race_eggman);
    race_eggman_turn(work, &race_eggman);
    CHECK_INT(work->ang.z, 0x40);
}

TEST(eggmans_mobile_jets_and_glare_turn_with_him)
{
    struct task_work *work = flying();

    work->pos.x = 50.0F;
    work->ang.y = 0x4000; /* z to x */
    race_eggman_draw(&tasks[0]);
    CHECK_INT(trees, 2);
    CHECK_NEAR(tree_at[12], 50.0F, 0.001F);
    CHECK_NEAR(tree_at[8], 1.0F, 0.001F);
    race_eggman_spark(&tasks[0], &race_sparks[0]);
    CHECK_NEAR(sparks[0].pos.x, 50.0F - 7.747F, 0.001F);
    CHECK_NEAR(sparks[0].pos.y, 4.886F, 0.001F);
    CHECK_NEAR(sparks[0].pos.z, -8.1F, 0.001F);
    CHECK_NEAR(sparks[0].speed.x, -2.0F, 0.001F);
    CHECK_NEAR(sparks[0].speed.y, 0.0F, 0.001F);
    race_eggman_glare(&tasks[0]);
    CHECK_NEAR(glare_pos.x, 59.714F, 0.001F);
    CHECK_NEAR(glare_dir.x, 1.0F, 0.001F);
    CHECK_NEAR(glare_dir.z, 0.0F, 0.001F);
    work->ang.y = 0;
    work->ang.z = 0x4000; /* x to y */
    race_eggman_draw(&tasks[0]);
    CHECK_NEAR(tree_at[1], 1.0F, 0.001F);
    race_eggman_spark(&tasks[0], &race_sparks[2]);
    CHECK_NEAR(sparks[1].pos.y, -8.1F, 0.001F);
    race_eggman_glare(&tasks[0]);
    CHECK_NEAR(glare_pos.x, 50.6F, 0.001F);
    CHECK_INT(_stack_size_, 1);
}

/* the voices */

/* the voice said as the lead goes from one to the other */
static int said(int from, int to)
{
    struct task_work *work = &works[0].work;

    VARS(work)->point[0] = 20 + from;
    VARS(work)->point[1] = 20;
    extra.wait = 0;
    extra.last = SAY_START;
    extra.turns = 0;
    voice = -1;
    race_voice_step(&tasks[0], 20 + to, 20);
    return voice < 0 ? -1 : extra.last;
}

TEST(the_racers_change_of_lead_is_said)
{
    racing(POINT_RUN);
    race_voice_step(&tasks[0], 5, 0);
    CHECK_INT(extra.mode, VOICES_WAIT);
    race_voice_step(&tasks[0], 5, 1);
    CHECK_INT(extra.mode, VOICES_RACE);
    CHECK_INT(extra.last, SAY_START);
    CHECK_INT(voice, race_sonic_voices[15]);
    CHECK_INT(extra.wait, 180);
    CHECK_INT(said(2, 1), SAY_RACER_CLOSES);
    CHECK_INT(said(0, 1), SAY_LEADING);
    CHECK_INT(said(-3, 2), SAY_LEADING);
    CHECK_INT(said(1, 2), -1);
    CHECK_INT(said(3, 2), -1);
    CHECK_INT(said(-2, -1), SAY_TAILS_CLOSES);
    CHECK_INT(said(0, -1), SAY_TRAILING);
    CHECK_INT(said(2, -9), SAY_TRAILING);
    CHECK_INT(said(-8, -9), SAY_FAR_BEHIND);
    CHECK_INT(said(-9, -8), -1);
    CHECK_INT(said(-9, -9), -1);
    CHECK_INT(said(3, 0), -1);
    race_set_won();
    CHECK_INT(said(2, 1), -1);
}

TEST(a_saying_turns_between_two_voices_and_waits)
{
    racing(POINT_RUN);
    extra.last = SAY_START;
    race_say(&extra, SAY_LEADING);
    CHECK_INT(voice, race_sonic_voices[5]);
    CHECK_INT(extra.wait, 180);
    race_say(&extra, SAY_TRAILING);
    CHECK_INT(voices_said, 1);
    extra.wait = 0;
    race_say(&extra, SAY_LEADING);
    CHECK_INT(voices_said, 1);
    race_say(&extra, SAY_TRAILING);
    CHECK_INT(voice, race_sonic_voices[7]);
    extra.wait = 0;
    race_say(&extra, SAY_LEADING);
    CHECK_INT(voice, race_sonic_voices[4]);
    /* Eggman's on Speed Highway */
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    extra.wait = 0;
    race_say(&extra, SAY_TRAILING);
    CHECK_INT(voice, race_eggman_voices[6]);
}

/* the screen */

TEST(the_bar_marks_each_racers_share)
{
    racing(POINT_RUN);
    race_draw_bar(3.0F, 9.0F, 6.0F, 9.0F);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(sprites[0].n, RACE_BAR);
    CHECK_FLOAT(sprites[0].sprite.sx, 16.0F);
    CHECK_FLOAT(sprites[0].sprite.p.x, 184.0F);
    CHECK_FLOAT(sprites[0].sprite.p.y, 424.0F);
    CHECK_INT(sprites[1].n, RACE_SONIC);
    CHECK_NEAR(sprites[1].sprite.p.x, 354.0F, 0.001F);
    CHECK_FLOAT(sprites[1].sprite.p.y, 416.0F);
    CHECK_FLOAT(sprites[1].sprite.sx, 1.0F);
    CHECK_INT(sprites[2].n, RACE_TAILS);
    CHECK_NEAR(sprites[2].sprite.p.x, 269.0F, 0.001F);
    CHECK(sprites[2].pri > sprites[1].pri && sprites[1].pri > sprites[0].pri);
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    sprite_count = 0;
    race_draw_bar(3.0F, 9.0F, 6.0F, 9.0F);
    CHECK_INT(sprites[1].n, RACE_EGGMAN);
    hud_hidden = -1;
    race_draw_bar(3.0F, 9.0F, 6.0F, 9.0F);
    hud_hidden = 0;
    frame_step = 0;
    race_draw_bar(3.0F, 9.0F, 6.0F, 9.0F);
    CHECK_INT(sprite_count, 3);
}

TEST(the_banner_grows_shrinks_and_stays)
{
    struct task_work *work = racing(POINT_RUN);
    int i;

    work->mode = BANNER_INIT;
    race_set_won();
    race_result_step(&tasks[0]);
    CHECK_FLOAT(BANNER(work)->sprite, 3.0F);
    CHECK_FLOAT(BANNER(work)->scale, 0.5F);
    CHECK(tasks[0].draw == race_banner_draw);
    for (i = 1; i < 14; i++) {
        race_result_step(&tasks[0]);
        CHECK_FLOAT(BANNER(work)->scale, 0.5F + (0.25F * i));
        CHECK_INT(work->mode, BANNER_GROW);
    }
    race_result_step(&tasks[0]);
    CHECK_FLOAT(BANNER(work)->scale, 4.0F);
    CHECK_INT(work->mode, BANNER_SHRINK);
    for (i = 0; i < 7; i++) {
        race_result_step(&tasks[0]);
    }
    CHECK_FLOAT(BANNER(work)->scale, 2.25F);
    CHECK_INT(work->mode, BANNER_SHRINK);
    race_result_step(&tasks[0]);
    race_result_step(&tasks[0]);
    CHECK_FLOAT(BANNER(work)->scale, 2.0F);
    CHECK_INT(work->mode, BANNER_SHOW);
    CHECK_INT(stub_calls("object_step_draw"), 24);
    race_banner_draw(&tasks[0]);
    CHECK_INT(sprite_count, 4);
    for (i = 0; i < 4; i++) {
        CHECK_INT(sprites[i].n, RACE_YOU_WIN + i);
        CHECK_FLOAT(sprites[i].sprite.sx, 2.0F);
        CHECK_FLOAT(sprites[i].sprite.p.x, SCREEN_MIDDLE_X);
        CHECK_FLOAT(sprites[i].sprite.p.y, SCREEN_MIDDLE_Y);
    }
    frame_step = 0;
    race_banner_draw(&tasks[0]);
    CHECK_INT(sprite_count, 4);
    work->mode = BANNER_INIT;
    race_result = RACE_RUNNING;
    race_result_step(&tasks[0]);
    CHECK_FLOAT(BANNER(work)->sprite, 7.0F);
}

static char *loaded;
static NJS_TEXLIST *loaded_into, *released;

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    loaded = name;
    loaded_into = texlist;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    return 0;
}

TEST(texture_tasks_load_and_release)
{
    racing(POINT_RUN);
    race_texture_step(&tasks[0]);
    CHECK_STR(loaded, "MILESRACE");
    CHECK_PTR(loaded_into, &milesrace_texlist);
    CHECK(tasks[0].step == object_idle);
    tasks[0].destructor(&tasks[0]);
    CHECK_PTR(released, &milesrace_texlist);
    race_eggman_texture_step(&tasks[0]);
    CHECK_STR(loaded, "MRACE_EGGMOBLE");
    tasks[0].destructor(&tasks[0]);
    CHECK_PTR(released, &highway_eggmobile_texlist);
}
