/* modules/shooting/kirai.c: the mines, and the batteries on the ground */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/kirai.c"
#undef rand

#include "modules/shooting/foes.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static Bool on_screen;
static NJS_POINT3 path[2100];

Bool draw_on_screen(struct task_work *work)
{
    CHECK_PTR(work, WORK);
    return on_screen;
}

TEST(a_mine_waits)
{
    int i;

    foe_begin(kirai_step, COLLISION_ITEM, 1);
    WORK->collision->hit = NULL;
    for (i = 0; i < 70; i++) {
        foe_step(1);
        CHECK_FLOAT(shown, (Float)(i % 30));
    }
    CHECK_INT(registers, 70);
    CHECK_PTR(drawn[0].what, &kirai_action);
    CHECK_NEAR(njScalor(&drawn[0].x), 2.0F, 1e-5F);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_HELD();
    frame_step = 1;
    SELF->draw(SELF);
    frame_step = 0;
    event = TRUE;
    SELF->draw(SELF);
    event = FALSE;
    CHECK_INT(draws, 70);
    SELF->destructor(SELF);
    CHECK_LOG("end;");
    shooting_stage_mode = SHOOTING_CLEAR;
    foe_step(1);
    CHECK_LOG("placement kill;");
    CHECK_POPPED();
}

TEST(any_touch_bursts_a_mine)
{
    foe_begin(kirai_step, COLLISION_ITEM, 1);
    touch(WORK->collision, &players[0].task);
    foe_step(1);
    CHECK_LOG("score 20;count;bomb 5;sound %d;", SE_SHOT_DOWN);
    CHECK_INT(WORK->mode, KIRAI_GONE);
    foe_step(10);
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 1);
    foe_step(1);
    CHECK_LOG("placement kill;");
}

/* a battery with a stretch of points 1000 to 1200 */
static void begin(void)
{
    place(&WORK->scl, 7.5F, 0.0F, 0.0F);
    place(&camera.pos, 10.0F, 20.0F, 30.0F);
    foe_begin(hodai_step, COLLISION_ITEM, 1);
    made = 1;
    stretches[7].start = 1000;
    stretches[7].end = 1200;
    shooting_path_index = 1100;
    shooting_path = path;
    on_screen = TRUE;
    DICE(0.0);
}

