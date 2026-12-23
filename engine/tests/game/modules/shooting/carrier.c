/* modules/shooting/carrier.c: the egg carrier at act 2's end */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/carrier.c"
#undef rand

#include "modules/shooting/foes.h"

static int stage_act = STAGE_ACT(STAGE_SHOOTING2, 0);
static int loud;
static NJS_POINT3 smoke;

#define CORE (&units[1].task)
#define LEFT TASK_TIMER(WORK)

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void njFogDisable(void)
{
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(id, (int)(size_t)SELF);
    if (se == SE_CARRIER_ENGINE) {
        CHECK_INT(updates, 10);
    } else {
        say("%s;", se == SE_CARRIER_HATCH ? "hatch" : "charge");
    }
    return 0;
}

SOUND_DONE sound_set_volume(int id, int volume)
{
    loud = volume;
#ifdef SA_US
    return 0;
#endif
}

void life_gauge_create_child(int x, int y, int health, struct task *parent)
{
    CHECK_PTR(parent, SELF);
    say("gauge %d;", health);
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(speed->y, 8.0F);
    smoke = *pos;
    say("smoke %g;", scale);
}

void shooting_time_bonus(int steps)
{
    say("bonus %d;", steps);
}

/* step the carrier alone, and take its children's step out of the log */
static void step(void)
{
    char *end;

    world_log[0] = 0;
    draws = registers = 0;
    carrier_step(SELF);
    end = strstr(world_log, "step children;");
    CHECK(end != NULL && end[14] == 0);
    *end = 0;
}

static void begin(void)
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    WORK->mode = 0;
    shooting_stage_mode = SHOOTING_FLY;
    carrier_arrived = 0;
    step();
    CHECK_INT(made, 2);
    CHECK_PTR(CORE->step, core_step);
    CHECK_VEC(WORK->pos, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(life_gauge_health, 6.0F);
}

/* the fight, waiting to open for the first time */
static void begin_fight(void)
{
    int i;

    begin();
    carrier_arrived = 1;
    step();
    for (i = 0; i < 120; i++) {
        step();
    }
    CHECK_INT(WORK->mode, CARRIER_WAIT);
    CHECK_INT(LEFT, 120);
}

TEST(it_flies_the_course_at_full_size)
{
    static const struct {
        int stage, point, loud;
    } places[] = {{STAGE_SHOOTING1, 3000, 32}, {STAGE_SHOOTING1, 3001, 64},
                  {STAGE_SHOOTING1, 4299, 64}, {STAGE_SHOOTING1, 4300, 32},
                  {STAGE_SHOOTING1, 8000, 32}, {STAGE_SHOOTING2, 3000, 32},
                  {STAGE_SHOOTING2, 3001, 64}, {STAGE_SHOOTING2, 4299, 64},
                  {STAGE_SHOOTING2, 4300, 32}, {STAGE_SHOOTING2, 7000, 32},
                  {STAGE_SHOOTING2, 7001, 64}, {STAGE_SHOOTING2, 8999, 64},
                  {STAGE_SHOOTING2, 9000, 32}};
    int i;

    begin();
    for (i = 0; i < (int)(sizeof places / sizeof places[0]); i++) {
        stage_act = STAGE_ACT(places[i].stage, 1);
        shooting_path_index = places[i].point;
        hodai_may_fire = TRUE;
        step();
        CHECK_INT(loud, places[i].loud);
        CHECK_INT(hodai_may_fire, FALSE);
        CHECK_INT(draws, 2);
        CHECK_NEAR(njScalor(&drawn[0].x), 1.0F, 1e-5F);
        CHECK_FLOAT(shown, (i * 0.5F) + 0.5F);
    }
    CHECK_PTR(drawn[0].what, &carrier_action);
    CHECK_PTR(drawn[1].what, &carrier_propellers_action);
    CHECK_INT(WORK->mode, CARRIER_COURSE);
    frame_step = 1;
    step();
    CHECK_INT(draws, 0);
    CHECK_POPPED();
    SELF->destructor(SELF);
}

