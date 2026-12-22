/* src/enemy/spina.c: the fliers with a blade on top, in three kinds */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/enemy.c"
#include "enemy/spina.c"
#undef rand

#define SOUND_RULES {SE_BLADE, 1, 1, 0}, {SE_SPARKS, 1, 1, 0}
#include "src/enemy/enemies.h"

static int time_now;

int play_time_get(void)
{
    return time_now;
}

void draw_line(Float x1, Float y1, Float z1, Float x2, Float y2, Float z2)
{
    NJS_POINT3 from, to;

    place(&from, x1, y1, z1);
    place(&to, x2, y2, z2);
    draw_line_v(&from, &to);
}

/* a spina of one kind, past its first step */
static void start(void (*kind)(struct task *task))
{
    world_setup();
    line_count = 0;
    time_now = 10;
    self.step = kind;
    place(&work.pos, 10.0F, 50.0F, 30.0F);
    place(&work.scl, 40.0F, 20.0F, -10.0F);
    work.ang.x = 0x1000;
    work.ang.z = 0x20a;
    kind(&self);
}

static void step(void)
{
    draws = registers = sounds = line_count = 0;
    self.step(&self);
}

TEST(a_spina_starts)
{
    void (*kinds[3])(struct task *task) = {spina_a_step, spina_b_step,
                                           spina_c_step};
    int i;

    for (i = 0; i < 3; i++) {
        start(kinds[i]);
        CHECK_INT(work.mode, SPINA_FLY);
        CHECK_INT(work.ang.z, 2);
        CHECK_INT(PIECE(record), 10);
        CHECK_INT(piece_found, 10);
        CHECK_INT(SWING(record), 0x1000 + 20);
        CHECK_FLOAT(HEIGHT(record), 50.0F);
        check_point(&record->home, 10.0F, 50.0F, 30.0F);
        CHECK_INT(collision.kind, COLLISION_ITEM);
        CHECK_INT(collision.count, 3);
        CHECK_PTR(self.draw, spina_draw);
        CHECK_FLOAT(record->sight_distance, 6400.0F);
        CHECK_FLOAT(record->near_distance, 400.0F);
        CHECK_INT(record->sight_angle, NJM_DEG_ANG(160));
        CHECK_INT(record->turn_speed, 0x180);
        CHECK_FLOAT(record->motion.speed.x, 0.4F);
        CHECK_INT(registers, 0);
        CHECK_INT(work.timer, 0);
    }
    world_setup();
    random_count = 1;
    randoms[0] = UNIT / 4;
    work.ang.z = -1;
    spina_init(&self, &work);
    CHECK_INT(work.ang.z, -1);
    CHECK_INT(PIECE(record), -1);
    CHECK_NEAR(record->phase, 0x4000, 1);
}

TEST(a_spina_a_flies)
{
    start(spina_a_step);
    players[0].pos.y = 100.0F;
    step();
    check_point(&work.pos, 10.4F, 50.2F, 30.0F);
    CHECK_INT(record->angles[SPINA_HOVER], 0x280);
    CHECK_INT(registers, 1);
    CHECK_INT(finds, 2);
    CHECK_INT(work.flags, 0);
    CHECK_INT(draws, 2);
    CHECK_INT(sounds, 0);
    check_point(&record->last_pos, 10.4F, 50.2F, 30.0F);
    /* it hovers 1.6 either way, and never past 20 from home */
    record->angles[SPINA_HOVER] = 0x4000;
    HEIGHT(record) = 69.9F;
    record->motion.accel.x = -0.1F;
    record->motion.speed.z = 2.0F;
    record->motion.accel.z = -1.0F;
    work.ang.y = 0x4000;
    step();
    check_point(&work.pos, 11.4F, 71.6F, 29.7F);
    players[0].pos.y = 0.0F;
    HEIGHT(record) = 30.1F;
    record->motion.accel.x = -1.0F;
    step();
    CHECK_FLOAT(HEIGHT(record), 30.0F);
    CHECK_FLOAT(record->motion.speed.x, 0.1F);
    record->motion.accel.x = 1.0F;
    step();
    CHECK_FLOAT(record->motion.speed.x, 0.4F);
    HEIGHT(record) = 40.0F;
    step();
    CHECK_NEAR(HEIGHT(record), 39.8F, 0.0001F);
    leaving = TRUE;
    step();
    CHECK_INT(registers, 0);
}

