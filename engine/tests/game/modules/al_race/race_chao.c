/* modules/al_race/race_chao.c: a Chao in the race: its modes, the choice of
 * the next, the ground and walls, its gains and its voice */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/race_chao.c"
#undef rand

#include "src/object/objects.h"

#define GROWN 5

static struct alife_chao chao;
static struct chao record;
static struct racer racer;
static struct sides_query around; /* what lies about the Chao */
static int wet; /* the terrain's flags as found */
static Bool followed, active;
static int leader; /* how far the first has run */
static int race_kind, eyes, mouth, ripples;
static enum zone_size zone;
static NJS_VECTOR sprayed;

int racer_is_followed(struct racer *of)
{
    return followed;
}

int racer_is_active(struct racer *of)
{
    return active;
}

int racer_place(struct racer *of)
{
    return of->place;
}

int racer_take_command(struct racer *of, int command)
{
    if (of->command != command) {
        return FALSE;
    }
    of->command = COMMAND_NONE;
    return TRUE;
}

void racer_spray(struct racer *of, NJS_POINT3 *pos, NJS_VECTOR *speed)
{
    CHECK_PTR(pos, &WORK->pos);
    sprayed = *speed;
}

int fun_0cb8b860(int place, int what)
{
    CHECK_INT(place, 0);
    CHECK_INT(what, 1);
    return leader;
}

int race_get_kind(int *kind)
{
    *kind = race_kind;
    return 1;
}

enum zone_size zone_get_size(struct collision_work *collision)
{
    return zone;
}

int alife_find_sides(struct chao_terrain *terrain)
{
    memcpy(terrain->query.sides, around.sides, sizeof around.sides);
    terrain->flags = wet;
    return 1;
}

void alife_face_set_eyes(struct alife_chao *of, int which, int steps)
{
    eyes = which;
}

void alife_face_set_mouth(struct alife_chao *of, int which, int steps)
{
    mouth = which;
}

void alife_face_look(struct alife_chao *of, Angle x, Angle z, int steps)
{
    say("look %d %d;", x, steps);
}

void splash_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    say("splash %d;", (int)(speed->y * 10.0F + 0.5F));
}

void ripple_create(NJS_POINT3 *pos, NJS_VECTOR *growth, Float size)
{
    ripples++;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    say("loop %d;", se);
    return 0;
}

void sound_play_near(int se, NJS_POINT3 *pos,
                     const struct sound_falloff *falloff)
{
    CHECK_PTR(pos, &WORK->pos);
    CHECK_PTR(falloff, &race_chao_falloff);
    say("near %d;", se - FIRST_VOICE);
}

/* a Chao alone on a plain, in mode, that faces +x */
static void begin(int mode)
{
    static struct collision_shape shape;

    world_begin();
    memset(&chao, 0, sizeof chao);
    memset(&record, 0, sizeof record);
    memset(&racer, 0, sizeof racer);
    memset(&around, 0, sizeof around);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    SELF->motion = (struct task_motion *)&chao;
    chao.record = &record;
    record.type = GROWN;
    record.pleasure = record.unk_66 = record.anger = 100;
    RACER_VARS(WORK)->racer = &racer;
    racer.work = WORK;
    racer.lane = 3;
    WORK->mode = mode;
    WORK->submode = 0;
    WORK->timer = WORK->tick = 0;
    WORK->flags = 0;
    collision_init(SELF, &shape, 0, 0, 1);
    around.sides[SIDE_BELOW].level = -200.0F;
    around.sides[SIDE_ABOVE].level = 900.0F;
    around.sides[SIDE_MINUS_X].level = around.sides[SIDE_MINUS_Z].level =
        -900.0F;
    around.sides[SIDE_PLUS_X].level = around.sides[SIDE_PLUS_Z].level = 900.0F;
    wet = 0;
    followed = active = FALSE;
    eyes = mouth = -1;
    ripples = 0;
    DICE(0.999);
    world_log[0] = 0;
}

typedef void mode_fn(struct task_work *work, struct alife_chao *chao);

/* run a mode's function count steps, with nothing moved between */
static void run(mode_fn *fn, int count)
{
    while (count--) {
        place(&chao.accel, 0.0F, 0.0F, 0.0F);
        WORK->flags &= ~(CHAO_MAY_SETTLE | CHAO_MAY_LEAVE | CHAO_TILT);
        fn(WORK, &chao);
        WORK->timer++;
        WORK->tick++;
    }
}

#define MAY_BOTH (CHAO_MAY_SETTLE | CHAO_MAY_LEAVE)
#define MAY() (WORK->flags & MAY_BOTH)

TEST(a_skill_gives_a_value_between_two)
{
    begin(MODE_RUN);
    CHECK_NEAR(race_chao_take_skill_value(&racer, 0.0F, 0.25F, 0.5F), 0.25F,
               1e-6F);
    CHECK_NEAR(race_chao_take_skill_value(&racer, 5000.0F, 0.25F, 0.5F), 0.375F,
               1e-6F);
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 9000.0F, 0.0F, 9.0F), 1.25F);
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 9999.0F, 0.25F, 0.5F), 0.9F);
    racer.distance = 1300.0F;
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 9999.0F, 0.25F, 0.5F),
                0.75F);
    racer.distance = 1340.0F;
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 9999.0F, 0.25F, 0.5F), 0.9F);
    WORK->mode = MODE_CLIMB;
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 9999.0F, 0.25F, 0.5F),
                0.75F);
    /* a cheer does as much, once */
    WORK->mode = MODE_RUN;
    racer.flags = RACER_CHEERED | RACER_CURIOUS;
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 0.0F, 0.25F, 0.5F), 0.9F);
    CHECK_INT(racer.flags, RACER_CURIOUS);
    CHECK_FLOAT(race_chao_take_skill_value(&racer, 0.0F, 0.25F, 0.5F), 0.25F);
}

TEST(gains_are_paid_twice_in_64_steps)
{
    int i;

    begin(MODE_RUN);
    for (i = 1; i < 64; i++) {
        racer.sleep_gain = 1;
        racer.unk_64_gain = 2;
        racer.unk_65_gain = 3;
        race_chao_add_gains(WORK, &chao);
        CHECK_INT(record.sleep, i >= 30);
        CHECK_INT(record.unk_64, (i >= 10) * 2 + (i >= 40) * 2);
        CHECK_INT(record.unk_65, (i >= 15) * 3 + (i >= 45) * 3);
        CHECK_INT(racer.sleep_gain, i != 30);
    }
    record.sleep = 199;
    racer.sleep_gain = 5;
    race_chao_add_gains(WORK, &chao);
    CHECK_INT(record.sleep, 200);
    /* a loss is none, and the count goes round */
    record.unk_65 = 50;
    racer.gain_timer = 14;
    racer.unk_65_gain = -3;
    race_chao_add_gains(WORK, &chao);
    CHECK_INT(record.unk_65, 50);
    CHECK_INT(racer.unk_65_gain, 0);
    racer.gain_timer = 0xfffe;
    race_chao_add_gains(WORK, &chao);
    CHECK_INT(racer.gain_timer, 0);
    record.unk_64 = record.unk_65 = 199;
    racer.gain_timer = 9;
    racer.unk_64_gain = racer.unk_65_gain = 9;
    race_chao_add_gains(WORK, &chao);
    CHECK_INT(record.unk_64, 200);
    racer.gain_timer = 44;
    race_chao_add_gains(WORK, &chao);
    CHECK_INT(record.unk_65, 200);
}

TEST(a_small_zone_is_noticed)
{
    begin(MODE_RUN);
    zone = ZONE_SMALL;
    racer.in_zone = 1;
    race_chao_set_in_zone(WORK, &chao);
    CHECK_INT(racer.in_zone, 0);
    touch(WORK->collision, SELF);
    race_chao_set_in_zone(WORK, &chao);
    CHECK_INT(racer.in_zone, 1);
    zone = ZONE_LARGE;
    race_chao_set_in_zone(WORK, &chao);
    CHECK_INT(racer.in_zone, 0);
}

TEST(a_step_moves_it_by_its_speed)
{
    begin(MODE_RUN);
    place(&chao.speed, 1.0F, 1.0F, 1.0F);
    place(&chao.accel, 0.5F, 0.25F, -0.5F);
    race_chao_integrate(WORK, &chao);
    CHECK_VEC(chao.speed, 1.5F, 1.2F, 0.5F, 1e-6F);
    CHECK_VEC(WORK->pos, 11.5F, 21.2F, 30.5F, 1e-5F);
    CHECK_VEC(chao.accel, 0.0F, 0.0F, 0.0F, 0.0F);
    racer.flags = RACER_TURNING;
    place(&chao.accel, 0.5F, 0.05F, -0.5F);
    race_chao_integrate(WORK, &chao);
    CHECK_VEC(chao.speed, 1.5F, 1.2F, 0.5F, 1e-6F);
    CHECK_VEC(WORK->pos, 11.5F, 22.4F, 30.5F, 1e-5F);
    CHECK_VEC(chao.accel, 0.0F, 0.0F, 0.0F, 0.0F);
}

/* the motion a Chao takes to run with these */
static int runs_with(int run_skill, int fly, int kind)
{
    begin(MODE_RUN);
    record.skills.run = run_skill;
    record.skills.fly = fly;
    record.kind = kind;
    run(race_chao_run, 1);
    CHECK_INT(chao.motion.flags & MOTION_NEW, MOTION_NEW);
    CHECK_INT(racer.run_motion, chao.motion.id);
    return chao.motion.id;
}