TEST(a_battery_fires_in_its_stretch)
{
    static const struct {
        int point;
        double roll;
        Bool in;
    } places[] = {{999, 0.0, FALSE},  {1000, 0.0, TRUE},  {1199, 0.0, TRUE},
                  {1200, 0.0, FALSE}, {882, 0.99, TRUE},  {881, 0.99, FALSE},
                  {940, 0.501, TRUE}, {939, 0.501, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin();
        shooting_path_index = places[i].point;
        DICE(places[i].roll);
        foe_step(1);
        CHECK_INT(made, places[i].in ? 2 : 1);
        CHECK_FLOAT(VARS(WORK)->frame, places[i].in ? 1.0F : 0.0F);
    }
    begin();
    STRETCH(WORK) = 20; /* past the table */
    foe_step(1);
    CHECK_INT(made, 1);
}

TEST(a_battery_waits_between_shells)
{
    begin();
    DICE(0.0, 0.999);
    foe_step(1);
    CHECK_LOG("sound %d;step children;", SE_HODAI);
    CHECK_PTR(MADE(0)->task.step, hodai_shell_step);
    CHECK_INT(VARS(WORK)->wait, 179);
    foe_step(100);
    CHECK_FLOAT(VARS(WORK)->frame, 31.0F);
    on_screen = FALSE;
    foe_step(100);
    CHECK_INT(VARS(WORK)->wait, 79);
    on_screen = TRUE;
    foe_step(79);
    CHECK_INT(made, 2);
    DICE(0.0);
    camera.pos.x = 10.0F + 5001.0F;
    foe_step(1);
    CHECK_INT(made, 2);
    camera.pos.x = 10.0F + 5000.0F;
    foe_step(1);
    CHECK_INT(made, 3);
    CHECK_INT(VARS(WORK)->wait, 120);
}

TEST(a_battery_takes_hits_when_near)
{
    begin();
    shooting_path_index = 0;
    camera.pos.z = 30.0F - 3000.0F;
    foe_step(1);
    CHECK_INT(registers, 1);
    camera.pos.z = 30.0F - 3001.0F;
    foe_step(1);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &hodai_object);
    world_log[0] = 0;
    CHECK_HELD();
    frame_step = 1;
    SELF->draw(SELF);
    frame_step = 0;
    event = TRUE;
    SELF->draw(SELF);
    event = FALSE;
    CHECK_INT(draws, 2);
    HITS(WORK) = 2; /* one more than any starts with */
    world_log[0] = 0;
    WORK->flags = COLLISION_DAMAGED;
    foe_step(1);
    CHECK_LOG("let go;score 50;count;bomb 3;step children;");
    foe_step(1);
    CHECK_LOG("let go;score 50;count;bomb 6;step children;");
    draws = 0;
    foe_step(3); /* down, it is not even drawn, but in a pause */
    CHECK_INT(draws, 0);
    CHECK_LOG("step children;step children;step children;");
    SELF->draw(SELF);
    CHECK_INT(draws, 1);
    shooting_stage_mode = SHOOTING_CLEAR;
    foe_step(1);
    CHECK_LOG("placement kill;step children;");
    SELF->destructor(SELF);
    CHECK_LOG("end;");
    CHECK_POPPED();
}

static struct task *shell_begin(double roll)
{
    struct task *shell;

    begin();
    DICE(roll);
    shell = task_create_child(TASK_WORK, hodai_shell_step, SELF);
    shell->work->mode = 0;
    shell->work->flags = 0;
    shell->step(shell);
    world_log[0] = 0;
    draws = registers = 0;
    return shell;
}

TEST(a_shell_flies_at_the_path_ahead)
{
    struct task *shell;
    int i;

    place(&path[1100], 10.0F, 20.0F, 530.0F);
    place(&path[1199], 310.0F, 420.0F, 30.0F);
    shell = shell_begin(0.0);
    CHECK_INT(shell->work->collision->kind, COLLISION_ENEMY);
    CHECK_VEC(shell->work->scl, 0.0F, 0.0F, 30.0F, 1e-3F);
    CHECK_NEAR(shell->work->ang.y, 0, 1.0F);
    for (i = 0; i < 120; i++) {
        CHECK_INT(shell->work->mode, KIRAI_RUN);
        shell->step(shell);
        CHECK_FLOAT(shown, (Float)(i % 61));
    }
    CHECK_NEAR(shell->work->pos.z, 30.0F + 3600.0F, 0.1F);
    CHECK_INT(registers, 120);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, -1.0F, 1e-3F);
    CHECK_LOG("%s", "");
    shell->step(shell);
    CHECK_LOG("destroy;");
    frame_step = 1;
    shell->draw(shell);
    CHECK_INT(draws, 120);
    shell->destructor(shell);
    CHECK_LOG("end;");
    frame_step = 0;
    shell = shell_begin(0.999); /* 99 points ahead */
    CHECK_VEC(shell->work->scl, 18.0F, 24.0F, 0.0F, 1e-2F);
    CHECK_NEAR(shell->work->ang.y, 0x4000, 1.0F);
    CHECK_NEAR(shell->work->ang.x, -9672, 2.0F);
    shell->work->flags = COLLISION_DAMAGED;
    shell->step(shell);
    CHECK_LOG("let go;score 5;bomb 3;sound %d;", SE_HIT);
    CHECK_PTR(scorer, shell->work);
    shell->step(shell);
    CHECK_LOG("destroy;");
    CHECK_POPPED();
}
