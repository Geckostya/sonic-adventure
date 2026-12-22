/* modules/shooting/fire.c: a flame, and the tornado's six */
#include "check.h"

#include "shooting/fire.c"

#include "src/object/objects.h"

static int frame;
static NJS_TEXLIST *list;
static Float alpha;

#define TORNADO (&units[20].body.work)

void njFogDisable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha = a;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_FLOAT(sprite->sx, FIRE_SIZE);
    CHECK_FLOAT(sprite->sy, FIRE_SIZE);
    CHECK_VEC(sprite->p, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_PTR(sprite->tanim, fire_l_frames);
    frame = n;
    list = sprite->tlist;
    note_draw(sprite);
}

static void begin(void)
{
    world_begin();
    unit_init(&units[20]);
    place(&TORNADO->pos, 100.0F, 200.0F, 300.0F);
    TORNADO->ang.x = TORNADO->ang.z = 0;
    TORNADO->ang.y = 0x4000;
    SELF->parent = &units[20].task;
    WORK->mode = 0;
    WORK->timer = 0;
}

TEST(a_flame_burns_where_it_started)
{
    int i;

    begin();
    fire_l_step(SELF);
    CHECK_INT(draws, 0);
    TORNADO->pos.x = 0.0F;
    for (i = 1; i <= 8; i++) {
        fire_l_step(SELF);
        CHECK_INT(draws, i);
        CHECK_INT(frame, i % 8);
        CHECK_PTR(list, &fire_l_texlist);
        CHECK_VEC(drawn[i - 1].at, 100.0F, 200.0F, 300.0F, 0.0F);
    }
    fire_l_step(SELF);
    CHECK_LOG("%s", "");
    fire_l_step(SELF);
    CHECK_LOG("destroy;");
    CHECK_INT(draws, 8);
    CHECK_POPPED();
}

TEST(one_with_no_parent_s_work_keeps_its_place)
{
    begin();
    SELF->parent->work = NULL;
    fire_l_step(SELF);
    fire_l_step(SELF);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    begin();
    SELF->parent->work = NULL;
    WORK->timer = 5;
    pom_step(SELF);
    CHECK_INT(WORK->mode, FIRE_BURN);
    CHECK_INT(WORK->timer, 5);
}

TEST(a_flame_that_loops)
{
    int i;

    begin();
    FIRE_FRAME(WORK) = 0;
    for (i = 0; i < 20; i++) {
        fire_l_loop(WORK);
        CHECK_INT(frame, i % 8);
    }
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_POPPED();
}

TEST(six_burn_on_the_tornado)
{
    int i, j;

    for (i = 0; i < POM_POINTS; i++) {
        pom_points[i][0] = i + 1.0F;
        pom_points[i][1] = 10.0F * i;
        pom_points[i][2] = 0.0F;
    }
    begin();
    pom_step(SELF);
    CHECK_INT(draws, 0);
    for (i = 0; i < 8; i++) {
        draws = 0;
        TORNADO->pos.x += 1.0F; /* and move with it */
        pom_step(SELF);
        CHECK_INT(draws, 6);
        CHECK_INT(frame, i);
        CHECK_PTR(list, &pom_texlist);
        CHECK_FLOAT(alpha, 0.0F);
        for (j = 0; j < 6; j++) {
            CHECK_VEC(drawn[j].at, 101.0F + i, 200.0F + (10.0F * j), 299.0F - j,
                      1e-3F);
        }
    }
    draws = 0;
    pom_step(SELF);
    CHECK_LOG("%s", "");
    pom_step(SELF);
    CHECK_LOG("destroy;");
    CHECK_INT(draws, 0);
    CHECK_POPPED();
}