TEST(a_grown_chao_s_run_goes_by_its_skills)
{
    CHECK_INT(runs_with(3500, 9999, 0), 0);
    CHECK_INT(runs_with(3500, 9999, 1), 48);
    CHECK_INT(runs_with(3501, 3500, 1), 49);
    CHECK_INT(runs_with(3501, 3501, 1), 10);
    CHECK_FLOAT(chao.terrain.query_height, 7.0F);
}

TEST(a_grown_chao_runs)
{
    begin(MODE_RUN);
    run(race_chao_run, 1);
    CHECK_VEC(chao.accel, 0.023F, 0.0F, 0.0F, 1e-6F);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    CHECK_INT(racer.sleep_gain, 1);
    CHECK_INT(racer.unk_64_gain, 1);
    place(&chao.speed, 0.0F, 0.0F, -3.0F);
    WORK->ang.y = 0x4000;
    run(race_chao_run, 1);
    CHECK_VEC(chao.accel, 0.0F, 0.0F, -0.023F, 1e-4F);
    CHECK_VEC(chao.speed, 0.0F, 0.0F, -0.25F, 1e-5F);
    CHECK_NEAR(chao.motion.rate, 0.125F, 1e-5F);
    /* across its heading the speed is braked */
    place(&chao.speed, 0.2F, 0.0F, 0.0F);
    run(race_chao_run, 1);
    CHECK_NEAR(chao.accel.x, -0.0046F, 1e-5F);
    WORK->timer = 61;
    run(race_chao_run, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    /* then it weaves */
    WORK->ang.y = 0;
    racer.phase = 0x4000;
    place(&chao.speed, 0.0F, 0.0F, 0.0F);
    WORK->timer = 90;
    run(race_chao_run, 1);
    CHECK_NEAR(chao.accel.z, 0.0F, 1e-6F);
    run(race_chao_run, 1);
    CHECK_NEAR(chao.accel.z, 0.01F, 1e-6F);
}

TEST(a_rise_holds_a_runner_back)
{
    static const Float left[3][3] = {
        {0.03F, 0.0F, 0.7F}, {5.0F, 0.0F, 0.5F}, {5.0F, 10000.0F, 0.75F}};
    static mode_fn *const fns[2] = {race_chao_run, race_chao_walk};
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            begin(MODE_RUN);
            racer.rise = left[i][0];
            record.skills.power = left[i][1];
            record.type = j & 1 ? CHAO_CHILD : GROWN;
            run(fns[j / 2], 1);
            CHECK_NEAR(chao.accel.x, 0.023F * left[i][2], 1e-5F);
            CHECK_INT(racer.unk_64_gain, j == 0 ? 2 : 0);
        }
    }
    begin(MODE_RUN);
    racer.rise = 0.01F;
    record.skills.power = 4000;
    run(race_chao_run, 1);
    CHECK_NEAR(chao.accel.x, 0.023F, 1e-6F);
}

TEST(a_runner_stumbles_and_tires)
{
    /* the first stumbles 15 times in 1000, and each place after 2 fewer */
    begin(MODE_RUN);
    WORK->submode = 1;
    WORK->timer = 301;
    DICE(0.0145);
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_KOKE);
    CHECK_INT(WORK->submode, 0);
    begin(MODE_RUN);
    WORK->submode = 1;
    WORK->timer = 300;
    DICE(0.0145);
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    racer.place = 1;
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    /* a tired one pauses, but not in its first second */
    begin(MODE_RUN);
    WORK->submode = 1;
    WORK->timer = 60;
    record.sleep = record.unk_65 = 200;
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_PAUSE_SLEEP);
    CHECK_INT(record.sleep, 0);
    WORK->mode = MODE_RUN;
    WORK->submode = 1;
    WORK->timer = 61;
    record.agres = 1;
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_PAUSE_AGRES);
    CHECK_INT(record.unk_65, 0);
    WORK->mode = MODE_RUN;
    WORK->submode = 1;
    WORK->timer = 61;
    record.agres = 0;
    record.unk_65 = 200;
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_PAUSE_MILD);
}

TEST(a_runner_speaks_now_and_then)
{
    static const Float rates[5] = {0.5F, 2.7F, 2.0F, 2.0F, 1.0F};
    static const Uint8 motions[5] = {0, 48, 10, 49, 77};
    int i;

    begin(MODE_RUN);
    WORK->submode = 1;
    WORK->tick = 120;
    run(race_chao_run, 1);
    CHECK_INT(racer.voice, 0);
    run(race_chao_run, 1);
    CHECK_INT(racer.voice, 1);
    CHECK_INT(WORK->tick, 10);
    racer.rise = 0.001F;
    WORK->tick = 121;
    run(race_chao_run, 1);
    CHECK_INT(racer.voice, 5);
    for (i = 0; i < 5; i++) {
        racer.run_motion = motions[i];
        place(&chao.speed, 0.1F, 0.0F, 0.0F);
        run(race_chao_run, 1);
        CHECK_NEAR(chao.motion.rate, 0.1F * rates[i], 1e-5F);
    }
}

TEST(a_child_runs_its_own_way)
{
    begin(MODE_RUN);
    record.type = 0x80 | CHAO_CHILD;
    followed = TRUE;
    place(&chao.speed, 1.0F, 0.0F, 0.0F);
    run(race_chao_run, 1);
    CHECK_LOG("loop %d;", 0x26d);
    CHECK_INT(chao.motion.id, 47);
    CHECK_NEAR(chao.speed.x, 0.1F, 1e-6F);
    CHECK_NEAR(chao.motion.rate, 1.5F, 1e-5F);
    CHECK_INT(WORK->flags & CHAO_TILT, CHAO_TILT);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    CHECK_INT(racer.sleep_gain, 1);
    followed = FALSE;
    WORK->tick = 127;
    racer.phase = 0x4000;
    WORK->timer = 91;
    run(race_chao_run, 1);
    CHECK_INT(racer.voice, 2);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_NEAR(chao.accel.z, 0.01F, 1e-4F);
    record.sleep = 200;
    run(race_chao_run, 1);
    CHECK_INT(WORK->mode, MODE_PAUSE_SLEEP);
    CHECK_INT(record.sleep, 0);
    CHECK_LOG("%s", "");
    /* one that starts late runs as grown */
    begin(MODE_RUN);
    record.type = CHAO_CHILD;
    racer.flags = RACER_LATE_START;
    run(race_chao_run, 1);
    CHECK_INT(chao.motion.id, 0);
}

