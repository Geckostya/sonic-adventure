/* modules/shooting/tornado.c: the plane the player flies */
#include "check.h"

#include <math.h>

#include "shooting/tornado.c"

#include "src/object/objects.h"

static int stage_act = STAGE_ACT(STAGE_SHOOTING1, 0);
static NJS_POINT3 path[110];
static NJS_MOTION motions[12];
static Float shown, alpha;
static int finished;

#define FLIGHT shooting_flight
#define PAD pad_records[0]
#define RECORD (&their_records[0])

NJS_ACTION dat_0c966f1c = {NULL, &motions[0]};
NJS_ACTION dat_0c969c28 = {NULL, &motions[1]};
NJS_ACTION dat_0c96d2c4 = {NULL, &motions[2]};
NJS_ACTION dat_0c96ff00 = {NULL, &motions[3]};
NJS_ACTION dat_0c9ee880 = {NULL, &motions[4]};
NJS_ACTION dat_0c9f1544 = {NULL, &motions[5]};
NJS_ACTION dat_0c9f4bc8 = {NULL, &motions[6]};
NJS_ACTION dat_0c9f740c = {NULL, &motions[7]};
NJS_ACTION dat_0ca03794 = {NULL, &motions[8]};
NJS_ACTION dat_0ca06238 = {NULL, &motions[9]};
NJS_ACTION dat_0ca092ec = {NULL, &motions[10]};
NJS_ACTION dat_0ca0ba60 = {NULL, &motions[11]};

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void njFogDisable(void)
{
}

Float(njRoundOff)(Float n)
{
    return floorf(n + 0.5F);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    if (stub_calls("draw_attr_save") > stub_calls("draw_attr_restore")) {
        alpha = a != 0.0F ? a : alpha;
    }
}

void draw_action(NJS_ACTION *action, Float frame)
{
    shown = frame;
    note_draw(action);
}

void player_init(int player, struct task *task)
{
    CHECK_INT(player, 0);
    CHECK_PTR(task, SELF);
    RECORD->consts.radius = 4.5F;
    say("player;");
}

void player_free(int player)
{
    say("free %d;", player);
}

void player_down(int player)
{
    say("down %d;", player);
}

void player_finish_step(struct task_work *work, struct task_motion *motion,
                        struct player *record)
{
    CHECK_PTR(record, motion->record);
    work->flags &= ~PLAYER_REQUEST;
    finished++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_PTR(pos, &WORK->pos);
    say("bomb %g;", scale);
}

void vibration_start_fading(int pad, int power, int freq, int time)
{
    say("shake;");
}

void shooting_camera_start(void)
{
    say("watch;");
}

void stream_request_voice(int voice)
{
    say("voice %d;", voice);
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(updates, 4);
    say("fly %d;", se);
    return 0;
}

/* a step, whose log leaves out what each step has */
static void step(void)
{
    char *found;

    world_log[0] = 0;
    draws = 0;
    shooting_player_step(SELF);
    found = strstr(world_log, "step children;");
    if (found) {
        memmove(found, found + 14, strlen(found + 14) + 1);
    }
    found = strstr(world_log, "fly 668;");
    if (found) {
        memmove(found, found + 8, strlen(found + 8) + 1);
    }
}

/* a path along z, 10 to a point, of 100 points */
static void begin(void)
{
    int i;

    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    for (i = 0; i < 110; i++) {
        place(&path[i], 0.0F, 0.0F, 10.0F * i);
    }
    for (i = 0; i < 12; i++) {
        motions[i].nbFrame = 40;
    }
    shooting_path = path;
    shooting_path_count = 100;
    shooting_path_index = 10;
    shooting_path_running = TRUE;
    shooting_stage_mode = SHOOTING_FLY;
    shooting_course_part = 0;
    shooting_lives = 3.0F;
    pad_action_buttons = 0x4;
    pad_jump_buttons = 0x2;
    memset(&PAD, 0, sizeof PAD);
    memset(&FLIGHT, 0xa5, sizeof FLIGHT);
    WORK->mode = WORK->submode = 0;
    WORK->flags = 0;
    WORK->timer = 0;
    WORK->collision = NULL;
    SELF->motion->record = RECORD;
    player_work[0] = WORK;
    PLAYER_VARS(WORK)->player = 0;
    step();
    CHECK_LOG("player;");
    CHECK_INT(WORK->mode, TORNADO_FLY);
    registers = finished = 0;
}

