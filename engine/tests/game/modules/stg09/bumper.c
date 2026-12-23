/* modules/stg09/bumper.c: the bumpers on the pinball tables */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "stg09/bumper.c"
#undef rand

#include "src/object/objects.h"

static PDS_PERIPHERAL pad;
#define POST(i) (&MADE(i)->task)

Float pinball_player_speed(void)
{
    return 3.0F;
}

Float pinball_cap_speed(Float speed)
{
    return speed > 9.0F ? 9.0F : speed;
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

static NJS_VECTOR sent;
static Angle way;

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player | steps | ang[0] | ang[2], 0);
    sent = *speed;
    way = ang[1];
    say("fly;");
}

void player_set_accel(Sint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    say("push %g %g %g;", x, y, z);
}

void world_tilt_gravity(Angle ang_x, Angle ang_z)
{
    say("tilt %d %d;", (int)ang_x, (int)ang_z);
}

static void begin(void (*start)(struct task *task))
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    WORK->mode = 0;
    WORK->flags = 0;
    WORK->timer = WORK->tick = 5;
    WORK->scl.y = 2.0F;
    WORK->scl.z = 1.0F;
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    DICE(0.5);
    start(SELF);
    world_log[0] = 0;
}

static void hold(struct task *task)
{
    touch(task->work->collision, &players[0].task);
    task->step(task);
    task->work->collision->flags = 0;
}

static void let_go(struct task *task)
{
    task->work->collision->flags = 0;
    task->step(task);
}

TEST(a_bumper_sends_the_player_off)
{
    begin(bumper_step);
    CHECK_INT(WORK->timer | WORK->tick, 0);
    let_go(SELF);
    CHECK_LOG("%s", "");
    place(&PLAYER(0)->pos, 60.0F, 20.0F, 30.0F);
    hold(SELF);
    CHECK_LOG("fly;sound 245;vibrate 0 4 15 0;rings 1;");
    CHECK_VEC(sent, 5.0F, 0.0F, 0.0F, 1e-5F); /* 1 + 3 + half of 2 */
    CHECK_INT(way, 0x4000);
    hold(SELF); /* a touch hits once */
    CHECK_LOG("%s", "");
    let_go(SELF);
    place(&PLAYER(0)->pos, 10.0F, 20.0F, 80.0F);
    WORK->scl.z = 20.0F;
    hold(SELF);
    CHECK_LOG("fly;sound 245;vibrate 0 4 15 0;rings 1;");
    CHECK_FLOAT(sent.x, 9.0F); /* capped */
    CHECK_INT(way, 0);
    CHECK_INT(registers, 5);
}

TEST(every_twentieth_hit_pays_a_bonus)
{
    int bonus, i;

    begin(bumper_step);
    for (bonus = 1; bonus <= 27; bonus++) {
        for (i = 1; i <= 20; i++) {
            world_log[0] = 0;
            hold(SELF);
            let_go(SELF);
            CHECK_INT(WORK->tick, i % 20);
            /* the 26th's 261 leaves 5 */
            CHECK_LOG("fly;sound 245;vibrate 0 4 15 0;rings %d;",
                      i < 20 ? 1 : ((10 * bonus) + 1) & 0xff);
        }
        CHECK_INT(WORK->timer, bonus);
    }
}

TEST(a_hit_lights_two_draws)
{
    int i;

    begin(bumper_step);
    hold(SELF);
    let_go(SELF);
    frame_redrawing = TRUE; /* the port's extra picture repeats the last */
    SELF->draw(SELF);
    frame_redrawing = FALSE;
    let_go(SELF);
    frame_redrawing = TRUE;
    SELF->draw(SELF);
    frame_redrawing = FALSE;
    for (i = 0; i < 5; i++) {
        CHECK_PTR(drawn[i].what, i < 3 ? &bumper_lit_model : &bumper_model);
    }
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_POPPED();
    SELF->destructor(SELF); /* does nothing */
}

TEST(two_posts_bounce_the_player_back)
{
    begin(bumper2_step);
    CHECK_INT(made, 3);
    CHECK_VEC(POST(0)->work->pos, 10.0F, 20.0F, -80.0F, 0.0F);
    CHECK_VEC(POST(1)->work->pos, 10.0F, 20.0F, -36.5F, 0.0F);
    CHECK_INT(POST(1)->work->collision->shapes->flags & 0xf, SHAPE_CYLINDER);
    place(&player_motion[0]->speed, 3.0F, -4.0F, 5.0F);
    POST(0)->work->mode = 0;
    hold(POST(0));
    CHECK_LOG("push -3 6 0;sound 245;vibrate 0 4 15 0;");
    CHECK_INT(WORK->flags & BUMPER2_BOUNCED, BUMPER2_BOUNCED);
    CHECK_INT(WORK->mode, 2);
    hold(POST(0));
    CHECK_LOG("%s", "");
    CHECK_PTR(drawn[0].what, &bumper_model); /* it never lights */
    let_go(POST(1)); /* the other's step lets the first hit again */
    hold(POST(0));
    CHECK_LOG("push -3 6 0;sound 245;vibrate 0 4 15 0;");
}

TEST(after_the_bounce_the_stick_steers)
{
    begin(bumper2_step);
    pad.x1 = -100;
    PLAYER(0)->pos.y = 20.0F;
    PLAYER(0)->flags = 0;
    SELF->step(SELF); /* not before it */
    CHECK_LOG("step children;");
    WORK->flags |= BUMPER2_BOUNCED;
    SELF->step(SELF);
    CHECK_LOG("step children;push 0 0 -0.05;");
    pad.x1 = 100;
    SELF->step(SELF);
    CHECK_LOG("step children;push 0 0 0.05;");
    pad.x1 = 12; /* on the dead zone's edge */
    SELF->step(SELF);
    pad.x1 = -12;
    SELF->step(SELF);
    CHECK_LOG("step children;step children;");
    pad.x1 = 13;
    PLAYER(0)->flags = PLAYER_ON_LAND;
    SELF->step(SELF);
    CHECK_LOG("step children;");
    PLAYER(0)->pos.y = 19.0F; /* he falls below it */
    SELF->step(SELF);
    CHECK_LOG("step children;tilt %d 0;", -NJM_DEG_ANG(15));
    CHECK_INT(WORK->flags & BUMPER2_BOUNCED, 0);
    SELF->step(SELF);
    CHECK_LOG("step children;");
}
