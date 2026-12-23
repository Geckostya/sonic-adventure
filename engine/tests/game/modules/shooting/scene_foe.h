/* the tests a scene's zako and its renzako share. the file that includes this
 * defines, by the game's names:
 *  STEP, TRACK, FACE, GUN_STEP  its functions
 *  NEAR_ACTION, FAR_ACTION      what it draws near and far
 *  POINTS                       what a hit scores */
#include "modules/shooting/foes.h"

static struct task_work camera;
struct task_work *camera_work = &camera;

static NJS_POINT3 way[40];
static int start = 100, stop = 130;
static struct shooting_scene scenes[4];
static Bool seen; /* it's on the screen */

#define ACTIVE shooting_actors[2].active
#define GUN MADE(0)
#define VARS SCENE_VARS(WORK)

void njFogDisable(void)
{
}

Bool draw_on_screen(struct task_work *work)
{
    CHECK_PTR(work, WORK);
    return seen;
}

/* its scene is the third, from point 100 up to 130, along x, 10 to a point */
static void begin(void)
{
    int i;

    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    for (i = 0; i < 40; i++) {
        place(&way[i], 10.0F * i, 50.0F, 0.0F);
    }
    scenes[2].path = way;
    scenes[2].begin = &start;
    scenes[2].end = &stop;
    shooting_scenes = scenes;
    seen = editing = FALSE;
    foe_begin(STEP, COLLISION_ENEMY, 1);
    CHECK_INT(WORK->mode, SCENE_FLY);
    CHECK_INT(VARS->frame, 0);
    CHECK_INT(made, 2);
    CHECK_PTR(GUN->task.step, GUN_STEP);
    CHECK_PTR(GUN->task.parent, SELF);
    VARS->scene = 2;
    VARS->sounded = 0;
    ACTIVE = 7;
    shooting_path_index = 110;
    place(&camera.pos, 0.0F, 0.0F, 0.0F);
}

/* step it, and clear the log of its children's steps */
static void fly(void)
{
    char *found;

    world_log[0] = 0;
    foe_step(1);
    while ((found = strstr(world_log, "step children;")) != NULL) {
        memmove(found, found + 14, strlen(found + 14) + 1);
    }
}

TEST(it_flies_its_scene_s_path)
{
    int i;

    begin();
    for (i = 0; i < 20; i++) {
        shooting_path_index = 105 + i;
        fly();
        CHECK_VEC(WORK->pos, 50.0F + (10.0F * i), 50.0F, 0.0F, 0.0F);
        CHECK_INT(ACTIVE, 1);
        CHECK_FLOAT(shown, (Float)(i % 15));
        CHECK_LOG("%s", "");
    }
    CHECK_INT(draws, 20);
    CHECK_INT(registers, 20);
    CHECK_HELD();
    CHECK_POPPED();
    SELF->destructor(SELF);
    CHECK_LOG("end;");
}

TEST(it_waits_outside_its_scene)
{
    begin();
    shooting_path_index = 99;
    fly();
    CHECK_INT(WORK->mode, SCENE_WAIT);
    CHECK_INT(ACTIVE, 0);
    CHECK_INT(draws + registers, 0);
    CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    fly();
    CHECK_INT(WORK->mode, SCENE_WAIT);
    shooting_path_index = 100;
    fly(); /* it takes its place, and draws from the next step */
    CHECK_INT(WORK->mode, SCENE_FLY);
    CHECK_VEC(WORK->pos, 0.0F, 50.0F, 0.0F, 0.0F);
    CHECK_INT(draws + registers, 0);
    fly();
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
}