TEST(a_push_goes_by_power)
{
    static const int by[3][3] = {
        {5000, 0, 159}, {5000, 1, 128}, {5001, 1, 160}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(MODE_PUSH);
        record.skills.power = by[i][0];
        record.kind = by[i][1];
        run(race_chao_push, 1);
        CHECK_INT(chao.motion.id, by[i][2]);
        CHECK_INT(racer.run_motion, by[i][2]);
    }
    CHECK_INT(racer.unk_64_gain, 3);
    CHECK_INT(racer.sleep_gain, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_INT(eyes, 1);
    WORK->tick = 91;
    run(race_chao_push, 1);
    CHECK_INT(racer.voice, 7);
    CHECK_INT(chao.icon.kind, ICON_HURT);
    CHECK_INT(chao.icon.timer, 10);
    record.skills.power = 0;
    followed = TRUE;
    WORK->tick = 90;
    place(&chao.speed, 5.0F, 0.0F, 0.0F);
    racer.sound_distance = 3.95F;
    racer.voice = 0;
    run(race_chao_push, 1);
    CHECK_NEAR(chao.speed.x, 0.1F, 1e-6F);
    CHECK_NEAR(chao.motion.rate, 0.68F, 1e-5F);
    CHECK_LOG("sound %d;", SE_STEP);
    CHECK_FLOAT(racer.sound_distance, 0.0F);
    CHECK_INT(racer.voice, 0);
    run(race_chao_push, 1);
    CHECK_INT(racer.voice, 5);
    CHECK_LOG("%s", "");
    WORK->timer = 301;
    DICE(0.0);
    run(race_chao_push, 1);
    CHECK_INT(WORK->mode, MODE_KOKE);
}

TEST(a_walk_steps_and_settles)
{
    begin(MODE_WALK);
    followed = TRUE;
    DICE(0.5);
    place(&chao.speed, 0.1F, 0.0F, 0.0F);
    run(race_chao_walk, 1);
    CHECK_INT(WORK->timer, 31);
    CHECK_NEAR(chao.accel.x, 0.016F, 1e-5F);
    CHECK_NEAR(chao.motion.rate, 0.05F, 1e-5F);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    racer.sound_distance = 3.95F;
    WORK->timer = 120;
    WORK->tick = 73;
    run(race_chao_walk, 1);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    CHECK_LOG("sound %d;", SE_STEP);
    CHECK_INT(racer.voice, 1);
    CHECK_INT(WORK->tick, 6);
    run(race_chao_walk, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_LOG("%s", "");
}

TEST(a_rest_slows_to_a_stop)
{
    begin(MODE_REST);
    followed = TRUE;
    run(race_chao_rest, 61);
    CHECK_LOG("%s", "");
    CHECK_NEAR(chao.accel.x, 0.023F, 1e-6F);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    run(race_chao_rest, 1);
    CHECK_LOG("sound %d;", SE_REST);
    CHECK_INT(MAY(), MAY_BOTH);
    place(&chao.speed, 0.4F, 0.0F, 0.0F);
    run(race_chao_rest, 1);
    CHECK_NEAR(chao.accel.x, -0.05F, 1e-6F);
    CHECK_NEAR(chao.motion.rate, 0.2F, 1e-6F);
    CHECK_INT(WORK->submode, 2);
    place(&chao.speed, 0.05F, 0.0F, 0.05F);
    run(race_chao_rest, 1);
    CHECK_VEC(chao.accel, -0.05F, 0.0F, -0.05F, 1e-6F);
    CHECK_INT(chao.motion.id, 4);
    CHECK_INT(eyes, -1);
    run(race_chao_rest, 1);
    CHECK_INT(eyes, 4);
}

TEST(a_toy_is_played_for_ten_seconds)
{
    static const int toys[3][3] = {{MODE_PLAY_RAPPA, 41, 2},
                                   {MODE_PLAY_JYOURO, 116, 3},
                                   {MODE_PLAY_SCOOP, 76, 4}};
    static const char *const first[3] = {"sound 622;", "", ""};
    static const char *const second[3] = {
        "sound 622;", "loop 619;loop 619;sound 619;", "sound 633;"};
    int i;

    for (i = 0; i < 3; i++) {
        begin(toys[i][0]);
        followed = TRUE;
        place(&chao.speed, 1.0F, 0.0F, -1.0F);
        run(race_chao_play, 1);
        CHECK_LOG("sound 616;");
        CHECK_VEC(chao.accel, -0.1F, 0.0F, 0.1F, 1e-6F);
        CHECK_INT(racer.voice, 9);
        CHECK_INT(racer.flags, RACER_HELD);
        CHECK_INT(chao.motion.id, 20);
        CHECK_INT(chao.icon.kind, ICON_SYMBOL_5);
        run(race_chao_play, 60);
        CHECK_LOG("%s", "");
        run(race_chao_play, 1);
        CHECK_LOG("%s", first[i]);
        CHECK_INT(chao.motion.id, toys[i][1]);
        CHECK_INT(WORK->submode, toys[i][2]);
        CHECK_INT(WORK->timer, 1);
        WORK->timer = 0;
        racer.voice = 0;
        run(race_chao_play, 2);
        CHECK_LOG("%s", second[i]);
        CHECK_INT(eyes, 2);
        CHECK_INT(mouth, i == 0 ? -1 : i == 1 ? 3 : 1);
        CHECK_INT(racer.voice, i == 0 ? 0 : i == 1 ? 2 : 17);
        followed = FALSE;
        run(race_chao_play, 599);
        CHECK_LOG("%s", "");
        CHECK_INT(WORK->submode, toys[i][2]);
        run(race_chao_play, 1);
        CHECK_INT(WORK->submode, 5);
        CHECK_INT(WORK->mode, toys[i][0]);
        run(race_chao_play, 1);
        CHECK_INT(WORK->mode, MODE_RUN);
    }
    CHECK_INT(stub_calls("racer_hold_path") > 600, TRUE);
}

TEST(a_player_is_called_away)
{
    begin(MODE_PLAY_RAPPA);
    racer.command = COMMAND_RACE;
    run(race_chao_play, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    begin(MODE_PLAY_RAPPA);
    racer.command = COMMAND_RETURN;
    run(race_chao_play, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    begin(MODE_PLAY_RAPPA);
    racer.flags = RACER_CHEERED;
    run(race_chao_play, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    CHECK_LOG("%s", "");
}

TEST(a_tumble_lasts_a_second)
{
    begin(MODE_KOKE);
    followed = TRUE;
    place(&chao.speed, 1.0F, 0.0F, -1.0F);
    run(race_chao_koke, 1);
    CHECK_LOG("sound 613;");
    CHECK_VEC(chao.accel, -0.03F, 0.0F, 0.03F, 1e-6F);
    CHECK_INT(chao.motion.id, 1);
    CHECK_NEAR(chao.motion.rate, 1.41421F, 1e-4F);
    CHECK_INT(chao.icon.kind, ICON_GLAD);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    CHECK_INT(racer.unk_65_gain, 3);
    run(race_chao_koke, 29);
    CHECK_INT(racer.voice, 0);
    run(race_chao_koke, 1);
    CHECK_INT(racer.voice, 15);
    /* it is level, so it stays down for no more */
    DICE(0.0);
    run(race_chao_koke, 30);
    CHECK_INT(WORK->submode, 1);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    run(race_chao_koke, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_NEAR(chao.accel.y, 0.065F, 1e-6F);
    /* uphill it brakes twice as hard, and down it doesn't */
    racer.rise = 0.2F;
    run(race_chao_koke, 1);
    CHECK_NEAR(chao.accel.x, -0.06F, 1e-6F);
    racer.rise = -0.2F;
    run(race_chao_koke, 1);
    CHECK_NEAR(chao.accel.x, 0.0F, 1e-6F);
    begin(MODE_KOKE);
    record.type = CHAO_CHILD;
    racer.flags = RACER_CHEERED;
    run(race_chao_koke, 1);
    CHECK_INT(chao.motion.id, 46);
    CHECK_INT(MAY(), MAY_BOTH);
}

/* whether a Chao tumbling down by rise stays down */
static Bool stays_down(Float rise, int agres, double chance)
{
    begin(MODE_KOKE);
    racer.rise = rise;
    record.agres = agres;
    WORK->submode = 1;
    WORK->timer = 60;
    DICE(chance, 0.5);
    run(race_chao_koke, 1);
    return WORK->submode == 2;
}

TEST(a_tumble_downhill_may_hold_it_down)
{
    CHECK_INT(stays_down(-0.1F, 0, 0.66), TRUE);
    CHECK_INT(stays_down(-0.1F, 0, 0.67), FALSE);
    CHECK_INT(stays_down(-0.1F, 50, 0.4), FALSE);
    CHECK_INT(stays_down(-0.08F, 0, 0.0), FALSE);
    CHECK_INT(stays_down(-0.09F, 0, 0.0), TRUE);
    CHECK_INT(WORK->timer, 16);
    CHECK_INT(chao.icon.kind, ICON_HURT);
    run(race_chao_koke, 1);
    CHECK_INT(chao.motion.id, 62);
    CHECK_INT(racer.unk_65_gain, -3);
    WORK->timer = 65;
    run(race_chao_koke, 1);
    CHECK_INT(racer.voice, 13);
    WORK->timer = 120;
    run(race_chao_koke, 1);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    run(race_chao_koke, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_NEAR(chao.accel.y, 0.065F, 1e-6F);
}

static int pause_motion;

static void pause_step(struct task_work *work, struct alife_chao *of)
{
    race_chao_pause(work, of, pause_motion);
}

TEST(a_pause_runs_by_its_motion)
{
    static const int kinds[4][3] = {
        {84, 84, 3}, {78, 78, 5}, {63, 63, 2}, {99, 84, 3}};
    static const char *const looks[4] = {"look 0 180;", "look 16384 300;", "",
                                         "look 0 180;"};
    int i;

    for (i = 0; i < 4; i++) {
        begin(MODE_PAUSE_MILD);
        pause_motion = kinds[i][0];
        place(&chao.speed, 0.2F, 0.0F, 0.0F);
        run(pause_step, 1);
        CHECK_NEAR(chao.accel.x, -0.02F, 1e-6F);
        CHECK_NEAR(chao.motion.rate, 0.1F, 1e-6F);
        CHECK_INT(racer.flags, RACER_HELD);
        run(pause_step, 59);
        CHECK_INT(WORK->submode, 1);
        run(pause_step, 1);
        CHECK_LOG("%s", looks[i]);
        CHECK_INT(chao.motion.id, kinds[i][1]);
        CHECK_INT(WORK->submode, 2);
        WORK->timer = kinds[i][2] * 60;
        run(pause_step, 1);
        CHECK_NEAR(chao.accel.x, -0.2F, 1e-6F);
        CHECK_INT(MAY(), CHAO_MAY_LEAVE);
        CHECK_INT(WORK->flags & CHAO_TILT, i == 1 ? CHAO_TILT : 0);
        CHECK_INT(eyes, i == 1 ? 4 : -1);
        run(pause_step, 1);
        CHECK_INT(MAY(), MAY_BOTH);
        /* a slow one stops at once, and a cheer ends it */
        begin(MODE_PAUSE_MILD);
        racer.flags = RACER_CHEERED;
        run(pause_step, 1);
        CHECK_INT(WORK->submode, 2);
        CHECK_INT(MAY(), MAY_BOTH);
    }
}

TEST(a_pause_sounds_where_it_is_followed)
{
    begin(MODE_PAUSE_MILD);
    pause_motion = 84;
    followed = TRUE;
    run(pause_step, 1);
    CHECK_INT(WORK->tick, 1);
    run(pause_step, 1);
    CHECK_INT(racer.voice, 17);
    racer.voice = 0;
    run(pause_step, 100);
    CHECK_INT(racer.voice, 0);
    begin(MODE_PAUSE_SLEEP);
    pause_motion = 78;
    followed = TRUE;
    run(pause_step, 1);
    CHECK_LOG("look 16384 300;");
    run(pause_step, 60);
    CHECK_LOG("%s", "");
    run(pause_step, 1);
    CHECK_LOG("sound %d;", SE_PAUSE_SLEEP);
    run(pause_step, 61);
    CHECK_LOG("sound %d;", SE_PAUSE_SLEEP);
    begin(MODE_PAUSE_AGRES);
    pause_motion = 63;
    followed = TRUE;
    run(pause_step, 20);
    CHECK_LOG("%s", "");
    run(pause_step, 1);
    CHECK_LOG("sound %d;", SE_PAUSE_AGRES);
    run(pause_step, 100);
    CHECK_LOG("%s", "");
}

/* water at level, over it or under */
static void water(int side, Float level)
{
    chao.terrain.flags =
        side == SIDE_ABOVE ? TERRAIN_WATER_ABOVE : TERRAIN_WATER_BELOW;
    chao.terrain.query.sides[side].level = level;
}

TEST(the_water_s_level_is_found)
{
    begin(MODE_SWIM);
    CHECK_FLOAT(race_chao_water_level(WORK, &chao), NO_WATER);
    water(SIDE_BELOW, 5.0F);
    CHECK_FLOAT(race_chao_water_level(WORK, &chao), 5.0F);
    water(SIDE_ABOVE, 6.0F);
    chao.terrain.flags |= TERRAIN_WATER_BELOW;
    CHECK_FLOAT(race_chao_water_level(WORK, &chao), 6.0F);
}

TEST(a_drowning_chao_struggles)
{
    begin(MODE_DROWN);
    followed = TRUE;
    water(SIDE_ABOVE, 32.5F); /* 10 over where it would float */
    place(&chao.speed, 1.0F, 0.0F, 2.0F);
    run(race_chao_drown, 1);
    CHECK_NEAR(chao.accel.y, 0.08F, 1e-6F);
    CHECK_VEC(sprayed, -1.25F, 0.5F, -2.5F, 1e-6F);
    CHECK_INT(racer.voice, 14);
    CHECK_INT(racer.unk_65_gain, 4);
    CHECK_INT(eyes, 1);
    CHECK_INT(mouth, 5);
    CHECK_INT(MAY(), 0);
    CHECK_INT(ripples, 0);
    run(race_chao_drown, 1); /* on an odd step */
    CHECK_INT(ripples, 1);
    CHECK_LOG("sound 624;");
    DICE(0.85);
    run(race_chao_drown, 2);
    CHECK_INT(ripples, 1);
    water(SIDE_ABOVE, 20.0F);
    run(race_chao_drown, 1);
    CHECK_NEAR(chao.accel.y, 0.047F, 1e-6F);
    water(SIDE_ABOVE, 19.5F);
    run(race_chao_drown, 1);
    CHECK_FLOAT(chao.accel.y, 0.0F);
    racer.flags |= RACER_CHEERED;
    run(race_chao_drown, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    racer.flags = 0;
    WORK->timer = 72;
    run(race_chao_drown, 1);
    CHECK_INT(MAY(), 0);
    run(race_chao_drown, 1);
    CHECK_INT(MAY(), MAY_BOTH);
}

/* the motion a Chao takes to swim with these */
static int swims_with(int type, int swim, double chance)
{
    begin(MODE_SWIM);
    record.type = type;
    record.skills.swim = swim;
    water(SIDE_ABOVE, 32.5F);
    DICE(chance, 0.999);
    run(race_chao_swim, 1);
    return chao.motion.id;
}

TEST(a_swim_goes_by_its_skill)
{
    CHECK_INT(swims_with(GROWN, 2000, 0.999), 16);
    CHECK_INT(swims_with(GROWN, 2001, 0.999), 15);
    CHECK_INT(swims_with(CHAO_SWIM, 0, 0.24), 100);
    CHECK_INT(swims_with(CHAO_SWIM, 0, 0.25), 15);
    CHECK_INT(racer.sleep_gain, 2);
    CHECK_INT(racer.unk_65_gain, 2);
    CHECK_INT(MAY(), 0);
    CHECK_NEAR(chao.accel.y, 0.08F, 1e-6F);
    WORK->timer = 60;
    run(race_chao_swim, 1);
    CHECK_INT(MAY(), 0);
    run(race_chao_swim, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    CHECK_INT(ripples, 1);
    place(&chao.speed, 1.0F, 0.0F, 0.0F);
    run(race_chao_swim, 1);
    CHECK_NEAR(chao.speed.x, 0.13F, 1e-6F);
    CHECK_NEAR(chao.motion.rate, 1.0F, 1e-6F);
    swims_with(GROWN, 2000, 0.999);
    CHECK_INT(racer.unk_65_gain, 0);
}

TEST(a_swimmer_s_stroke_ends_by_sounding_each_step)
{
    swims_with(GROWN, 0, 0.999);
    followed = TRUE;
    racer.sound_distance = 5.4F;
    place(&chao.speed, 0.1F, 0.0F, 0.0F);
    run(race_chao_swim, 1);
    CHECK_LOG("%s", "");
    run(race_chao_swim, 3);
    CHECK_LOG("sound 601;sound 601;sound 601;");
}

TEST(a_swimmer_lands_or_drowns)
{
    swims_with(GROWN, 9000, 0.999);
    WORK->flags |= CHAO_ON_GROUND;
    water(SIDE_ABOVE, 23.5F);
    run(race_chao_swim, 1);
    CHECK_INT(WORK->mode, MODE_SWIM);
    water(SIDE_ABOVE, 23.4F);
    run(race_chao_swim, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    /* the worst drowns ten times in 3000 */
    swims_with(GROWN, 0, 0.999);
    DICE(0.0032);
    run(race_chao_swim, 2);
    CHECK_INT(WORK->mode, MODE_DROWN);
    swims_with(GROWN, 1500, 0.999);
    DICE(0.0032);
    run(race_chao_swim, 2);
    CHECK_INT(WORK->mode, MODE_SWIM);
    swims_with(GROWN, 5000, 0.999);
    DICE(0.0);
    run(race_chao_swim, 2);
    CHECK_INT(WORK->mode, MODE_SWIM);
}

static int meal_seconds;

static void eat_step(struct task_work *work, struct alife_chao *of)
{
    race_chao_eat(work, of, 58, meal_seconds);
}

TEST(a_meal_is_eaten_standing)
{
    begin(MODE_EAT);
    meal_seconds = 0;
    run(eat_step, 1);
    CHECK_INT(chao.motion.id, 58);
    CHECK_INT(WORK->submode, 3);
    CHECK_INT(MAY(), MAY_BOTH);
    place(&chao.speed, 0.5F, 0.0F, 0.25F);
    run(eat_step, 1);
    CHECK_VEC(chao.accel, -0.5F, 0.0F, -0.25F, 0.0F);
    WORK->timer = 1200;
    run(eat_step, 1);
    CHECK_INT(WORK->mode, MODE_EAT);
    run(eat_step, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    /* or walked to for a while */
    begin(MODE_EAT);
    meal_seconds = 1;
    run(eat_step, 61);
    CHECK_INT(WORK->submode, 1);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    CHECK_INT(chao.motion.id, 0);
    run(eat_step, 1);
    CHECK_INT(WORK->submode, 2);
    place(&chao.speed, 0.4F, 0.0F, 0.0F);
    run(eat_step, 1);
    CHECK_NEAR(chao.accel.x, -0.05F, 1e-6F);
    place(&chao.speed, 0.0F, 0.0F, 0.0F);
    run(eat_step, 1);
    CHECK_INT(chao.motion.id, 58);
    CHECK_INT(WORK->submode, 3);
}

TEST(a_swing_is_two_strokes)
{
    begin(MODE_SWING);
    followed = TRUE;
    place(&chao.speed, 0.5F, 0.0F, 0.25F);
    run(race_chao_swing, 41);
    CHECK_VEC(chao.accel, -0.5F, 0.0F, -0.25F, 0.0F);
    CHECK_INT(racer.voice, 8);
    CHECK_INT(mouth, 4);
    CHECK_INT(chao.icon.kind, ICON_GLAD_3);
    CHECK_INT(racer.unk_64_gain, 2);
    CHECK_LOG("%s", "");
    run(race_chao_swing, 1);
    CHECK_LOG("sound %d;", SE_SWING);
    run(race_chao_swing, 50);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    run(race_chao_swing, 1);
    CHECK_INT(MAY(), MAY_BOTH);
}

TEST(a_goal_is_met_standing)
{
    begin(MODE_GOAL);
    place(&chao.speed, 0.5F, 0.0F, 0.5F);
    run(race_chao_goal, 1);
    CHECK_INT(chao.motion.id, 11);
    CHECK_VEC(chao.accel, -0.05F, 0.0F, -0.05F, 1e-6F);
    CHECK_INT(chao.icon.kind, ICON_SYMBOL_4);
    CHECK_INT(chao.icon.timer, 2);
    CHECK_INT(MAY(), CHAO_MAY_SETTLE);
    /* a speed back along an axis ends at once */
    place(&chao.speed, -0.5F, 0.0F, -0.5F);
    run(race_chao_goal, 1);
    CHECK_VEC(chao.speed, 0.0F, 0.0F, 0.0F, 0.0F);
    WORK->tick = 85;
    run(race_chao_goal, 1);
    CHECK_INT(racer.voice, 2);
    CHECK_INT(WORK->tick, 10);
    WORK->timer = 121;
    run(race_chao_goal, 1);
    CHECK_INT(WORK->submode, 1);
    racer.flags = RACER_LATE_START;
    WORK->timer = 120;
    run(race_chao_goal, 1);
    CHECK_INT(WORK->submode, 1);
    place(&chao.speed, -0.5F, 0.0F, 0.5F);
    run(race_chao_goal, 1);
    CHECK_INT(WORK->submode, 6);
    CHECK_INT(chao.motion.id, 155);
    CHECK_FLOAT(chao.speed.x, 0.0F);
    CHECK_NEAR(chao.accel.z, -0.1F, 1e-6F); /* braked twice */
    chao.motion.id = 0;
    place(&chao.speed, 0.5F, 0.0F, -0.5F);
    run(race_chao_goal, 1);
    CHECK_INT(chao.motion.id, 0);
    CHECK_FLOAT(chao.speed.z, 0.0F);
}

TEST(a_stand_closes_its_eyes)
{
    begin(MODE_WAIT);
    run(fun_0cb83ec0, 1);
    CHECK_INT(chao.motion.id, 8);
    CHECK_FLOAT(chao.motion.rate, 0.5F);
    CHECK_INT(eyes, -1);
    run(fun_0cb83ec0, 1);
    CHECK_INT(eyes, 4);
    WORK->submode = 2;
    eyes = 0;
    run(fun_0cb83ec0, 1);
    CHECK_INT(eyes, 0);
}

TEST(a_wait_idles_until_the_start)
{
    begin(MODE_WAIT);
    DICE(0.39, 0.5);
    run(race_chao_wait, 1);
    CHECK_INT(chao.motion.id, 8);
    CHECK_INT(WORK->timer, 16);
    CHECK_INT(MAY(), CHAO_MAY_SETTLE);
    WORK->timer = 120;
    run(race_chao_wait, 1);
    CHECK_INT(WORK->submode, 1);
    run(race_chao_wait, 1);
    CHECK_INT(WORK->submode, 0);
    run(race_chao_wait, 1);
    CHECK_INT(chao.motion.id, 9);
    racer.command = COMMAND_RACE;
    DICE(0.951);
    run(race_chao_wait, 1);
    CHECK_INT(WORK->submode, 2);
    CHECK_INT(WORK->timer, 39);
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), CHAO_MAY_SETTLE);
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    begin(MODE_WAIT);
    water(SIDE_ABOVE, 0.0F);
    run(race_chao_wait, 1);
    CHECK_INT(WORK->mode, MODE_FLOAT);
    CHECK_INT(MAY(), 0);
}

TEST(a_late_starter_gives_the_first_a_lead)
{
    begin(MODE_WAIT);
    racer.flags = RACER_LATE_START;
    race_kind = 1;
    run(race_chao_wait, 1);
    CHECK_INT(chao.motion.id, 155);
    chao.motion.id = 0;
    run(race_chao_wait, 1);
    CHECK_INT(chao.motion.id, 0);
    racer.command = COMMAND_RACE;
    run(race_chao_wait, 1);
    leader = 669;
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), CHAO_MAY_SETTLE);
    leader = 670;
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    leader = 0;
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), MAY_BOTH);
    race_kind = 0;
    leader = 159;
    run(race_chao_wait, 1);
    CHECK_INT(MAY(), CHAO_MAY_SETTLE);
}

TEST(a_float_rides_the_water)
{
    begin(MODE_FLOAT);
    water(SIDE_ABOVE, 32.5F);
    place(&chao.speed, 1.0F, 1.0F, -1.0F);
    run(race_chao_float, 1);
    CHECK_INT(chao.motion.id, 4);
    CHECK_VEC(chao.accel, -0.05F, 0.05F, 0.05F, 1e-6F);
    place(&chao.speed, 0.0F, 0.0F, 0.0F);
    water(SIDE_BELOW, 20.5F);
    run(race_chao_float, 1);
    CHECK_NEAR(chao.accel.y, 0.052F, 1e-6F);
    water(SIDE_BELOW, 19.5F);
    run(race_chao_float, 1);
    CHECK_NEAR(chao.accel.y, -0.05F, 1e-6F);
    chao.terrain.flags = 0;
    run(race_chao_float, 1);
    CHECK_INT(WORK->mode, MODE_WAIT);
}

TEST(a_flight_leaps_and_glides)
{
    begin(MODE_FLY);
    followed = TRUE;
    WORK->ang.y = 0x4000;
    record.skills.fly = 1999;
    DICE(0.999);
    run(race_chao_fly, 1);
    CHECK_LOG("sound %d;", SE_CHAO_SQUEAK);
    CHECK_INT(chao.motion.id, 37);
    CHECK_INT(eyes, 1);
    CHECK_INT(racer.voice, 6);
    CHECK_INT(MAY(), MAY_BOTH);
    /* 1.58 long, brought down to its best */
    CHECK_NEAR(njScalor(&chao.speed), 0.67996F, 1e-4F);
    CHECK_NEAR(chao.speed.y / -chao.speed.z, 0.3333F, 1e-3F);
    CHECK_NEAR(chao.accel.y, 0.0025F + 0.035F * 0.1999F, 1e-5F);
    DICE(0.25);
    run(race_chao_fly, 1);
    CHECK_NEAR(chao.accel.y, 0.045F, 1e-6F);
    WORK->tick = 97;
    DICE(0.5);
    run(race_chao_fly, 1);
    CHECK_INT(racer.voice, 3);
    CHECK_INT(WORK->tick, 26);
    WORK->timer = 300;
    run(race_chao_fly, 1);
    CHECK_INT(WORK->mode, MODE_FLY);
    run(race_chao_fly, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    begin(MODE_FLY);
    record.skills.fly = 2000;
    run(race_chao_fly, 1);
    CHECK_INT(chao.motion.id, 14);
    CHECK_INT(eyes, 2);
}

TEST(a_climb_goes_up_the_wall_and_over)
{
    begin(MODE_CLIMB);
    WORK->flags = CHAO_WALL_AHEAD;
    DICE(0.5);
    run(race_chao_climb, 1);
    CHECK_INT(WORK->timer, 8);
    CHECK_INT(racer.flags, RACER_CLIMBING);
    CHECK_INT(racer.unk_64_gain, 5);
    CHECK_INT(racer.sleep_gain, 3);
    CHECK_VEC(chao.accel, 0.01F, 0.055F, 0.0F, 1e-6F);
    place(&chao.speed, 0.0F, 1.0F, 0.0F);
    run(race_chao_climb, 1);
    CHECK_NEAR(chao.motion.rate, 6.3F, 1e-5F);
    CHECK_NEAR(chao.speed.y, 0.15F, 1e-6F);
    racer.overhang = 1;
    place(&chao.speed, 0.0F, 1.0F, 0.0F);
    run(race_chao_climb, 1);
    CHECK_NEAR(chao.speed.y, 0.25F, 1e-6F);
    WORK->tick = 133;
    run(race_chao_climb, 1);
    CHECK_INT(racer.voice, 5);
    CHECK_INT(chao.icon.kind, ICON_HURT);
    record.skills.power = 5001;
    WORK->tick = 133;
    run(race_chao_climb, 1);
    CHECK_INT(racer.voice, 8);
    record.skills.power = 0;
    WORK->flags = 0;
    run(race_chao_climb, 1);
    CHECK_INT(WORK->submode, 2);
    CHECK_FLOAT(chao.terrain.query_height, 3.0F);
    place(&chao.speed, 0.0F, 1.0F, 0.0F);
    run(race_chao_climb, 13);
    CHECK_NEAR(chao.speed.y, 0.1F, 1e-6F);
    CHECK_VEC(chao.accel, 0.002F, 0.055F, 0.0F, 1e-6F);
    WORK->flags = CHAO_WALL_AHEAD; /* a wall again, which starts it over */
    run(race_chao_climb, 1);
    CHECK_INT(WORK->timer, 1);
    WORK->flags = 0;
    run(race_chao_climb, 14);
    CHECK_INT(WORK->mode, MODE_CLIMB);
    run(race_chao_climb, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
    begin(MODE_CLIMB);
    WORK->submode = 2;
    WORK->flags = CHAO_ON_GROUND;
    run(race_chao_climb, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
}

TEST(a_dance_changes_its_steps)
{
    begin(MODE_DANCE);
    followed = TRUE;
    DICE(0.5, 0.75, 0.0);
    place(&chao.speed, 0.8F, 0.0F, 0.0F);
    run(race_chao_dance, 1);
    CHECK_LOG("sound %d;", SE_DANCE + 1);
    CHECK_INT(chao.motion.id, 35);
    CHECK_FLOAT(chao.motion.rate, 4.0F);
    CHECK_NEAR(chao.accel.x, -0.1F, 1e-6F);
    CHECK_INT(racer.flags, RACER_HELD);
    CHECK_INT(MAY(), CHAO_MAY_LEAVE);
    run(race_chao_dance, 50);
    CHECK_INT(WORK->submode, 1);
    run(race_chao_dance, 1);
    CHECK_INT(WORK->submode, 0);
    CHECK_LOG("%s", "");
    run(race_chao_dance, 1);
    CHECK_LOG("sound %d;", SE_DANCE);
    CHECK_INT(chao.motion.id, 32);
    racer.command = COMMAND_RACE;
    run(race_chao_dance, 1);
    CHECK_INT(WORK->mode, MODE_RUN);
}

TEST(the_rest_pose)
{
    begin(MODE_FINISH_4);
    run(race_chao_finish_4, 1);
    CHECK_INT(chao.motion.id, 82);
    CHECK_INT(eyes, -1);
    place(&chao.speed, 0.8F, 0.0F, -0.8F);
    run(race_chao_finish_4, 1);
    CHECK_VEC(chao.accel, -0.1F, 0.0F, 0.1F, 1e-6F);
    CHECK_INT(eyes, 5);
    CHECK_INT(mouth, 6);
    CHECK_INT(chao.icon.kind, ICON_HOLD_2);
    begin(MODE_FINISH_6);
    run(race_chao_finish_6, 1);
    CHECK_INT(chao.motion.id, 83);
    CHECK_INT(eyes, -1);
    run(race_chao_finish_6, 1);
    CHECK_INT(eyes, 5);
    CHECK_INT(chao.icon.timer, 3);
}

TEST(each_mode_has_its_gait)
{
    static const int gaits[23] = {
        GAIT_WAIT,  GAIT_WAIT,  GAIT_FOOT,  GAIT_FOOT,  GAIT_FOOT,  GAIT_FOOT,
        GAIT_FOOT,  GAIT_FOOT,  GAIT_FLY,   GAIT_SWIM,  GAIT_CLIMB, GAIT_FOOT,
        GAIT_STILL, GAIT_STILL, GAIT_STILL, GAIT_STILL, GAIT_STILL, GAIT_STILL,
        GAIT_FOOT,  GAIT_SWIM,  GAIT_STILL, GAIT_STILL, GAIT_STILL};
    static const int motions[23] = {6,  4,  0,  0,   1,  78, 63, 84,
                                    37, 16, 55, 159, 11, 20, 20, 20,
                                    52, 58, 0,  36,  35, 82, 83};
    int i;

    for (i = 0; i < 23; i++) {
        begin(i);
        racer.gait = 99;
        water(SIDE_ABOVE, 32.5F);
        if (i == MODE_WAIT) {
            chao.terrain.flags = 0;
        }
        WORK->flags = MAY_BOTH | CHAO_TILT;
        race_chao_move(WORK, &chao);
        CHECK_INT(racer.gait, gaits[i]);
        CHECK_INT(chao.motion.id, motions[i]);
        CHECK_INT(chao.turn_speed, 0x200);
        /* all but the wait turn to the target */
        CHECK_INT(stub_calls("alife_turn_to_target"), i);
        CHECK_INT(WORK->flags & CHAO_TILT, i == MODE_KOKE ? CHAO_TILT : 0);
    }
}

/* the mode a Chao in mode and gait takes for command, with flags */
static int obeys(int mode, int gait, int command, int flags)
{
    int wetness = chao.terrain.flags;

    begin(mode);
    chao.terrain.flags = wetness;
    racer.gait = gait;
    racer.command = command;
    WORK->flags = flags;
    WORK->submode = 1;
    WORK->timer = 5;
    race_chao_obey(WORK, &chao);
    if (WORK->mode != mode) {
        CHECK_INT(WORK->submode, 0);
        CHECK_INT(WORK->timer, 0);
    }
    return WORK->mode;
}

TEST(a_chao_on_foot_obeys)
{
    static const int asks[7][2] = {{COMMAND_PLAY_RAPPA, MODE_PLAY_RAPPA},
                                   {COMMAND_PLAY_JYOURO, MODE_PLAY_JYOURO},
                                   {COMMAND_PLAY_SCOOP, MODE_PLAY_SCOOP},
                                   {COMMAND_SWING, MODE_SWING},
                                   {COMMAND_EAT, MODE_EAT},
                                   {COMMAND_DANCE, MODE_DANCE},
                                   {COMMAND_HAPPY, MODE_GOAL}};
    int i;

    for (i = 0; i < 7; i++) {
        CHECK_INT(obeys(MODE_WALK, GAIT_FOOT, asks[i][0], CHAO_MAY_LEAVE),
                  asks[i][1]);
        CHECK_INT(racer.command, COMMAND_NONE);
        CHECK_INT(obeys(MODE_WALK, GAIT_FOOT, asks[i][0], 0), MODE_WALK);
        CHECK_INT(racer.command, asks[i][0]);
        CHECK_INT(obeys(MODE_SWIM, GAIT_SWIM, asks[i][0], MAY_BOTH), MODE_SWIM);
        /* and one that stands still */
        CHECK_INT(obeys(MODE_REST, GAIT_STILL, asks[i][0], CHAO_MAY_SETTLE),
                  asks[i][1]);
        CHECK_INT(obeys(asks[i][1], GAIT_STILL, asks[i][0], CHAO_MAY_SETTLE),
                  asks[i][1]);
        CHECK_INT(WORK->timer, 5);
    }
    CHECK_INT(obeys(MODE_WALK, GAIT_FOOT, 0, MAY_BOTH), MODE_RUN);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, 0, MAY_BOTH), MODE_RUN);
    CHECK_INT(WORK->timer, 5);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_REST, MAY_BOTH), MODE_RUN);
    CHECK_INT(racer.command, COMMAND_NONE);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_DEBUG, MAY_BOTH), MODE_KOKE);
    CHECK_INT(obeys(MODE_KOKE, GAIT_FOOT, COMMAND_DEBUG, MAY_BOTH), MODE_KOKE);
    CHECK_INT(WORK->timer, 5);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_WALK, MAY_BOTH), MODE_WALK);
    CHECK_INT(obeys(MODE_WALK, GAIT_FOOT, COMMAND_WALK, MAY_BOTH), MODE_WALK);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_PUSH, MAY_BOTH), MODE_PUSH);
    CHECK_INT(obeys(MODE_PUSH, GAIT_FOOT, COMMAND_PUSH, MAY_BOTH), MODE_PUSH);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_WALK, CHAO_MAY_LEAVE),
              MODE_RUN);
}

