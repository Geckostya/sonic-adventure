/* modules/shooting/carrier_hodai.c: the batteries on the carrier's hull */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/carrier_hodai.c"
#undef rand

#include "modules/shooting/foes.h"

#define CARRIER (&units[20])

Bool hodai_may_fire;
static Bool on_screen, near;
static Float reach;

Bool draw_on_screen(struct task_work *work)
{
    CHECK_PTR(work, WORK);
    return on_screen;
}

Bool hodai_near(struct task *task, Float range)
{
    reach = range;
    return near;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_PTR(pos, &WORK->pos);
    CHECK_VEC(*speed, 0.0F, 6.0F, 0.0F, 0.0F);
    say("smoke %g;", scale);
}

static void begin(void)
{
    unit_init(CARRIER);
    CARRIER_VARS(CARRIER->task.work)->down = FALSE;
    SELF->parent = &CARRIER->task;
    place(&WORK->scl, 3.9F, 0.0F, 0.0F);
    foe_begin(carrier_hodai_step, COLLISION_ITEM, 1);
    made = 1;
    hodai_may_fire = on_screen = near = TRUE;
    DICE(0.0);
}

TEST(it_fires_and_waits)
{
    int i;

    begin();
    CHECK_INT(STRETCH(WORK), 3);
    CHECK_INT(HITS(WORK), 1);
    foe_step(1);
    CHECK_LOG("sound %d;step children;", SE_HODAI);
    CHECK_FLOAT(reach, 49000000.0F);
    CHECK_INT(made, 2);
    CHECK_PTR(MADE(0)->task.step, carrier_hodai_shell_step);
    CHECK_INT(VARS(WORK)->wait, 120);
    DICE(0.999);
    foe_step(60);
    on_screen = FALSE; /* where it doesn't even wait */
    foe_step(30);
    CHECK_INT(VARS(WORK)->wait, 60);
    on_screen = TRUE;
    foe_step(60);
    CHECK_INT(made, 2);
    hodai_may_fire = FALSE;
    foe_step(5);
    hodai_may_fire = TRUE;
    near = FALSE;
    foe_step(5);
    CHECK_INT(made, 2);
    near = TRUE;
    foe_step(1);
    CHECK_INT(made, 3);
    CHECK_INT(VARS(WORK)->wait, 199);
    i = 1 + 60 + 30 + 60 + 11;
    CHECK_INT(draws, i);
    CHECK_INT(registers, i);
    CHECK_PTR(drawn[0].what, &hodai_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    frame_step = 1;
    SELF->draw(SELF);
    CHECK_INT(draws, i);
    CHECK_POPPED();
    world_log[0] = 0;
    SELF->destructor(SELF);
    CHECK_LOG("end;");
}

TEST(a_hit_downs_it_and_it_smokes)
{
    int i;

    begin();
    hodai_may_fire = FALSE;
    HITS(WORK) = 2; /* one more than any starts with */
    WORK->flags = COLLISION_DAMAGED;
    foe_step(1);
    CHECK_LOG("let go;score 50;count;bomb 3;step children;");
    CHECK_INT(WORK->mode, HODAI_RUN);
    foe_step(1);
    CHECK_LOG("let go;score 50;count;bomb 6;step children;");
    CHECK_INT(WORK->mode, HODAI_DOWN);
    CHECK_INT(registers, 2);
    for (i = 1; i <= 12; i++) {
        foe_step(1);
        CHECK_LOG("%sstep children;", i % 4 == 0 ? "smoke 9;" : "");
    }
    CHECK_INT(registers, 2);
    CHECK_INT(draws, 14);
}

TEST(it_only_draws_once_the_carrier_is_down)
{
    begin();
    hodai_may_fire = FALSE;
    CARRIER_VARS(CARRIER->task.work)->down = TRUE;
    foe_step(1);
    CHECK_INT(WORK->mode, HODAI_IDLE);
    hodai_may_fire = TRUE;
    WORK->flags = COLLISION_DAMAGED;
    world_log[0] = 0;
    foe_step(5);
    CHECK_LOG("step children;step children;step children;step children;step "
              "children;");
    CHECK_INT(draws, 6);
    CHECK_INT(registers, 1);
    WORK->mode = HODAI_KILL;
    foe_step(1);
    CHECK_LOG("kill;step children;");
}

static struct task *shell_begin(Float x, Float y, Float z)
{
    struct task *shell;

    begin();
    place(&PLAYER(0)->pos, 10.0F + x, 20.0F + y, 30.0F + z);
    shell = task_create_child(TASK_WORK, carrier_hodai_shell_step, SELF);
    shell->work->mode = 0;
    shell->work->flags = 0;
    shell->step(shell);
    world_log[0] = 0;
    draws = registers = 0;
    return shell;
}

TEST(a_shell_flies_at_the_player)
{
    struct task *shell = shell_begin(0.0F, 0.0F, 500.0F);
    int i;

    CHECK_INT(shell->work->collision->kind, COLLISION_ENEMY);
    CHECK_VEC(shell->work->scl, 0.0F, 0.0F, 30.0F, 1e-3F);
    CHECK_NEAR(shell->work->ang.y, 0, 1.0F);
    CHECK_NEAR(shell->work->ang.x, 0, 1.0F);
    for (i = 0; i < 240; i++) {
        CHECK_INT(shell->work->mode, HODAI_RUN);
        shell->step(shell);
        CHECK_FLOAT(shown, (Float)(i % 61));
    }
    CHECK_NEAR(shell->work->pos.z, 30.0F + 7200.0F, 0.1F);
    CHECK_INT(registers, 240);
    CHECK_INT(draws, 240);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, -1.0F, 1e-3F);
    CHECK_LOG("%s", "");
    shell->step(shell);
    CHECK_LOG("kill;");
    frame_step = 1;
    shell->draw(shell);
    CHECK_INT(draws, 240);
    shell->destructor(shell);
    CHECK_LOG("end;");
    CHECK_POPPED();
    shell = shell_begin(300.0F, 400.0F, 0.0F);
    CHECK_VEC(shell->work->scl, 18.0F, 24.0F, 0.0F, 1e-2F);
    CHECK_NEAR(shell->work->ang.y, 0x4000, 1.0F);
    CHECK_NEAR(shell->work->ang.x, -9672, 2.0F);
}

TEST(a_hit_bursts_a_shell)
{
    struct task *shell = shell_begin(0.0F, 0.0F, 500.0F);

    shell->work->flags = COLLISION_DAMAGED;
    shell->step(shell);
    CHECK_LOG("let go;score 5;bomb 3;sound %d;", SE_HIT);
    CHECK_PTR(scorer, shell->work);
    shell->step(shell);
    CHECK_LOG("kill;");
}