TEST(a_spina_a_turns)
{
    start(spina_a_step);
    place(&players[0].pos, 10.0F, 50.0F, -20.0F);
    step();
    CHECK_INT(work.flags, SPINA_SEES);
    CHECK_INT(work.ang.y, 0x180);
    /* past its range, it turns home instead */
    work.pos.x = 111.0F;
    players[0].pos.x = 111.0F;
    work.ang.y = 0;
    step();
    CHECK_INT(work.flags, SPINA_SEES | SPINA_FAR);
    CHECK_INT((Uint16)work.ang.y, 0x10000 - 0x180);
    players[0].pos.x = FAR_OFF;
    work.pos.x = 108.0F;
    step();
    CHECK_INT(work.flags, 0);
}

TEST(the_blades_sound)
{
    void (*kinds[3])(struct task *task) = {spina_a_step, spina_b_step,
                                           spina_c_step};
    int i;

    for (i = 0; i < 3; i++) {
        start(kinds[i]);
        work.submode = SPINA_RESTING;
        players[0].pos = work.pos;
        place(&work.scl, 0.0F, 0.0F, 0.0F);
        players[0].pos.z += 239.0F;
        step();
        CHECK_INT(sounds, 1);
        CHECK_INT(sound_last, SE_BLADE);
        CHECK_INT(sound_id, (int)(size_t)(void *)&work);
        check_point(&sound_at, work.pos.x, work.pos.y, work.pos.z);
        players[0].pos.z += 2.0F;
        step();
        CHECK_INT(sounds, 0);
    }
}

TEST(a_spina_b_swings_by_the_play_time)
{
    start(spina_b_step);
    time_now = (0x4000 - 0x1000) / 2;
    step();
    check_point(&work.pos, 50.0F, 70.0F, 20.0F);
    CHECK_INT(SWING(record), 0x1000 + 20 + 2);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 2);
    time_now = 0;
    step();
    check_point(&work.pos, 10.0F + (40.0F * njSin(0x1000)),
                50.0F + (20.0F * njSin(0x1000)),
                30.0F - (10.0F * njSin(0x1000)));
}

TEST(a_spina_c_swings_by_its_own)
{
    start(spina_c_step);
    SWING(record) = 0x4000;
    step();
    check_point(&work.pos, 50.0F, 70.0F, 20.0F);
    CHECK_INT(SWING(record), 0x4002);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(registers, 1);
}

TEST(a_spina_c_sparks_and_rests)
{
    int i;

    start(spina_c_step);
    CHECK_INT(own_shapes[SPARKS_SHAPE].flags & SHAPE_OFF, SHAPE_OFF);
    for (i = 0; work.submode == SPINA_SPARKING; i++) {
        CHECK(i < 200);
        step();
        CHECK_INT(line_count, 48);
        CHECK_FLOAT(view_radius, 30.0F);
    }
    CHECK_INT(i, 122);
    for (i = 0; work.submode == SPINA_RESTING; i++) {
        CHECK(i < 300);
        step();
        CHECK_INT(line_count, 0);
        CHECK_INT(own_shapes[SPARKS_SHAPE].flags & SHAPE_OFF,
                  work.submode == SPINA_RESTING ? SHAPE_OFF : 0);
    }
    CHECK_INT(i, 181); /* its timer starts at 1 from here on */
    CHECK_INT(own_shapes[SPARKS_SHAPE].flags & SHAPE_OFF, 0);
    for (i = 0; work.submode == SPINA_SPARKING; i++) {
        CHECK(i < 200);
        step();
    }
    CHECK_INT(i, 121);
    CHECK_INT(own_shapes[SPARKS_SHAPE].flags & SHAPE_OFF, SHAPE_OFF);
}