TEST(a_child_doesn_t_walk_or_push)
{
    begin(MODE_KOKE);
    record.type = CHAO_CHILD;
    racer.gait = GAIT_FOOT;
    racer.command = COMMAND_WALK;
    WORK->flags = CHAO_MAY_SETTLE;
    race_chao_obey(WORK, &chao);
    CHECK_INT(WORK->mode, MODE_RUN);
    CHECK_INT(racer.command, COMMAND_WALK);
}

TEST(the_ground_goes_before_a_command)
{
    int ahead = CHAO_MAY_LEAVE | CHAO_WALL_AHEAD;

    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_EAT,
                    CHAO_MAY_LEAVE | CHAO_OVER_DROP),
              MODE_FLY);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, COMMAND_EAT, ahead), MODE_CLIMB);
    CHECK_INT(obeys(MODE_SWIM, GAIT_SWIM, 0, ahead), MODE_CLIMB);
    CHECK_INT(obeys(MODE_FLY, GAIT_FLY, 0, ahead), MODE_CLIMB);
    CHECK_INT(obeys(MODE_FLY, GAIT_FLY, 0, ahead | CHAO_ON_GROUND), MODE_RUN);
    CHECK_INT(obeys(MODE_WAIT, GAIT_WAIT, 0, CHAO_MAY_LEAVE), MODE_RUN);
    CHECK_INT(obeys(MODE_GOAL, GAIT_WAIT, 0, CHAO_MAY_SETTLE), MODE_WAIT);
    CHECK_INT(obeys(MODE_WAIT, GAIT_WAIT, 0, CHAO_MAY_SETTLE), MODE_WAIT);
    CHECK_INT(WORK->timer, 5);
    CHECK_INT(obeys(MODE_CLIMB, GAIT_CLIMB, 0, ahead), MODE_CLIMB);
    CHECK_INT(obeys(MODE_DROWN, GAIT_SWIM, 0, MAY_BOTH), MODE_SWIM);
    CHECK_INT(obeys(MODE_RUN, GAIT_FLY, 0, MAY_BOTH), MODE_FLY);
    CHECK_INT(obeys(MODE_RUN, GAIT_CLIMB, 0, MAY_BOTH), MODE_CLIMB);
    CHECK_INT(obeys(MODE_EAT, GAIT_STILL, COMMAND_RACE, CHAO_MAY_LEAVE),
              MODE_RUN);
    CHECK_INT(obeys(MODE_EAT, GAIT_STILL, COMMAND_RETURN, CHAO_MAY_LEAVE),
              MODE_RUN);
    CHECK_INT(obeys(MODE_EAT, GAIT_STILL, COMMAND_RACE, CHAO_MAY_SETTLE),
              MODE_EAT);
    chao.terrain.flags = TERRAIN_WATER_ABOVE;
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, 0, MAY_BOTH), MODE_SWIM);
    CHECK_LOG("splash 0;");
    CHECK_INT(ripples, 2);
    CHECK_INT(obeys(MODE_RUN, GAIT_FOOT, 0, ahead), MODE_CLIMB);
    CHECK_INT(obeys(MODE_FLY, GAIT_FLY, 0, MAY_BOTH), MODE_SWIM);
    CHECK_INT(ripples, 2);
    CHECK_INT(obeys(MODE_WAIT, GAIT_WAIT, 0, CHAO_MAY_LEAVE), MODE_SWIM);
    CHECK_INT(ripples, 0);
    CHECK_INT(obeys(MODE_WAIT, GAIT_WAIT, 0, CHAO_MAY_SETTLE), MODE_FLOAT);
    CHECK_INT(obeys(MODE_FLOAT, GAIT_WAIT, 0, CHAO_MAY_SETTLE), MODE_FLOAT);
    CHECK_INT(WORK->timer, 5);
}

