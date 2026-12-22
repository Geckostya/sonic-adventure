/* src/enemy/sai.c: the rhino on treads that revs and charges */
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
#include "enemy/sai.c"
#undef rand

#define SOUND_RULES {SE_REV, 1, 1, 0}, {SE_CHARGE, 1, 1, 0}
#include "src/enemy/enemies.h"

#include "system/port.h"

static int blends[4];
static int rewound, untimed;

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR || target == NJD_DESTINATION_COLOR) {
        blends[target == NJD_SOURCE_COLOR ? 0 : 1] = mode;
    }
}

Float njFraction(Float n)
{
    return n - floorf(n);
}

int meshset_count_points(NJS_MESHSET *meshset)
{
    return meshset->nbMesh * 4;
}

int present_rewound(const struct task *of)
{
    CHECK_PTR(of, &self);
    return rewound;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : 0x100;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(updates, 2);
    return sound_note(se, id, priority, volume);
}

static NJS_MESHSET meshset_plus, meshset_minus;
static NJS_MOTION drive_motion;
static NJS_OBJECT drive_object;

/* the models and keys, which the disc has. each tread has 2 meshes, so
 * its copy holds 8 uvs */
static void data_setup(void)
{
    int i;

    memset(&meshset_plus, 0, sizeof meshset_plus);
    memset(&meshset_minus, 0, sizeof meshset_minus);
    meshset_plus.nbMesh = meshset_minus.nbMesh = 2;
    meshset_plus.vertuv = sai_tread_plus_z_uvs;
    meshset_minus.vertuv = sai_tread_minus_z_uvs;
    sai_tread_plus_z_model->meshsets = &meshset_plus;
    sai_tread_minus_z_model->meshsets = &meshset_minus;
    for (i = 0; i < 9; i++) {
        sai_tread_plus_z_uvs[i].tex.v = (Sint16)(100 + i);
        sai_tread_minus_z_uvs[i].tex.v = (Sint16)(200 + i);
    }
    drive_motion.nbFrame = 16;
    sai_drive_action->motion = &drive_motion;
    sai_drive_action->object = &drive_object;
    for (i = 0; i < REV_KEYS; i++) {
        sai_rev_pos_keys[i].key[2] = (Float)i;
        sai_rev_ang_keys[i].key[1] = i * 0x100;
    }
}

/* a sai past its first step, driving level from the origin */
static void start(void)
{
    world_setup();
    data_setup();
    rewound = untimed = 0;
    sai_step(&self);
}

static void step(void)
{
    draws = registers = sounds = dusts = 0;
    sai_step(&self);
}

TEST(a_sai_starts)
{
    int i;

    world_setup();
    data_setup();
    random_count = 1;
    randoms[0] = UNIT / 4;
    floor_y = 7.0F;
    place(&work.pos, 1.0F, 9.0F, 3.0F);
    work.ang.x = work.ang.z = 5;
    work.ang.y = 6;
    sai_step(&self);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 2);
    CHECK_INT(work.mode, SAI_DRIVE);
    CHECK_PTR(self.draw, sai_draw);
    CHECK_FLOAT(record->frame, 4.0F);
    CHECK_FLOAT(record->sight_distance, 10000.0F);
    CHECK_FLOAT(record->near_distance, 225.0F);
    CHECK_FLOAT(record->friction, 1.0F);
    CHECK_FLOAT(record->floor_bounce, 0.2F);
    CHECK_FLOAT(record->radius, 15.0F);
    CHECK_FLOAT(record->top, 6.0F);
    CHECK_FLOAT(record->bottom, -8.0F);
    check_point(&record->probe_offset, 0.0F, 8.0F, 0.0F);
    check_point(&record->home, 1.0F, 9.0F, 3.0F);
    check_point(&record->last_pos, 1.0F, 9.0F, 3.0F);
    CHECK((record->flags & (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW | ENEMY_TILT)) ==
          (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW | ENEMY_TILT));
    check_point(&work.pos, 1.0F, 7.0F, 3.0F);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.y, 6);
    CHECK_INT(work.ang.z, 0);
    check_point(&work.scl, 1.0F, 1.0F, 0.0F);
    for (i = 0; i < 8; i++) {
        CHECK_INT(VARS(&work)->tread_plus_z_uvs[i].tex.v, 100 + i);
        CHECK_INT(VARS(&work)->tread_minus_z_uvs[i].tex.v, 200 + i);
    }
    CHECK_INT(registers, 0);
}