TEST(the_sparks_sound)
{
    start(spina_c_step);
    place(&work.scl, 0.0F, 0.0F, 0.0F);
    players[0].pos = work.pos;
    players[0].pos.x += 119.0F;
    step();
    CHECK_INT(sounds, 2);
    CHECK_INT(sound_last, SE_SPARKS);
    players[0].pos.x += 2.0F;
    step();
    CHECK_INT(sounds, 1);
    in_view = FALSE;
    step();
    CHECK_INT(line_count, 0);
}

static Float turn_of(Float degrees)
{
    return degrees * 65536.0F / 360.0F;
}

TEST(how_the_sparks_fork)
{
    start(spina_c_step);
    /* nine draws make a fork, and the ninth is the first again */
    random_count = 8;
    randoms[0] = UNIT / 4;
    randoms[1] = UNIT / 4;
    randoms[2] = UNIT / 4;
    randoms[3] = (UNIT / 4) * 3;
    randoms[4] = UNIT / 4;
    randoms[5] = UNIT / 4;
    randoms[6] = 0;
    randoms[7] = UNIT - 1;
    random_next = 0;
    step();
    CHECK_INT(line_count, 48);
    CHECK_INT(random_next, 16 * 9);
    random_next = 0;
    line_count = 0;
    spina_draw_sparks(&work);
    CHECK_INT(line_count, 48);
    CHECK_INT(random_next, 16 * 9);
}

TEST(a_forks_places)
{
    int pass;

    for (pass = 0; pass < 2; pass++) {
        start(spina_c_step);
        place(&work.scl, 0.0F, 0.0F, 0.0F);
        random_count = 0;
        step(); /* all random draws 0: straight up, 5 long */
        check_point(&lines[0].from, 10.0F, 55.0F, 30.0F);
        check_point(&lines[0].to, 10.0F, 60.0F, 30.0F);
        random_count = 8;
        randoms[0] = UNIT / 4;
        randoms[1] = UNIT / 4;
        randoms[2] = UNIT / 4;
        randoms[3] = (UNIT / 4) * 3;
        randoms[4] = UNIT / 4;
        randoms[5] = UNIT / 4;
        randoms[6] = 0;
        randoms[7] = UNIT - 1;
        random_next = 0;
        if (pass == 0) {
            step();
        } else {
            line_count = 0;
            spina_draw_sparks(&work);
        }
        /* the ninth draw is a quarter: 2.5 long */
        check_point(&lines[1].from, lines[0].to.x, lines[0].to.y,
                    lines[0].to.z);
        check_point(&lines[2].from, lines[1].to.x, lines[1].to.y,
                    lines[1].to.z);
        CHECK_NEAR(lines[0].to.y - 55.0F, 7.5F * njSin(0x2000), 0.01F);
        CHECK_NEAR(lines[0].to.x, 10.0F, 0.01F);
        CHECK_NEAR(lines[0].to.z - 30.0F, 7.5F * njCos(0x2000), 0.01F);
        CHECK_NEAR(lines[1].to.y - lines[0].to.y,
                   5.0F * njSin((Angle)turn_of(15.0F)), 0.01F);
        CHECK_NEAR(lines[1].to.x - lines[0].to.x,
                   5.0F * njCos((Angle)turn_of(15.0F)) *
                       njCos((Angle)turn_of(110.0F)),
                   0.01F);
        CHECK_NEAR(lines[2].to.y - lines[1].to.y,
                   2.5F * njSin((Angle)turn_of(75.0F)), 0.01F);
        CHECK_NEAR(lines[2].to.z - lines[1].to.z,
                   2.5F * njCos((Angle)turn_of(75.0F)) *
                       njSin((Angle)turn_of(70.0F)),
                   0.01F);
        /* the next fork starts at the body again */
        check_point(&lines[3].from, 10.0F, 55.0F, 30.0F);
    }
}

