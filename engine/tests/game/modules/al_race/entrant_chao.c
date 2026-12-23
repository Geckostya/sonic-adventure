/* modules/al_race/entrant_chao.c: the Chao that takes an entrant's place */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/entrant_chao.c"
#undef rand

#include "src/object/objects.h"

static struct alife_chao chao;
static struct chao record;
static struct entrant entrant;
static Bool at_cursor, opened;
static int opened_for;
static NJS_POINT3 name_at;

Bool entrant_take_command(struct entrant *of, int command)
{
    CHECK_PTR(of, &entrant);
    if (command != of->command) {
        return FALSE;
    }
    of->command = 0;
    return TRUE;
}

Bool entrant_at_cursor(struct entrant *of)
{
    return at_cursor;
}

void entrant_set_chao(struct entrant *of, struct task_work *work,
                      struct alife_chao *is)
{
    CHECK_PTR(of, &entrant);
    CHECK_PTR(is, &chao);
    say("set;");
}

void entrant_clear(struct entrant *of)
{
    CHECK_PTR(of, &entrant);
    say("clear;");
}

void race_chao_dance_moves(struct task_work *work, struct alife_chao *of)
{
    say("dance;");
}

void race_chao_stop(struct task_work *work, struct alife_chao *of)
{
    say("stop;");
}

void fun_0cb83ec0(struct task_work *work, struct alife_chao *of)
{
    say("stand;");
}

int fun_0cb8b510(int *timer, int which)
{
    CHECK_INT(which, 0);
    if (opened) {
        *timer = opened_for;
    }
    return opened;
}

void chao_name_draw_at(struct chao *of, NJS_POINT3 *pos, Float scale,
                       NJS_COLOR *color)
{
    CHECK_PTR(of, &record);
    CHECK_FLOAT(scale, 1.0F);
    CHECK_INT(color->color, 0xff000000);
    name_at = *pos;
    say("name;");
}

void alife_chao_show(struct task_work *work, struct alife_chao *of)
{
    say("show;");
}

static void begin(int mode)
{
    world_begin();
    memset(&chao, 0, sizeof chao);
    memset(&entrant, 0, sizeof entrant);
    chao.record = &record;
    SELF->motion = (struct task_motion *)&chao;
    ENTRANT_VARS(WORK)->entrant = &entrant;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    WORK->mode = mode;
    WORK->submode = 0;
    WORK->timer = 0;
    WORK->tick = 0;
    DICE(0.0);
}

/* step it once with command, and leave its log */
static void obey(int command)
{
    entrant.command = command;
    entrant_chao_step(SELF);
}

TEST(a_chao_takes_its_entrant_s_place)
{
    begin(9);
    WORK->timer = WORK->tick = 5;
    CHECK_PTR(entrant_chao_init(SELF), &chao);
    CHECK_LOG("set;");
    CHECK_INT(WORK->mode, ENTRANT_CHAO_IDLE);
    CHECK_INT(WORK->timer | WORK->tick, 0);
    CHECK_INT(chao.flags, CHAO_NO_FAR_TREES);
    CHECK_INT(chao.motion.id, 0);
    WORK->ang.z = 1;
    entrant_chao_init(SELF);
    CHECK_INT(chao.motion.id, 12);
    CHECK_INT(chao.motion.flags, MOTION_NEW);
    world_log[0] = 0;
    entrant_chao_destroy(SELF);
    CHECK_LOG("clear;");
    CHECK_INT(stub_calls("fun_0c9002ac"), 1);
}