TEST(each_place_has_its_mode)
{
    static const int modes[8] = {MODE_GOAL,     MODE_DANCE,    MODE_DANCE,
                                 MODE_FINISH_4, MODE_FINISH_4, MODE_FINISH_6,
                                 MODE_FINISH_6, MODE_FINISH_6};
    static const int placed[4] = {MODE_GOAL, MODE_DANCE, MODE_FINISH_4,
                                  MODE_FINISH_6};
    int i, j;

    for (i = 0; i < 8; i++) {
        begin(MODE_RUN);
        racer.gait = GAIT_FOOT;
        racer.place = i;
        racer.command = COMMAND_COMMENDATION;
        WORK->flags = CHAO_MAY_LEAVE;
        place(&chao.speed, 1.0F, 2.0F, 3.0F);
        race_chao_obey(WORK, &chao);
        CHECK_INT(WORK->mode, modes[i]);
        CHECK_VEC(chao.speed, 0.0F, 2.0F, 0.0F, 0.0F);
        for (j = 0; j < 4; j++) {
            racer.gait = GAIT_STILL;
            racer.command = COMMAND_COMMENDATION;
            WORK->mode = placed[j];
            WORK->timer = 5;
            WORK->flags = CHAO_MAY_SETTLE;
            race_chao_obey(WORK, &chao);
            CHECK_INT(WORK->mode, modes[i]);
            CHECK_INT(WORK->timer, placed[j] == modes[i] ? 5 : 0);
        }
        racer.command = COMMAND_COMMENDATION;
        WORK->mode = MODE_EAT;
        race_chao_obey(WORK, &chao);
        CHECK_INT(WORK->mode, MODE_EAT);
    }
}

