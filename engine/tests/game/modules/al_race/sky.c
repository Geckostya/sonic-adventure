/* modules/al_race/sky.c: the dome around the course */
#include "check.h"

#include "al_race/sky.c"

#include "things.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static int stage_act = 0x2300 | ACT_COURSE;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void njFogDisable(void)
{
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &sky_texlist);
    say("load %s;", name);
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    say("release;");
    return 1;
}

static void begin(void)
{
    world_begin();
    place(&camera.pos, 100.0F, 200.0F, 300.0F);
    race_sky_step(SELF);
}

TEST(the_sky_hangs_about_the_camera)
{
    begin();
    CHECK_LOG("load BG_AL_RACE02;");
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &sky_object);
    CHECK_FLOAT(drawn[0].at.x, 100.0F);
    CHECK_FLOAT(drawn[0].at.y, 60.0F);
    CHECK_FLOAT(drawn[0].at.z, 300.0F);
    CHECK_INT(stub_calls("draw_control_save"), 1);
    CHECK_INT(stub_calls("draw_control_restore"), 1);
    CHECK_POPPED();
    frame_step = 1;
    sky_step(SELF);
    CHECK_INT(draws, 1);
}

TEST(the_sky_goes_with_the_course)
{
    begin();
    stage_act = 0x2300 | ACT_HALL;
    sky_step(SELF);
    sky_step(SELF);
    CHECK_INT(draws, 1);
    CHECK_INT(SKY(SELF)->mode, SKY_SHOW);
    stage_act = 0x2300 | ACT_COURSE;
    sky_step(SELF);
    CHECK_INT(draws, 2);
    CHECK_LOG("load BG_AL_RACE02;"); /* once */
    stage_act = 0x2400 | ACT_COURSE;
    sky_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 2);
    sky_destroy(SELF);
    sky_destroy(SELF);
    CHECK_LOG("release;");
    stage_act = 0x2300 | ACT_COURSE;
    SKY(SELF)->mode = 5;
    sky_step(SELF);
    CHECK_LOG("kill;");
}