TEST(it_starts_with_a_record_and_a_reticle)
{
    begin();
    CHECK_FLOAT(WORK->collision->shapes->radius, 4.5F);
    CHECK_INT(WORK->collision->kind, COLLISION_PLAYER);
    CHECK_INT(stub_calls("locks_clear"), 1);
    CHECK_PTR(MADE(0)->task.step, reticle_step);
    CHECK_INT(made, 2);
    CHECK_VEC(FLIGHT.offset, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_VEC(FLIGHT.pos, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(FLIGHT.ang.x | FLIGHT.ang.y | FLIGHT.ang.z, 0);
    CHECK_INT(FLIGHT.bullets | FLIGHT.charge | FLIGHT.phase, 0);
    CHECK_FLOAT(FLIGHT.alpha, 0.0F);
    step();
    /* its guard down, it still attacks a little */
    CHECK_INT(WORK->collision->shapes->levels & (SHAPE_ATTACK | SHAPE_GUARD),
              ATTACK(1));
    SELF->destructor(SELF);
    CHECK_LOG("free 0;");
}

TEST(it_rides_the_path)
{
    int i;

    begin();
    step();
    CHECK_VEC(WORK->pos, 0.0F, 0.0F, 100.0F, 1e-3F);
    CHECK_FLOAT(FLIGHT.speed, 100.0F);
    CHECK_INT(WORK->ang.y, 0);
    shooting_path_index = 11;
    step();
    CHECK_VEC(WORK->scl, 0.0F, 0.0F, 10.0F, 0.0F);
    CHECK_FLOAT(FLIGHT.speed, 10.0F);
    CHECK_INT(finished, 2);
    CHECK_INT(registers, 2);
    CHECK_LOG("%s", "");
    /* a path along x turns it, and its offset with it */
    for (i = 0; i < 110; i++) {
        place(&path[i], 10.0F * i, 10.0F * i, 0.0F);
    }
    place(&FLIGHT.offset, 5.0F, 0.0F, 0.0F);
    step();
    CHECK_NEAR(WORK->ang.y, 0x4000, 1.0F);
    CHECK_NEAR(WORK->ang.x, -0x2000, 1.0F);
    CHECK_INT(WORK->ang.z, 0);
    /* turned about y first, then x */
    CHECK_VEC(WORK->pos, 110.0F, 106.4645F, -3.5355F, 1e-2F);
    CHECK_POPPED();
}

TEST(it_faces_two_points_ahead)
{
    begin();
    path[99].x = 20.0F;
    path[0].x = -980.0F;
    tornado_face_path(WORK, 97, 0x77);
    CHECK_NEAR(WORK->ang.y, 0x2000, 1.0F);
    CHECK_INT(WORK->ang.z, 0x77);
    path[0].z = 980.0F; /* past the last, the first */
    tornado_face_path(WORK, 98, 0);
    CHECK_NEAR((Sint16)WORK->ang.y, -0x4000, 1.0F);
    path[2].z = 980.0F;
    tornado_face_path(WORK, 100, 0);
    CHECK_NEAR(WORK->ang.y, 0x4000, 1.0F);
}

TEST(the_stick_steers_within_reach)
{
    begin();
    PAD.x1 = -100;
    PAD.y1 = 50;
    step();
    CHECK_NEAR(FLIGHT.offset.x, 1.5625F, 1e-5F);
    CHECK_NEAR(FLIGHT.offset.y, -0.78125F, 1e-5F);
    FLIGHT.offset.x = 49.0F;
    FLIGHT.offset.y = -39.9F;
    step();
    CHECK_FLOAT(FLIGHT.offset.x, 50.0F);
    CHECK_FLOAT(FLIGHT.offset.y, -40.0F);
    PAD.x1 = 100;
    PAD.y1 = -50;
    FLIGHT.offset.x = -49.0F;
    FLIGHT.offset.y = 39.9F;
    step();
    CHECK_FLOAT(FLIGHT.offset.x, -50.0F);
    CHECK_FLOAT(FLIGHT.offset.y, 40.0F);
    shooting_path_running = FALSE;
    step();
    CHECK_NEAR(FLIGHT.offset.x, -51.5625F, 1e-4F);
    CHECK_NEAR(FLIGHT.offset.y, 40.78125F, 1e-4F);
    FLIGHT.offset.x = 60.0F;
    FLIGHT.offset.y = -60.0F;
    step();
    CHECK_NEAR(FLIGHT.offset.x, 58.4375F, 1e-4F);
    CHECK_NEAR(FLIGHT.offset.y, -59.21875F, 1e-4F);
}

TEST(it_banks_with_the_stick_and_eases_back)
{
    int way, i, bank;

    for (way = -1; way <= 1; way += 2) {
        begin();
        PAD.x1 = way;
        bank = 0;
        for (i = 0; i < 80; i++) {
            step();
            bank -= bank ? 64 : 0;
            bank += 0xc0;
            bank = bank > 0x1800 ? 0x1800 : bank;
            CHECK_INT(FLIGHT.ang.z, way * bank);
        }
        CHECK_INT(bank, 0x1800);
        PAD.x1 = 0;
        for (i = 1; i <= 96; i++) {
            step();
            CHECK_INT(FLIGHT.ang.z, way * (0x1800 - (64 * i)));
        }
        step();
        CHECK_INT(FLIGHT.ang.z, 0);
        FLIGHT.ang.z = way * 63;
        FLIGHT.ang.x = way * 70;
        FLIGHT.ang.y = -way * 40;
        step();
        CHECK_INT(FLIGHT.ang.z, 0);
        CHECK_INT(FLIGHT.ang.x, way * 38);
        CHECK_INT(FLIGHT.ang.y, -way * 8);
        step();
        CHECK_INT(FLIGHT.ang.x, way * 6);
        CHECK_INT(FLIGHT.ang.y, 0);
        step();
        CHECK_INT(FLIGHT.ang.x, 0);
    }
}

TEST(the_camera_rolls_with_it)
{
    begin();
    FLIGHT.ang.z = 0x1000 + 64;
    step();
    CHECK_INT(shooting_camera_ang_z, 0);
    FLIGHT.ang.z = 0x1000 + 64;
    FLIGHT.offset.x = 25.0F;
    step();
    CHECK_INT(shooting_camera_ang_z, 0x200);
    FLIGHT.ang.z = 0x1000 + 64;
    FLIGHT.offset.x = -50.0F;
    step();
    CHECK_INT(shooting_camera_ang_z, 0x800);
}

TEST(a_submode_starts_the_flames)
{
    begin();
    WORK->submode = 1;
    step();
    CHECK_INT(made, 3);
    CHECK_PTR(MADE(1)->task.step, pom_step);
    CHECK_INT(WORK->submode, 0);
    step();
    CHECK_INT(made, 3);
}

TEST(a_press_fires_five_bullets)
{
    int i, fired = 0;

    for (i = 0; i < 2; i++) {
        begin();
        PAD.press = i ? pad_jump_buttons : pad_action_buttons;
        bullet_parity = 0;
        for (fired = 0; fired < 30; fired++) {
            step();
            PAD.press = 0;
            CHECK_INT(made, 2 + (fired / 4 < 5 ? (fired / 4) + 1 : 5));
            if (fired < 20 && fired % 8 == 0) {
                CHECK_LOG("sound %d;", SE_BULLET);
            } else {
                CHECK_LOG("%s", "");
            }
        }
        CHECK_PTR(MADE(5)->task.step, shooting_shot_step);
        CHECK_PTR(MADE(5)->task.parent, SELF);
        CHECK_INT(SHOT_VARS(MADE(5)->task.work)->lock, -1);
        CHECK_INT(bullet_parity, 1);
    }
    /* another press starts the burst anew. with no room it waits */
    begin();
    PAD.press = pad_jump_buttons;
    step();
    PAD.press = 0;
    for (i = 0; i < 4; i++) {
        step();
    }
    CHECK_INT(FLIGHT.bullets, 3);
    PAD.press = pad_jump_buttons | 0x100;
    no_tasks = TRUE;
    for (i = 0; i < 8; i++) {
        step();
    }
    CHECK_INT(FLIGHT.bullets, 5);
    no_tasks = FALSE;
}

TEST(the_charge_is_full_at_32_steps)
{
    int i;

    begin();
    PAD.on = pad_jump_buttons;
    for (i = 1; i <= 40; i++) {
        PAD.on = i % 2 ? pad_action_buttons : pad_jump_buttons;
        CHECK_INT(tornado_count_charge(), i >= 32);
        CHECK_INT(FLIGHT.charge, i);
    }
    PAD.on = 0x100;
    CHECK_INT(tornado_count_charge(), FALSE);
    CHECK_INT(FLIGHT.charge, 0);
}

TEST(a_full_charge_let_go_fires_missiles)
{
    begin();
    lock_targets[1] = &units[20].task;
    lock_targets[4] = &units[21].task;
    FLIGHT.charge = 31;
    PAD.on = pad_jump_buttons; /* the other still held */
    PAD.release = pad_action_buttons;
    step();
    PAD.on = pad_action_buttons;
    PAD.release = pad_jump_buttons;
    step();
    PAD.on = 0;
    PAD.release = 0x100;
    step();
    CHECK_INT(made, 2);
    CHECK_LOG("%s", "");
    PAD.release = pad_jump_buttons;
    step();
    CHECK_INT(made, 4);
    CHECK_LOG("sound %d;vibrate 0 6 30 0;", SE_MISSILES);
    CHECK_PTR(MADE(1)->task.step, shooting_shot_step);
    CHECK_PTR(MADE(1)->task.extra, &units[20].task);
    CHECK_INT(SHOT_VARS(MADE(1)->task.work)->lock, 1);
    CHECK_PTR(MADE(2)->task.extra, &units[21].task);
    CHECK_INT(SHOT_VARS(MADE(2)->task.work)->lock, 4);
    FLIGHT.charge = 30; /* a step short */
    step();
    CHECK_LOG("%s", "");
    lock_targets[1] = lock_targets[4] = NULL;
    FLIGHT.charge = 31;
    step(); /* with no lock the pad shakes all the same */
    CHECK_LOG("vibrate 0 6 30 0;");
    CHECK_INT(made, 4);
    lock_targets[0] = &units[20].task;
    FLIGHT.charge = 31;
    no_tasks = TRUE;
    step();
    CHECK_LOG("vibrate 0 6 30 0;");
    no_tasks = FALSE;
}

TEST(a_hit_takes_half_a_life_and_blinks)
{
    int i;

    begin();
    WORK->flags = PLAYER_HURT | PLAYER_BALL | PLAYER_ON_PATH | PLAYER_HOLDING;
    step();
    CHECK_LOG("bomb 2;shake;sound %d;", SE_HURT);
    CHECK_FLOAT(shooting_lives, 2.5F);
    CHECK_INT((Uint16)WORK->flags, PLAYER_RECOILING);
    CHECK_INT(WORK->mode, TORNADO_HIT);
    CHECK_INT(WORK->timer, 30);
    for (i = 29; i > 0; i--) {
        WORK->flags |= PLAYER_HURT; /* no more until it runs out */
        step();
        CHECK_LOG("%s", "");
        CHECK_INT(WORK->flags & PLAYER_HURT, 0);
        CHECK_FLOAT(FLIGHT.alpha, i % 4 ? 0.0F : -0.8F);
        CHECK_PTR(drawn[0].what, &dat_0c969c28);
        CHECK_INT(WORK->mode, TORNADO_HIT);
    }
    step();
    CHECK_INT(WORK->mode, TORNADO_FLY);
    CHECK_FLOAT(FLIGHT.alpha, 0.0F);
    CHECK_PTR(drawn[0].what, &dat_0c966f1c);
    CHECK_FLOAT(shooting_lives, 2.5F);
    step();
    CHECK_INT(WORK->flags & PLAYER_RECOILING, 0);
    /* it flies and fires while it blinks */
    CHECK_INT(finished, 32);
    tornado_invincible = 1;
    WORK->flags = PLAYER_HURT;
    step();
    CHECK_LOG("bomb 2;");
    CHECK_FLOAT(shooting_lives, 2.5F);
    CHECK_INT(WORK->mode, TORNADO_FLY);
    CHECK_INT(WORK->timer, 30);
}

TEST(the_last_hit_brings_it_down)
{
    int act, i;

    for (act = 0; act < 2; act++) {
        stage_act = STAGE_ACT(act ? STAGE_SHOOTING2 : STAGE_SHOOTING1, act);
        begin();
        step();
        shooting_lives = 0.5F;
        WORK->flags = PLAYER_HURT;
        FLIGHT.offset.x = 5.0F;
        for (i = 1; i <= 40; i++) {
            step();
            CHECK_LOG("%s", i == 1    ? "bomb 2;shake;"
                            : i == 40 ? act ? "watch;voice 1071;"
                                            : "watch;voice 1028;"
                                      : "");
            CHECK_PTR(drawn[0].what, &dat_0c96d2c4);
            CHECK_FLOAT(shown, i - 1.0F);
            CHECK_NEAR(FLIGHT.offset.y, -0.01F * i * (i + 1), 1e-3F);
            CHECK_VEC(WORK->pos, 5.0F, FLIGHT.offset.y, 100.0F, 1e-3F);
        }
        CHECK_INT(WORK->mode, TORNADO_DOWN);
        shooting_path_index = 12;
        for (i = 1; i <= 60; i++) {
            WORK->flags = PLAYER_HURT;
            step();
            CHECK_LOG("%s", i == 60 ? "down 0;" : "");
            CHECK_PTR(drawn[0].what, &dat_0c96ff00);
        }
        CHECK_NEAR(WORK->pos.z, 120.0F, 1e-3F);
        CHECK_FLOAT(shooting_lives, 0.0F);
        CHECK_POPPED();
    }
}

TEST(a_hit_as_it_falls_starts_the_fall_again)
{
    int i;

    begin();
    shooting_lives = 0.5F;
    WORK->flags = PLAYER_HURT;
    for (i = 0; i < 31; i++) { /* thirty steps after the last hit */
        step();
    }
    CHECK_INT(WORK->timer, 0);
    WORK->flags = PLAYER_HURT;
    step();
    CHECK_LOG("bomb 2;shake;");
    CHECK_FLOAT(shooting_lives, -0.5F);
    CHECK_INT(WORK->mode, TORNADO_FALL);
    CHECK_FLOAT(shown, 0.0F);
    CHECK_NEAR(WORK->scl.y, -0.02F, 1e-6F);
}

TEST(requests_hold_it_and_let_it_go)
{
    static const struct {
        int from, submode, to;
    } asks[] = {{TORNADO_FLY, PLAYER_MODE_STILL, TORNADO_STILL},
                {TORNADO_FLY, PLAYER_MODE_SPRING, TORNADO_FLY},
                {TORNADO_FLY, PLAYER_MODE_LAUNCH, TORNADO_FLY},
                {TORNADO_FLY, PLAYER_MODE_DOWN, TORNADO_FLY},
                {TORNADO_FLY, 77, TORNADO_FLY},
                {TORNADO_FLY, SUBMODE_EVENT, TORNADO_EVENT},
                {TORNADO_STILL, PLAYER_MODE_RESET, TORNADO_FLY},
                {TORNADO_STILL, PLAYER_MODE_SPRING, TORNADO_STILL},
                {TORNADO_STILL, SUBMODE_EVENT, TORNADO_EVENT}};
    int i;

    for (i = 0; i < 9; i++) {
        begin();
        WORK->mode = asks[i].from;
        WORK->submode = asks[i].submode;
        step(); /* a submode without a request does nothing here */
        CHECK_INT(WORK->mode, asks[i].from);
        WORK->submode = asks[i].submode;
        WORK->flags = PLAYER_REQUEST;
        step();
        CHECK_INT(WORK->mode, asks[i].to);
    }
    begin();
    WORK->mode = TORNADO_HIT;
    WORK->timer = 10;
    WORK->submode = PLAYER_MODE_STILL;
    WORK->flags = PLAYER_REQUEST;
    step();
    CHECK_INT(WORK->mode, TORNADO_HIT);
    /* held still, it isn't drawn but it can be touched */
    begin();
    WORK->mode = TORNADO_STILL;
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 1);
    CHECK_INT(finished, 1);
    CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
}

TEST(an_event_parks_it)
{
    static const int modes[2] = {SHOOTING_EVENT1, SHOOTING_EVENT2};
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        step();
        registers = finished = 0;
        shooting_stage_mode = modes[i];
        step();
        CHECK_INT(WORK->mode, TORNADO_EVENT);
        CHECK_VEC(WORK->pos, 0.0F, 0.0F, -525.0F, 0.0F);
        CHECK_INT(draws + registers + finished, 0);
        shooting_stage_mode = SHOOTING_AFTER;
        step();
        CHECK_INT(WORK->mode, TORNADO_FLY);
        CHECK_NEAR(WORK->pos.z, 100.0F, 1e-3F);
    }
}