TEST(the_floor_holds_it_up)
{
    begin(MODE_RUN);
    chao.terrain.query_height = 7.0F;
    chao.last_pos.y = 19.0F;
    around.sides[SIDE_BELOW].level = 21.0F;
    chao.speed.y = -1.0F;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, 21.0F);
    CHECK_FLOAT(chao.speed.y, 0.0F);
    CHECK_FLOAT(chao.terrain.query.pos.y, 27.0F);
    CHECK_FLOAT(racer.rise, 2.0F);
    CHECK_INT(WORK->flags, CHAO_ON_GROUND);
    around.sides[SIDE_BELOW].level = 20.0F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(WORK->flags, 0);
    /* water isn't stood on */
    around.sides[SIDE_BELOW].level = 25.0F;
    wet = TERRAIN_WATER_BELOW;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, 21.0F);
    CHECK_INT(WORK->flags, 0);
    /* a floor just over the point it looks from lifts it */
    wet = 0;
    around.sides[SIDE_BELOW].level = -10.0F;
    around.sides[SIDE_ABOVE].level = 29.4F;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, 21.0F);
    around.sides[SIDE_ABOVE].normal.y = 1.0F;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, 29.4F);
    CHECK_INT(WORK->flags, CHAO_ON_GROUND);
}

TEST(below_the_sea_is_water)
{
    begin(MODE_RUN);
    WORK->pos.y = -0.25F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(chao.terrain.flags, 0);
    WORK->pos.y = -9.0F;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, -0.25F);
    CHECK_INT(chao.terrain.flags, TERRAIN_WATER_ABOVE);
    CHECK_FLOAT(chao.terrain.query.sides[SIDE_ABOVE].level, 0.0F);
    WORK->pos.y = -9.0F;
    wet = TERRAIN_WATER_ABOVE;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.y, -9.0F);
}

