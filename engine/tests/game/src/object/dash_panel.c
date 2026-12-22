/* src/object/dash_panel.c: the panel that sends a player off */
#include "check.h"

#include "object/dash_panel.c"

#include "src/object/objects.h"

static NJS_MOTION motion;
static Float drawn_frame;
static NJS_VECTOR sent_speed;
static Angle sent_ang[3];
static Bool paused;

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &dash_panel_action);
    note_draw(action);
    drawn_frame = frame;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    sent_speed = *speed;
    memcpy(sent_ang, ang, sizeof sent_ang);
    say("send %d %d;", player, steps);
}

void e102_set_skating(int player)
{
    say("skate %d;", player);
}

void njPrintF(Int loc, Float val, Int digit)
{
    say("number %d %d %g %d;", (int)(loc >> 16), (int)(loc & 0xffff), val,
        (int)digit);
}

Bool stage_paused(void)
{
    return paused;
}

static void begin(void)
{
    int i;

    world_begin();
    dash_panel_action.motion = &motion;
    motion.nbFrame = 4;
    for (i = 0; i < 2; i++) {
        PLAYER_VARS(PLAYER(i))->player = i;
        PLAYER(i)->flags |= PLAYER_ON_LAND;
    }
}

static void started(void)
{
    begin();
    dash_panel_step(SELF);
    draws = 0;
}

TEST(a_panel_starts_with_its_defaults)
{
    begin();
    WORK->scl.y = -2.0F;
    dash_panel_step(SELF);
    CHECK_INT(WORK->mode, DASH_PANEL_RUN);
    CHECK_INT(WORK->submode, NO_PLAYER);
    CHECK_FLOAT(WORK->scl.x, 14.0F);
    CHECK_FLOAT(WORK->scl.y, 60.0F);
    CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
    CHECK_INT(WORK->collision->count, 1);
    CHECK(SELF->draw == dash_panel_draw);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
    SELF->destructor(SELF);
    CHECK_LOG("kill;");
}

TEST(a_panel_keeps_the_settings_it_has)
{
    begin();
    WORK->scl.x = 3.0F;
    WORK->scl.y = 0.5F;
    dash_panel_step(SELF);
    CHECK_FLOAT(WORK->scl.x, 3.0F);
    CHECK_FLOAT(WORK->scl.y, 0.5F);
}

TEST(a_touch_on_the_ground_sends_the_player_off)
{
    started();
    WORK->ang.x = 1;
    WORK->ang.y = 2;
    WORK->ang.z = 3;
    WORK->scl.y = 10.5F;
    touch(WORK->collision, &players[1].task);
    dash_panel_step(SELF);
    CHECK_LOG("send 1 11;sound 699;vibrate 1 4 15 0;");
    CHECK_VEC(sent_speed, 14.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(sent_ang[0], 1);
    CHECK_INT(sent_ang[1], 2);
    CHECK_INT(sent_ang[2], 3);
    CHECK_INT(WORK->submode, 1);
    CHECK_INT(VARS(WORK)->steps, 11);
    CHECK_INT(registers, 1);
}

TEST(the_same_player_waits_its_steps_out)
{
    int i;

    started();
    WORK->scl.y = 3.0F;
    touch(WORK->collision, &players[0].task);
    dash_panel_step(SELF);
    CHECK_LOG("send 0 3;sound 699;vibrate 0 4 15 0;");
    for (i = 0; i < 2; i++) {
        dash_panel_step(SELF);
        CHECK_LOG("");
    }
    dash_panel_step(SELF);
    CHECK_LOG("send 0 3;sound 699;vibrate 0 4 15 0;");
    /* another goes at once */
    touch(WORK->collision, &players[1].task);
    dash_panel_step(SELF);
    CHECK_LOG("send 1 3;sound 699;vibrate 1 4 15 0;");
}

TEST(only_a_player_on_the_ground_is_sent)
{
    started();
    dash_panel_step(SELF);
    CHECK_LOG("");
    CHECK_INT(VARS(WORK)->steps, 0);
    touch(WORK->collision, &players[0].task);
    toucher.kind = COLLISION_ATTACK;
    dash_panel_step(SELF);
    CHECK_LOG("");
    toucher.kind = COLLISION_PLAYER;
    PLAYER(0)->flags = 0;
    dash_panel_step(SELF);
    CHECK_LOG("");
    CHECK_INT(registers, 3);
}

TEST(e102_skates_off)
{
    started();
    PLAYER_VARS(PLAYER(0))->character = CHARACTER_E102;
    touch(WORK->collision, &players[0].task);
    dash_panel_step(SELF);
    CHECK_LOG("send 0 60;sound 699;vibrate 0 4 15 0;skate 0;");
}

TEST(it_draws_a_half_turn_round_and_runs_its_frames)
{
    int i;

    started();
    WORK->ang.y = -0x4000;
    for (i = 0; i < 9; i++) {
        dash_panel_step(SELF);
        CHECK_FLOAT(drawn_frame, (Float)(i % 4));
    }
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    WORK->ang.y = NJM_DEG_ANG(180);
    WORK->ang.z = 0x4000;
    draws = 0;
    dash_panel_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0;
    WORK->ang.x = 0x4000;
    draws = 0;
    dash_panel_draw(SELF);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(a_redraw_is_half_a_frame_back)
{
    started();
    VARS(WORK)->frame = 2.0F;
    frame_redrawing = TRUE;
    dash_panel_draw(SELF);
    CHECK_FLOAT(drawn_frame, 1.5F);
    VARS(WORK)->frame = 0.0F;
    dash_panel_draw(SELF);
    CHECK_FLOAT(drawn_frame, 0.0F);
}

TEST(out_of_view_its_frames_stand)
{
    started();
    out_of_view = TRUE;
    dash_panel_step(SELF);
    CHECK_INT(draws, 0);
    CHECK_FLOAT(VARS(WORK)->frame, 0.0F);
}

TEST(only_the_us_release_holds_its_frames_paused)
{
    started();
    paused = TRUE;
    dash_panel_draw(SELF);
#ifdef SA_US
    CHECK_FLOAT(VARS(WORK)->frame, 0.0F);
#else
    CHECK_FLOAT(VARS(WORK)->frame, 1.0F);
#endif
}

TEST(the_editor_explains_its_settings)
{
    static const int columns[8] = {20, 20, 20, 33, 20, 20, 20, 33};

    begin();
    editing = TRUE;
    dash_panel_step(SELF);
    CHECK_LOG("print 5 SCL_X IS FOR SPEED.;print 6 IF 0.0F OR LOWER,;"
              "print 7 IT'S ;number 25 7 14 2;print 7 .;"
              "print 8 SCL_Y IS FOR DISABLE TIME.;print 9 IF 0.0F OR LOWER,;"
              "print 10 IT'S ;number 25 10 60 2;print 10 .;");
    CHECK_INT(prints, 8);
    CHECK_MEM(print_columns, columns, sizeof columns);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(VARS(WORK)->frame, 0.0F);
    CHECK_INT(WORK->mode, DASH_PANEL_INIT);
}

TEST(idle_or_out_of_range_it_does_nothing)
{
    started();
    WORK->mode = DASH_PANEL_IDLE;
    dash_panel_step(SELF);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
    WORK->mode = DASH_PANEL_RUN;
    leaves = TRUE;
    dash_panel_step(SELF);
    CHECK_INT(draws, 0);
}