TEST(commands_set_the_modes)
{
    static const int modes[4][2] = {{ENTRANT_TELL_BOARD, ENTRANT_CHAO_PLACED},
                                    {ENTRANT_TELL_CURSOR, ENTRANT_CHAO_DANCE},
                                    {ENTRANT_TELL_ENTERED, ENTRANT_CHAO_STOP},
                                    {ENTRANT_TELL_GATES, ENTRANT_CHAO_POSE}};
    static const char *const does[4] = {"stand;", "dance;", "stop;", ""};
    int i;

    for (i = 0; i < 4; i++) {
        begin(ENTRANT_CHAO_IDLE);
        WORK->submode = 1;
        WORK->timer = 50;
        obey(0);
        CHECK_LOG("step children;");
        obey(modes[i][0]);
        CHECK_LOG("step children;"); /* the mode runs from the next step */
        CHECK_INT(WORK->mode, modes[i][1]);
        CHECK_INT(WORK->submode, 0);
        CHECK_INT(WORK->timer, 1);
        obey(0);
        CHECK_LOG("%sstep children;", does[i]);
    }
    obey(ENTRANT_TELL_RESET);
    CHECK_INT(entrant.command, ENTRANT_TELL_RESET);
    CHECK_INT(WORK->mode, ENTRANT_CHAO_POSE);
}

TEST(a_dancing_chao_cries_at_the_cursor)
{
    begin(ENTRANT_CHAO_DANCE);
    chao.icon.symbol.state = chao.icon.ball.state = 3;
    at_cursor = TRUE;
    DICE(0.0);
    obey(0);
    CHECK_LOG("sound 840;dance;step children;");
    CHECK_INT(chao.icon.kind, ICON_SYMBOL_5);
    CHECK_INT(chao.icon.symbol.state | chao.icon.ball.state, 0);
    CHECK_INT(chao.icon.timer, 30);
    DICE(0.999);
    obey(0);
    CHECK_LOG("sound 842;dance;step children;");
    at_cursor = FALSE;
    obey(0);
    CHECK_LOG("dance;step children;");
    chao.icon.timer = 0;
    WORK->submode = 1;
    at_cursor = TRUE;
    obey(0);
    CHECK_LOG("dance;step children;");
    CHECK_INT(chao.icon.timer, 0);
    WORK->submode = 0;
    WORK->timer = 300;
    obey(0);
    CHECK_LOG("dance;step children;");
}

TEST(an_entered_chao_cries_once_the_window_is_open)
{
    static const int cries[3] = {854, 877, 883};
    int i;

    begin(ENTRANT_CHAO_STOP);
    obey(0);
    CHECK_LOG("stop;step children;");
    opened = TRUE;
    opened_for = 5;
    obey(0);
    CHECK_LOG("stop;step children;");
    opened_for = 6;
    for (i = 0; i < 3; i++) {
        DICE(i / 3.0 + 0.01);
        obey(0);
        CHECK_LOG("sound %d;stop;step children;", cries[i]);
    }
    WORK->submode = 1;
    obey(0);
    CHECK_LOG("stop;step children;");
}

TEST(a_chao_poses_at_the_gates)
{
    begin(ENTRANT_CHAO_POSE);
    DICE(0.5);
    obey(0);
    CHECK_INT(chao.motion.id, 29);
    CHECK_INT(chao.motion.flags, MOTION_NEW);
    CHECK_FLOAT(chao.motion.rate, 2.0F);
    CHECK_FLOAT(chao.terrain.query_height, 7.0F);
    CHECK_INT(WORK->timer, 31);
    CHECK_FLOAT(chao.scale, 1.0F);
    chao.motion.id = 0;
    obey(0);
    CHECK_FLOAT(chao.scale, 2.3F);
    CHECK_INT(chao.motion.id, 0);
    CHECK_INT(WORK->submode, 1);
}

TEST(a_chao_shows_as_its_entrant_asks)
{
    begin(ENTRANT_CHAO_IDLE);
    entrant.flags = ENTRANT_NAME;
    obey(0);
    CHECK_LOG("step children;");
    CHECK_INT(entrant.flags, ENTRANT_NAME);
    entrant.flags |= ENTRANT_SHOW;
    obey(0);
    CHECK_LOG("show;name;step children;");
    CHECK_VEC(name_at, 10.0F, 24.8F, 30.0F, 1e-5F);
    obey(0);
    CHECK_LOG("show;step children;"); /* a name is asked for each step */
    CHECK_INT(registers, 3);
    CHECK_INT(WORK->tick, 3);
    WORK->timer = 0x7fff;
    obey(0);
    CHECK_INT(WORK->timer, 0x1000);
    world_log[0] = 0;
    edit_mode = 1;
    obey(0);
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 4);
}