TEST(no_room_for_the_treads)
{
    world_setup();
    data_setup();
    /* the record comes, then the copies don't */
    record = enemy_alloc_record(&self, &work);
    VARS(&work)->tread_plus_z_uvs = NULL;
    VARS(&work)->tread_minus_z_uvs = NULL;
    sai_end(&self, &work, record);
    CHECK_INT(frees, 0);
}

TEST(a_sai_drives)
{
    start();
    work.ang.y = 0x4000;
    step();
    CHECK_FLOAT(SPEED(record), 0.02F);
    check_point(&work.pos, 0.0F, -0.4F, -0.02F);
    CHECK_INT(work.mode, SAI_DRIVE);
    CHECK_INT(JET_ALPHA(record), JET_ALPHA_MIN);
    CHECK_INT(work.tick, 1);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(registers, 1);
    CHECK_INT(sounds, 0);
    check_point(&record->last_pos, work.pos.x, work.pos.y, work.pos.z);
    SPEED(record) = 2.0F;
    step();
    CHECK_NEAR(SPEED(record), 0.5F, 0.0001F);
    CHECK_INT(own_shapes[0].push, PUSH_ALL);
}

TEST(a_sai_meets_an_object)
{
    start();
    random_count = 2;
    randoms[0] = UNIT / 4;
    randoms[1] = (UNIT / 4) * 3;
    place(&record->last_pos, 1.0F, 2.0F, 3.0F);
    place(&work.pos, 5.0F, 6.0F, 7.0F);
    TASK_TIMER(&work) = 40;
    record->turn_speed = 9;
    collision.flags = COLLISION_HIT;
    touching.kind = COLLISION_OBJECT;
    collision.hit = &touching;
    SPEED(record) = 0.3F;
    sai_drive(&work, record);
    CHECK_INT(work.mode, SAI_TURN);
    CHECK_INT(record->turn_speed, 0);
    CHECK_INT(TASK_TIMER(&work), 0);
    check_point(&work.pos, 1.0F, 6.0F, 3.0F);
    /* toward -x and +z, the angle from +z */
    CHECK_NEAR((Sint16)record->aim_y, -0x2000, 40);
    work.mode = SAI_DRIVE;
    step();
    CHECK_INT(own_shapes[0].push, PUSH_ALL | PUSH_FIRM(PUSH_ALL));
    work.mode = SAI_DRIVE;
    touching.kind = COLLISION_PLAYER;
    sai_drive(&work, record);
    CHECK_INT(work.mode, SAI_DRIVE);
    touching.kind = COLLISION_OBJECT;
    collision.flags = ~COLLISION_HIT;
    sai_drive(&work, record);
    CHECK_INT(work.mode, SAI_DRIVE);
}

TEST(a_sai_turns)
{
    int i;

    start();
    work.mode = SAI_TURN;
    SPEED(record) = 1.0F;
    PUSH(record) = 0.0F;
    record->aim_y = 0x4000;
    step();
    CHECK_INT(work.ang.y, 0xf0);
    CHECK_FLOAT(SPEED(record), 0.0F);
    CHECK_INT(record->turn_speed, 0xf0);
    CHECK_INT(work.mode, SAI_TURN);
    for (i = 1; work.mode == SAI_TURN; i++) {
        CHECK(i < 100);
        step();
    }
    CHECK_INT(work.ang.y, i * 0xf0);
    work.mode = SAI_TURN;
    work.ang.y = 0;
    record->aim_y = 0xf0 + 0x800; /* 0x800 itself isn't near enough */
    sai_turn(&work, record);
    CHECK_INT(work.mode, SAI_TURN);
    CHECK_INT(i, 60); /* less than 0x800 short of it */
    /* @bug: a turn the other way ends at once */
    work.mode = SAI_TURN;
    TASK_TIMER(&work) = 9;
    work.ang.y = 0;
    record->aim_y = -0x4000;
    sai_turn(&work, record);
    CHECK_INT(work.ang.y, -0xf0);
    CHECK_INT(work.mode, SAI_DRIVE);
    CHECK_INT(TASK_TIMER(&work), 0);
}