TEST(a_spina_is_hit)
{
    void (*kinds[3])(struct task *task) = {spina_a_step, spina_b_step,
                                           spina_c_step};
    int i;

    for (i = 0; i < 3; i++) {
        start(kinds[i]);
        step();
        work.timer = 9;
        hit_by(COLLISION_PLAYER);
        step();
        CHECK_INT(work.mode, SPINA_EXPLODE);
        CHECK_INT(record->last_mode, SPINA_FLY);
        CHECK_FLOAT(record->unk_84, 0.5F);
        check_point(&record->home, work.pos.x, work.pos.y, work.pos.z);
        /* only the first kind still registers */
        CHECK_INT(registers, i == 0 ? 1 : 0);
        CHECK_INT(TASK_TIMER(&work), i == 2 ? 1 : 0);
        CHECK_INT(kills, 0);
        step();
        CHECK_INT(explosions, 1);
        check_point(&explosion_at, work.pos.x, work.pos.y + 5.0F, work.pos.z);
        CHECK_FLOAT(explosion_scale, 1.4F);
        CHECK_INT(made, 8);
        CHECK_INT(work.mode, SPINA_GONE);
        CHECK_INT(piece_taken, 10);
        CHECK_INT(animals, 1);
        CHECK_INT(animal_kind, 5);
        check_point(&animal_at, work.pos.x, work.pos.y, work.pos.z);
        CHECK_INT(kills, 1);
        CHECK_INT(registers, 0);
        /* gone, it goes again without the blast */
        step();
        CHECK_INT(explosions, 1);
        CHECK_INT(takes, 2);
    }
}

TEST(a_spina_springs)
{
    void (*kinds[3])(struct task *task) = {spina_a_step, spina_b_step,
                                           spina_c_step};
    int i, steps;

    for (i = 0; i < 3; i++) {
        start(kinds[i]);
        work.mode = SPINA_SPRING;
        work.timer = 0;
        record->motion.speed.x = 0.0F;
        place(&work.pos, 0.0F, 40.0F, 40.0F);
        step();
        check_point(&record->motion.speed, 0.6F, 1.0F, -0.6F);
        check_point(&work.pos, 0.6F, 41.0F, 39.4F);
        CHECK_INT(draws, 2);
        CHECK_INT(registers, i == 0 ? 1 : 0);
        for (steps = 1; work.mode == SPINA_SPRING; steps++) {
            CHECK(steps < 60);
            step();
        }
        /* SPINA C's timer counts twice a step */
        CHECK_INT(steps, i == 2 ? 14 : 27);
    }
}

TEST(leaving_ends_the_step)
{
    start(spina_b_step);
    leaving = TRUE;
    step();
    CHECK_INT(registers, 0);
    start(spina_c_step);
    leaving = TRUE;
    step();
    CHECK_INT(registers, 0);
    CHECK_INT(TASK_TIMER(&work), 1);
}

TEST(how_a_spina_draws)
{
    Angle eight = (Angle)turn_of(8.0F);

    start(spina_a_step);
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    record->angles[SPINA_TILT_Z] = 0x4000 - 0x340;
    record->angles[SPINA_TILT_X] = -0x240;
    record->angles[SPINA_BOB] = 0x4000 - 0x300;
    record->phase = 0;
    draws = 0;
    spina_draw_spinning(&work, record);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &spina_body_model);
    CHECK_PTR(drawn[1].what, &spina_blade_model);
    CHECK_PTR(drawn[0].texlist, &supi_supi_texlist);
    CHECK_FLOAT(view_radius, 20.0F);
    CHECK_INT(record->angles[SPINA_TILT_Z], 0x4000);
    CHECK_INT(record->angles[SPINA_TILT_X], 0);
    CHECK_INT(record->angles[SPINA_BOB], 0x4000);
    CHECK_INT(record->phase, 0x3000);
    /* x of the model is -z of the world */
    check_point(&drawn[0].at, 100.0F, 207.0F - (5.0F * njCos(eight)),
                300.0F - (5.0F * njSin(eight)));
    check_point(&drawn[0].z, 1.5F, 0.0F, 0.0F);
    check_point(&drawn[1].at, 100.0F, 207.0F + (2.5F * njCos(eight)),
                300.0F + (2.5F * njSin(eight)));
    check_point(&drawn[1].z, 1.5F * njCos(eight),
                -1.5F * njSin(eight) * njCos(eight),
                -1.5F * njSin(eight) * njSin(eight));
    CHECK_INT(_stack_size_, DEPTH);
    in_view = FALSE;
    spina_draw_spinning(&work, record);
    CHECK_INT(draws, 2);
    CHECK_INT(record->phase, 0x3000);
}