TEST(walls_push_it_out)
{
    static const int sides[4] = {SIDE_MINUS_X, SIDE_PLUS_X, SIDE_MINUS_Z,
                                 SIDE_PLUS_Z};
    int i, front;

    for (i = 0; i < 8; i++) {
        struct surface *wall;
        Float way = i & 1 ? 1.0F : -1.0F; /* where the wall lies */
        Float *at;

        begin(MODE_RUN);
        around.sides[SIDE_BELOW].level = 0.0F;
        front = i < 4; /* or seen from behind */
        wall = &around.sides[sides[i % 4]];
        at = i % 4 < 2 ? &WORK->pos.x : &WORK->pos.z;
        wall->level = *at + way * 1.4F;
        *(i % 4 < 2 ? &wall->normal.x : &wall->normal.z) = front ? -way : way;
        chao.target = WORK->pos;
        *(i % 4 < 2 ? &chao.target.x : &chao.target.z) += way * 50.0F;
        race_chao_collide(WORK, &chao);
        CHECK_NEAR(*at, wall->level + (front ? -way : way) * 1.35F, 1e-4F);
        CHECK_INT(WORK->flags, CHAO_AT_WALL | CHAO_WALL_AHEAD);
        CHECK_INT(racer.overhang, 0);
        /* a target the other way, and a wall that leans out */
        wall->level = *at + way * 1.4F;
        wall->normal.y = -0.27F;
        *(i % 4 < 2 ? &chao.target.x : &chao.target.z) -= way * 100.0F;
        race_chao_collide(WORK, &chao);
        CHECK_INT(WORK->flags, CHAO_AT_WALL);
        CHECK_INT(racer.overhang, 1);
        wall->level = *at + way * 1.6F;
        race_chao_collide(WORK, &chao);
        CHECK_INT(WORK->flags, 0);
        CHECK_INT(racer.overhang, 0);
    }
}

TEST(a_climber_turns_to_the_wall)
{
    begin(MODE_CLIMB);
    around.sides[SIDE_PLUS_X].level = 12.9F;
    around.sides[SIDE_PLUS_X].normal.x = -1.0F;
    chao.target.x = 50.0F;
    WORK->ang.y = 0x1000;
    race_chao_collide(WORK, &chao);
    CHECK_NEAR(WORK->pos.x, 11.55F, 1e-4F);
    CHECK_INT(WORK->flags, CHAO_AT_WALL | CHAO_WALL_AHEAD);
    CHECK_NEAR(WORK->ang.y, 0xc00, 2.0F);
    WORK->ang.y = 0xf000; /* the short way round */
    around.sides[SIDE_PLUS_X].level = WORK->pos.x + 1.0F;
    race_chao_collide(WORK, &chao);
    CHECK_NEAR(WORK->ang.y, 0xf400, 2.0F);
    /* a ceiling that leans over it */
    around.sides[SIDE_PLUS_X].level = 900.0F;
    around.sides[SIDE_ABOVE].level = 22.9F;
    around.sides[SIDE_ABOVE].normal.y = -0.25F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(racer.overhang, 0);
    around.sides[SIDE_ABOVE].normal.y = -0.26F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(racer.overhang, 1);
}

TEST(a_drop_is_forty_deep)
{
    begin(MODE_RUN);
    chao.last_pos.y = 20.0F;
    around.sides[SIDE_BELOW].level = -20.0F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(WORK->flags, 0);
    around.sides[SIDE_BELOW].level = -20.1F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(WORK->flags, CHAO_OVER_DROP);
    around.sides[SIDE_PLUS_X].level = 11.0F;
    around.sides[SIDE_PLUS_X].normal.x = -1.0F;
    chao.target.x = 50.0F;
    race_chao_collide(WORK, &chao);
    CHECK_INT(WORK->flags, CHAO_AT_WALL | CHAO_WALL_AHEAD);
}

/* where a racer at distance in mode, put at z, ends */
static Float held_at(Float distance, int mode, Float z)
{
    begin(mode);
    active = TRUE;
    racer.distance = distance;
    WORK->pos.z = z;
    race_chao_collide(WORK, &chao);
    return WORK->pos.z;
}

TEST(the_course_holds_its_racers_in)
{
    CHECK_FLOAT(held_at(359.0F, MODE_RUN, -200.0F), -99.3F);
    CHECK_FLOAT(held_at(359.0F, MODE_RUN, 200.0F), 38.0F);
    CHECK_FLOAT(held_at(359.0F, MODE_RUN, 0.0F), 0.0F);
    CHECK_FLOAT(held_at(360.0F, MODE_RUN, 200.0F), 200.0F);
    CHECK_FLOAT(held_at(1540.0F, MODE_RUN, 0.0F), 0.0F);
    CHECK_FLOAT(held_at(1541.0F, MODE_RUN, 0.0F), 100.3F);
    CHECK_FLOAT(held_at(2000.0F, MODE_RUN, 0.0F), 0.0F);
    CHECK_FLOAT(held_at(2351.0F, MODE_RUN, 0.0F), 0.0F);
    CHECK_FLOAT(held_at(2351.0F, MODE_FLY, 0.0F), 190.0F);
    CHECK_FLOAT(held_at(2351.0F, MODE_FLY, 500.0F), 400.0F);
    CHECK_FLOAT(held_at(2351.0F, MODE_FLY, 300.0F), 300.0F);
    held_at(0.0F, MODE_RUN, 0.0F);
    active = FALSE;
    WORK->pos.z = 200.0F;
    race_chao_collide(WORK, &chao);
    CHECK_FLOAT(WORK->pos.z, 200.0F);
}

/* the racer's flags for a Chao with these */
static int starts_with(int type, int curio, int swim, double first,
                       double second)
{
    begin(MODE_RUN);
    record.type = type;
    record.curio = curio;
    record.skills.swim = swim;
    DICE(first, second);
    CHECK_PTR(race_chao_init(SELF), &chao);
    return racer.flags;
}