TEST(a_sai_looks)
{
    int mode;

    for (mode = SAI_DRIVE; mode <= SAI_TURN; mode++) {
        start();
        work.mode = (Sint8)mode;
        TASK_TIMER(&work) = 30;
        record->aim_y = 0x4000;
        players[0].pos.x = 90.0F;
        on_screen_at.x = 320.0F;
        on_screen_at.y = 200.0F;
        step();
        CHECK_INT(work.mode, SAI_REV);
        CHECK_INT(TASK_TIMER(&work), 31); /* which it doesn't reset */
        check_point(&record->target, 90.0F, 0.0F, 0.0F);
    }
    /* off the screen, it charges to one side */
    start();
    random_count = 1;
    randoms[0] = UNIT / 4;
    players[0].pos.x = 90.0F;
    sai_look(&work, record, &players[0]);
    CHECK_INT(work.mode, SAI_REV);
    check_point(&record->target, 110.0F, 0.0F, -40.0F);
    /* too far, or, @bug, 10000 up */
    start();
    players[0].pos.x = 101.0F;
    sai_look(&work, record, &players[0]);
    CHECK_INT(work.mode, SAI_DRIVE);
    players[0].pos.x = 90.0F;
    players[1].pos.y = 10000.0F;
    sai_look(&work, record, &players[1]);
    CHECK_INT(work.mode, SAI_DRIVE);
    players[1].pos.y = -9999.0F;
    sai_look(&work, record, &players[1]);
    CHECK_INT(work.mode, SAI_REV);
    work.mode = SAI_DRIVE;
    work.pos.y = players[0].pos.y = 6000.0F;
    players[1].pos.y = -6000.0F;
    sai_look(&work, record, &players[1]);
    CHECK_INT(work.mode, SAI_DRIVE);
}

TEST(a_sai_revs)
{
    start();
    work.mode = SAI_REV;
    place(&players[0].pos, 0.0F, 0.0F, -100.0F); /* a quarter turn */
    SPEED(record) = 0.7F;
    record->turn_speed = 9;
    JET_ALPHA(record) = 100;
    TASK_TIMER(&work) = 100;
    step();
    CHECK_NEAR(SPEED(record), 0.2F, 0.0001F);
    CHECK_INT(record->turn_speed, 0);
    CHECK_INT(work.ang.y, 0x300);
    CHECK_NEAR(record->aim_y, 0x4000, 1);
    CHECK_INT(JET_ALPHA(record), 92);
    CHECK_INT(dusts, 0);
    CHECK_INT(work.mode, SAI_REV);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_REV);
    CHECK_INT(sound_id, (int)(size_t)(void *)&self);
    CHECK_INT(registers, 1);
    step();
    CHECK_INT(dusts, 2);
    CHECK_FLOAT(SPEED(record), 0.0F);
    CHECK_INT(work.mode, SAI_CHARGE);
    CHECK_INT(TASK_TIMER(&work), 1);
}