TEST(a_spinas_other_tilt)
{
    Angle eight = (Angle)turn_of(8.0F);

    start(spina_a_step);
    record->angles[SPINA_TILT_X] = 0x4000 - 0x240;
    record->angles[SPINA_TILT_Z] = -0x340;
    record->angles[SPINA_BOB] = -0x300;
    record->phase = 0x4000;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    draws = 0;
    spina_draw_spinning(&work, record);
    check_point(&drawn[0].at, -5.0F * njSin(eight),
                5.0F - (5.0F * njCos(eight)), 0.0F);
    check_point(&drawn[1].x, -1.5F * njCos(2 * eight), 1.5F * njSin(2 * eight),
                0.0F);
}

/* the callback draws the same, and advances nothing */
TEST(a_spinas_callback)
{
    struct drawn stepped[2];

    start(spina_a_step);
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    record->angles[SPINA_TILT_Z] = 0x1000;
    record->angles[SPINA_TILT_X] = 0x2000;
    record->angles[SPINA_BOB] = 0x3000;
    record->phase = 0x5000;
    work.ang.y = 0x1234;
    draws = 0;
    spina_draw_spinning(&work, record);
    memcpy(stepped, drawn, sizeof stepped);
    draws = 0;
    record->phase = 0x5000;
    self.draw(&self);
    CHECK_INT(draws, 2);
    CHECK_INT(memcmp(stepped, drawn, sizeof stepped), 0);
    CHECK_INT(record->phase, 0x5000);
    CHECK_INT(record->angles[SPINA_BOB], 0x3300);
    CHECK_INT(_stack_size_, DEPTH);
    /* the second picture stands half a turn on, its blade half a turn back */
    draws = 0;
    frame_redrawing = TRUE;
    self.draw(&self);
    frame_redrawing = FALSE;
    CHECK_INT(record->phase, 0x5000);
    CHECK_INT(record->angles[SPINA_TILT_Z], 0x1340);
    CHECK_INT(record->angles[SPINA_TILT_X], 0x2240);
    CHECK_INT(record->angles[SPINA_BOB], 0x3300);
    memcpy(stepped, drawn, sizeof stepped);
    record->phase -= 0x1800;
    record->angles[SPINA_TILT_Z] += 0x1a0;
    record->angles[SPINA_TILT_X] += 0x120;
    record->angles[SPINA_BOB] += 0x180;
    draws = 0;
    self.draw(&self);
    CHECK_INT(memcmp(stepped, drawn, sizeof stepped), 0);
}

TEST(the_second_pictures_sparks)
{
    start(spina_c_step);
    self.draw(&self);
    CHECK_INT(line_count, 0);
    frame_redrawing = TRUE;
    self.draw(&self);
    CHECK_INT(line_count, 48);
    line_count = 0;
    work.submode = SPINA_RESTING;
    self.draw(&self);
    work.submode = SPINA_SPARKING;
    work.mode = SPINA_SPRING;
    self.draw(&self);
    work.mode = SPINA_FLY;
    in_view = FALSE;
    self.draw(&self);
    in_view = TRUE;
    self.step = spina_b_step;
    self.draw(&self);
    CHECK_INT(line_count, 0);
    frame_redrawing = FALSE;
}