TEST(it_goes_past_its_scene_s_end)
{
    begin();
    shooting_path_index = 129;
    fly();
    CHECK_INT(WORK->mode, SCENE_FLY);
    shooting_path_index = 130;
    fly();
    CHECK_INT(WORK->mode, SCENE_WAIT);
    CHECK_INT(ACTIVE, 0);
    fly();
    CHECK_INT(WORK->mode, SCENE_WAIT);
    shooting_path_index = 131;
    fly();
    CHECK_INT(WORK->mode, SCENE_GONE);
    ACTIVE = 7;
    foe_step(1);
    CHECK_LOG("destroy;");
    CHECK_INT(ACTIVE, 0);
    /* from flight it takes one step more, through its wait */
    begin();
    shooting_path_index = 131;
    fly();
    CHECK_INT(WORK->mode, SCENE_WAIT);
    fly();
    CHECK_INT(WORK->mode, SCENE_GONE);
}

TEST(it_faces_three_points_ahead)
{
    begin();
    way[13].y = 50.0F + 30.0F;
    fly();
    CHECK_NEAR((Uint16)WORK->ang.y, 0xc000, 1.0F); /* along x */
    CHECK_NEAR(WORK->ang.x, 0x2000, 1.0F); /* and up */
    CHECK_INT(WORK->ang.z, 0);
    place(&way[13], 100.0F, 50.0F, 30.0F);
    fly();
    CHECK_NEAR((Uint16)WORK->ang.y, 0x8000, 1.0F); /* along z */
    CHECK_INT(WORK->ang.x, 0);
    /* its last points face the path's first */
    shooting_path_index = 126;
    fly();
    CHECK_NEAR((Uint16)WORK->ang.y, 0xc000, 1.0F);
    shooting_path_index = 127;
    fly();
    CHECK_NEAR((Uint16)WORK->ang.y, 0x4000, 1.0F);
    WORK->ang.x = WORK->ang.y = 0x123;
    FACE(WORK, 99, 0);
    FACE(WORK, 131, 0);
    CHECK_INT(WORK->ang.x, 0x123);
    CHECK_INT(WORK->ang.y, 0x123);
    FACE(WORK, 130, 0); /* the end itself still turns it */
    CHECK_NEAR((Uint16)WORK->ang.y, 0x4000, 1.0F);
}

TEST(it_draws_simpler_from_afar)
{
    begin();
    place(&WORK->pos, 10.0F, 20.0F, 30.0F);
    place(&camera.pos, 10.0F, 20.0F, 30.0F + 999.0F);
    WORK->ang.x = WORK->ang.y = 0x4000; /* a point turns about x, then y */
    VARS->frame = 9;
    SELF->draw(SELF);
    CHECK_PTR(drawn[0].what, &NEAR_ACTION);
    CHECK_FLOAT(shown, 9.0F);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F); /* twice the size */
    CHECK_VEC(drawn[0].y, 2.0F, 0.0F, 0.0F, 1e-4F);
    camera.pos.z = 30.0F + 1000.0F;
    SELF->draw(SELF);
    CHECK_PTR(drawn[1].what, &FAR_ACTION);
    CHECK_POPPED();
    frame_step = 1;
    SELF->draw(SELF);
    frame_step = 0;
    event = TRUE;
    SELF->draw(SELF);
    event = FALSE;
    shooting_path_index = 99;
    SELF->draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(a_hit_sends_it_tumbling)
{
    int i;

    begin();
    fly();
    DICE(0.0, 0.5, 0.75, 0.25, 0.75, 0.0);
    WORK->flags = COLLISION_DAMAGED;
    ACTIVE = 7;
    fly();
    CHECK_LOG("let go;score %d;count;bomb 3;sound %d;", POINTS, SE_HIT);
    CHECK_PTR(scorer, WORK);
    CHECK_INT(WORK->mode, SCENE_FALL);
    CHECK_VEC(WORK->scl, -5.0F, 5.0F, 2.5F, 0.0F);
    CHECK_INT(registers, 2);
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0;
    for (i = 1; i <= 120; i++) {
        fly();
        CHECK_LOG("%s", i % 8 == 0 ? "bomb 3;" : "");
        CHECK_INT((Sint16)WORK->ang.x, (Sint16)(-512 * i));
        CHECK_INT((Sint16)WORK->ang.y, (Sint16)(512 * i));
        CHECK_INT((Sint16)WORK->ang.z, (Sint16)(-1024 * i));
        CHECK_INT(ACTIVE, 0);
    }
    CHECK_INT(draws, 122);
    CHECK_INT(registers, 2);
    /* 120 steps at 5 up, less 0.3 more each */
    CHECK_VEC(WORK->pos, 100.0F - 600.0F, 50.0F + 600.0F - 2142.0F, 300.0F,
              0.1F);
    CHECK_INT(WORK->mode, SCENE_FALL);
    fly();
    CHECK_INT(WORK->mode, SCENE_GONE);
    foe_step(1);
    CHECK_LOG("destroy;");
}

