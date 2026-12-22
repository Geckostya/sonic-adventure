/* modules/shooting/boss.c: the boss that flies behind the tornado */
#include "check.h"

#include <ninja.h>

/* its parts' actions, each long enough for the longest test */
static NJS_MOTION motions[15];
NJS_ACTION dat_0c98013c = {NULL, &motions[0]};
NJS_ACTION dat_0c981a80 = {NULL, &motions[1]};
NJS_ACTION dat_0c981e64 = {NULL, &motions[2]};
NJS_ACTION dat_0c985fc8 = {NULL, &motions[3]};
NJS_ACTION dat_0c98665c = {NULL, &motions[4]};
NJS_ACTION dat_0c987500 = {NULL, &motions[5]};
NJS_ACTION dat_0c987da4 = {NULL, &motions[6]};
NJS_ACTION dat_0c988c68 = {NULL, &motions[7]};
NJS_ACTION dat_0c988e8c = {NULL, &motions[8]};
NJS_ACTION dat_0c989e10 = {NULL, &motions[9]};
NJS_ACTION dat_0c98ac34 = {NULL, &motions[10]};
NJS_ACTION dat_0c98b818 = {NULL, &motions[11]};
NJS_ACTION dat_0c98ba3c = {NULL, &motions[12]};
NJS_ACTION dat_0c98c620 = {NULL, &motions[13]};
NJS_ACTION dat_0c98ebe4 = {NULL, &motions[14]};

#include "shooting/boss.c"

#include "src/object/objects.h"

#define PATH 9010

static NJS_POINT3 path[PATH];
NJS_POINT3 dat_0caa414c[110];
int course_span_start = 500, course_span_end = 600;
static struct {
    NJS_ACTION *action;
    Float frame;
} played[BOSS_PARTS];
static NJS_MATRIX posed; /* the base of the last pose */
static struct dust_params breath;
static NJS_POINT3 burst;

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    say("record;");
    return NULL;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *record)
{
    CHECK_PTR(record, task->motion);
    say("end;");
}

void lock_release(struct task *task)
{
    CHECK_PTR(task, SELF);
    say("let go;");
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 3.0F);
    burst = *pos;
    say("bomb;");
}

void flame_create_from(struct dust_params *params)
{
    breath = *params;
    say("flame;");
}

void snow_create_from(struct dust_params *params)
{
    breath = *params;
    say("snow;");
}

void draw_action(NJS_ACTION *action, Float frame)
{
    if (draws < BOSS_PARTS) {
        played[draws].action = action;
        played[draws].frame = frame;
    }
    note_draw(action);
}

/* node n lies n along the pose's x */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    njPushMatrix(&posed);
    njTranslate(NULL, node, 0.0F, 0.0F);
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    njPushMatrix(base);
    njGetMatrix(&posed);
    njPopMatrix(1);
    return pose_get_matrix(node, out);
}

/* the course runs along +x, a unit to a point */
static void begin(void)
{
    int i;

    world_begin();
    for (i = 0; i < PATH; i++) {
        place(&path[i], i, 0.0F, 0.0F);
    }
    for (i = 0; i < (int)(sizeof motions / sizeof motions[0]); i++) {
        motions[i].nbFrame = 1000;
    }
    shooting_path = path;
    shooting_path_index = 1150;
    WORK->mode = BOSS_INIT;
    WORK->flags = 0;
    SELF->draw = boss_draw;
    boss_step(SELF);
    draws = registers = 0;
}

static void step(int mode)
{
    draws = registers = 0;
    world_log[0] = 0;
    WORK->mode = mode;
    boss_step(SELF);
    CHECK_INT(WORK->mode, BOSS_FLY);
}

TEST(it_starts_with_a_record)
{
    begin();
    CHECK_LOG("record;");
    CHECK_INT(WORK->mode, BOSS_FLY);
    CHECK_PTR(SELF->draw, NULL);
    CHECK_INT(WORK->collision->kind, COLLISION_ENEMY);
    CHECK_FLOAT(WORK->collision->shapes[0].radius, 500.0F);
    SELF->destructor(SELF);
    CHECK_LOG("end;");
    step(77);
    CHECK_INT(draws, 0);
}