TEST(a_chao_joins_its_racer)
{
    CHECK_INT(starts_with(GROWN, 0, 0, 0.695, 0.755), RACER_SKIPS_FIRST_PATH);
    CHECK_INT(WORK->mode, MODE_WAIT);
    CHECK_INT(WORK->collision->kind, COLLISION_ENEMY);
    CHECK_INT(stub_calls("racer_attach"), 1);
    CHECK_INT(stub_calls("alife_shape_init"), 1);
    CHECK_INT(chao.motion.id, 0);
    CHECK_INT(starts_with(GROWN, 0, 0, 0.705, 0.765), RACER_CURIOUS);
    CHECK_INT(starts_with(GROWN, 0, 3100, 0.695, 0.0), 0);
    CHECK_INT(starts_with(GROWN, 80, 0, 0.0, 0.0), RACER_CURIOUS);
    CHECK_INT(starts_with(CHAO_CHILD, -50, 0, 0.99, 0.0),
              RACER_SKIPS_FIRST_PATH | RACER_CURIOUS);
    WORK->ang.z = 1;
    race_chao_init(SELF);
    CHECK_INT(chao.motion.id, 12);
}

TEST(a_whole_step_runs_it)
{
    begin(MODE_RUN);
    chao.unk_080 = chao.spin = 5;
    racer.flags = RACER_HELD | RACER_CLIMBING | RACER_CURIOUS;
    around.sides[SIDE_BELOW].level = 20.0F;
    race_chao_step(SELF);
    CHECK_LOG("step children;");
    CHECK_INT(chao.spin | chao.unk_080, 0);
    CHECK_INT(racer.flags, RACER_CURIOUS);
    CHECK_NEAR(WORK->pos.x, 10.023F, 1e-4F);
    CHECK_FLOAT(WORK->pos.y, 20.0F);
    CHECK_INT(WORK->flags & CHAO_ON_GROUND, CHAO_ON_GROUND);
    CHECK_INT(WORK->timer, 1);
    CHECK_INT(WORK->tick, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(stub_calls("alife_motion_step"), 1);
    CHECK_INT(stub_calls("alife_save_pos"), 1);
    WORK->timer = 0x7fff;
    race_chao_step(SELF);
    CHECK_INT(WORK->timer, 0x1000);
    edit_mode = 1;
    race_chao_step(SELF);
    CHECK_INT(WORK->timer, 0x1000);
    CHECK_INT(registers, 2);
    race_chao_draw(SELF);
    CHECK_INT(stub_calls("race_chao_show"), 3);
    race_chao_destroy(SELF);
    CHECK_INT(stub_calls("racer_detach"), 1);
    CHECK_INT(stub_calls("fun_0c9002ac"), 1);
}

TEST(a_reset_puts_it_back_to_wait)
{
    begin(MODE_CLIMB);
    WORK->submode = WORK->timer = WORK->tick = 3;
    place(&chao.speed, 1.0F, 1.0F, 1.0F);
    place(&chao.accel, 1.0F, 1.0F, 1.0F);
    race_chao_reset(SELF);
    CHECK_INT(WORK->mode, MODE_WAIT);
    CHECK_INT(WORK->submode | WORK->timer | WORK->tick, 0);
    CHECK_VEC(chao.speed, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_VEC(chao.accel, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(chao.motion.id, 0);
    WORK->ang.z = 5;
    race_chao_reset(SELF);
    CHECK_INT(chao.motion.id, 12);
}

TEST(a_fall_into_water_splashes)
{
    begin(MODE_FLY);
    followed = TRUE;
    water(SIDE_ABOVE, 5.0F);
    chao.speed.y = -2.0F;
    race_chao_splash(WORK, &chao);
    CHECK_LOG("splash 20;sound %d;", SE_SPLASH);
    chao.speed.y = -7.0F;
    followed = FALSE;
    race_chao_splash(WORK, &chao);
    CHECK_LOG("splash 30;");
    CHECK_INT(ripples, 4);
}

/* the voice a followed Chao gives for request at a mood of -500 to 100
 * before its record's kind, or -1 for none */
static int voiced(int request, int mood, int kind, double more)
{
    int number = -1;

    begin(MODE_RUN);
    followed = TRUE;
    record.kind = kind;
    racer.voice = request;
    DICE((mood + 500.5) / 1000.0, more);
    race_chao_voice(WORK, &chao);
    if (world_log[0]) {
        sscanf(world_log, "near %d;", &number);
        CHECK_INT(racer.voice, 0);
    }
    return number;
}

TEST(a_voice_goes_by_mood)
{
    /* request, mood, kind, voice */
    static const int table[][4] = {
        {3, 0, 0, 80},     {2, 0, 0, 80},     {1, 0, 0, 44},
        {3, 0, 100, 66},   {3, -499, 0, 14},  {3, -499, -100, 35},
        {4, 0, 0, 23},     {10, 0, 0, 24},    {11, 0, 0, 24},
        {10, -499, 0, 72}, {5, 0, 0, 3},      {5, 100, 50, 54},
        {5, -100, 0, 18},  {5, -200, 0, 70},  {6, 0, 0, 13},
        {6, 1, 0, 45},     {7, 0, 0, 59},     {8, 1, 0, 60},
        {9, 0, 0, 2},      {9, 100, 50, 17},  {9, -200, 0, 15},
        {12, 0, 0, 25},    {12, 50, 0, 26},   {12, -300, 0, 78},
        {13, 0, 0, 25},    {13, 100, 50, 26}, {13, -200, 0, 78},
        {14, 0, 0, 83},    {14, 1, 0, 80},    {16, 0, 0, 11},
        {16, 100, 50, 1},  {16, 100, 101, 0}, {16, -200, 0, 44},
        {0, 0, 0, -1},     {18, 0, 0, -1}};
    int i;

    for (i = 0; i < (int)(sizeof table / sizeof table[0]); i++) {
        CHECK_INT(voiced(table[i][0], table[i][1], table[i][2], 0.0),
                  table[i][3]);
    }
    CHECK_INT(racer.voice, 18); /* which is never cleared */
    CHECK_INT(voiced(15, 0, 0, 0.49), 86);
    CHECK_INT(voiced(15, 0, 0, 0.5), 73);
    CHECK_INT(voiced(17, 0, 0, 0.0), 22);
    CHECK_INT(voiced(17, 0, 0, 0.99), 82);
    /* in a high mood, any of them, whatever was asked */
    CHECK_INT(voiced(6, 101, 0, 0.5), 43);
    CHECK_INT(voiced(6, 499, 0, 0.999), 86);
}

TEST(a_mood_is_the_record_s_too)
{
    begin(MODE_RUN);
    followed = TRUE;
    racer.voice = 4;
    record.kind = 100;
    record.agres = -100;
    record.pleasure = 255;
    record.unk_66 = record.anger = 0;
    DICE(0.6005);
    race_chao_voice(WORK, &chao);
    CHECK_LOG("near 9;"); /* past the last, which the port keeps to it */
    racer.voice = 3;
    race_chao_voice(WORK, &chao);
    CHECK_LOG("near 61;");
    racer.voice = 2;
    race_chao_voice(WORK, &chao);
    CHECK_LOG("near 62;");
    /* one not followed keeps quiet but in a high mood */
    followed = FALSE;
    racer.voice = 3;
    race_chao_voice(WORK, &chao);
    CHECK_LOG("%s", "");
    CHECK_INT(racer.voice, 0);
    racer.voice = 3;
    DICE(0.7, 0.0);
    race_chao_voice(WORK, &chao);
    CHECK_LOG("near 0;");
}

TEST(four_modes_keep_a_sound)
{
    int i;

    begin(MODE_RUN);
    WORK->mode = MODE_FLY;
    race_chao_loop_sound(WORK, &chao);
    CHECK_LOG("%s", "");
    followed = TRUE;
    for (i = 0; i <= MODE_FINISH_6; i++) {
        WORK->mode = i;
        race_chao_loop_sound(WORK, &chao);
    }
    CHECK_LOG("loop 615;loop 623;loop 625;loop 620;");
}

static NJS_MOTION motions[2];
static int posed;

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    njUnitMatrix(out);
    njTranslate(out, frame, node, action->motion == &motions[1] ? 10.0F : 0.0F);
    return posed-- > 0;
}

TEST(a_node_lies_between_two_motions)
{
    static struct chao_motion_entry table[3];
    NJS_POINT3 pos = {9.0F, 9.0F, 9.0F};

    begin(MODE_RUN);
    chao.motion.table = table;
    chao.motion.current = 1;
    chao.motion.next = 2;
    table[1].motion = &motions[0];
    table[2].motion = &motions[1];
    chao.motion.frame = 4.0F;
    chao.motion.next_frame = 8.0F;
    chao.motion.ratio = 0.25F;
    posed = 0;
    CHECK_INT(race_chao_node_pos(&pos, WORK, &chao, 3), 0);
    posed = 1;
    CHECK_INT(race_chao_node_pos(&pos, WORK, &chao, 3), 0);
    CHECK_FLOAT(pos.x, 9.0F);
    posed = 2;
    CHECK_INT(race_chao_node_pos(&pos, WORK, &chao, 3), 1);
    CHECK_VEC(pos, 5.0F, 3.0F, 2.5F, 1e-5F);
}