TEST(a_fall_ends_as_its_scene_does)
{
    begin();
    WORK->flags = COLLISION_DAMAGED;
    fly();
    shooting_path_index = 130; /* it falls on, unseen */
    draws = 0;
    fly();
    CHECK_INT(WORK->mode, SCENE_FALL);
    CHECK_INT(draws, 0);
    shooting_path_index = 131;
    fly();
    CHECK_INT(WORK->mode, SCENE_GONE);
    /* a hit counts while it waits, too */
    begin();
    shooting_path_index = 99;
    fly();
    WORK->flags = COLLISION_DAMAGED;
    fly();
    CHECK_LOG("let go;score %d;count;bomb 3;sound %d;", POINTS, SE_HIT);
    CHECK_INT(WORK->mode, SCENE_FALL);
}

TEST(the_editor_holds_it)
{
    begin();
    editing = TRUE;
    fly();
    CHECK_INT(draws + registers, 0);
    CHECK_INT(WORK->mode, SCENE_FLY);
    CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(ACTIVE, 7);
}

TEST(it_sounds_once_as_it_nears)
{
    begin();
    place(&PLAYER(0)->pos, 100.0F, 50.0F, 1039.3F);
    fly();
    CHECK_LOG("%s", "");
    PLAYER(0)->pos.z = -1039.2F;
    fly();
    CHECK_LOG("sound %d;", SE_ZAKO_NEAR);
    fly();
    CHECK_LOG("%s", "");
}

/* the gun rides it, and fires as long as it's on the screen */
static void gun_step(void)
{
    world_log[0] = 0;
    GUN->task.step(&GUN->task);
    CHECK_LOG("step children;");
}

TEST(its_gun_fires_every_31_steps_seen)
{
    int i;

    begin();
    fly();
    place(&PLAYER(0)->pos, 130.0F, 90.0F, 0.0F);
    memset(&GUN->body, 0xa5, sizeof GUN->body);
    GUN->body.work.mode = 0;
    gun_step();
    CHECK_INT(GUN->body.work.mode, 1);
    CHECK_INT(
        GUN->body.work.ang.x | GUN->body.work.ang.y | GUN->body.work.ang.z, 0);
    gun_step();
    CHECK_VEC(GUN->body.work.pos, 100.0F, 50.0F, 0.0F, 0.0F);
    CHECK_INT(made, 2);
    seen = TRUE;
    for (i = 0; i < 65; i++) {
        gun_step();
        CHECK_INT(made, 3 + (i / 31));
    }
    CHECK_PTR(MADE(1)->task.step, scene_shot_step);
    CHECK_PTR(MADE(1)->task.parent, &GUN->task);
    seen = FALSE; /* out of sight its wait stands still */
    for (i = 0; i < 40; i++) {
        gun_step();
    }
    seen = TRUE;
    for (i = 0; i < 28; i++) {
        gun_step();
        CHECK_INT(made, 5);
    }
    gun_step();
    CHECK_INT(made, 6);
    /* it stops as the craft does */
    WORK->mode = SCENE_FALL;
    WORK->pos.x = 0.0F;
    for (i = 0; i < 40; i++) {
        gun_step();
    }
    CHECK_INT(made, 6);
    CHECK_VEC(GUN->body.work.pos, 100.0F, 50.0F, 0.0F, 0.0F);
}