TEST(a_spina_keeps_low)
{
    start(spina_a_step);
    floor_y = 10.0F;
    work.pos.y = 14.0F;
    spina_keep_low(&work);
    CHECK_FLOAT(work.pos.y, 13.0F);
    CHECK_FLOAT(shadow_scale, 1.2F);
    work.pos.y = 12.0F;
    spina_keep_low(&work);
    CHECK_FLOAT(work.pos.y, 12.0F);
}

/* its name blinks above its notes */
static void check_name(int limit, int column, const char *on, const char *off)
{
    placing = TRUE;
    prints = 0;
    work.tick = (Uint8)limit;
    step();
    check_print(0, column, 8, off);
    prints = 0;
    step();
    check_print(0, column, 8, on);
}

TEST(a_spina_a_in_the_editor)
{
    static const char *const notes[6] = {
        "->              ", "->  OBJECT ANG  ", "->  EMERALD     ",
        "->  SEARCH RANGE", "->              ", "->              "};

    start(spina_a_step);
    edit_mode = 1;
    work.ang.y = 0x4000;
    step();
    CHECK_INT(prints, 0);
    CHECK_INT(draws, 2);
    CHECK_INT(registers, 0);
    CHECK_PTR(drawn[0].what, &spina_object);
    check_point(&drawn[0].at, 10.0F, 50.0F, 30.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.0F);
    CHECK_PTR(drawn[1].what, &marker_cylinder_object);
    check_point(&drawn[1].x, 11.0F, 0.0F, 0.0F);
    check_point(&drawn[1].y, 0.0F, 0.02F, 0.0F);
    check_point(&drawn[1].z, 0.0F, 0.0F, 11.0F);
    CHECK_FLOAT(drawn[1].material[0], 0.2F);
    CHECK_FLOAT(drawn[1].material[2], 1.0F);
    placing = TRUE;
    step();
    CHECK_INT(prints, 7);
    check_notes(1, notes);
    CHECK_INT(work.tick, 1);
    work.tick = 50;
    step();
    CHECK_INT(work.tick, 51);
    work.tick = 51;
    step();
    CHECK_INT(work.tick, 0);
    CHECK_INT(_stack_size_, DEPTH);
    check_name(25, 12, "<< SPINNA A >>", "<<          >>");
}

static void editors(void (*kind)(struct task *task), int blink)
{
    static const char *const notes[6] = {"-> PHASE       ", "-> OBJECT ANG  ",
                                         "-> SPEED&EME   ", "-> X WIDTH     ",
                                         "-> Y WIDTH     ", "-> Z WIDTH     "};

    start(kind);
    edit_mode = 1;
    work.timer = 0;
    time_now = (0x4000 - 0x1000) / 2;
    step();
    CHECK_INT(prints, 0);
    CHECK_INT(draws, 2);
    /* where its phase puts it, then where the time does */
    check_point(&drawn[0].at, 10.0F + (40.0F * njSin(0x1000)),
                50.0F + (20.0F * njSin(0x1000)),
                30.0F - (10.0F * njSin(0x1000)));
    check_point(&drawn[1].at, 50.0F, 70.0F, 20.0F);
    CHECK_INT(line_count, 1);
    check_point(&lines[0].from, -30.0F, 30.0F, 40.0F);
    check_point(&lines[0].to, 50.0F, 70.0F, 20.0F);
    step();
    step();
    CHECK_INT(draws, 2);
    step(); /* the second blinks, one step in four */
    CHECK_INT(draws, 1);
    CHECK_INT(TASK_TIMER(&work), 0);
    step();
    CHECK_INT(draws, 2);
    placing = TRUE;
    step();
    CHECK_INT(prints, 7);
    check_notes(1, notes);
    work.tick = (Uint8)(blink + 1);
    step();
    CHECK_INT(work.tick, 0);
    work.tick = (Uint8)blink;
    step();
    CHECK_INT(work.tick, blink + 1);
}