TEST(each_mode_has_its_pose)
{
    static const int modes[5] = {TORNADO_FLY, TORNADO_HIT, TORNADO_FALL,
                                 TORNADO_DOWN, TORNADO_STILL};
    int part, i;

    begin();
    for (i = 0; i < 12; i++) {
        motions[i].nbFrame = 10 + i;
    }
    for (part = 0; part < 3; part++) {
        shooting_course_part = part;
        for (i = 0; i < 5; i++) {
            WORK->mode = modes[i];
            draws = 0;
            TORNADO_FRAME(WORK) = 8.0F + (part * 4) + (i % 4);
            SELF->draw(SELF);
            CHECK_PTR(drawn[0].what, tornado_poses[part][i % 4].action);
            CHECK_FLOAT(shown, 8.0F + (part * 4) + (i % 4));
            tornado_animate(SELF);
            CHECK_FLOAT(TORNADO_FRAME(WORK), 9.0F + (part * 4) + (i % 4));
            tornado_animate(SELF);
            CHECK_FLOAT(TORNADO_FRAME(WORK), 0.0F);
        }
    }
    CHECK_PTR(tornado_poses[1][POSE_FALL].texlist, &shooting2_texlist);
    frame_step = 1;
    draws = 0;
    SELF->draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(it_draws_offset_from_the_path)
{
    begin();
    place(&FLIGHT.pos, 100.0F, 200.0F, 300.0F);
    place(&FLIGHT.offset, 5.0F, 6.0F, 0.0F);
    WORK->ang.x = WORK->ang.z = 0;
    WORK->ang.y = 0x4000;
    FLIGHT.ang.z = 0x4000;
    FLIGHT.alpha = -0.8F;
    SELF->draw(SELF);
    CHECK_VEC(drawn[0].at, 100.0F, 206.0F, 295.0F, 1e-3F);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-5F);
    CHECK_FLOAT(alpha, -0.8F);
    CHECK_POPPED();
}

TEST(it_sounds_by_the_course_s_part)
{
    static const int sounds[4] = {SE_FLIGHT, SE_FLIGHT, SE_FLIGHT_SECOND, 0};
    int part;

    begin();
    for (part = 0; part < 4; part++) {
        shooting_course_part = part;
        world_log[0] = 0;
        tornado_play_flight_sound(5);
        if (sounds[part]) {
            CHECK_LOG("fly %d;", sounds[part]);
        }
        CHECK_LOG("%s", "");
    }
    shooting_course_part = 0;
    frame_step = 1;
    tornado_play_flight_sound(5);
    CHECK_LOG("%s", "");
}

TEST(it_knows_when_it_stands_on_a_task)
{
    begin();
    SELF->motion->speed.y = 0.1F;
    WORK->flags = COLLISION_ON_TOP;
    step();
    CHECK_INT(WORK->flags & PLAYER_ON_TASK, 0);
    SELF->motion->speed.y = 0.0F;
    WORK->flags = COLLISION_ON_TOP;
    step();
    CHECK_INT(WORK->flags & PLAYER_ON_TASK, PLAYER_ON_TASK);
}