TEST(it_arrives_with_six_hodai)
{
    int i;

    begin();
    for (i = 0; i < 6; i++) {
        place(&carrier_hodai_places[i], 10.0F * i, 20.0F, -30.0F);
    }
    carrier_arrived = 1;
    step();
    CHECK_LOG("gauge 6;");
    CHECK_INT(carrier_arrived, 0);
    CHECK_INT(made, 8);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(MADE(1 + i)->task.step, carrier_hodai_step);
        CHECK_VEC(MADE(1 + i)->task.work->pos, 5.0F * i, 10.0F, -15.0F, 0.0F);
    }
    CHECK_PTR(SELF->draw, carrier_draw);
    for (i = 0; i < 120; i++) {
        CHECK_INT(WORK->mode, CARRIER_ARRIVE);
        step();
        CHECK_LOG("%s", "");
    }
    CHECK_NEAR(njScalor(&drawn[0].x), 0.5F, 1e-5F);
    CHECK_INT(WORK->mode, CARRIER_WAIT);
    CHECK_INT(carrier_steps, 0);
    begin();
    no_tasks = TRUE; /* it does without them */
    carrier_arrived = 1;
    step();
    CHECK_INT(WORK->mode, CARRIER_ARRIVE);
    no_tasks = FALSE;
}

TEST(it_opens_fires_and_shuts)
{
    int i, charges = 0, blasts = 0, shells;

    begin_fight();
    for (i = 0; i < 120; i++) {
        CHECK_INT(WORK->mode, CARRIER_WAIT);
        step();
        CHECK_LOG("%s", "");
        CHECK_INT(hodai_may_fire, TRUE);
        CHECK_INT(registers, 0);
    }
    for (i = 1; i <= 59; i++) {
        CHECK_INT(WORK->mode, CARRIER_OPEN);
        step();
        CHECK_INT(hodai_may_fire, TRUE);
        CHECK_INT(registers, 1);
        if (i < 59) {
            CHECK_LOG("hatch;");
            CHECK_FLOAT(VARS(WORK)->hatch, i * 0.5F);
        }
    }
    CHECK_LOG("hatch;sound %d;", SE_CARRIER_HATCH_STOP);
    CHECK_FLOAT(VARS(WORK)->hatch, 29.0F);
    CHECK_INT(made, 9);
    CHECK_PTR(MADE(7)->task.step, carrier_blast_step);
    for (i = 1; i <= 220; i++) {
        CHECK_INT(WORK->mode, CARRIER_FIRE);
        shells = made;
        step();
        CHECK_INT(hodai_may_fire, FALSE);
        CHECK_INT(registers, 1);
        CHECK_INT(made - shells, i >= 100 && i <= 120 && i % 4 == 0);
        if (i == 135) {
            CHECK_LOG("sound %d;", SE_CARRIER_BLAST);
            blasts++;
        } else {
            charges += world_log[0] != 0;
            CHECK_LOG("%s", i < 120 ? "charge;" : "");
        }
    }
    CHECK_INT(charges, 119);
    CHECK_INT(blasts, 1);
    CHECK_INT(made, 15);
    CHECK_PTR(MADE(13)->task.step, shell_step);
    DICE(0.5);
    for (i = 1; i <= 58; i++) {
        CHECK_INT(WORK->mode, CARRIER_CLOSE);
        step();
        CHECK_INT(hodai_may_fire, TRUE);
        CHECK_INT(registers, 1);
    }
    CHECK_LOG("hatch;sound %d;", SE_CARRIER_HATCH_STOP);
    CHECK_INT(WORK->mode, CARRIER_WAIT);
    CHECK_INT(LEFT, 390);
    CHECK_FLOAT(VARS(WORK)->hatch, 0.0F);
    /* the last step of the fire counts twice */
    CHECK_INT(carrier_steps, 120 + 59 + 221 + 58);
    CHECK_POPPED();
}

TEST(the_propellers_turn_through_30_frames)
{
    int i;

    begin();
    for (i = 1; i <= 130; i++) {
        CHECK_FLOAT(VARS(WORK)->spin, i % 60 * 0.5F);
        step();
    }
}

TEST(an_event_hides_it)
{
    begin_fight();
    shooting_stage_mode = SHOOTING_EVENT2;
    step();
    CHECK_INT(WORK->mode, CARRIER_HIDDEN);
    CHECK_PTR(SELF->draw, NULL);
    CHECK_INT(draws, 0);
    shooting_stage_mode = SHOOTING_SECOND;
    step();
    CHECK_INT(draws, 0);
    shooting_stage_mode = SHOOTING_AFTER;
    step();
    CHECK_INT(WORK->mode, CARRIER_COURSE);
    CHECK_PTR(SELF->draw, carrier_draw_full);
    CHECK_INT(draws, 2);
    shooting_stage_mode = SHOOTING_EVENT1;
    step();
    CHECK_INT(WORK->mode, CARRIER_HIDDEN);
}

