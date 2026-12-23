/* modules/shooting/scenery.c: the land and the cloud under the tornado */
#include "check.h"

#include "shooting/scenery.c"

#include "src/object/objects.h"

static NJS_COLOR uvs[2][4];
static NJS_MESHSET meshsets[2] = {{.vertuv = uvs[0]}, {.vertuv = uvs[1]}};
static NJS_MODEL models[2] = {{.meshsets = &meshsets[0]},
                              {.meshsets = &meshsets[1]}};
NJS_OBJECT act1_cloud_object = {.model = &models[0]};
NJS_OBJECT act2_cloud_object = {.model = &models[1]};
static Bool event;
static NJS_POINT3 sun;
static int suns;

Bool shooting_event_playing(void)
{
    return event;
}

void njFogDisable(void)
{
}

void lens_draw(NJS_POINT3 *pos)
{
    sun = *pos;
    suns++;
}

static void begin(void (*step)(struct task *task))
{
    world_begin();
    made = 1;
    draws = 0;
    WORK->mode = 0;
    SELF->step = step;
    place(&PLAYER(0)->pos, 100.0F, 200.0F, 300.0F);
    memset(&PLAYER(0)->ang, 0, sizeof PLAYER(0)->ang);
    SELF->step(SELF);
    CHECK_INT(draws, 0);
}

TEST(the_land_lies_far_under_the_player)
{
    begin(shooting_scenery_step);
    CHECK_INT(made, 2);
    CHECK_PTR(MADE(0)->task.step, cloud_step);
    SELF->step(SELF);
    CHECK_PTR(drawn[0].what, &act1_land_object);
    CHECK_VEC(drawn[0].at, 100.0F, -3800.0F, 300.0F, 0.0F);
    CHECK_NEAR(njScalor(&drawn[0].x), 4.0F, 1e-5F);
    CHECK_INT(suns, 1);
    CHECK_VEC(sun, -3949.08F, 33018.02F, -4125.56F, 0.01F);
    event = TRUE;
    SELF->step(SELF);
    CHECK_VEC(drawn[1].at, 0.0F, -4000.0F, 0.0F, 0.0F);
    CHECK_INT(suns, 1);
    event = FALSE;
    shooting_act = 1;
    SELF->step(SELF);
    CHECK_PTR(drawn[2].what, &act2_land_object);
    CHECK_INT(suns, 1);
    frame_step = 1;
    SELF->draw(SELF);
    CHECK_INT(draws, 3);
    WORK->mode = SCENERY_STILL;
    frame_step = 0;
    SELF->step(SELF);
    CHECK_INT(draws, 3);
    CHECK_LOG("step children;step children;step children;step children;step "
              "children;");
    SELF->destructor(SELF);
    CHECK_POPPED();
}

TEST(the_cloud_drifts_in_two_layers)
{
    int act, i, j;
    void *cloud;

    for (act = 0; act < 2; act++) {
        shooting_act = act;
        cloud = act ? &act2_cloud_object : &act1_cloud_object;
        begin(cloud_step);
        PLAYER(0)->ang.y = 0x4000;
        for (i = 1; i <= 200; i++) {
            draws = 0;
            SELF->step(SELF);
            for (j = 0; j < 4; j++) {
                CHECK_INT(uvs[act][j].tex.u, 0);
                CHECK_INT(uvs[act][j].tex.v, (256 * 2 - (2 * i)) & 0xff);
            }
        }
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[0].what, cloud);
        CHECK_PTR(drawn[1].what, cloud);
        CHECK_VEC(drawn[0].at, 100.0F, -1800.0F, 300.0F, 0.0F);
        CHECK_VEC(drawn[1].at, 100.0F, -3800.0F, 300.0F, 0.0F);
        CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -24.0F, 1e-3F);
        CHECK_VEC(drawn[1].y, 0.0F, 1.0F, 0.0F, 1e-5F);
        event = TRUE;
        SELF->step(SELF);
        CHECK_VEC(drawn[2].at, 0.0F, -2000.0F, 0.0F, 0.0F);
        event = FALSE;
    }
    CHECK_INT(stub_calls("draw_attr_save"), 402);
    CHECK_INT(stub_calls("draw_attr_restore"), 402);
    CHECK_INT(stub_calls("draw_set_material"), 804);
    draws = 0;
    WORK->mode = SCENERY_STILL;
    SELF->step(SELF);
    CHECK_INT(draws, 0);
    SELF->destructor(SELF);
    CHECK_POPPED();
}

TEST(the_low_cloud_lies_lower)
{
    begin(shooting_low_cloud_step);
    event = TRUE; /* which it doesn't mind */
    SELF->step(SELF);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &act2_cloud_object);
    CHECK_VEC(drawn[0].at, 100.0F, -11800.0F, 300.0F, 0.0F);
    CHECK_NEAR(njScalor(&drawn[0].x), 8.0F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[0].y), 1.0F, 1e-5F);
    /* in a pause it draws as the other cloud does, and where that is */
    draws = 0;
    SELF->draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &act1_cloud_object);
    CHECK_VEC(drawn[0].at, 100.0F, -1800.0F, 300.0F, 0.0F);
    WORK->mode = SCENERY_STILL;
    SELF->step(SELF);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}