TEST(the_others_in_the_editor)
{
    editors(spina_b_step, 50);
    check_name(25, 4, "< SPINNA B (BIRIBIRI NASHI) >",
               "<                           >");
    editors(spina_c_step, 8);
    check_name(4, 4, "< SPINNA C (BIRIBIRI ARI) >",
               "<                        >");
}

TEST(just_at_its_range_a_spina_is_home)
{
    start(spina_a_step);
    work.pos.x = 110.0F; /* 60 and its scl.x from home */
    spina_mark_far(&work, record);
    CHECK_INT(work.flags, 0);
}

TEST(a_spina_a_follows_the_height)
{
    start(spina_a_step);
    players[0].pos.y = 47.0F; /* 6 on is over it */
    step();
    CHECK_NEAR(HEIGHT(record), 50.2F, 0.0001F);
    start(spina_a_step);
    players[0].pos.y = 44.0F;
    record->motion.speed.z = 1.0F;
    step();
    CHECK_NEAR(HEIGHT(record), 49.8F, 0.0001F);
    CHECK_NEAR(work.pos.z, 31.0F, 0.0001F);
}

/* just at the range of each sound, it is quiet */
TEST(just_at_the_sounds_ranges)
{
    void (*kinds[3])(struct task *task) = {spina_a_step, spina_b_step,
                                           spina_c_step};
    int i, pass;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 at = {10.0F, 50.0F, 30.0F};

        /* it lands where it did as the player stood by there */
        for (pass = 0; pass < 4; pass++) {
            start(kinds[i % 3]);
            place(&work.scl, 0.0F, 0.0F, 0.0F);
            players[0].pos = at;
            players[0].pos.z += i == 3 ? 0.0F : 240.0F;
            if (i == 3) {
                break;
            }
            work.submode = SPINA_RESTING;
            step();
            if (pass == 3) {
                CHECK_FLOAT(enemy_player_distance2(&work, 0), 57600.0F);
                CHECK_INT(sounds, 0);
            }
            at = work.pos;
        }
    }
    start(spina_c_step);
    place(&work.scl, 0.0F, 0.0F, 0.0F);
    players[0].pos = work.pos;
    players[0].pos.z += 120.0F;
    step();
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_BLADE);
}

/* the way of a length, a pitch and a yaw in degrees, from a place */
static void check_way(int line, Float length, Float pitch, Float yaw)
{
    Angle up = (Angle)turn_of(pitch), round = (Angle)turn_of(yaw);

    CHECK_NEAR(lines[line].to.x - lines[line].from.x,
               length * njCos(up) * njCos(round), 0.01F);
    CHECK_NEAR(lines[line].to.y - lines[line].from.y, length * njSin(up),
               0.01F);
    CHECK_NEAR(lines[line].to.z - lines[line].from.z,
               length * njCos(up) * njSin(round), 0.01F);
}

TEST(a_forks_every_way)
{
    static const int eighths[8] = {3, 1, 2, 1, 2, 4, 6, 7};
    int pass, i;

    for (pass = 0; pass < 2; pass++) {
        start(spina_c_step);
        for (i = 0; i < 8; i++) {
            randoms[i] = UNIT / 8 * eighths[i];
        }
        random_count = 8;
        random_next = line_count = 0;
        if (pass == 0) {
            step();
        } else {
            spina_draw_sparks(&work);
        }
        check_way(0, 7.5F, 22.5F, 45.0F);
        check_way(1, 6.0F, 67.5F, 65.0F);
        check_way(2, 2.75F, 37.5F, 35.0F);
    }
}

TEST(a_spring_pulls_from_where_it_is)
{
    start(spina_a_step);
    work.mode = SPINA_SPRING;
    place(&record->motion.speed, 0.0F, 0.0F, 0.0F);
    place(&work.pos, 5.0F, 40.0F, 40.0F);
    step();
    check_point(&record->motion.speed, 0.3F, 1.0F, -0.6F);
}