TEST(how_a_revving_sai_shakes)
{
    start();
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    sai_rev_ang_keys[4].key[1] = 0;
    sai_rev_ang_keys[5].key[1] = 0x100;
    record->frame = 4.25F;
    work.ang.y = 0x4000 - 0x3f;
    sai_rev_shake(&work, record);
    CHECK_FLOAT(JET_SWAY(record), 4.25F);
    CHECK_INT(record->phase, 0x3f); /* a hair short of 0x40 */
    CHECK_INT(dusts, 2);
    check_point(&dust[0].pos, 6.0F, 21.0F, 34.0F);
    check_point(&dust[1].pos, 14.0F, 21.0F, 34.0F);
    check_point(&dust[0].speed, 0.0F, 0.0F, 3.0F);
    check_point(&dust[1].speed, 0.0F, 0.0F, 3.0F);
    CHECK_FLOAT(dust[0].scale, 0.7F);
    CHECK_FLOAT(dust[1].scale, 0.7F);
    CHECK_INT(_stack_size_, DEPTH);
    /* the last key leads round to the first */
    record->frame = 15.5F;
    sai_rev_shake(&work, record);
    CHECK_FLOAT(JET_SWAY(record), 7.5F);
    CHECK_NEAR(record->phase, 0x780, 1);
    /* and 16 is the first, repaired in the port */
    record->frame = 16.0F;
    sai_rev_shake(&work, record);
    CHECK_FLOAT(JET_SWAY(record), 0.0F);
    CHECK_INT(record->phase, 0);
    /* on a slope */
    dusts = 0;
    work.ang.y = 0;
    work.ang.x = 0x4000;
    sai_rev_shake(&work, record);
    check_point(&dust[0].pos, 6.0F, 24.0F, 31.0F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    sai_rev_shake(&work, record);
    check_point(&dust[2].pos, 9.0F, 16.0F, 26.0F);
}

TEST(a_sai_charges)
{
    start();
    work.mode = SAI_CHARGE;
    place(&record->target, 0.0F, 0.0F, -100.0F);
    players[0].pos.x = 100.0F;
    JET_ALPHA(record) = 50;
    step();
    CHECK_INT(work.ang.y, 0x40);
    CHECK_INT(record->turn_speed, 0x40);
    CHECK_FLOAT(SPEED(record), 0.1F);
    CHECK_INT(JET_ALPHA(record), 52);
    CHECK_INT(dusts, 0);
    CHECK_INT(sound_last, SE_CHARGE);
    CHECK_INT(sounds, 1);
    CHECK_INT(work.mode, SAI_CHARGE);
    step();
    CHECK_INT(dusts, 2);
    SPEED(record) = 3.35F;
    step();
    CHECK_FLOAT(SPEED(record), 3.4F);
    TASK_TIMER(&work) = 180;
    step();
    CHECK_INT(work.mode, SAI_CHARGE);
    step();
    CHECK_INT(work.mode, SAI_BRAKE);
    CHECK_INT(TASK_TIMER(&work), 1);
    /* it stops once the player is behind */
    work.mode = SAI_CHARGE;
    players[0].pos.x = -100.0F;
    step();
    CHECK_INT(work.mode, SAI_BRAKE);
    work.mode = SAI_CHARGE;
    work.ang.y = 0x4000;
    record->target.z = -10000.0F;
    place(&players[0].pos, work.pos.x, 0.0F, work.pos.z - 10.0F);
    step();
    CHECK_INT(work.mode, SAI_CHARGE);
}

/* @bug: the clamp never runs, and the alpha wraps */
TEST(the_jets_alpha)
{
    start();
    JET_ALPHA(record) = 126;
    sai_flare_jet(&work, record);
    CHECK_INT(JET_ALPHA(record), -128);
    JET_ALPHA(record) = 43;
    sai_dim_jet(&work, record);
    CHECK_INT(JET_ALPHA(record), 35);
    JET_ALPHA(record) = 42;
    sai_dim_jet(&work, record);
    CHECK_INT(JET_ALPHA(record), 35);
}

TEST(a_sai_brakes)
{
    start();
    work.mode = SAI_BRAKE;
    SPEED(record) = 0.6F;
    TASK_TIMER(&work) = 1;
    step();
    CHECK_NEAR(SPEED(record), 0.45F, 0.0001F);
    CHECK_INT(work.mode, SAI_BRAKE);
    CHECK_INT(dusts, 2);
    check_point(&dust[0].pos, -1.0F, 0.0F, -4.0F);
    check_point(&dust[1].pos, -1.0F, 0.0F, 4.0F);
    check_point(&dust[0].speed, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(dust[0].scale, 0.7F);
    CHECK_FLOAT(dust[1].scale, 0.7F);
    step();
    CHECK_INT(dusts, 0);
    CHECK_INT(work.mode, SAI_REV);
    CHECK_FLOAT(SPEED(record), 0.0F);
    CHECK_FLOAT(PUSH(record), 0.0F);
}

TEST(the_dust_turns_with_it)
{
    start();
    TASK_TIMER(&work) = 1;
    work.ang.y = 0x4000;
    sai_trail_dust(&work);
    check_point(&dust[0].pos, -4.0F, 0.0F, 1.0F);
    work.ang.y = 0;
    work.ang.x = 0x4000;
    sai_trail_dust(&work);
    check_point(&dust[2].pos, -1.0F, 4.0F, 0.0F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    sai_trail_dust(&work);
    check_point(&dust[4].pos, 0.0F, -1.0F, -4.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_the_treads_roll)
{
    int i;

    start();
    SPEED(record) = 2.0F;
    record->turn_speed = 0xf0;
    sai_roll_treads(&work, record);
    for (i = 0; i < 8; i++) {
        CHECK_INT(VARS(&work)->tread_plus_z_uvs[i].tex.v, 100 + i + 46);
        CHECK_INT(VARS(&work)->tread_minus_z_uvs[i].tex.v, 200 + i + 33);
    }
    CHECK_PTR(meshset_plus.vertuv, VARS(&work)->tread_plus_z_uvs);
    CHECK_PTR(meshset_minus.vertuv, VARS(&work)->tread_minus_z_uvs);
    CHECK_INT(sai_tread_plus_z_uvs[0].tex.v, 100);
}

TEST(how_a_sai_moves)
{
    start();
    work.ang.y = 0x2000;
    SPEED(record) = 1.0F;
    PUSH(record) = 1.0F;
    CLIMB(record) = 10.0F;
    sai_move(&work, record);
    check_point(&work.pos, 1.41421F, 9.5F, -1.41421F);
    CHECK_FLOAT(CLIMB(record), 9.5F);
    PUSH(record) = -9.0F;
    sai_move(&work, record);
    CHECK_FLOAT(SPEED(record), 0.0F);
}

TEST(how_its_scale_springs)
{
    start();
    work.scl.y = 1.5F;
    SPRING_SPEED(&work) = 0.5F;
    sai_spring_scale(&work);
    CHECK_NEAR(SPRING_SPEED(&work), 0.28F, 0.0001F);
    CHECK_NEAR(work.scl.y, 1.78F, 0.0001F);
    CHECK_NEAR(work.scl.x, 0.22F, 0.0001F);
}

/* the jet, then the body */
TEST(how_a_sai_is_animated)
{
    start();
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    work.ang.y = 0x4000;
    work.tick = 5;
    JET_ALPHA(record) = 51;
    JET_SWAY(record) = 9.0F;
    record->phase = 0x1000;
    record->frame = 3.0F;
    meshset_plus.vertuv = meshset_minus.vertuv = NULL;
    draws = 0;
    sai_animate(&work, record);
    CHECK_INT(draws, 2);
    CHECK_FLOAT(JET_SWAY(record), 0.0F); /* it sways only as it revs */
    CHECK_INT(record->phase, 0);
    CHECK_PTR(drawn[0].what, &sai_jet_object);
    CHECK_PTR(drawn[0].texlist, &e_sai_texlist);
    check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.0F);
    CHECK_NEAR(drawn[0].material[0], 0.2F, 0.0001F);
    CHECK_FLOAT(drawn[0].material[1], 1.0F);
    CHECK_INT(blends[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(sai_jet_materials->attr_texId, 2);
    CHECK_INT(sai_jet_materials->diffuse.argb.a, 54);
    CHECK_PTR(drawn[1].what, sai_drive_action);
    CHECK_FLOAT(drawn[1].frame, 3.0F);
    CHECK_FLOAT(record->frame, 3.5F);
    CHECK_FLOAT(view_radius, 10.0F);
    CHECK_PTR(meshset_plus.vertuv, sai_tread_plus_z_uvs);
    CHECK_PTR(meshset_minus.vertuv, sai_tread_minus_z_uvs);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_a_revving_sai_is_animated)
{
    start();
    work.mode = SAI_REV;
    work.ang.y = 0x3000;
    record->phase = 0x1000;
    JET_SWAY(record) = 9.0F;
    record->frame = 15.5F;
    work.scl.y = 1.5F;
    draws = 0;
    sai_animate(&work, record);
    check_point(&drawn[0].at, 9.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &sai_rev_action);
    check_point(&drawn[1].at, 0.0F, 0.0F, 0.0F);
    check_point(&drawn[1].y, 0.0F, 1.34F, 0.0F);
    check_point(&drawn[1].x, 0.66F * njCos(0x3000), 0.0F,
                -0.66F * njSin(0x3000));
    CHECK_FLOAT(record->frame, 0.25F);
    record->frame = 15.25F; /* 16 itself stays */
    sai_animate(&work, record);
    CHECK_FLOAT(record->frame, 16.0F);
}

TEST(a_tilted_sai)
{
    start();
    work.ang.x = 0x4000;
    draws = 0;
    sai_animate(&work, record);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.0F);
    check_point(&drawn[1].y, 0.0F, 0.0F, 1.0F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    sai_animate(&work, record);
    check_point(&drawn[2].x, 0.0F, 1.0F, 0.0F);
    check_point(&drawn[3].x, 0.0F, 1.0F, 0.0F);
}

TEST(a_sai_out_of_view)
{
    start();
    in_view = FALSE;
    record->frame = 3.0F;
    draws = 0;
    sai_animate(&work, record);
#ifdef SA_US
    CHECK_INT(draws, 0);
#else
    CHECK_INT(draws, 1); /* the jet */
#endif
    CHECK_FLOAT(record->frame, 3.0F);
    CHECK_INT(untimed, 0);
    /* the frame's second step draws the body half a step back */
    frame_step = 1;
    frame_later_draws = TRUE;
    draws = 0;
    sai_animate(&work, record);
    CHECK_INT(untimed, 0x101);
    CHECK_PTR(drawn[draws - 1].what, sai_drive_action);
    CHECK_FLOAT(drawn[draws - 1].frame, 2.75F);
    CHECK_FLOAT(record->frame, 3.0F);
    work.mode = SAI_REV;
    record->frame = 0.25F;
    draws = 0;
    sai_animate(&work, record);
    CHECK_PTR(drawn[draws - 1].what, &sai_rev_action);
    CHECK_FLOAT(drawn[draws - 1].frame, 15.875F);
    in_view_any = FALSE;
    draws = 0;
    untimed = 0;
    sai_animate(&work, record);
    CHECK_INT(untimed, 0x101);
#ifdef SA_US
    CHECK_INT(draws, 0);
#else
    CHECK_INT(draws, 1);
#endif
    in_view_any = TRUE;
    frame_later_draws = FALSE;
    untimed = 0;
    sai_animate(&work, record);
    CHECK_INT(untimed, 0);
    frame_step = 0;
}

TEST(the_second_steps_body)
{
    start();
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    place(&work.scl, 2.0F, 3.0F, 0.0F);
    work.ang.y = 0x4000;
    draws = 0;
    sai_draw_body(&work, record);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].texlist, &e_sai_texlist);
    check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -2.0F);
    check_point(&drawn[0].y, 0.0F, 3.0F, 0.0F);
    check_point(&drawn[0].z, 2.0F, 0.0F, 0.0F);
    work.ang.y = 0;
    work.ang.x = 0x4000;
    sai_draw_body(&work, record);
    check_point(&drawn[1].y, 0.0F, 0.0F, 3.0F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    sai_draw_body(&work, record);
    check_point(&drawn[2].x, 0.0F, 2.0F, 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_sais_callback)
{
    int last;

    start();
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    place(&work.scl, 2.0F, 3.0F, 0.0F);
    work.ang.y = 0x4000;
    record->frame = 4.0F;
    draws = 0;
    self.draw(&self);
#ifdef SA_US
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &sai_jet_object);
#else
    CHECK_INT(draws, 1);
#endif
    last = draws - 1;
    CHECK_PTR(drawn[last].what, sai_drive_action);
    CHECK_PTR(drawn[last].texlist, &e_sai_texlist);
    CHECK_FLOAT(drawn[last].frame, 4.0F);
    check_point(&drawn[last].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[last].x, 0.0F, 0.0F, -2.0F);
    check_point(&drawn[last].y, 0.0F, 3.0F, 0.0F);
    CHECK_FLOAT(record->frame, 4.0F);
    work.mode = SAI_REV;
    work.ang.y = 0;
    work.ang.x = 0x4000;
    draws = 0;
    self.draw(&self);
    CHECK_PTR(drawn[last].what, &sai_rev_action);
    check_point(&drawn[last].y, 0.0F, 0.0F, 3.0F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    draws = 0;
    self.draw(&self);
    check_point(&drawn[last].x, 0.0F, 2.0F, 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

#ifdef SA_US
TEST(a_sais_callback_out_of_view)
{
    start();
    in_view = FALSE;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 0);
}
#else
static int jet_images[4];

static void note_jet(void)
{
    jet_images[draws & 3] = sai_jet_materials->attr_texId;
}

TEST(the_second_pictures_sai)
{
    start();
    draw_hook = note_jet;
    frame_redrawing = TRUE;
    work.tick = 6;
    record->frame = 4.0F;
    sai_jet_materials->attr_texId = 77;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &sai_jet_object);
    CHECK_INT(jet_images[1], 2); /* as the tick before drew it */
    CHECK_FLOAT(drawn[1].frame, 3.75F);
    CHECK_INT(work.tick, 6);
    CHECK_INT(sai_jet_materials->attr_texId, 77);
    CHECK_PTR(meshset_plus.vertuv, sai_tread_plus_z_uvs);
    CHECK_PTR(meshset_minus.vertuv, sai_tread_minus_z_uvs);
    rewound = 1;
    in_view = FALSE;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 1);
    CHECK_INT(jet_images[1], 0);
    draw_hook = NULL;
    CHECK_INT(work.tick, 6);
    CHECK_INT(sai_jet_materials->attr_texId, 77);
    frame_redrawing = FALSE;
}
#endif

TEST(a_sai_is_hit)
{
    int i;
    static NJS_MODEL *models[] = {
        &sai_front_model,        &sai_burner_model,
        &sai_side_plus_z_model,  &sai_side_minus_z_model,
        &sai_board_model,        sai_tread_plus_z_model,
        sai_tread_minus_z_model, &sai_head_burner_plus_z_model,
        &sai_horn_model,         &sai_head_burner_minus_z_model,
        &sai_head_model,         &sai_body_model,
    };

    start();
    hit_by(COLLISION_PLAYER);
    VARS(&work)->hit_steps = 9;
    step();
    CHECK_INT(work.mode, SAI_HIT);
    CHECK_INT(VARS(&work)->hit_steps, 0);
    CHECK_INT(VARS(&work)->hit, 1);
    CHECK_NEAR(SPRING_SPEED(&work), 0.308F, 0.0001F);
    for (i = 0; work.mode == SAI_HIT; i++) {
        CHECK(i < 40);
        step();
        CHECK_INT(registers, 0);
        CHECK_INT(draws, 3); /* its shadow, jet and body */
    }
    CHECK_INT(i, 12);
    CHECK_INT(explosions, 0);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, 12 + 8);
    CHECK_INT(frees, 2);
    CHECK_INT(kills, 1);
    for (i = 0; i < 12; i++) {
        CHECK_PTR(sai_debris_models[i], models[i]);
    }
    CHECK(sai_debris_models[12] == NULL);
}

TEST(a_sai_leaves)
{
    start();
    leaving = TRUE;
    in_view = FALSE; /* so the models still name its copies */
    step();
    CHECK_INT(registers, 0);
    CHECK_INT(frees, 2);
    CHECK_PTR(meshset_plus.vertuv, sai_tread_plus_z_uvs);
    CHECK_PTR(meshset_minus.vertuv, sai_tread_minus_z_uvs);
    /* another's copies stay */
    start();
    meshset_plus.vertuv = meshset_minus.vertuv = (void *)&self;
    sai_end(&self, &work, record);
    CHECK_PTR(meshset_plus.vertuv, &self);
    CHECK_PTR(meshset_minus.vertuv, &self);
}

TEST(what_nothing_calls)
{
    start();
    place(&players[0].pos, 0.0F, 0.0F, 99.0F);
    CHECK_INT(sai_sees(&work, &players[0], record), TRUE);
    place(&players[0].pos, -60.0F, 60.0F, 60.0F);
    CHECK_INT(sai_sees(&work, &players[0], record), FALSE);
    place(&players[0].pos, 0.0F, 0.0F, 101.0F);
    CHECK_INT(sai_sees(&work, &players[0], record), FALSE);
    /* a little way off, from far out */
    place(&work.pos, 1000.0F, 2000.0F, 3000.0F);
    place(&players[0].pos, 1050.0F, 2050.0F, 3050.0F);
    CHECK_INT(sai_sees(&work, &players[0], record), TRUE);
    place(&players[0].pos, 1100.0F, 2000.0F, 3000.0F);
    CHECK_INT(sai_sees(&work, &players[0], record), FALSE);
    place(&record->home, 1000.0F, 2000.0F, 3010.0F);
    sai_aim_home(&work, record); /* +z */
    CHECK_NEAR((Sint16)record->aim_y, -0x4000, 1);
    place(&record->home, 1010.0F, 2000.0F, 3000.0F);
    sai_aim_home(&work, record); /* +x */
    CHECK_NEAR((Sint16)record->aim_y, 0, 1);
    random_count = 1;
    randoms[0] = UNIT / 2;
    sai_aim_random(&work, record);
    CHECK_NEAR((Sint16)record->aim_y, 0x4000, 1);
    place(&record->home, 1000.0F, 2000.0F, 3010.0F);
    sai_aim_random(&work, record);
    CHECK_NEAR((Sint16)record->aim_y, 0, 1);
    random_count = 0;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&record->home, 0.0F, 0.0F, -10.0F);
    sai_aim_home(&work, record);
    CHECK_NEAR(record->aim_y, 0x4000, 1);
    work.pos.y = -5.0F;
    sides[SIDE_BELOW].level = 0.0F;
    record->bottom = 0.0F;
    shadows = 0;
    probed.x = 1.0F;
    sai_collide(&work, record);
    CHECK_FLOAT(probed.x, 0.0F);
}

TEST(a_sai_in_the_editor)
{
    start();
    edit_mode = 1;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 0x4000;
    work.tick = 4;
    step();
    CHECK_INT(prints, 1);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &drive_object);
    CHECK_PTR(drawn[1].what, &sai_jet_object);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[1].x, 0.0F, 0.0F, -1.0F);
    CHECK_FLOAT(drawn[1].material[0], 0.0F);
    CHECK_FLOAT(drawn[1].material[1], 1.0F);
    CHECK_FLOAT(material[1], 0.0F);
    CHECK_INT(sai_jet_materials->attr_texId, 1);
    CHECK_INT(work.tick, 4);
    CHECK_INT(registers, 0);
    CHECK_INT(_stack_size_, DEPTH);
}