TEST(a_hit_flashes_it)
{
    int i;

    begin_fight();
    VARS(WORK)->flash = 20;
    for (i = 0; i < 30; i++) {
        step();
        CHECK_INT(stub_calls("draw_set_material"), i < 20 ? i + 1 : 20);
    }
    CHECK_INT(VARS(WORK)->flash, 0);
    CHECK_INT(stub_calls("draw_attr_save"), stub_calls("draw_attr_restore"));
    frame_step = 1;
    SELF->draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(an_empty_gauge_brings_it_down)
{
    int i, bombs = 0, smokes = 0;

    begin_fight();
    WORK->ang.y = 0x4000;
    VARS(WORK)->hatch = 29.0F;
    WORK->mode = CARRIER_CLOSE;
    life_gauge_health = 0.0F;
    step();
    CHECK_INT(WORK->mode, CARRIER_EXPLODE);
    CHECK_INT(VARS(WORK)->down, TRUE);
    hodai_may_fire = 77;
    for (i = 359; i >= 0; i--) {
        CHECK_INT(WORK->mode, CARRIER_EXPLODE);
        step();
        if (i > 120 && i % 16 == 0) {
            CHECK_LOG("bomb 6;sound %d;", SE_HIT);
            bombs++;
        } else if (i <= 120 && i % 8 == 0) {
            CHECK_LOG("smoke 30;");
            smokes++;
        } else {
            CHECK_LOG("%s", "");
        }
    }
    CHECK_INT(bombs, 15);
    CHECK_INT(smokes, 16);
    /* the bursts turn with the carrier, and the smoke doesn't */
    CHECK_VEC(burst, -1849.0F, -324.0F, 0.0F, 0.1F);
    CHECK_VEC(smoke, 0.0F, -324.0F, -1849.0F, 0.1F);
    smokes = 0;
    for (i = 1; i <= 228; i++) { /* from 28.5 at an eighth a step */
        CHECK_INT(WORK->mode, CARRIER_SINK);
        step();
        smokes += strstr(world_log, "smoke 50;") != NULL;
    }
    CHECK_INT(smokes, 56); /* the last step sets the timer anew */
    CHECK_INT(WORK->mode, CARRIER_DELAY);
    CHECK_FLOAT(VARS(WORK)->hatch, 0.0F);
    CHECK_INT(hodai_may_fire, 77);
    for (i = LEFT; i > 0; i--) {
        CHECK_INT(WORK->mode, CARRIER_DELAY);
        step();
    }
    CHECK_INT(carrier_arrived, 0);
    step();
    CHECK_INT(WORK->mode, CARRIER_GONE);
    CHECK_INT(carrier_arrived, -1);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}

TEST(ninety_seconds_bring_it_down_as_well)
{
    int i, sinks = 0;

    begin_fight();
    /* waiting or opening it goes on */
    carrier_steps = 6000;
    step();
    CHECK_INT(WORK->mode, CARRIER_WAIT);
    WORK->mode = CARRIER_OPEN;
    step();
    CHECK_INT(WORK->mode, CARRIER_OPEN);
    WORK->mode = CARRIER_FIRE;
    LEFT = 200;
    carrier_steps = 5399;
    step();
    CHECK_INT(WORK->mode, CARRIER_FIRE);
    step();
    CHECK_INT(WORK->mode, CARRIER_EXPLODE);
    CHECK_FLOAT(life_gauge_health, 0.0F);
    CHECK_INT(LEFT, 360);
    for (i = 0; i < 360; i++) {
        step();
    }
    CHECK_INT(WORK->mode, CARRIER_SINK);
    /* its time still up, it goes back to explode at every other step, and
     * so takes twice as long to sink */
    for (i = 0; WORK->mode != CARRIER_DELAY; i++) {
        CHECK_INT(WORK->mode, i % 2 ? CARRIER_EXPLODE : CARRIER_SINK);
        sinks += WORK->mode == CARRIER_SINK;
        step();
        CHECK(i < 1000);
    }
    CHECK_INT(sinks, 232);
    CHECK_INT(i, 463);
}

TEST(the_blast_plays_once)
{
    struct task *blast;
    int i;

    begin();
    blast = task_create_child(TASK_WORK, carrier_blast_step, SELF);
    blast->step(blast);
    CHECK_INT(blast->work->collision->kind, COLLISION_ITEM);
    place(&WORK->pos, 1000.0F, 0.0F, 0.0F);
    draws = 0;
    world_log[0] = 0;
    for (i = 0; i < 199; i++) {
        CHECK_LOG("%s", "");
        blast->step(blast);
        CHECK_FLOAT(shown, i * 0.5F);
    }
    CHECK_LOG("kill;");
    CHECK_INT(draws, 199);
    CHECK_VEC(drawn[0].at, 1000.0F, -324.0F, -1849.0F, 1e-2F);
    CHECK_PTR(drawn[0].what, &carrier_blast_action);
    blast->step(blast);
    CHECK_INT(draws, 199);
    blast->destructor(blast);
    CHECK_POPPED();
}

TEST(a_shell_flies_two_seconds)
{
    struct task *shell;
    int i;

    begin();
    shell = task_create_child(TASK_WORK, shell_step, SELF);
    WORK->ang.y = 0x1234;
    shell->step(shell);
    CHECK_VEC(shell->work->pos, 0.0F, -324.0F, -1849.0F, 0.0F);
    CHECK_INT(shell->work->ang.y, 0x1234);
    CHECK_FLOAT(shell->work->collision->radius, 180.0F);
    registers = 0;
    WORK->pos.x = 50.0F; /* it goes along with the carrier */
    for (i = 1; i <= 120; i++) {
        CHECK_INT(shell->work->mode, CARRIER_WAIT);
        shell->step(shell);
        CHECK_VEC(shell->work->pos, 50.0F, -324.0F, -1849.0F - (90.0F * i),
                  0.01F);
    }
    CHECK_INT(registers, 120);
    world_log[0] = 0;
    shell->step(shell);
    CHECK_LOG("destroy;");
}

TEST(the_core_takes_hits_while_the_hatch_moves)
{
    static const struct {
        int mode;
        Bool open;
    } modes[] = {{CARRIER_COURSE, FALSE}, {CARRIER_ARRIVE, FALSE},
                 {CARRIER_OPEN, TRUE},    {CARRIER_FIRE, TRUE},
                 {CARRIER_CLOSE, TRUE},   {CARRIER_WAIT, FALSE},
                 {CARRIER_EXPLODE, FALSE}};
    int i;

    begin();
    world_log[0] = 0;
    CORE->step(CORE);
    CHECK_LOG("record;");
    WORK->ang.y = 0x4000;
    for (i = 0; i < 7; i++) {
        WORK->mode = modes[i].mode;
        registers = 0;
        CORE->work->flags = 0;
        CORE->step(CORE);
        CHECK_INT(registers, modes[i].open);
        CHECK_INT(CORE->work->collision->shapes->levels & SHAPE_GUARD,
                  modes[i].open ? 0 : SHAPE_GUARD);
        CHECK_LOG("%s", modes[i].open ? "" : "let go;");
    }
    CHECK_VEC(CORE->work->pos, -1849.0F, -324.0F, 0.0F, 0.1F);
    CHECK_POPPED();
    CORE->destructor(CORE);
    CHECK_LOG("end;");
}

TEST(six_hits_break_the_core)
{
    int hit, i;

    begin();
    CORE->step(CORE);
    WORK->mode = CARRIER_FIRE;
    carrier_steps = 1234;
    for (hit = 1; hit <= 6; hit++) {
        world_log[0] = 0;
        registers = 0;
        CORE->work->flags = COLLISION_DAMAGED | 0x100;
        CORE->step(CORE);
        CHECK_FLOAT(life_gauge_health, 6.0F - hit);
        CHECK_PTR(scorer, CORE->work);
        CHECK_INT(VARS(WORK)->flash, 20);
        CHECK_INT(registers, 1);
        if (hit < 6) {
            CHECK_LOG("score 100;let go;sound %d;bomb 6;", SE_HIT);
            /* no more until the flash ends */
            for (i = 0; i < 20; i++) {
                CORE->work->flags = COLLISION_DAMAGED | 0x100;
                CORE->step(CORE);
                CHECK_INT(CORE->work->flags, 0x100);
            }
            CHECK_INT(registers, 1);
            CHECK_LOG("%s", "");
        }
    }
    CHECK_LOG("score 100;let go;sound %d;bomb 6;sound %d;bonus 1234;", SE_HIT,
              SE_SHOT_DOWN);
    CORE->step(CORE);
    CHECK_LOG("kill;");
}