TEST(it_flies_150_points_behind)
{
    begin();
    step(BOSS_FLY);
    CHECK_VEC(WORK->pos, 1000.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(WORK->ang.x, 0);
    CHECK_INT(WORK->ang.y, 0xc000);
    CHECK_INT(draws, 4);
    CHECK_INT(registers, 1);
    CHECK_PTR(SELF->draw, boss_draw);
    shooting_path_index = 149; /* it waits at the first point */
    step(BOSS_FLY);
    CHECK_VEC(WORK->pos, 0.0F, 0.0F, 0.0F, 0.0F);
    shooting_path_index = 0;
    step(BOSS_FLY);
    CHECK_INT(draws, 4);
    shooting_path_index = 8999;
    step(BOSS_FLY);
    CHECK_VEC(WORK->pos, 8849.0F, 0.0F, 0.0F, 0.0F);
}

TEST(off_the_course_it_is_not_there)
{
    int mode, i;

    begin();
    for (mode = BOSS_FLY; mode <= BOSS_POSE_3; mode++) {
        for (i = 0; i < 2; i++) {
            shooting_path_index = 1150;
            step(mode);
            CHECK_INT(draws, 4);
            CHECK_INT(registers, 1);
            CHECK_PTR(SELF->draw, boss_draw);
            shooting_path_index = i ? 9000 : -1;
            step(mode);
            CHECK_INT(draws + registers, 0);
            CHECK_PTR(SELF->draw, NULL);
            CHECK_LOG("%s", "");
            CHECK_VEC(WORK->pos, 1000.0F, 0.0F, 0.0F, 0.0F);
        }
    }
}

TEST(it_faces_three_points_ahead)
{
    begin();
    place(&path[1003], 1000.0F, 0.0F, 5.0F);
    step(BOSS_FLY);
    CHECK_NEAR(WORK->ang.y, 0x8000, 1.0F);
    place(&path[1003], 1000.0F, 0.0F, -5.0F);
    step(BOSS_FLY);
    CHECK_NEAR(WORK->ang.y, 0x10000, 1.0F);
    place(&path[1003], 1003.0F, -5.0F, 4.0F);
    step(BOSS_FLY);
    CHECK_NEAR(WORK->ang.x, -0x2000, 1.0F);
    /* past the end it looks to the first point */
    path[0].z = 100000.0F;
    boss_face(WORK, 8996, 0);
    CHECK_NEAR(WORK->ang.y, 0xc000, 1.0F);
    boss_face(WORK, 8997, 0);
    CHECK_NEAR(WORK->ang.y, 0x8000 - 935, 2.0F);
    WORK->ang.x = WORK->ang.y = 5;
    boss_face(WORK, 9001, 0);
    boss_face(WORK, -1, 0);
    CHECK_INT(WORK->ang.x + WORK->ang.y, 10);
    boss_face(WORK, 9000, 0);
    CHECK(WORK->ang.y != 5);
}

TEST(it_can_face_along_the_other_path)
{
    int i;

    begin();
    for (i = 0; i < 110; i++) {
        place(&dat_0caa414c[i], 0.0F, 0.0F, i);
    }
    WORK->ang.x = WORK->ang.y = 5;
    boss_face_other(WORK, 499);
    boss_face_other(WORK, 601);
    CHECK_INT(WORK->ang.x + WORK->ang.y, 10);
    boss_face_other(WORK, 500);
    CHECK_NEAR(WORK->ang.y, 0x8000, 1.0F);
    CHECK_INT(WORK->ang.x, 0);
    boss_face_other(WORK, 596);
    CHECK_NEAR(WORK->ang.y, 0x8000, 1.0F);
    boss_face_other(WORK, 597); /* back to the first */
    CHECK_NEAR(WORK->ang.y, 0x10000, 1.0F);
    dat_0caa414c[0].y = 100.0F;
    boss_face_other(WORK, 600);
    CHECK_NEAR(WORK->ang.x, 0x2000, 1.0F);
}

TEST(each_mode_plays_its_row)
{
    static const int rows[6] = {0, 0, 5, 6, 7, 5};
    int mode, i;

    begin();
    for (mode = BOSS_FLY; mode <= BOSS_POSE_3; mode++) {
        step(mode);
        for (i = 0; i < BOSS_PARTS; i++) {
            CHECK_PTR(played[i].action, boss_actions[rows[mode]][i]);
            if (mode != BOSS_BREATHE && mode < BOSS_BREATHE) {
                CHECK_FLOAT(played[i].frame, mode - 1.0F);
            }
        }
        CHECK_POPPED();
    }
}

TEST(each_part_goes_round_alone)
{
    int i;

    begin();
    dat_0c985fc8.motion->nbFrame = 3;
    dat_0c98013c.motion->nbFrame = 4;
    dat_0c981e64.motion->nbFrame = 5;
    for (i = 0; i < 20; i++) {
        step(BOSS_FLY);
        CHECK_FLOAT(played[0].frame, (Float)(i % 3));
        CHECK_FLOAT(played[1].frame, (Float)(i % 4));
        CHECK_FLOAT(played[2].frame, (Float)(i % 5));
        CHECK_FLOAT(played[3].frame, (Float)i);
    }
}

TEST(the_parts_hang_from_the_body)
{
    begin();
    njTranslate(NULL, 0.0F, 7.0F, 0.0F); /* the view */
    step(BOSS_FLY);
    /* it faces +x, so the body's x is the world's +z */
    CHECK_VEC(drawn[0].at, 1000.0F, 7.0F, 0.0F, 1e-3F);
    CHECK_VEC(drawn[1].at, 1000.0F, 7.0F, 32.0F, 1e-2F);
    CHECK_VEC(drawn[2].at, 1000.0F, 7.0F, 31.0F, 1e-2F);
    CHECK_VEC(drawn[3].at, 1000.0F, 7.0F, 30.0F, 1e-2F);
    /* the world's own places leave the view out */
    CHECK_NEAR(mouth[13], 0.0F, 1e-3F);
    CHECK_NEAR(mouth[14], 40.0F, 1e-2F);
    CHECK_NEAR(part_2_tip[14], 33.0F, 1e-2F);
    CHECK_NEAR(part_3_tip[14], 38.0F, 1e-2F);
}

TEST(it_breathes_flame_from_the_mouth)
{
    begin();
    step(BOSS_FLY);
    step(BOSS_BREATHE);
    CHECK_LOG("flame;");
    CHECK_FLOAT(played[1].frame, 29.0F);
    CHECK_FLOAT(played[0].frame, 1.0F);
    CHECK_VEC(breath.pos, 1000.0F, 0.0F, 40.0F, 1e-2F);
    /* on ahead, the way the boss flies */
    CHECK_VEC(breath.speed, 60.0F, 0.0F, 0.0F, 1e-2F);
    CHECK_FLOAT(breath.scale, 20.0F);
    CHECK_FLOAT(breath.growth, 0.07F);
    step(BOSS_BREATHE); /* each step */
    CHECK_LOG("flame;");
    CHECK_FLOAT(played[1].frame, 29.0F);
    CHECK_INT(WORK->vars.b[0], 1);
    boss_frost_breathe(SELF);
    boss_frost_breathe(SELF);
    CHECK_LOG("snow;snow;");
    CHECK_VEC(breath.pos, 1000.0F, 0.0F, 40.0F, 1e-2F);
    CHECK_VEC(breath.speed, 60.0F, 0.0F, 0.0F, 1e-2F);
    CHECK_FLOAT(breath.growth, 0.038F);
}

TEST(a_hit_scores_in_two_modes)
{
    int mode;

    begin();
    step(BOSS_FLY);
    shooting_score = 0;
    for (mode = BOSS_FLY; mode <= BOSS_POSE_3; mode++) {
        WORK->flags = COLLISION_DAMAGED;
        shooting_path_index++;
        step(mode);
        CHECK_INT(shooting_score, mode < BOSS_BREATHE ? 100 : 200);
        CHECK_LOG("%s", mode == BOSS_FLY       ? "let go;bomb;"
                        : mode == BOSS_BREATHE ? "let go;bomb;flame;"
                                               : "");
        if (mode == BOSS_BREATHE) {
            CHECK_FLOAT(burst.x, 1002.0F); /* before it moves on */
        }
        WORK->flags = ~COLLISION_DAMAGED;
        step(BOSS_FLY);
        CHECK_LOG("%s", "");
    }
}
